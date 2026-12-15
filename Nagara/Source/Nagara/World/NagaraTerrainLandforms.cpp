// NAGARA - map generation: one landform pass per biome, laid over the shared height field before water and sites.
// Design: Docs/Design/2026-11-14-biome-map-generation-design.md, section 3.

#include "NagaraTerrain.h"
#include "Math/RandomStream.h"

namespace
{
	float LandSmooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	/** Ridged noise in 0..1: sharp crests where the noise crosses zero, like mountain ridges */
	float Ridged(const FVector2D& P, const FVector2D& Offset, int32 Octaves)
	{
		float Sum = 0.f, Amp = 1.f, Norm = 0.f;
		FVector2D Q = P;
		for (int32 i = 0; i < Octaves; ++i)
		{
			const float N = 1.f - FMath::Abs(FMath::PerlinNoise2D(Q + Offset * (1.f + 0.41f * i)));
			Sum += Amp * N * N;
			Norm += Amp;
			Amp *= 0.5f;
			Q *= 2.07f;
		}
		return Sum / Norm;
	}

	/** Cuts a waterfall's plunge basin: a gentle shallow dish (at most 38 cm deep, slope under 12 degrees, so no wet walls and
	 *  no water step over 40 cm) at Lm.PoolSurface, ringed by a bank that blends into the land. Phase (radians) wobbles its rim. */
	void CarveWaterfall(FNagaraTerrain& T, const FNagaraScenicLandmark& Lm, float Phase)
	{
		const FVector2D PoolCenter = Lm.Point;
		const float PoolRadius = Lm.PoolRadius;
		const float PoolSurface = Lm.PoolSurface;
		const float BankOuter = PoolRadius + 460.f;
		const int32 PX0 = FMath::Clamp(FMath::FloorToInt((PoolCenter.X - BankOuter) / T.Spec.CellSize), 1, T.NumX - 2);
		const int32 PX1 = FMath::Clamp(FMath::CeilToInt((PoolCenter.X + BankOuter) / T.Spec.CellSize), 1, T.NumX - 2);
		const int32 PY0 = FMath::Clamp(FMath::FloorToInt((PoolCenter.Y - BankOuter + T.SizeY * 0.5f) / T.Spec.CellSize), 1, T.NumY - 2);
		const int32 PY1 = FMath::Clamp(FMath::CeilToInt((PoolCenter.Y + BankOuter + T.SizeY * 0.5f) / T.Spec.CellSize), 1, T.NumY - 2);
		for (int32 YY = PY0; YY <= PY1; ++YY)
		{
			for (int32 XX = PX0; XX <= PX1; ++XX)
			{
				const FVector2D Q = T.SampleLocal(XX, YY);
				const FVector2D Rel = Q - PoolCenter;
				const float Ang = FMath::Atan2(Rel.Y, Rel.X);
				const float WobbleR = PoolRadius * (1.f + 0.14f * FMath::Sin(Ang * 3.f + Phase) + 0.08f * FMath::Cos(Ang * 5.f - Phase));
				const float D = Rel.Size();
				const int32 Idx = T.Index(XX, YY);
				if (D < WobbleR)
				{
					const float TNorm = D / WobbleR;
					const float Depth = 38.f * (1.f - LandSmooth01(TNorm));
					T.Height[Idx] = PoolSurface - Depth;
					T.WaterSurface[Idx] = PoolSurface;
				}
				else if (D < BankOuter)
				{
					const float EdgeAlpha = LandSmooth01((D - WobbleR) / FMath::Max(BankOuter - WobbleR, 1.f));
					T.Height[Idx] = FMath::Lerp(PoolSurface + 6.f, T.Height[Idx], EdgeAlpha);
				}
			}
		}
	}

	/** Ground the tall waterfall's lip in a short rocky shelf upstream of the pool. Keep the walkable bank downstream. */
	void RaiseWaterfallHeadwall(FNagaraTerrain& T, const FNagaraScenicLandmark& Lm)
	{
		constexpr float Reach = 3300.f;
		const float Cell = T.Spec.CellSize;
		const FIntPoint Center(FMath::RoundToInt(Lm.CliffTop.X / Cell),
			FMath::RoundToInt((Lm.CliffTop.Y + T.SizeY * 0.5f) / Cell));
		const int32 Cells = FMath::CeilToInt(Reach / Cell);
		const FVector2D Side(-Lm.FlowDir.Y, Lm.FlowDir.X);
		const float LipHeight = Lm.PoolSurface + Lm.DropHeight;
		for (int32 Y = FMath::Max(1, Center.Y - Cells); Y <= FMath::Min(T.NumY - 2, Center.Y + Cells); ++Y)
		{
			for (int32 X = FMath::Max(1, Center.X - Cells); X <= FMath::Min(T.NumX - 2, Center.X + Cells); ++X)
			{
				const int32 Index = T.Index(X, Y);
				const FVector2D Offset = T.SampleLocal(X, Y) - Lm.CliffTop;
				const float Along = FVector2D::DotProduct(Offset, Lm.FlowDir);
				const float Across = FVector2D::DotProduct(Offset, Side);
				const float Face = 1.f - LandSmooth01((Along - 210.f) / 360.f);
				const float Shoulder = 1.f - LandSmooth01((FMath::Abs(Across) - Lm.Width * 0.6f) / 1150.f);
				const float Back = LandSmooth01((Along + 3000.f) / 2200.f);
				const float Blend = Face * Shoulder * Back;
				T.Height[Index] = FMath::Lerp(T.Height[Index], FMath::Max(T.Height[Index], LipHeight), Blend);
			}
		}
	}

	/** The plan's waterfall: the one landmark of a planned world. Its pool takes the level of the river's head, so the water
	 *  runs on from it; the trail to it comes later (Trail stays empty). */
	void BuildPlannedWaterfall(FNagaraTerrain& T, FRandomStream& Rng)
	{
		const FNagaraPlannedWaterfall& Plan = T.Spec.Plan.Waterfall;
		FNagaraScenicLandmark Lm;
		Lm.Kind = ENagaraLandmarkKind::Waterfall;
		Lm.Point = NagaraTerrain::PlanToLocal(T, Plan.Pool);
		Lm.CliffTop = NagaraTerrain::PlanToLocal(T, Plan.Lip);
		Lm.FlowDir = (Lm.Point - Lm.CliffTop).GetSafeNormal();
		Lm.DropHeight = Plan.Drop;
		Lm.Width = Plan.Width;
		Lm.PoolRadius = Plan.PoolRadius;
		Lm.PoolSurface = NagaraTerrain::SampleHeight(T, Lm.Point) - 14.f;
		for (const FNagaraWaterBody& B : T.Water)
		{
			if (!B.bLake && B.Surface.Num() > 0)
			{
				Lm.PoolSurface = B.Surface[0];
				break;
			}
		}
		if (Lm.DropHeight > 1500.f)
		{
			RaiseWaterfallHeadwall(T, Lm);
		}
		CarveWaterfall(T, Lm, Rng.FRandRange(0.f, 2.f * PI));
		T.ScenicLandmarks.Add(MoveTemp(Lm));
	}
}

void NagaraTerrain::ApplyHighland(FNagaraTerrain& T, FRandomStream& Rng)
{
	// Picture 3: a broad meadow valley walled along both long sides by mountains 60-120 m high, whose feet start
	// 75-150 m in from the edge and wander along the level. They fade out where the level turns into the
	// wetlands, so the far end is the pass the Great Tree is seen through.
	const float Half = T.SizeY * 0.5f;
	const FVector2D InsetOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const FVector2D RidgeOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const FVector2D SideOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D L = T.SampleLocal(X, Y);
			const float Side = L.Y >= 0.f ? 1.f : -1.f;
			// where the mountains' feet are, different on each side and wandering along the level
			const FVector2D InsetAt(L.X / 30000.f, Side * 3.7f);
			const float Inset = 11000.f + 3500.f * FMath::PerlinNoise2D(InsetAt + InsetOff) + 1500.f * FMath::PerlinNoise2D(InsetAt * 3.3f + SideOff);
			const float ToEdge = Half - FMath::Abs(L.Y);
			const float Rise = LandSmooth01((Inset - ToEdge) / 9000.f);
			if (Rise <= 0.f)
			{
				continue;
			}
			const float Crest = Ridged(L / 9000.f, RidgeOff, 4);
			const float Fade = 1.f - FMath::Max(0.f, T.BiomeBlend[T.Index(X, Y)]);
			T.Height[T.Index(X, Y)] += FMath::Pow(Rise, 1.3f) * (6000.f + 6000.f * Crest) * Fade;
		}
	}

	// two to four low plateaus in the valley, with sides gentle enough to walk up
	const int32 NumPlateaus = Rng.RandRange(2, 4);
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	for (int32 k = 0, Tries = 0; k < NumPlateaus && Tries < 200; ++Tries)
	{
		const FVector2D C(Rng.FRandRange(0.2f, 0.75f) * T.SizeX, Rng.FRandRange(-0.45f, 0.45f) * (Half - 25000.f) * 2.f * 0.5f);
		if (FVector2D::Distance(C, StartAt) < 12000.f || FVector2D::Distance(C, GoalAt) < 12000.f)
		{
			continue;
		}
		++k;
		const float Radius = Rng.FRandRange(2500.f, 4500.f);
		const float Lift = Rng.FRandRange(400.f, 600.f);
		const float Edge = Lift * 3.f; // about 18 degrees
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const float D = FVector2D::Distance(T.SampleLocal(X, Y), C);
				if (D < Radius + Edge)
				{
					T.Height[T.Index(X, Y)] += Lift * (1.f - LandSmooth01((D - Radius) / Edge));
				}
			}
		}
	}
}

void NagaraTerrain::ApplyWetlands(FNagaraTerrain& T, FRandomStream& Rng)
{
	// Picture 5: low, nearly flat land where the ground sits around one water level, so shallow pools lie between
	// low banks and raised islands, with a few deeper channels. Almost all of it can be waded.
	const FVector2D ReliefOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const FVector2D FineOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D L = T.SampleLocal(X, Y);
			// gentle relief of about 1.5 m: hollows become pools, rises become banks
			T.Height[T.Index(X, Y)] += 160.f * FMath::PerlinNoise2D(L / 9000.f + ReliefOff) + 60.f * FMath::PerlinNoise2D(L / 2600.f + FineOff);
		}
	}

	// the water table: set so about 40% of the inner land (inside the world's outline, where it is drawn) lies below it
	TArray<float> Inner;
	const bool bOutline = T.EdgeDistance.Num() == T.NumX * T.NumY;
	for (int32 Y = 0; Y < T.NumY; Y += 4)
	{
		for (int32 X = 0; X < T.NumX; X += 4)
		{
			const int32 I = T.Index(X, Y);
			if (FMath::Abs(T.BiomeBlend[I]) < 0.2f && (!bOutline || T.EdgeDistance[I] > 0.f)) { Inner.Add(T.Height[I]); }
		}
	}
	Inner.Sort();
	const float Table = Inner.Num() > 0 ? Inner[Inner.Num() * 40 / 100] : 0.f;
	T.WaterTable = Table;

	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	// raised islands, 40-70 m across, standing 1-2.5 m out of the water
	const int32 NumIslands = Rng.RandRange(4, 8);
	TArray<TPair<FVector2D, float>> Islands;
	for (int32 Tries = 0; Islands.Num() < NumIslands && Tries < 400; ++Tries)
	{
		const FVector2D C(Rng.FRandRange(0.15f, 0.85f) * T.SizeX, Rng.FRandRange(-0.35f, 0.35f) * T.SizeY);
		bool bRoom = FVector2D::Distance(C, StartAt) > 15000.f && FVector2D::Distance(C, GoalAt) > 15000.f;
		for (const TPair<FVector2D, float>& I : Islands) { bRoom &= FVector2D::Distance(C, I.Key) > 15000.f; }
		if (bRoom) { Islands.Add({ C, float(Rng.FRandRange(2000.f, 3500.f)) }); }
	}
	// short deep channels (deeper than wading, blocked until swimming), never long enough to close a route
	struct FChannel { FVector2D A, B; float Half; };
	TArray<FChannel> Channels;
	for (int32 k = 0, Tries = 0; k < 2 && Tries < 100; ++Tries)
	{
		const FVector2D A(Rng.FRandRange(0.25f, 0.75f) * T.SizeX, Rng.FRandRange(-0.3f, 0.3f) * T.SizeY);
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const FVector2D B = A + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Rng.FRandRange(10000.f, 18000.f);
		if (FMath::Min(FVector2D::Distance(A, StartAt), FVector2D::Distance(B, StartAt)) < 15000.f || FMath::Min(FVector2D::Distance(A, GoalAt), FVector2D::Distance(B, GoalAt)) < 15000.f)
		{
			continue;
		}
		Channels.Add({ A, B, float(Rng.FRandRange(300.f, 500.f)) });
		++k;
	}

	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D L = T.SampleLocal(X, Y);
			const int32 I = T.Index(X, Y);
			float H = T.Height[I];
			// pools stay wadeable: no hollow more than 55 cm below the table
			H = FMath::Max(H, Table - 55.f);
			// raise toward a target only near it (a plain "at least" lifted all the land to the water level, leaving none)
			auto RaiseNear = [&H](float Target, float Weight)
			{
				if (Weight > 0.f)
				{
					H = FMath::Lerp(H, FMath::Max(H, Target), Weight);
				}
			};
			for (const TPair<FVector2D, float>& Island : Islands)
			{
				const float D = FVector2D::Distance(L, Island.Key);
				RaiseNear(Table + 180.f, 1.f - LandSmooth01((D - Island.Value * 0.55f) / (Island.Value * 0.45f)));
			}
			// dry ground around the start and the goal
			for (const FVector2D& End : { StartAt, GoalAt })
			{
				const float D = FVector2D::Distance(L, End);
				RaiseNear(Table + 120.f, 1.f - LandSmooth01((D - 7000.f) / 3000.f));
			}
			// the land dries out toward the neighbouring biomes
			H += FMath::Abs(T.BiomeBlend[I]) * 350.f;
			for (const FChannel& C : Channels)
			{
				const FVector2D AB = C.B - C.A;
				const float U = FMath::Clamp(FVector2D::DotProduct(L - C.A, AB) / FMath::Max(AB.SizeSquared(), 1.f), 0.f, 1.f);
				const float D = FVector2D::Distance(L, C.A + AB * U);
				if (D < C.Half)
				{
					H = FMath::Min(H, Table - 60.f - 70.f * (1.f - LandSmooth01(D / C.Half)));
				}
			}
			T.Height[I] = H;
			if (H < Table)
			{
				T.WaterSurface[I] = Table;
			}
		}
	}
	FNagaraWaterBody& Marsh = T.Water.AddDefaulted_GetRef();
	Marsh.bLake = true;
	Marsh.Course = { FVector2D(T.SizeX * 0.5f, 0.f) };
	Marsh.Width = { T.SizeY };
	Marsh.Surface = { Table };
}

namespace
{
	float LandmarkDistToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B, float* OutU = nullptr)
	{
		const FVector2D AB = B - A;
		const float Len2 = FMath::Max(AB.SizeSquared(), 1.f);
		const float U = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f);
		if (OutU) { *OutU = U; }
		return FVector2D::Distance(P, A + AB * U);
	}

	float LandmarkDistToRoute(const FVector2D& P, const TArray<FVector2D>& Route, float* OutTargetHeight, const TArray<float>& RouteH)
	{
		float BestDist = BIG_NUMBER;
		float BestH = 0.f;
		for (int32 i = 0; i + 1 < Route.Num(); ++i)
		{
			float U = 0.f;
			const float D = LandmarkDistToSegment(P, Route[i], Route[i + 1], &U);
			if (D < BestDist)
			{
				BestDist = D;
				BestH = FMath::Lerp(RouteH[i], RouteH[i + 1], U);
			}
		}
		if (OutTargetHeight) { *OutTargetHeight = BestH; }
		return BestDist;
	}

	bool NearAnySiteOrEnd(const FNagaraTerrain& T, const FVector2D& P, float MinSiteDist, float EndClear)
	{
		if (T.Regions.IsValidIndex(T.StartRegion) && FVector2D::Distance(P, T.Regions[T.StartRegion].Seed) < EndClear)
		{
			return true;
		}
		if (T.Regions.IsValidIndex(T.GoalRegion) && FVector2D::Distance(P, T.Regions[T.GoalRegion].Seed) < EndClear)
		{
			return true;
		}
		for (const FNagaraSite& S : T.Sites)
		{
			if (FVector2D::Distance(P, S.Local) < MinSiteDist)
			{
				return true;
			}
		}
		return false;
	}
}

void NagaraTerrain::CarveBranchTrail(FNagaraTerrain& T, const TArray<FVector2D>& Trail, float HalfWidth, float Blend)
{
	if (Trail.Num() < 2 || HalfWidth <= 0.f)
	{
		return;
	}
	TArray<float> RouteH;
	RouteH.SetNum(Trail.Num());
	for (int32 i = 0; i < Trail.Num(); ++i)
	{
		RouteH[i] = SampleHeight(T, Trail[i]);
	}
	// Smooth longitudinal grade while staying anchored to endpoint heights (especially ridge peaks & pool shores)
	for (int32 Pass = 0; Pass < 4; ++Pass)
	{
		for (int32 i = 1; i + 1 < Trail.Num(); ++i)
		{
			RouteH[i] = 0.25f * RouteH[i - 1] + 0.5f * RouteH[i] + 0.25f * RouteH[i + 1];
		}
	}

	FVector2D Lo2(BIG_NUMBER, BIG_NUMBER), Hi2(-BIG_NUMBER, -BIG_NUMBER);
	for (const FVector2D& P : Trail)
	{
		Lo2.X = FMath::Min(Lo2.X, P.X); Lo2.Y = FMath::Min(Lo2.Y, P.Y);
		Hi2.X = FMath::Max(Hi2.X, P.X); Hi2.Y = FMath::Max(Hi2.Y, P.Y);
	}
	const float Reach = HalfWidth + Blend;
	const int32 X0 = FMath::Clamp(FMath::FloorToInt((Lo2.X - Reach) / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 X1 = FMath::Clamp(FMath::CeilToInt((Hi2.X + Reach) / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 Y0 = FMath::Clamp(FMath::FloorToInt((Lo2.Y - Reach + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	const int32 Y1 = FMath::Clamp(FMath::CeilToInt((Hi2.Y + Reach + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);

	for (int32 Y = Y0; Y <= Y1; ++Y)
	{
		for (int32 X = X0; X <= X1; ++X)
		{
			const int32 Idx = T.Index(X, Y);
			if (T.WaterSurface[Idx] > -BIG_NUMBER * 0.5f)
			{
				continue;
			}
			const FVector2D L = T.SampleLocal(X, Y);
			// Never alter flat site pads (Start/Goal flatness & EndSound invariant)
			bool bOnSitePad = false;
			for (const FNagaraSite& Site : T.Sites)
			{
				if (FVector2D::DistSquared(L, Site.Local) < FMath::Square(T.Spec.PadRadius + 250.f))
				{
					bOnSitePad = true;
					break;
				}
			}
			if (bOnSitePad)
			{
				continue;
			}
			float TargetH = T.Height[Idx];
			const float Dist = LandmarkDistToRoute(L, Trail, &TargetH, RouteH);
			if (Dist >= Reach)
			{
				continue;
			}
			const float W = Dist <= HalfWidth ? 1.f : 1.f - LandSmooth01((Dist - HalfWidth) / FMath::Max(Blend, 1.f));
			T.Height[Idx] = FMath::Lerp(T.Height[Idx], TargetH, W);
		}
	}
}

void NagaraTerrain::BuildScenicLandmarks(FNagaraTerrain& T, FRandomStream& Rng)
{
	T.ScenicLandmarks.Reset();
	if (T.Spec.Plan.IsSet())
	{
		BuildPlannedWaterfall(T, Rng); // a planned world has only its planned waterfall
		return;
	}
	if (T.Sites.Num() < 2 || T.NumX < 10 || T.NumY < 10)
	{
		return;
	}
	const float MinSiteClear = T.Spec.PadRadius + 2400.f;
	const float EndClear = FMath::Max(T.Spec.WaterClearOfEnds + 1200.f, 7400.f);
	const float SafeMaxX = (T.Biome == ENagaraBiome::Highland)
		? (T.SizeX - NagaraTerrain::BlendFar - 9500.f)
		: (T.SizeX - 12000.f);

	auto NearestSite = [&](const FVector2D& P) -> int32
	{
		int32 Best = INDEX_NONE;
		float BestD2 = BIG_NUMBER;
		for (int32 i = 0; i < T.Sites.Num(); ++i)
		{
			const float D2 = FVector2D::DistSquared(T.Sites[i].Local, P);
			if (D2 < BestD2)
			{
				BestD2 = D2;
				Best = i;
			}
		}
		return Best;
	};

	auto AddTrailFromNearestSite = [&](FNagaraScenicLandmark& Lm, const FVector2D& Dest) -> bool
	{
		const int32 SIdx = NearestSite(Dest);
		if (!T.Sites.IsValidIndex(SIdx))
		{
			return false;
		}
		TArray<FVector2D> Path = FindWalkPath(T, T.Sites[SIdx].Local, Dest);
		if (Path.Num() < 4 || Path.Num() > 42)
		{
			return false;
		}
		Lm.Trail = MoveTemp(Path);
		CarveBranchTrail(T, Lm.Trail, 200.f, 260.f);
		return true;
	};

	// 1. Place 1-2 scenic waterfalls cascading from hill/slope drops into smooth shallow wadeable plunge pools
	int32 WaterfallsBuilt = 0;
	const int32 WantWaterfalls = (T.Biome == ENagaraBiome::Wetlands) ? 1 : 2;
	for (int32 Try = 0; Try < 220 && WaterfallsBuilt < WantWaterfalls; ++Try)
	{
		const float X = Rng.FRandRange(18000.f, FMath::Max(26000.f, SafeMaxX));
		const float Y = Rng.FRandRange(-T.SizeY * 0.38f, T.SizeY * 0.38f);
		const FVector2D P(X, Y);
		if (SampleEdgeDistance(T, P) < 4800.f || SampleWaterDepth(T, P) > 0.f)
		{
			continue;
		}
		if (NearAnySiteOrEnd(T, P, MinSiteClear + 1200.f, EndClear + 1000.f))
		{
			continue;
		}
		bool bTooClose = false;
		for (const FNagaraScenicLandmark& Existing : T.ScenicLandmarks)
		{
			if (FVector2D::Distance(Existing.Point, P) < 28000.f) { bTooClose = true; break; }
		}
		if (bTooClose)
		{
			continue;
		}

		// Inspect uphill vs downhill gradient direction to orient the cascade facing open ground
		const float C = T.Spec.CellSize * 2.f;
		const float GradX = (SampleHeight(T, P + FVector2D(C, 0.f)) - SampleHeight(T, P - FVector2D(C, 0.f))) / (2.f * C);
		const float GradY = (SampleHeight(T, P + FVector2D(0.f, C)) - SampleHeight(T, P - FVector2D(0.f, C))) / (2.f * C);
		const FVector2D SlopeVec(GradX, GradY);
		const FVector2D DownDir = SlopeVec.SizeSquared() > 0.002f ? -SlopeVec.GetSafeNormal() : FVector2D(-1.f, 0.f);

		const FVector2D PoolCenter = P + DownDir * 950.f;
		const FVector2D LipPoint = P - DownDir * 600.f;
		if (SampleEdgeDistance(T, PoolCenter) < 4200.f || NearAnySiteOrEnd(T, PoolCenter, MinSiteClear, EndClear))
		{
			continue;
		}
		if (SlopeDegAt(T, PoolCenter) > 16.f)
		{
			continue;
		}

		const float PoolRadius = Rng.FRandRange(720.f, 920.f);
		// Keep plunge pool clear of existing rivers/lakes AND keep its basin on gentle ground (< 20 deg) so no water touches a wall
		bool bBadBasin = false;
		float MinRingZ = BIG_NUMBER, MaxRingZ = -BIG_NUMBER;
		for (int32 k = 0; k < 16; ++k)
		{
			const float Ang = 2.f * PI * k / 16.f;
			const FVector2D Probe = PoolCenter + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * (PoolRadius + 240.f);
			if (SlopeDegAt(T, Probe) > 20.f) { bBadBasin = true; break; }
			const float HZ = SampleHeight(T, Probe);
			MinRingZ = FMath::Min(MinRingZ, HZ);
			MaxRingZ = FMath::Max(MaxRingZ, HZ);
		}
		if (bBadBasin || (MaxRingZ - MinRingZ) > 240.f)
		{
			continue;
		}
		const int32 WX0 = FMath::Clamp(FMath::FloorToInt((PoolCenter.X - PoolRadius - 1800.f) / T.Spec.CellSize), 0, T.NumX - 1);
		const int32 WX1 = FMath::Clamp(FMath::CeilToInt((PoolCenter.X + PoolRadius + 1800.f) / T.Spec.CellSize), 0, T.NumX - 1);
		const int32 WY0 = FMath::Clamp(FMath::FloorToInt((PoolCenter.Y - PoolRadius - 1800.f + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
		const int32 WY1 = FMath::Clamp(FMath::CeilToInt((PoolCenter.Y + PoolRadius + 1800.f + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
		for (int32 YY = WY0; YY <= WY1 && !bBadBasin; ++YY)
		{
			for (int32 XX = WX0; XX <= WX1; ++XX)
			{
				if (T.WaterSurface[T.Index(XX, YY)] > -BIG_NUMBER * 0.5f) { bBadBasin = true; break; }
			}
		}
		if (bBadBasin)
		{
			continue;
		}

		const FVector2D ShorePoint = PoolCenter + DownDir * (PoolRadius + 340.f);
		if (SampleWaterDepth(T, ShorePoint) > 0.f || NearAnySiteOrEnd(T, ShorePoint, T.Spec.PadRadius + 1800.f, EndClear))
		{
			continue;
		}

		const float PoolSurface = MinRingZ - 14.f;
		const float LipTopZ = FMath::Max(SampleHeight(T, LipPoint), PoolSurface + Rng.FRandRange(520.f, 880.f));
		const float DropHeight = LipTopZ - PoolSurface;
		if (DropHeight < 460.f || DropHeight > 1100.f)
		{
			continue;
		}

		FNagaraScenicLandmark Lm;
		Lm.Kind = ENagaraLandmarkKind::Waterfall;
		Lm.Point = PoolCenter;
		Lm.CliffTop = LipPoint;
		Lm.FlowDir = DownDir;
		Lm.DropHeight = DropHeight;
		Lm.Width = Rng.FRandRange(640.f, 920.f);
		Lm.PoolRadius = PoolRadius;
		Lm.PoolSurface = PoolSurface;
		if (!AddTrailFromNearestSite(Lm, ShorePoint))
		{
			continue;
		}

		CarveWaterfall(T, Lm, Rng.FRandRange(0.f, 2.f * PI));

		T.ScenicLandmarks.Add(MoveTemp(Lm));
		++WaterfallsBuilt;
	}

	// 2. Place 1-2 scenic Cliff Overlooks / Mountain Ridge vistas on hills & rim bluffs with carved walkable trails
	int32 OverlooksBuilt = 0;
	TArray<FNagaraHill> SortedHills = T.Hills;
	SortedHills.Sort([](const FNagaraHill& A, const FNagaraHill& B) { return A.Height > B.Height; });
	for (const FNagaraHill& H : SortedHills)
	{
		if (OverlooksBuilt >= 2)
		{
			break;
		}
		if (H.Height < 900.f)
		{
			continue;
		}
		const FVector2D Vista = H.Centre + H.Crest * (H.HalfLength * 0.35f);
		if (Vista.X < 15000.f || Vista.X > SafeMaxX || SampleEdgeDistance(T, Vista) < 4200.f || SampleWaterDepth(T, Vista) > 0.f)
		{
			continue;
		}
		if (NearAnySiteOrEnd(T, Vista, MinSiteClear, EndClear))
		{
			continue;
		}
		bool bTooClose = false;
		for (const FNagaraScenicLandmark& Existing : T.ScenicLandmarks)
		{
			if (FVector2D::Distance(Existing.Point, Vista) < 25000.f) { bTooClose = true; break; }
		}
		if (bTooClose)
		{
			continue;
		}

		// Steep side faces +90 deg left of Crest; flatten a cozy 5.5m overlook landing on the crest
		const FVector2D SteepOut(-H.Crest.Y, H.Crest.X);
		const float VistaZ = SampleHeight(T, Vista);
		const float PadR = 460.f, PadB = 520.f;
		const int32 PX0 = FMath::Clamp(FMath::FloorToInt((Vista.X - PadR - PadB) / T.Spec.CellSize), 1, T.NumX - 2);
		const int32 PX1 = FMath::Clamp(FMath::CeilToInt((Vista.X + PadR + PadB) / T.Spec.CellSize), 1, T.NumX - 2);
		const int32 PY0 = FMath::Clamp(FMath::FloorToInt((Vista.Y - PadR - PadB + T.SizeY * 0.5f) / T.Spec.CellSize), 1, T.NumY - 2);
		const int32 PY1 = FMath::Clamp(FMath::CeilToInt((Vista.Y + PadR + PadB + T.SizeY * 0.5f) / T.Spec.CellSize), 1, T.NumY - 2);
		for (int32 YY = PY0; YY <= PY1; ++YY)
		{
			for (int32 XX = PX0; XX <= PX1; ++XX)
			{
				const float D = FVector2D::Distance(T.SampleLocal(XX, YY), Vista);
				if (D < PadR + PadB)
				{
					const int32 Idx = T.Index(XX, YY);
					if (T.WaterSurface[Idx] > -BIG_NUMBER * 0.5f) { continue; }
					const float W = D <= PadR ? 0.f : LandSmooth01((D - PadR) / PadB);
					T.Height[Idx] = FMath::Lerp(VistaZ, T.Height[Idx], W);
				}
			}
		}

		FNagaraScenicLandmark Lm;
		Lm.Kind = (H.Size >= 2) ? ENagaraLandmarkKind::MountainRidge : ENagaraLandmarkKind::CliffOverlook;
		Lm.Point = Vista;
		Lm.CliffTop = Vista + SteepOut * 550.f;
		Lm.FlowDir = SteepOut;
		Lm.DropHeight = H.Height * 0.55f;
		Lm.Width = 900.f;
		if (!AddTrailFromNearestSite(Lm, Vista))
		{
			continue;
		}
		T.ScenicLandmarks.Add(MoveTemp(Lm));
		++OverlooksBuilt;
	}
}
