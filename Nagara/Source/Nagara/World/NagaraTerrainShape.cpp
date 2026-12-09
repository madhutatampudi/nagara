// NAGARA - map generation: the world's outline. The playable land is an irregular band inside the rectangle, with
// bays and points; beyond it the biome closes the world (a bank too steep to climb, or deep water in the Wetlands).
// Design: Docs/Design/2026-11-14-handmade-pieces-map-design.md, section 5.

#include "NagaraTerrain.h"
#include "Math/RandomStream.h"

namespace
{
	float ShapeSmooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	/** Softplus: a smooth max(0, Z) */
	float ShapeSoftPlus(float Z)
	{
		return Z > 20.f ? Z : FMath::Loge(1.f + FMath::Exp(Z));
	}

	/** About max(V, Floor), but smooth: a limited curve keeps bending instead of running along the limit */
	float ShapeSoftFloor(float V, float Floor, float Softness)
	{
		return Floor + Softness * ShapeSoftPlus((V - Floor) / Softness);
	}

	/** About min(V, Ceiling), smooth */
	float ShapeSoftCeiling(float V, float Ceiling, float Softness)
	{
		return Ceiling - Softness * ShapeSoftPlus((Ceiling - V) / Softness);
	}

	/** Two-pass chamfer distance (in samples) from every sample to the nearest Source sample. Samples beyond the
	 *  map count as sources when bEdgeIsSource. */
	void ShapeChamfer(const FNagaraTerrain& T, const TArray<uint8>& Source, bool bEdgeIsSource, TArray<float>& Dist)
	{
		const int32 NX = T.NumX, NY = T.NumY;
		constexpr float Straight = 1.f;
		constexpr float Diagonal = 1.41421356f;
		Dist.SetNumUninitialized(NX * NY);
		for (int32 i = 0; i < Dist.Num(); ++i)
		{
			Dist[i] = Source[i] ? 0.f : BIG_NUMBER;
		}
		const float Edge = bEdgeIsSource ? 0.f : BIG_NUMBER;
		auto Get = [&](int32 X, int32 Y) { return (X >= 0 && Y >= 0 && X < NX && Y < NY) ? Dist[Y * NX + X] : Edge; };
		for (int32 Y = 0; Y < NY; ++Y)
		{
			for (int32 X = 0; X < NX; ++X)
			{
				float& D = Dist[Y * NX + X];
				if (D > 0.f)
				{
					D = FMath::Min(D, FMath::Min(FMath::Min(Get(X - 1, Y) + Straight, Get(X - 1, Y - 1) + Diagonal), FMath::Min(Get(X, Y - 1) + Straight, Get(X + 1, Y - 1) + Diagonal)));
				}
			}
		}
		for (int32 Y = NY - 1; Y >= 0; --Y)
		{
			for (int32 X = NX - 1; X >= 0; --X)
			{
				float& D = Dist[Y * NX + X];
				if (D > 0.f)
				{
					D = FMath::Min(D, FMath::Min(FMath::Min(Get(X + 1, Y) + Straight, Get(X + 1, Y + 1) + Diagonal), FMath::Min(Get(X, Y + 1) + Straight, Get(X - 1, Y + 1) + Diagonal)));
				}
			}
		}
	}

	/** Chamfer distance as above (no edge sources), also carrying each sample's nearest source's value of Value */
	void ShapeChamferCarry(const FNagaraTerrain& T, const TArray<uint8>& Source, const TArray<float>& Value, TArray<float>& Carried)
	{
		const int32 NX = T.NumX, NY = T.NumY;
		constexpr float Straight = 1.f;
		constexpr float Diagonal = 1.41421356f;
		TArray<float> Dist;
		Dist.SetNumUninitialized(NX * NY);
		Carried.SetNumUninitialized(NX * NY);
		for (int32 i = 0; i < Dist.Num(); ++i)
		{
			Dist[i] = Source[i] ? 0.f : BIG_NUMBER;
			Carried[i] = Value[i];
		}
		auto Relax = [&](int32 X, int32 Y, int32 NXo, int32 NYo, float W)
		{
			if (NXo < 0 || NYo < 0 || NXo >= NX || NYo >= NY)
			{
				return;
			}
			const int32 I = Y * NX + X, J = NYo * NX + NXo;
			if (Dist[J] + W < Dist[I])
			{
				Dist[I] = Dist[J] + W;
				Carried[I] = Carried[J];
			}
		};
		for (int32 Y = 0; Y < NY; ++Y)
		{
			for (int32 X = 0; X < NX; ++X)
			{
				Relax(X, Y, X - 1, Y, Straight);
				Relax(X, Y, X - 1, Y - 1, Diagonal);
				Relax(X, Y, X, Y - 1, Straight);
				Relax(X, Y, X + 1, Y - 1, Diagonal);
			}
		}
		for (int32 Y = NY - 1; Y >= 0; --Y)
		{
			for (int32 X = NX - 1; X >= 0; --X)
			{
				Relax(X, Y, X + 1, Y, Straight);
				Relax(X, Y, X + 1, Y + 1, Diagonal);
				Relax(X, Y, X, Y + 1, Straight);
				Relax(X, Y, X - 1, Y + 1, Diagonal);
			}
		}
	}

	/** 4-neighbour flood over samples where Mask equals Value, from every seed given */
	void ShapeFlood(const FNagaraTerrain& T, const TArray<uint8>& Mask, uint8 Value, TArray<int32> Stack, TArray<uint8>& Seen)
	{
		Seen.SetNumZeroed(T.NumX * T.NumY);
		for (const int32 I : Stack)
		{
			Seen[I] = 1;
		}
		while (Stack.Num() > 0)
		{
			const int32 I = Stack.Pop(EAllowShrinking::No);
			const int32 X = I % T.NumX, Y = I / T.NumX;
			for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				if (T.IsInside(X + D.X, Y + D.Y))
				{
					const int32 N = T.Index(X + D.X, Y + D.Y);
					if (!Seen[N] && Mask[N] == Value)
					{
						Seen[N] = 1;
						Stack.Add(N);
					}
				}
			}
		}
	}
}

void NagaraTerrain::BuildOutline(FNagaraTerrain& T, FRandomStream& Rng)
{
	if (T.Spec.Plan.IsSet())
	{
		BuildPlannedOutline(T, Rng);
		return;
	}
	const FNagaraTerrainSpec& S = T.Spec;
	const int32 Num = T.NumX * T.NumY;
	const float Half = T.SizeY * 0.5f;
	auto Offset = [&Rng]() { return FVector2D(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f)); };
	const FVector2D CentreOff = Offset(), LoOff = Offset(), HiOff = Offset(), BayOff = Offset(), FineOff = Offset();
	const float PhaseA = Rng.FRandRange(0.f, 2.f * PI);
	const float PhaseB = Rng.FRandRange(0.f, 2.f * PI);

	// Bays and points: 2D noise, read along each edge, pushes it in and out by about 20-80 m. A fine wobble of a few
	// metres (two sines with unrelated periods, about 10 m and 14 m, the first bending four times harder so the two never
	// cancel each other's bend) keeps any stretch from lying along one row of
	// samples: noise alone has broad flat patches. The wobble bends harder than the finest bays, so where a bay's bend
	// runs against it the edge still curves. Both move the edge itself (not a field the edge is drawn from), so
	// the wobble keeps its full size wherever the noise is steep.
	const float BayDepth = 6000.f;
	const float BayFine = 2500.f;
	const float WobbleA = 150.f;
	const float WobbleB = 50.f;
	const float BayMax = BayDepth + BayFine + WobbleA + WobbleB;
	// the edge of the band before bays stays this far from the long sides, so the bays, the 30 m bank and some scenery
	// beyond it all stay on the map
	const float Limit = Half - 14000.f;
	const float Softness = 4000.f;
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	// room round the start and the goal: clear of the outline by EndsInside, and by half the narrowest width so the
	// narrowest land still reaches them
	const float EndNeed = FMath::Max(S.EndsInside, S.MinPlayableWidth * 0.5f) + 3000.f;
	/** How far the edge at P is pushed outward (more land) by bays and the wobble; Side picks each edge's own wobble,
	 *  Along is the distance along the edge the wobble follows (X on the long edges, Y on the end caps) */
	auto BayAt = [&](const FVector2D& P, float Side, float Along)
	{
		// bays fade out round the ends, so the room kept there is not bitten into
		const float Near = FMath::Min(FVector2D::Distance(P, StartAt), FVector2D::Distance(P, GoalAt));
		const float Fade = ShapeSmooth01((Near - EndNeed - 2000.f) / 10000.f);
		const float Bays = BayDepth * FMath::PerlinNoise2D(P / 22000.f + BayOff) + BayFine * FMath::PerlinNoise2D(P / 9000.f + FineOff);
		const float Wobble = WobbleA * FMath::Sin(Along / 160.f + PhaseA + Side) + WobbleB * FMath::Sin(Along / 230.f + PhaseB - 2.f * Side);
		return Bays * Fade + Wobble;
	};

	// per column: the band's centre wanders up to 25% of the width either way; each side's distance from it has two
	// octaves of its own along the level
	TArray<float> Centre, LoWidth, HiWidth;
	Centre.SetNumUninitialized(T.NumX);
	LoWidth.SetNumUninitialized(T.NumX);
	HiWidth.SetNumUninitialized(T.NumX);
	for (int32 X = 0; X < T.NumX; ++X)
	{
		const float Lx = X * S.CellSize;
		Centre[X] = 0.25f * T.SizeY * (0.75f * FMath::PerlinNoise2D(FVector2D(Lx / 70000.f, 0.5f) + CentreOff) + 0.25f * FMath::PerlinNoise2D(FVector2D(Lx / 23000.f, 3.5f) + CentreOff));
		LoWidth[X] = 1.f + 0.22f * FMath::PerlinNoise2D(FVector2D(Lx / 50000.f, 1.5f) + LoOff) + 0.10f * FMath::PerlinNoise2D(FVector2D(Lx / 16000.f, 4.5f) + LoOff);
		HiWidth[X] = 1.f + 0.22f * FMath::PerlinNoise2D(FVector2D(Lx / 50000.f, 2.5f) + HiOff) + 0.10f * FMath::PerlinNoise2D(FVector2D(Lx / 16000.f, 5.5f) + HiOff);
	}

	const int32 StartIndex = T.Index(FMath::Clamp(FMath::RoundToInt(StartAt.X / S.CellSize), 0, T.NumX - 1), FMath::Clamp(FMath::RoundToInt((StartAt.Y + Half) / S.CellSize), 0, T.NumY - 1));
	TArray<int32> Border;
	for (int32 X = 0; X < T.NumX; ++X)
	{
		Border.Add(T.Index(X, 0));
		Border.Add(T.Index(X, T.NumY - 1));
	}
	for (int32 Y = 1; Y + 1 < T.NumY; ++Y)
	{
		Border.Add(T.Index(0, Y));
		Border.Add(T.Index(T.NumX - 1, Y));
	}

	auto BuildMask = [&](float Scale, TArray<uint8>& Mask)
	{
		const float BaseHalf = Half * 0.5f * (S.PlayableShareMin + S.PlayableShareMax) * Scale;
		const float NeedWidth = S.MinPlayableWidth + 2.f * BayMax;
		Mask.SetNumUninitialized(Num);
		TArray<float> LoCol, HiCol, LoEdge, HiEdge, CapStart, CapGoal;
		LoCol.SetNumUninitialized(T.NumX);
		HiCol.SetNumUninitialized(T.NumX);
		LoEdge.SetNumUninitialized(T.NumX);
		HiEdge.SetNumUninitialized(T.NumX);
		CapStart.SetNumUninitialized(T.NumY);
		CapGoal.SetNumUninitialized(T.NumY);
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const float Lx = X * S.CellSize;
			float Lo = ShapeSoftFloor(Centre[X] - BaseHalf * LoWidth[X], -Limit, Softness);
			float Hi = ShapeSoftCeiling(Centre[X] + BaseHalf * HiWidth[X], Limit, Softness);
			// never narrower than the narrowest allowed, even where the deepest bays bite from both sides
			if (Hi - Lo < NeedWidth)
			{
				const float Mid = 0.5f * (Lo + Hi);
				Lo = Mid - 0.5f * NeedWidth;
				Hi = Mid + 0.5f * NeedWidth;
			}
			for (const FVector2D& End : { StartAt, GoalAt })
			{
				const float W = 1.f - ShapeSmooth01((FMath::Abs(Lx - End.X) - EndNeed) / 8000.f);
				if (W > 0.f)
				{
					Lo = FMath::Lerp(Lo, FMath::Min(Lo, End.Y - EndNeed), W);
					Hi = FMath::Lerp(Hi, FMath::Max(Hi, End.Y + EndNeed), W);
				}
			}
			LoCol[X] = Lo;
			HiCol[X] = Hi;
			LoEdge[X] = Lo - BayAt(FVector2D(Lx, Lo), 0.f, Lx);
			HiEdge[X] = Hi + BayAt(FVector2D(Lx, Hi), 1.7f, Lx);
		}
		// The ends close round too, never along the map's edge: each end is a half-ellipse centred on the start's (or
		// the goal's) line, its tip EndNeed and 10 m more behind it, reaching halfway as deep as it is wide, so the
		// corners are rounded off. The bank (or deep water) beyond it wraps the end.
		auto CapAt = [&](const FVector2D& End, float Toward, float Side, TArray<float>& Out)
		{
			const int32 Column = FMath::Clamp(FMath::RoundToInt(End.X / S.CellSize), 0, T.NumX - 1);
			const float Wide = FMath::Max(End.Y - LoCol[Column], HiCol[Column] - End.Y) + 4000.f;
			const float Deep = 0.5f * Wide;
			const float Tip = End.X - Toward * (EndNeed + 1000.f);
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				const float Ly = -Half + Y * S.CellSize;
				const float U = FMath::Min(FMath::Abs(Ly - End.Y) / Wide, 1.f);
				const float Base = Tip + Toward * Deep * (1.f - FMath::Sqrt(1.f - U * U));
				Out[Y] = Base - Toward * BayAt(FVector2D(Base, Ly), Side, Ly);
			}
		};
		CapAt(StartAt, 1.f, 2.9f, CapStart);
		CapAt(GoalAt, -1.f, 4.1f, CapGoal);
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const float Lx = X * S.CellSize;
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				const float Ly = -Half + Y * S.CellSize;
				Mask[T.Index(X, Y)] = Ly > LoEdge[X] && Ly < HiEdge[X] && Lx > CapStart[Y] && Lx < CapGoal[Y] ? 1 : 0;
			}
		}
		// only the land joined to the start counts; pockets of outside enclosed by land become land, so no pillar of
		// scenery stands in the middle of the level
		TArray<uint8> Joined, Open;
		ShapeFlood(T, Mask, 1, Mask[StartIndex] ? TArray<int32>{ StartIndex } : TArray<int32>(), Joined);
		for (int32 i = 0; i < Num; ++i)
		{
			Mask[i] = Joined[i];
		}
		TArray<int32> OpenSeeds;
		for (const int32 I : Border)
		{
			if (!Mask[I]) { OpenSeeds.Add(I); }
		}
		ShapeFlood(T, Mask, 0, OpenSeeds, Open);
		for (int32 i = 0; i < Num; ++i)
		{
			Mask[i] = Mask[i] || !Open[i] ? 1 : 0;
		}
	};

	// fit the share into its range by scaling the band's width, at most 8 tries; keep the closest
	const float Target = 0.5f * (S.PlayableShareMin + S.PlayableShareMax);
	float Scale = 1.f;
	TArray<uint8> Mask, Best;
	float BestError = BIG_NUMBER;
	for (int32 Try = 0; Try < 8; ++Try)
	{
		BuildMask(Scale, Mask);
		int32 Inside = 0;
		for (const uint8 M : Mask) { Inside += M; }
		const float Share = float(Inside) / Num;
		if (FMath::Abs(Share - Target) < BestError)
		{
			BestError = FMath::Abs(Share - Target);
			Best = Mask;
		}
		if (Share >= S.PlayableShareMin + 0.01f && Share <= S.PlayableShareMax - 0.01f)
		{
			break;
		}
		Scale *= FMath::Clamp(Target / FMath::Max(Share, 0.01f), 0.7f, 1.4f);
	}

	// Ridge spurs: tongues of the outside reaching into the land from alternating sides, cut after the share is fitted.
	// Each is a bell along the level (widest at its root, rounded at its tip); it never leaves the land between its tip
	// and the far side narrower than MinPlayableWidth + SpurGapMargin, and none stands within EndNeed of the ends.
	T.SpurMask.Reset();
	T.SpurTips.Reset();
	T.SpurDirs.Reset();
	if (S.SpurSpacing > 0.f)
	{
		T.SpurMask.Init(0, Num);
		const float FromX = FMath::Min(StartAt.X, GoalAt.X) + EndNeed + S.SpurHalfLength;
		const float ToX = FMath::Max(StartAt.X, GoalAt.X) - EndNeed - S.SpurHalfLength;
		const int32 Count = ToX > FromX ? FMath::Max(1, FMath::FloorToInt((ToX - FromX) / S.SpurSpacing) + 1) : 0;
		const float Step = Count > 1 ? (ToX - FromX) / (Count - 1) : 0.f;
		const bool bFirstLow = Rng.FRand() < 0.5f;
		// the land's extent per column, read once before any spur is cut
		TArray<int32> ColLo, ColHi;
		ColLo.Init(-1, T.NumX);
		ColHi.Init(-1, T.NumX);
		for (int32 X = 0; X < T.NumX; ++X)
		{
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				if (Best[T.Index(X, Y)])
				{
					ColLo[X] = ColLo[X] < 0 ? Y : ColLo[X];
					ColHi[X] = Y;
				}
			}
		}
		const float KeepWidth = S.MinPlayableWidth + S.SpurGapMargin;
		for (int32 s = 0; s < Count; ++s)
		{
			const float Xs = (Count > 1 ? FromX + s * Step : 0.5f * (FromX + ToX)) + Rng.FRandRange(-0.15f, 0.15f) * S.SpurSpacing;
			const bool bLow = (s % 2 == 0) == bFirstLow;
			// the pass through the spur: a band along the level, PassFrom from the wall, that stays land
			const float PassFrom = Rng.FRandRange(S.SpurPassFromMin, S.SpurPassFromMax);
			const int32 CenterCol = FMath::Clamp(FMath::RoundToInt(Xs / S.CellSize), 0, T.NumX - 1);
			float TipY = 0.f;
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const float D = FMath::Abs(X * S.CellSize - Xs);
				if (D >= S.SpurHalfLength || ColLo[X] < 0)
				{
					continue;
				}
				const float Bell = 0.5f * (1.f + FMath::Cos(PI * D / S.SpurHalfLength));
				const float Width = (ColHi[X] - ColLo[X]) * S.CellSize;
				const float Depth = FMath::Clamp(FMath::Min(S.SpurReach * Bell * Width, Width - KeepWidth), 0.f, Width);
				const float LoY = -Half + ColLo[X] * S.CellSize, HiY = -Half + ColHi[X] * S.CellSize;
				const float Cut = bLow ? LoY + Depth : HiY - Depth;
				for (int32 Y = ColLo[X]; Y <= ColHi[X]; ++Y)
				{
					const float Ly = -Half + Y * S.CellSize;
					const float FromWall = bLow ? Ly - LoY : HiY - Ly;
					const bool bPass = FromWall >= PassFrom && FromWall < PassFrom + S.SpurPassWidth;
					if ((bLow ? Ly < Cut : Ly > Cut) && !bPass)
					{
						Best[T.Index(X, Y)] = 0;
						T.SpurMask[T.Index(X, Y)] = 1;
					}
				}
				if (X == CenterCol)
				{
					TipY = Cut;
				}
			}
			T.SpurTips.Add(FVector2D(Xs, TipY));
			T.SpurDirs.Add(FVector2D(0.f, bLow ? 1.f : -1.f));
		}
		// only the land still joined to the start counts (the width rule keeps it all joined; this is the guard)
		TArray<uint8> Joined;
		ShapeFlood(T, Best, 1, Best[StartIndex] ? TArray<int32>{ StartIndex } : TArray<int32>(), Joined);
		for (int32 i = 0; i < Num; ++i)
		{
			if (Best[i] && !Joined[i])
			{
				Best[i] = 0;
				T.SpurMask[i] = 1;
			}
		}
	}

	BuildEdgeDistance(T, Best);
}

void NagaraTerrain::BuildEdgeDistance(FNagaraTerrain& T, const TArray<uint8>& Best)
{
	const FNagaraTerrainSpec& S = T.Spec;
	const int32 Num = T.NumX * T.NumY;
	// signed distance: inside, to the nearest outside sample or the map's end; outside, to the nearest inside sample.
	// The outline lies halfway between the two.
	TArray<uint8> Outside;
	Outside.SetNumUninitialized(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		Outside[i] = Best[i] ? 0 : 1;
	}
	TArray<float> ToOutside, ToInside;
	ShapeChamfer(T, Outside, true, ToOutside);
	ShapeChamfer(T, Best, false, ToInside);
	T.EdgeDistance.SetNumUninitialized(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		T.EdgeDistance[i] = Best[i] ? (ToOutside[i] - 0.5f) * S.CellSize : -(ToInside[i] - 0.5f) * S.CellSize;
	}
}

void NagaraTerrain::ShapeOutside(FNagaraTerrain& T)
{
	if (T.EdgeDistance.Num() != T.NumX * T.NumY)
	{
		return;
	}
	const FNagaraTerrainSpec& S = T.Spec;
	// the bank: EdgeRise over its first 30 m, steepest at the outline (about 63 degrees there, 45 halfway) so it holds
	// even where the ground already falls away outward; then on up at about 7 degrees as scenery
	const float BankWidth = 3000.f;
	const float Beyond = 0.12f;
	// Wetlands: deep water (150 cm below the table, deeper than wading) reached within 4 m, at most 75 cm deeper per
	// sample, so the water never steps
	const float WetDepth = 150.f;
	const float WetRamp = 400.f;
	const bool bWetlands = T.Biome == ENagaraBiome::Wetlands;
	// the bank rises from the height of the outline nearest it, never from lower ground beyond, so nothing outside
	// lies below the land beside it (no pit to drop into over the edge)
	TArray<float> OutlineHeight;
	const bool bSpurs = T.SpurMask.Num() == T.EdgeDistance.Num();
	if (!bWetlands || bSpurs)
	{
		TArray<uint8> Inside;
		Inside.SetNumUninitialized(T.EdgeDistance.Num());
		for (int32 i = 0; i < Inside.Num(); ++i)
		{
			Inside[i] = T.EdgeDistance[i] > 0.f ? 1 : 0;
		}
		ShapeChamferCarry(T, Inside, T.Height, OutlineHeight);
	}
	for (int32 i = 0; i < T.EdgeDistance.Num(); ++i)
	{
		const float D = -T.EdgeDistance[i];
		if (D <= 0.f)
		{
			continue;
		}
		// a ridge spur rises as a bank even in the Wetlands: water does not screen a view
		if (bSpurs && T.SpurMask[i])
		{
			// whatever water the Wetlands table left here is gone: the spur is a dry bank
			T.WaterSurface[i] = -BIG_NUMBER;
		}
		if (bWetlands && !(bSpurs && T.SpurMask[i]))
		{
			T.Height[i] = FMath::Min(T.Height[i], T.WaterTable - WetDepth * FMath::Clamp(D / WetRamp, 0.f, 1.f));
			if (T.Height[i] < T.WaterTable)
			{
				T.WaterSurface[i] = T.WaterTable;
			}
		}
		else
		{
			const float U = FMath::Clamp(D / BankWidth, 0.f, 1.f);
			T.Height[i] = FMath::Max(T.Height[i], OutlineHeight[i]) + S.EdgeRise * (1.f - FMath::Square(1.f - U)) + Beyond * FMath::Max(0.f, D - BankWidth);
		}
	}
}

float NagaraTerrain::SampleEdgeDistance(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (T.EdgeDistance.Num() != T.NumX * T.NumY || T.NumX < 2 || T.NumY < 2)
	{
		return BIG_NUMBER;
	}
	const float Half = T.SizeY * 0.5f;
	const FVector2D Clamped(FMath::Clamp(Local.X, 0.f, (T.NumX - 1) * T.Spec.CellSize), FMath::Clamp(Local.Y, -Half, -Half + (T.NumY - 1) * T.Spec.CellSize));
	const float FX = Clamped.X / T.Spec.CellSize;
	const float FY = (Clamped.Y + Half) / T.Spec.CellSize;
	const int32 X0 = FMath::Min(FMath::FloorToInt(FX), T.NumX - 2);
	const int32 Y0 = FMath::Min(FMath::FloorToInt(FY), T.NumY - 2);
	const float AX = FX - X0, AY = FY - Y0;
	const float D00 = T.EdgeDistance[T.Index(X0, Y0)], D10 = T.EdgeDistance[T.Index(X0 + 1, Y0)];
	const float D01 = T.EdgeDistance[T.Index(X0, Y0 + 1)], D11 = T.EdgeDistance[T.Index(X0 + 1, Y0 + 1)];
	return FMath::Lerp(FMath::Lerp(D00, D10, AX), FMath::Lerp(D01, D11, AX), AY) - FVector2D::Distance(Local, Clamped);
}

bool FNagaraTerrain::IsPlayable(const FVector2D& Local) const
{
	return NagaraTerrain::SampleEdgeDistance(*this, Local) > 0.f;
}
