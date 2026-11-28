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
	if (Plan.Waterfall.Drop < 800.f || Plan.Waterfall.Drop > 1500.f)
	{
		return FString::Printf(TEXT("waterfall drop %.0f cm, wanted 800-1500"), Plan.Waterfall.Drop);
	}
	return FString();
}
