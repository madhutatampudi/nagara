// NAGARA - rain erosion: gullies carved over the playable land, with water, the Wetlands table flats and the ground
// round the start and the goal left untouched.
// Design: Docs/Design/2026-11-14-handmade-pieces-map-design.md, section 4.
// Plan: Docs/Plans/2026-11-14-map-pieces-part1-hills-erosion-outline.md, task 3.

#include "Misc/AutomationTest.h"
#include "NagaraTerrain.h"
#include "NagaraBiome.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraErosionTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** D8 flow accumulation over the playable dry land: every sample drains into its steepest lower neighbour among the
	 *  playable dry samples. Returns the share of those samples that drain MinCells or more samples (themselves
	 *  included). */
	float ErosionDrainShare(const FNagaraTerrain& T, int32 MinCells)
	{
		const int32 Num = T.NumX * T.NumY;
		TArray<uint8> Land;
		Land.SetNumZeroed(Num);
		TArray<int32> Order;
		for (int32 i = 0; i < Num; ++i)
		{
			if (T.EdgeDistance[i] > 0.f && T.WaterSurface[i] <= -BIG_NUMBER * 0.5f)
			{
				Land[i] = 1;
				Order.Add(i);
			}
		}
		// highest first; ties by index, so the order is fixed
		Order.Sort([&](int32 A, int32 B) { return T.Height[A] != T.Height[B] ? T.Height[A] > T.Height[B] : A < B; });
		TArray<int32> Acc;
		Acc.Init(1, Num);
		for (const int32 i : Order)
		{
			const int32 X = i % T.NumX, Y = i / T.NumX;
			int32 Best = INDEX_NONE;
			float BestDrop = 0.f;
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					if ((DX == 0 && DY == 0) || !T.IsInside(X + DX, Y + DY))
					{
						continue;
					}
					const int32 j = T.Index(X + DX, Y + DY);
					if (!Land[j])
					{
						continue;
					}
					const float Drop = (T.Height[i] - T.Height[j]) / ((DX != 0 && DY != 0) ? UE_SQRT_2 : 1.f);
					if (Drop > BestDrop)
					{
						BestDrop = Drop;
						Best = j;
					}
				}
			}
			if (Best != INDEX_NONE)
			{
				Acc[Best] += Acc[i];
			}
		}
		int32 Big = 0;
		for (const int32 i : Order)
		{
			Big += Acc[i] >= MinCells ? 1 : 0;
		}
		return Order.Num() > 0 ? float(Big) / Order.Num() : 0.f;
	}

	/** Water (a river or lake) within the inner 60% of a hill's reach: it was cut through */
	bool ErosionWaterThrough(const FNagaraTerrain& T, const FNagaraHill& H)
	{
		const float Reach = 0.6f * H.Radius;
		const int32 X0 = FMath::Max(0, FMath::FloorToInt((H.Centre.X - Reach) / T.Spec.CellSize));
		const int32 X1 = FMath::Min(T.NumX - 1, FMath::CeilToInt((H.Centre.X + Reach) / T.Spec.CellSize));
		const int32 Y0 = FMath::Max(0, FMath::FloorToInt((H.Centre.Y - Reach + T.SizeY * 0.5f) / T.Spec.CellSize));
		const int32 Y1 = FMath::Min(T.NumY - 1, FMath::CeilToInt((H.Centre.Y + Reach + T.SizeY * 0.5f) / T.Spec.CellSize));
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			for (int32 X = X0; X <= X1; ++X)
			{
				if (FVector2D::DistSquared(T.SampleLocal(X, Y), H.Centre) <= Reach * Reach && T.WaterSurface[T.Index(X, Y)] > -BIG_NUMBER * 0.5f)
				{
					return true;
				}
			}
		}
		return false;
	}

	/** How steep a large hill's wall stands on the actual ground (degrees). Cross-sections are cut across the crest
	 *  every 2 m along its middle (the inner 60% of its length), each from the crest out over the steeper side. In each,
	 *  the steepest 4 m pitch of the ground is found (SampleHeight), leaving out points near water, near the outline or
	 *  on a site's pad and its blend: those banks are cut by other steps and would hide a slumped wall. Returns the
	 *  median of those pitches over the cross-sections; OutCount is the number of cross-sections measured. */
	float ErosionWallDeg(const FNagaraTerrain& T, const FNagaraHill& H, int32& OutCount)
	{
		const FVector2D Across(-H.Crest.Y, H.Crest.X);
		const float SiteClear = T.Spec.PadRadius + T.Spec.PadBlend + 400.f;
		const float Clear = 3.f * T.Spec.CellSize;
		auto Usable = [&](const FVector2D& P)
		{
			if (NagaraTerrain::SampleEdgeDistance(T, P) < Clear)
			{
				return false;
			}
			const int32 CX = FMath::RoundToInt(P.X / T.Spec.CellSize), CY = FMath::RoundToInt((P.Y + T.SizeY * 0.5f) / T.Spec.CellSize);
			for (int32 DY = -3; DY <= 3; ++DY)
			{
				for (int32 DX = -3; DX <= 3; ++DX)
				{
					if (!T.IsInside(CX + DX, CY + DY) || T.WaterSurface[T.Index(CX + DX, CY + DY)] > -BIG_NUMBER * 0.5f)
					{
						return false;
					}
				}
			}
			for (const FNagaraSite& S : T.Sites)
			{
				if (FVector2D::DistSquared(S.Local, P) < FMath::Square(SiteClear))
				{
					return false;
				}
			}
			return true;
		};
		TArray<float> Pitches;
		const float Step = 200.f;
		for (float U = -0.3f * H.HalfLength; U <= 0.3f * H.HalfLength; U += Step)
		{
			float Best = -1.f;
			for (float V = 0.f; V + 2.f * Step <= H.SteepWidth * 1.2f; V += Step)
			{
				const FVector2D A = H.Centre + H.Crest * U + Across * V;
				const FVector2D B = A + Across * (2.f * Step);
				if (!Usable(A) || !Usable(B))
				{
					continue;
				}
				const float Rise = FMath::Abs(NagaraTerrain::SampleHeight(T, A) - NagaraTerrain::SampleHeight(T, B));
				Best = FMath::Max(Best, FMath::RadiansToDegrees(FMath::Atan(Rise / (2.f * Step))));
			}
			if (Best >= 0.f)
			{
				Pitches.Add(Best);
			}
		}
		OutCount = Pitches.Num();
		if (Pitches.Num() == 0)
		{
			return 0.f;
		}
		Pitches.Sort();
		return Pitches[Pitches.Num() / 2];
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraErosionProtectTest, "Nagara.World.Erosion.Protected", NagaraErosionTestFlags)
bool FNagaraErosionProtectTest::RunTest(const FString& Parameters)
{
	// A world built without erosion; its mask; then Erode on a copy. Every protected sample must keep its exact height.
	for (int32 Level = 1; Level <= 4; ++Level)
	{
		FNagaraTerrainSpec NoErosion;
		NoErosion.bNoErosion = true;
		const FNagaraTerrain Before = NagaraTerrain::Generate(3, Level, NoErosion);
		const TArray<uint8> Protect = NagaraTerrain::ErosionProtectMask(Before);
		if (!TestEqual(FString::Printf(TEXT("level %d: the mask has one value per sample"), Level), Protect.Num(), Before.Height.Num()))
		{
			continue;
		}
		// the mask holds what it should: water, the ground round the start and the goal
		int32 Wet = 0, WetProtected = 0, EndsProtected = 0, Ends = 0, TableFlat = 0, TableFlatProtected = 0;
		const FVector2D Seeds[2] = { Before.Regions[Before.StartRegion].Seed, Before.Regions[Before.GoalRegion].Seed };
		for (int32 Y = 0; Y < Before.NumY; ++Y)
		{
			for (int32 X = 0; X < Before.NumX; ++X)
			{
				const int32 I = Before.Index(X, Y);
				const FVector2D P = Before.SampleLocal(X, Y);
				if (Before.WaterSurface[I] > -BIG_NUMBER * 0.5f) { ++Wet; WetProtected += Protect[I]; }
				if (FMath::Min(FVector2D::Distance(P, Seeds[0]), FVector2D::Distance(P, Seeds[1])) < 5900.f) { ++Ends; EndsProtected += Protect[I]; }
				if (Before.Biome == ENagaraBiome::Wetlands && FMath::Abs(Before.Height[I] - Before.WaterTable) <= 59.f) { ++TableFlat; TableFlatProtected += Protect[I]; }
			}
		}
		TestEqual(FString::Printf(TEXT("level %d: every sample under water is protected"), Level), WetProtected, Wet);
		TestTrue(FString::Printf(TEXT("level %d: there is ground round the start and the goal (%d samples)"), Level, Ends), Ends > 1000);
		TestEqual(FString::Printf(TEXT("level %d: every sample within 60 m of the start and goal regions' seeds is protected"), Level), EndsProtected, Ends);
		TestEqual(FString::Printf(TEXT("level %d: every Wetlands sample within 60 cm of the water table is protected"), Level), TableFlatProtected, TableFlat);
		if (Before.Biome == ENagaraBiome::Wetlands)
		{
			TestTrue(FString::Printf(TEXT("level %d: the Wetlands have table flats and water to protect (%d, %d)"), Level, TableFlat, Wet), TableFlat > 1000 && Wet > 1000);
		}

		FNagaraTerrain After = Before;
		FRandomStream Rng(99);
		NagaraTerrain::Erode(After, Rng, Protect);
		int32 Moved = 0, MovedProtected = 0, MovedOutside = 0, FirstBad = INDEX_NONE;
		for (int32 i = 0; i < After.Height.Num(); ++i)
		{
			if (After.Height[i] == Before.Height[i])
			{
				continue;
			}
			++Moved;
			if (Protect[i])
			{
				++MovedProtected;
				FirstBad = FirstBad == INDEX_NONE ? i : FirstBad;
			}
			MovedOutside += Before.EdgeDistance[i] <= 0.f ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("level %d: erosion moved ground (%d samples)"), Level, Moved), Moved > After.Height.Num() / 20);
		TestEqual(FString::Printf(TEXT("level %d: no protected sample changed (first at index %d)"), Level, FirstBad), MovedProtected, 0);
		TestEqual(FString::Printf(TEXT("level %d: nothing beyond the outline changed (its bank must stay steeper than the hero can climb)"), Level), MovedOutside, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraErosionGulliesTest, "Nagara.World.Erosion.Gullies", NagaraErosionTestFlags)
bool FNagaraErosionGulliesTest::RunTest(const FString& Parameters)
{
	// Erosion gathers the rain into gullies: the share of land draining 200 or more samples (D8) rises at least 1.5 times
	FString PerSeed;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		FNagaraTerrainSpec NoErosion;
		NoErosion.bNoErosion = true;
		const float With = ErosionDrainShare(NagaraTerrain::Generate(Seed, 1), 200);
		const float Without = ErosionDrainShare(NagaraTerrain::Generate(Seed, 1, NoErosion), 200);
		PerSeed += FString::Printf(TEXT("%d: %.2f%%/%.2f%% (x%.2f)  "), Seed, With * 100.f, Without * 100.f, Without > 0.f ? With / Without : 0.f);
		TestTrue(FString::Printf(TEXT("seed %d: land draining 200+ samples is at least 1.5 times the share without erosion (%.2f%% vs %.2f%%)"), Seed, With * 100.f, Without * 100.f),
			Without > 0.f && With >= 1.5f * Without);
	}
	AddInfo(FString::Printf(TEXT("level 1 share draining 200+ samples, with/without erosion: %s"), *PerSeed));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraErosionDeterminismTest, "Nagara.World.Erosion.Determinism", NagaraErosionTestFlags)
bool FNagaraErosionDeterminismTest::RunTest(const FString& Parameters)
{
	FNagaraTerrainSpec NoErosion;
	NoErosion.bNoErosion = true;
	const FNagaraTerrain A = NagaraTerrain::Generate(77, 1);
	const FNagaraTerrain B = NagaraTerrain::Generate(77, 1);
	const FNagaraTerrain C = NagaraTerrain::Generate(77, 1, NoErosion);
	TestTrue(TEXT("the same seed gives the same heights twice, erosion included"), A.Height == B.Height);
	int32 Different = 0;
	for (int32 i = 0; i < A.Height.Num() && i < C.Height.Num(); ++i)
	{
		Different += A.Height[i] != C.Height[i] ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("erosion changes the land (%d of %d samples differ, want over 5%%)"), Different, A.Height.Num()), Different > A.Height.Num() / 20);
	// Erode alone: the same Rng state gives the same heights
	FNagaraTerrain D = C, E = C;
	const TArray<uint8> Protect = NagaraTerrain::ErosionProtectMask(C);
	FRandomStream RngD(5), RngE(5);
	NagaraTerrain::Erode(D, RngD, Protect);
	NagaraTerrain::Erode(E, RngE, Protect);
	TestTrue(TEXT("Erode with the same Rng state gives the same heights"), D.Height == E.Height);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraErosionValidTest, "Nagara.World.Erosion.ValidatorStillPasses", NagaraErosionTestFlags)
bool FNagaraErosionValidTest::RunTest(const FString& Parameters)
{
	// erosion must not cost the validator: at least 18 of 20 seeds per biome stay sound
	for (int32 Level = 1; Level <= 4; ++Level)
	{
		int32 Sound = 0;
		FString Failures;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			const FString Problem = NagaraTerrain::Validate(NagaraTerrain::Generate(Seed, Level));
			Sound += Problem.IsEmpty() ? 1 : 0;
			if (!Problem.IsEmpty()) { Failures += FString::Printf(TEXT("[seed %d: %s] "), Seed, *Problem); }
		}
		AddInfo(FString::Printf(TEXT("level %d: %d of 20 sound with erosion %s"), Level, Sound, *Failures));
		TestTrue(FString::Printf(TEXT("level %d: at least 18 of 20 eroded worlds validate (%d) %s"), Level, Sound, *Failures), Sound >= 18);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraErosionHillWallsTest, "Nagara.World.Erosion.HillWalls", NagaraErosionTestFlags)
bool FNagaraErosionHillWallsTest::RunTest(const FString& Parameters)
{
	// The thermal pass slumps ground past 40 degrees, so large hills' 40-48 degree walls soften. Measured on the eroded
	// ground itself, every large hill's wall that stood at 35 degrees (MaxWalkSlopeDeg) or more without erosion must
	// still do so: a wall the route goes round. Walls already under 35 degrees without erosion are logged, not judged.
	float WallMin = BIG_NUMBER, WallMax = 0.f, BaseMin = BIG_NUMBER, BaseMax = 0.f;
	int32 Walls = 0, Skipped = 0;
	FString BelowBefore, CutByWater;
	int32 Excused = 0;
	for (const int32 Level : { 1, 3, 4 })
	{
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			FNagaraTerrainSpec NoErosion;
			NoErosion.bNoErosion = true;
			const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level);
			const FNagaraTerrain Base = NagaraTerrain::Generate(Seed, Level, NoErosion);
			for (int32 h = 0; h < T.Hills.Num(); ++h)
			{
				const FNagaraHill& H = T.Hills[h];
				if (H.Size != 2)
				{
					continue;
				}
				int32 Count = 0, BaseCount = 0;
				const float Wall = ErosionWallDeg(T, H, Count);
				const float BaseWall = Base.Hills.IsValidIndex(h) ? ErosionWallDeg(Base, Base.Hills[h], BaseCount) : 0.f;
				// a wall cut away almost entirely by water, the outline or a pad has too little left to measure
				if (Count < 5)
				{
					++Skipped;
					continue;
				}
				++Walls;
				WallMin = FMath::Min(WallMin, Wall);
				WallMax = FMath::Max(WallMax, Wall);
				if (BaseCount >= 5)
				{
					BaseMin = FMath::Min(BaseMin, BaseWall);
					BaseMax = FMath::Max(BaseMax, BaseWall);
				}
				if (BaseCount < 5 || BaseWall < T.Spec.MaxWalkSlopeDeg)
				{
					// already under 35 degrees before erosion (another hill, a pad or the land under it): not erosion's doing
					BelowBefore += FString::Printf(TEXT("[L%d s%d %.1f/%.1f] "), Level, Seed, Wall, BaseWall);
					continue;
				}
				// a wall under 35 degrees with a river or lake through the hill's middle: the water's cut lowered it, not
				// erosion (erosion can move a river's course; rivers cut through hills by design). Logged, not judged.
				if (Wall < T.Spec.MaxWalkSlopeDeg && ErosionWaterThrough(T, H))
				{
					CutByWater += FString::Printf(TEXT("[L%d s%d %.1f/%.1f] "), Level, Seed, Wall, BaseWall);
					++Excused;
					continue;
				}
				TestTrue(FString::Printf(TEXT("seed %d level %d: a large hill%s keeps its wall at %.0f degrees or more on the eroded ground (median %.1f over %d cross-sections; %.1f without erosion)"),
					Seed, Level, H.bScreen ? TEXT(" (the screening hill)") : TEXT(""), T.Spec.MaxWalkSlopeDeg, Wall, Count, BaseWall),
					Wall >= T.Spec.MaxWalkSlopeDeg);
			}
		}
	}
	TestTrue(FString::Printf(TEXT("large hills' walls were measured (%d, %d skipped)"), Walls, Skipped), Walls >= 30);
	// the water excuse must stay rare: a growing list would hide erosion moving rivers onto large hills
	TestTrue(FString::Printf(TEXT("at most 2 walls are excused as cut through by water (%s)"), CutByWater.IsEmpty() ? TEXT("none") : *CutByWater), Excused <= 2);
	AddInfo(FString::Printf(TEXT("large hills' wall medians on the eroded ground %.1f-%.1f degrees over %d walls (%d skipped, under 5 cross-sections); without erosion %.1f-%.1f. Under 35 degrees already without erosion (with/without): %s. Under 35 degrees and cut through by a river or lake (with/without): %s"),
		WallMin, WallMax, Walls, Skipped, BaseMin, BaseMax, BelowBefore.IsEmpty() ? TEXT("none") : *BelowBefore, CutByWater.IsEmpty() ? TEXT("none") : *CutByWater));
	return true;
}



#endif
