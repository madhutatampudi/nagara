// NAGARA - land plan rules: fractions to local space, and the data check. Pure rules, no actor access.

#include "NagaraTerrain.h"

namespace
{
	/** Plan fraction to cm, from the spec's sizes (X 0..SizeX, Y -SizeY/2..+SizeY/2 as fractions -0.5..0.5) */
	FVector2D ToCm(const FNagaraTerrainSpec& Spec, const FVector2D& F)
	{
		return FVector2D(F.X * Spec.SizeX, F.Y * Spec.SizeY);
	}

	bool PointInPolygon(const TArray<FVector2D>& Poly, const FVector2D& P)
	{
		bool bInside = false;
		for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
		{
			if ((Poly[i].Y > P.Y) != (Poly[j].Y > P.Y)
				&& P.X < (Poly[j].X - Poly[i].X) * (P.Y - Poly[i].Y) / (Poly[j].Y - Poly[i].Y) + Poly[i].X)
			{
				bInside = !bInside;
			}
		}
		return bInside;
	}

	float DistanceToPolygonEdges(const TArray<FVector2D>& Poly, const FVector2D& P)
	{
		float Best = TNumericLimits<float>::Max();
		for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
		{
			const FVector2D Closest = FMath::ClosestPointOnSegment2D(P, Poly[j], Poly[i]);
			Best = FMath::Min(Best, float(FVector2D::Distance(P, Closest)));
		}
		return Best;
	}

	float Cross(const FVector2D& O, const FVector2D& A, const FVector2D& B)
	{
		return float((A.X - O.X) * (B.Y - O.Y) - (A.Y - O.Y) * (B.X - O.X));
	}

	/** Proper crossing of two segments (shared end points do not count; the caller skips neighbours) */
	bool SegmentsCross(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D)
	{
		const float D1 = Cross(A, B, C), D2 = Cross(A, B, D), D3 = Cross(C, D, A), D4 = Cross(C, D, B);
		return ((D1 > 0.f) != (D2 > 0.f)) && ((D3 > 0.f) != (D4 > 0.f)) && D1 != 0.f && D2 != 0.f && D3 != 0.f && D4 != 0.f;
	}
}

FVector2D NagaraTerrain::PlanToLocal(const FNagaraTerrain& T, const FVector2D& Fraction)
{
	return FVector2D(Fraction.X * T.SizeX, Fraction.Y * T.SizeY);
}

FString NagaraTerrain::ValidatePlan(const FNagaraLandPlan& Plan, const FNagaraTerrainSpec& Spec)
{
	if (Plan.Outline.Num() < 12 || Plan.Outline.Num() > 20)
	{
		return FString::Printf(TEXT("outline has %d points, wanted 12-20"), Plan.Outline.Num());
	}

	// outline in cm, and no self-crossing
	TArray<FVector2D> Poly;
	for (const FVector2D& F : Plan.Outline)
	{
		Poly.Add(ToCm(Spec, F));
	}
	const int32 N = Poly.Num();
	for (int32 a = 0; a < N; ++a)
	{
		for (int32 b = a + 2; b < N; ++b)
		{
			if (a == 0 && b == N - 1)
			{
				continue; // neighbours through the closing edge
			}
			if (SegmentsCross(Poly[a], Poly[(a + 1) % N], Poly[b], Poly[(b + 1) % N]))
			{
				return FString::Printf(TEXT("outline edges %d and %d cross"), a, b);
			}
		}
	}

	// start and goal ends need the same clearance BuildOutline asks for (cm)
	const float EndNeed = FMath::Max(Spec.EndsInside, Spec.MinPlayableWidth * 0.5f) + 3000.f;
	const FVector2D Ends[4] = { FVector2D(0.09, -0.08), FVector2D(0.09, 0.08), FVector2D(0.91, -0.08), FVector2D(0.91, 0.08) };
	for (const FVector2D& E : Ends)
	{
		const FVector2D P = ToCm(Spec, E);
		if (!PointInPolygon(Poly, P))
		{
			return FString::Printf(TEXT("end point (%.2f, %.2f) is outside the outline"), E.X, E.Y);
		}
		const float Edge = DistanceToPolygonEdges(Poly, P);
		if (Edge < EndNeed)
		{
			return FString::Printf(TEXT("end point (%.2f, %.2f) is %.0f cm from an edge, needs %.0f"), E.X, E.Y, Edge, EndNeed);
		}
	}

	for (const FNagaraPlannedLandmark& L : Plan.Landmarks)
	{
		if (!PointInPolygon(Poly, ToCm(Spec, L.Spot)))
		{
			return FString::Printf(TEXT("landmark %d spot is outside the outline"), int32(L.Id));
		}
		if (!PointInPolygon(Poly, ToCm(Spec, L.Approach)))
		{
			return FString::Printf(TEXT("landmark %d approach is outside the outline"), int32(L.Id));
		}
	}

	if (Plan.River.Num() < 4 || Plan.River.Num() > 8)
	{
		return FString::Printf(TEXT("river has %d points, wanted 4-8"), Plan.River.Num());
	}
	const float PoolGap = float(FVector2D::Distance(ToCm(Spec, Plan.River[0]), ToCm(Spec, Plan.Waterfall.Pool)));
	if (PoolGap > Plan.Waterfall.PoolRadius)
	{
		return FString::Printf(TEXT("river starts %.0f cm from the pool, wanted within %.0f"), PoolGap, Plan.Waterfall.PoolRadius);
	}
	if (Plan.Waterfall.Drop < 800.f || Plan.Waterfall.Drop > 3000.f)
	{
		return FString::Printf(TEXT("waterfall drop %.0f cm, wanted 800-3000"), Plan.Waterfall.Drop);
	}
	if (Plan.Waterfall.Width < 400.f || Plan.Waterfall.Width > 2.f * Plan.Waterfall.PoolRadius)
	{
		return FString::Printf(TEXT("waterfall width %.0f cm does not fit the plunge pool"), Plan.Waterfall.Width);
	}
	return FString();
}

void NagaraTerrain::BuildPlannedOutline(FNagaraTerrain& T, FRandomStream& Rng)
{
	const FNagaraTerrainSpec& S = T.Spec;
	const int32 Num = T.NumX * T.NumY;
	const float Half = T.SizeY * 0.5f;

	// The polygon is drawn by hand, so its bays are gentler than BuildOutline's: the edge moves outward only, by up to
	// BayDepth (cm) of 2D noise with a feature size of BayScale (cm), faded to nothing within EndNeed of the start and
	// the goal (full strength EndFade, cm, beyond that). The noise is steepened (tanh) so bays and points are distinct. The fine wobble (two sines along the edge, as BuildOutline's) keeps any stretch off a single row of samples.
	const float BayDepth = 2500.f;
	const float BayScale = 7000.f;
	const float BayGain = 6.f; // steepening of the noise; sets how sharply a bay turns into a point
	// the bays lean outward: 0..1 of BayDepth (0 to 25 m out), never in. The drawn polygon is the least land (a decision:
	// the hand-drawn shape, its landmarks and its width are never eaten); the bays open it. Tight noise (feature size
	// BayScale) so that even a 100 m edge swings by well over 8 m instead of running parallel to the drawn line.
	const float BayLean = 0.5f;
	const float EndFade = 2000.f;
	const float WobbleA = 150.f, WobbleB = 50.f;
	const float EndNeed = FMath::Max(S.EndsInside, S.MinPlayableWidth * 0.5f) + 3000.f;
	const FVector2D BayOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const float PhaseA = Rng.FRandRange(0.f, 2.f * PI);
	const float PhaseB = Rng.FRandRange(0.f, 2.f * PI);
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;

	TArray<FVector2D> Poly;
	TArray<float> Reach; // arc length at the start of each edge
	float Perimeter = 0.f;
	for (const FVector2D& F : S.Plan.Outline)
	{
		Poly.Add(PlanToLocal(T, F));
	}
	const int32 N = Poly.Num();
	for (int32 i = 0; i < N; ++i)
	{
		Reach.Add(Perimeter);
		Perimeter += float(FVector2D::Distance(Poly[i], Poly[(i + 1) % N]));
	}

	TArray<uint8> Inside;
	Inside.Init(0, Num);
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D P(X * S.CellSize, -Half + Y * S.CellSize);
			// nearest edge, and how far along the outline that point lies; the winding does not matter (even-odd)
			float Edge = TNumericLimits<float>::Max();
			float Along = 0.f;
			for (int32 i = 0; i < N; ++i)
			{
				const FVector2D& A = Poly[i];
				const FVector2D& B = Poly[(i + 1) % N];
				const FVector2D Closest = FMath::ClosestPointOnSegment2D(P, A, B);
				const float D = float(FVector2D::Distance(P, Closest));
				if (D < Edge)
				{
					Edge = D;
					Along = Reach[i] + float(FVector2D::Distance(A, Closest));
				}
			}
			const float Signed = PointInPolygon(Poly, P) ? Edge : -Edge;
			const float Near = FMath::Min(float(FVector2D::Distance(P, StartAt)), float(FVector2D::Distance(P, GoalAt)));
			const float Fade = FMath::SmoothStep(0.f, 1.f, (Near - EndNeed) / EndFade);
			const float Bays = BayDepth * (BayLean + (1.f - BayLean) * FMath::Tanh(BayGain * FMath::PerlinNoise2D(P / BayScale + BayOff))) * Fade;
			const float Wobble = WobbleA * FMath::Sin(Along / 160.f + PhaseA) + WobbleB * FMath::Sin(Along / 230.f + PhaseB);
			Inside[T.Index(X, Y)] = Signed + Bays + Wobble > 0.f ? 1 : 0;
		}
	}

	// only the land joined to the start counts (any pocket cut off by a deep bay is scenery)
	// flood the 4-connected land from the start sample
	const int32 StartIndex = T.Index(FMath::Clamp(FMath::RoundToInt(StartAt.X / S.CellSize), 0, T.NumX - 1), FMath::Clamp(FMath::RoundToInt((StartAt.Y + Half) / S.CellSize), 0, T.NumY - 1));
	if (Inside[StartIndex])
	{
		TArray<uint8> Joined;
		Joined.Init(0, Num);
		TArray<int32> Stack;
		Stack.Add(StartIndex);
		Joined[StartIndex] = 1;
		while (Stack.Num() > 0)
		{
			const int32 I = Stack.Pop(EAllowShrinking::No);
			const int32 X = I % T.NumX, Y = I / T.NumX;
			const int32 Nx[4] = { X - 1, X + 1, X, X };
			const int32 Ny[4] = { Y, Y, Y - 1, Y + 1 };
			for (int32 k = 0; k < 4; ++k)
			{
				if (Nx[k] < 0 || Ny[k] < 0 || Nx[k] >= T.NumX || Ny[k] >= T.NumY)
				{
					continue;
				}
				const int32 J = T.Index(Nx[k], Ny[k]);
				if (Inside[J] && !Joined[J])
				{
					Joined[J] = 1;
					Stack.Add(J);
				}
			}
		}
		Inside = Joined;
	}

	// a planned world has no ridge spurs
	T.SpurMask.Reset();
	T.SpurTips.Reset();
	T.SpurDirs.Reset();
	BuildEdgeDistance(T, Inside);
}
