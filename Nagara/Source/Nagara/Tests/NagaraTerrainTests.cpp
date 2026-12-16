// NAGARA - map generation v2 unit tests: regions, the height field, water and sites of the continuous world.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md

#include "Misc/AutomationTest.h"
#include "NagaraTerrain.h"
#include "NagaraPerfGoal.h"
#include "NagaraTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraTerrainTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainDeterminismTest, "Nagara.World.Terrain.Determinism", NagaraTerrainTestFlags)
bool FNagaraTerrainDeterminismTest::RunTest(const FString& Parameters)
{
	const FNagaraTerrain A = NagaraTerrain::Generate(1234);
	const FNagaraTerrain B = NagaraTerrain::Generate(1234);
	const FNagaraTerrain C = NagaraTerrain::Generate(1235);
	TestEqual(TEXT("1.2 x 1.8 km at 2 m gives 901 samples along X"), A.NumX, 901);
	TestEqual(TEXT("1.2 x 1.8 km at 2 m gives 601 samples across Y"), A.NumY, 601);
	TestTrue(TEXT("the same seed gives the same heights"), A.Height == B.Height);
	TestTrue(TEXT("the same seed gives the same regions"), A.RegionId == B.RegionId);
	int32 Different = 0;
	for (int32 i = 0; i < A.RegionId.Num() && i < C.RegionId.Num(); ++i)
	{
		Different += A.RegionId[i] != C.RegionId[i] ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("another seed gives other regions (%d of %d samples differ, want over 10%%)"), Different, A.RegionId.Num()), Different > A.RegionId.Num() / 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainBordersTest, "Nagara.World.Terrain.Borders", NagaraTerrainTestFlags)
bool FNagaraTerrainBordersTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		FIntPoint Where(0, 0);
		const int32 Run = NagaraTestHelpers::LongestStraightRun(T, T.RegionId, &Where);
		TestTrue(FString::Printf(TEXT("seed %d: no region border runs straight for over 40 m (longest %d samples ending at sample %d,%d; want 20 or fewer)"), Seed, Run, Where.X, Where.Y), Run <= 20);
		TestTrue(FString::Printf(TEXT("seed %d: 18 to 30 regions (got %d)"), Seed, T.Regions.Num()), T.Regions.Num() >= 18 && T.Regions.Num() <= 30);

		const FNagaraRegion& Start = T.Regions[T.StartRegion];
		const FNagaraRegion& Goal = T.Regions[T.GoalRegion];
		TestTrue(FString::Printf(TEXT("seed %d: the start region is on the near end (x %.0f)"), Seed, Start.Seed.X), Start.Seed.X < T.SizeX * 0.15f);
		TestTrue(FString::Printf(TEXT("seed %d: the goal region is on the far end (x %.0f)"), Seed, Goal.Seed.X), Goal.Seed.X > T.SizeX * 0.85f);
		bool bGoalHighest = true;
		for (const FNagaraRegion& R : T.Regions)
		{
			bGoalHighest &= R.BaseHeight <= Goal.BaseHeight;
		}
		TestTrue(FString::Printf(TEXT("seed %d: the goal region stands highest"), Seed), bGoalHighest);
		TestTrue(FString::Printf(TEXT("seed %d: the start region is Start, the goal region Goal"), Seed), Start.Type == ENagaraChunkType::Start && Goal.Type == ENagaraChunkType::Goal);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainSlopeTest, "Nagara.World.Terrain.Slope", NagaraTerrainTestFlags)
bool FNagaraTerrainSlopeTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		int32 Land = 0, Gentle = 0;
		for (int32 Y = 1; Y + 1 < T.NumY; Y += 3)
		{
			for (int32 X = 1; X + 1 < T.NumX; X += 3)
			{
				const FVector2D P = T.SampleLocal(X, Y);
				// land is the playable land: the bank and scenery beyond the world's outline are not
				if (NagaraTerrain::SampleWaterDepth(T, P) > 0.f || !T.IsPlayable(P))
				{
					continue;
				}
				++Land;
				Gentle += NagaraTerrain::SlopeDegAt(T, P) < T.Spec.MaxWalkSlopeDeg ? 1 : 0;
			}
		}
		const float Share = Land > 0 ? float(Gentle) / Land : 0.f;
		TestTrue(FString::Printf(TEXT("seed %d: at least 85%% of land is walkable slope (got %.1f%%)"), Seed, Share * 100.f), Share >= 0.85f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainRestingTest, "Nagara.World.Terrain.RestingHeight", NagaraTerrainTestFlags)
bool FNagaraTerrainRestingTest::RunTest(const FString& Parameters)
{
	// a 5 x 5 field, 100 cm cells, rising 50 cm per metre along X (about 27 degrees)
	FNagaraTerrain T;
	T.Spec.CellSize = 100.f;
	T.NumX = 5;
	T.NumY = 5;
	T.SizeY = 400.f;
	T.Height.SetNumZeroed(25);
	for (int32 Y = 0; Y < 5; ++Y)
	{
		for (int32 X = 0; X < 5; ++X)
		{
			T.Height[T.Index(X, Y)] = X * 50.f;
		}
	}
	const FVector2D C(200.f, 0.f);
	TestEqual(TEXT("no footprint rests at the centre's height"), NagaraTerrain::RestingHeight(T, C, 0.f), 100.f, 0.01f);
	TestEqual(TEXT("a 40 cm plant on the slope rests at its downhill edge"), NagaraTerrain::RestingHeight(T, C, 40.f), 90.f, 0.01f);
	TestEqual(TEXT("a wide model sinks at most 30 cm"), NagaraTerrain::RestingHeight(T, C, 200.f), 70.f, 0.01f);
	for (float& H : T.Height)
	{
		H = 40.f;
	}
	TestEqual(TEXT("flat ground: resting height is the ground"), NagaraTerrain::RestingHeight(T, C, 80.f), 40.f, 0.01f);
	TestTrue(TEXT("the centre is on the map"), NagaraTerrain::OnMap(T, C));
	TestFalse(TEXT("behind the start is off the map"), NagaraTerrain::OnMap(T, FVector2D(-10.f, 0.f)));
	TestFalse(TEXT("beyond the side is off the map"), NagaraTerrain::OnMap(T, FVector2D(200.f, 300.f)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainLevel8Test, "Nagara.World.Terrain.Level8Valid", NagaraTerrainTestFlags)
bool FNagaraTerrainLevel8Test::RunTest(const FString& Parameters)
{
	// Level 8 (Deepwood, second round) is the largest world of the first two rounds and the one where pits gathered
	// (OpenChecks C27: 93 of seeds 1-100 valid before hills, 89 with hills, 85 with erosion). At least 93 must validate.
	int32 Valid = 0;
	FString Bad;
	for (int32 Seed = 1; Seed <= 100; ++Seed)
	{
		const FString Problem = NagaraTerrain::Validate(NagaraTerrain::Generate(Seed, 8));
		if (Problem.IsEmpty())
		{
			++Valid;
		}
		else
		{
			Bad += FString::Printf(TEXT("[%d: %s] "), Seed, *Problem);
		}
	}
	AddInfo(FString::Printf(TEXT("level 8: %d of seeds 1-100 valid. %s"), Valid, *Bad));
	TestTrue(FString::Printf(TEXT("level 8: at least 93 of seeds 1-100 validate (%d)"), Valid), Valid >= 93);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainTimingTest, "Nagara.World.Terrain.Timing", NagaraTerrainTestFlags)
bool FNagaraTerrainTimingTest::RunTest(const FString& Parameters)
{
	// The owner waived the 5 s loading limit on Dec 15. Keep a regression watchdog and log the raw time.
	for (int32 Level : { 1, 4, 8 })
	{
		const double Start = FPlatformTime::Seconds();
		const FNagaraTerrain T = NagaraTerrain::Generate(4321, Level);
		const double Ms = (FPlatformTime::Seconds() - Start) * 1000.0;
		AddInfo(FString::Printf(TEXT("level %d: %d x %d samples generated in %.0f ms"), Level, T.NumX, T.NumY, Ms));
		TestTrue(FString::Printf(TEXT("level %d generates in under %.0f ms (took %.0f ms)"), Level, NagaraWorld::LayoutWatchdogMs, Ms), Ms < NagaraWorld::LayoutWatchdogMs);
		TestEqual(FString::Printf(TEXT("level %d is %d m longer"), Level, (Level - 1) * 60), T.SizeX, T.Spec.SizeX + T.Spec.LengthPerLevel * (Level - 1));
	}
	// the open worlds' branching trail network (Docs/Design/2026-11-28-branching-trails-design.md) costs extra time:
	// reported, and held to the same limit
	for (int32 Level : { 1, 4 })
	{
		FNagaraTerrainSpec Spec;
		const double Start0 = FPlatformTime::Seconds();
		NagaraTerrain::Generate(4321, Level, Spec);
		const double Without = (FPlatformTime::Seconds() - Start0) * 1000.0;
		Spec.Trails.Seed = 99;
		const double Start1 = FPlatformTime::Seconds();
		const FNagaraTerrain T = NagaraTerrain::Generate(4321, Level, Spec);
		const double With = (FPlatformTime::Seconds() - Start1) * 1000.0;
		AddInfo(FString::Printf(TEXT("level %d with trails: %.0f ms (%.0f ms without, trails add %.0f ms); %s"), Level, With, Without, With - Without, *NagaraTerrain::DescribeTrails(T)));
		TestTrue(FString::Printf(TEXT("level %d with trails generates in under %.0f ms (took %.0f ms)"), Level, NagaraWorld::LayoutWatchdogMs, With), With < NagaraWorld::LayoutWatchdogMs);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainWaterSmoothTest, "Nagara.World.Terrain.WaterSmooth", NagaraTerrainTestFlags)
bool FNagaraTerrainWaterSmoothTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		TArray<float> Depth;
		TArray<uint8> Wet;
		Depth.SetNumZeroed(T.NumX * T.NumY);
		Wet.SetNumZeroed(T.NumX * T.NumY);
		int32 NumWet = 0;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				Depth[T.Index(X, Y)] = NagaraTerrain::SampleWaterDepth(T, T.SampleLocal(X, Y));
				Wet[T.Index(X, Y)] = Depth[T.Index(X, Y)] > 0.f ? 1 : 0;
				NumWet += Wet[T.Index(X, Y)];
			}
		}
		// a bed slope of about 22 degrees at most: no wall of water and no sudden hole
		float Worst = 0.f;
		FIntPoint Where(0, 0);
		for (int32 Y = 0; Y + 1 < T.NumY; ++Y)
		{
			for (int32 X = 0; X + 1 < T.NumX; ++X)
			{
				const float D = Depth[T.Index(X, Y)];
				const float Step = FMath::Max(FMath::Abs(D - Depth[T.Index(X + 1, Y)]), FMath::Abs(D - Depth[T.Index(X, Y + 1)]));
				if (Step > Worst) { Worst = Step; Where = FIntPoint(X, Y); }
			}
		}
		TestTrue(FString::Printf(TEXT("seed %d: has water (%d wet samples)"), Seed, NumWet), NumWet > 2000);
		TestTrue(FString::Printf(TEXT("seed %d: depth changes by 80 cm or less between samples (worst %.0f cm at %d,%d)"), Seed, Worst, Where.X, Where.Y), Worst <= 80.f);
		// Any smooth curve runs along one row or column for a while where it turns: a run of N samples is a bend of
		// radius about N*N*2m/8. 25 samples (50 m) is a bend of about 150 m radius, still plainly curved; a straight
		// bank goes on far longer. (A 40 m limit failed on banks at the apex of clear 110 m bends.)
		FIntPoint Straight(0, 0);
		const int32 Run = NagaraTestHelpers::LongestStraightRun(T, Wet, &Straight);
		TestTrue(FString::Printf(TEXT("seed %d: no water edge runs straight for over 50 m (longest %d samples at %d,%d)"), Seed, Run, Straight.X, Straight.Y), Run <= 25);
		// nothing wet near the start or the goal
		for (const int32 R : { T.StartRegion, T.GoalRegion })
		{
			const FVector2D C = T.Regions[R].Seed;
			bool bDry = true;
			for (float A = 0.f; A < 360.f; A += 15.f)
			{
				for (float Dist = 0.f; Dist <= T.Spec.WaterClearOfEnds; Dist += 1000.f)
				{
					bDry &= NagaraTerrain::SampleWaterDepth(T, C + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * Dist) <= 0.f;
				}
			}
			TestTrue(FString::Printf(TEXT("seed %d: no water within 60 m of region %d (start or goal)"), Seed, R), bDry);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainRiverCrossingsTest, "Nagara.World.Terrain.RiverCrossings", NagaraTerrainTestFlags)
bool FNagaraTerrainRiverCrossingsTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		int32 Rivers = 0;
		for (const FNagaraWaterBody& W : T.Water)
		{
			if (W.bLake)
			{
				continue;
			}
			++Rivers;
			// walk the course: a crossing is 6 m or more of wadeable water along the middle
			float Along = 0.f, LastCrossing = 0.f, WorstGap = 0.f, WadeRun = 0.f;
			for (int32 i = 1; i < W.Course.Num(); ++i)
			{
				const float Step = FVector2D::Distance(W.Course[i - 1], W.Course[i]);
				Along += Step;
				WadeRun = NagaraTerrain::SampleWaterDepth(T, W.Course[i]) <= T.Spec.WadeDepth ? WadeRun + Step : 0.f;
				if (WadeRun >= 600.f)
				{
					WorstGap = FMath::Max(WorstGap, Along - LastCrossing);
					LastCrossing = Along;
				}
			}
			WorstGap = FMath::Max(WorstGap, Along - LastCrossing);
			TestTrue(FString::Printf(TEXT("seed %d: river %d has a crossing at least every %.0f m (worst gap %.0f m of %.0f m)"), Seed, Rivers, T.Spec.CrossingEvery / 100.f, WorstGap / 100.f, Along / 100.f),
				WorstGap <= T.Spec.CrossingEvery);
		}
		TestEqual(FString::Printf(TEXT("seed %d: number of rivers"), Seed), Rivers, T.Spec.NumRivers);

		// flood fill over dry and wadeable ground of walkable slope from the start: nearly all land is reached
		TArray<uint8> Seen;
		Seen.SetNumZeroed(T.NumX * T.NumY);
		auto Passable = [&](int32 X, int32 Y)
		{
			const FVector2D P = T.SampleLocal(X, Y);
			return NagaraTerrain::SampleWaterDepth(T, P) <= T.Spec.WadeDepth && NagaraTerrain::SlopeDegAt(T, P) < T.Spec.MaxWalkSlopeDeg;
		};
		const FVector2D S = T.Regions[T.StartRegion].Seed;
		TArray<FIntPoint> Stack = { FIntPoint(FMath::RoundToInt(S.X / T.Spec.CellSize), FMath::RoundToInt((S.Y + T.SizeY * 0.5f) / T.Spec.CellSize)) };
		Seen[T.Index(Stack[0].X, Stack[0].Y)] = 1;
		while (Stack.Num() > 0)
		{
			const FIntPoint C = Stack.Pop(EAllowShrinking::No);
			for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const FIntPoint N = C + D;
				if (T.IsInside(N.X, N.Y) && !Seen[T.Index(N.X, N.Y)] && Passable(N.X, N.Y))
				{
					Seen[T.Index(N.X, N.Y)] = 1;
					Stack.Add(N);
				}
			}
		}
		// land is dry ground of walkable slope inside the world's outline: mountain faces and other walls are not land
		// to reach, nor is the scenery beyond the outline
		int32 Land = 0, Reached = 0;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				if (T.IsPlayable(T.SampleLocal(X, Y)) && NagaraTerrain::SampleWaterDepth(T, T.SampleLocal(X, Y)) <= 0.f && NagaraTerrain::SlopeDegAt(T, T.SampleLocal(X, Y)) < T.Spec.MaxWalkSlopeDeg)
				{
					++Land;
					Reached += Seen[T.Index(X, Y)];
				}
			}
		}
		const float Share = Land > 0 ? float(Reached) / Land : 0.f;
		TestTrue(FString::Printf(TEXT("seed %d: over 95%% of land reached from the start on foot (got %.1f%%)"), Seed, Share * 100.f), Share > 0.95f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainWaterFlowsDownTest, "Nagara.World.Terrain.WaterFlowsDown", NagaraTerrainTestFlags)
bool FNagaraTerrainWaterFlowsDownTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		for (int32 w = 0; w < T.Water.Num(); ++w)
		{
			const FNagaraWaterBody& W = T.Water[w];
			if (W.bLake)
			{
				continue;
			}
			float WorstRise = 0.f;
			for (int32 i = 1; i < W.Surface.Num(); ++i)
			{
				WorstRise = FMath::Max(WorstRise, W.Surface[i] - W.Surface[i - 1]);
			}
			TestTrue(FString::Printf(TEXT("seed %d: river %d never runs uphill (worst rise %.0f cm)"), Seed, w, WorstRise), WorstRise <= 10.f);
			// rivers that cross the level run over 1 km; Highland streams end in a pool a third of the way along (biome
			// design), so they only need to be real streams of 300 m or more
			const float MinMetres = T.Biome == ENagaraBiome::Highland ? 300.f : 1000.f;
			TestTrue(FString::Printf(TEXT("seed %d: river %d has a course of over %.0f m (%d points)"), Seed, w, MinMetres, W.Course.Num()), W.Course.Num() * 4.f > MinMetres);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainSitesDryTest, "Nagara.World.Terrain.SitesDry", NagaraTerrainTestFlags)
bool FNagaraTerrainSitesDryTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		int32 Wet = 0, Rough = 0, Overlap = 0;
		float WorstSpread = 0.f;
		for (int32 i = 0; i < T.Sites.Num(); ++i)
		{
			const FNagaraSite& S = T.Sites[i];
			// no water on or just beside the pad
			for (float A = 0.f; A < 360.f; A += 30.f)
			{
				for (float R = 0.f; R <= T.Spec.PadRadius + 300.f; R += 400.f)
				{
					Wet += NagaraTerrain::SampleWaterDepth(T, S.Local + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * R) > 0.f ? 1 : 0;
				}
			}
			// the pad is flat
			float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
			for (float A = 0.f; A < 360.f; A += 30.f)
			{
				for (float R = 0.f; R <= T.Spec.PadRadius - 100.f; R += 400.f)
				{
					const float H = NagaraTerrain::SampleHeight(T, S.Local + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * R);
					Lo = FMath::Min(Lo, H);
					Hi = FMath::Max(Hi, H);
				}
			}
			WorstSpread = FMath::Max(WorstSpread, Hi - Lo);
			Rough += Hi - Lo > 30.f ? 1 : 0;
			for (int32 j = i + 1; j < T.Sites.Num(); ++j)
			{
				Overlap += FVector2D::Distance(S.Local, T.Sites[j].Local) < 2.f * T.Spec.PadRadius ? 1 : 0;
			}
		}
		TestEqual(FString::Printf(TEXT("seed %d: no wet sample on or beside any pad"), Seed), Wet, 0);
		TestEqual(FString::Printf(TEXT("seed %d: every pad flat within 30 cm (worst spread %.0f cm)"), Seed, WorstSpread), Rough, 0);
		TestEqual(FString::Printf(TEXT("seed %d: no two pads overlap"), Seed), Overlap, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainSiteMixTest, "Nagara.World.Terrain.SiteMix", NagaraTerrainTestFlags)
bool FNagaraTerrainSiteMixTest::RunTest(const FString& Parameters)
{
	using C = ENagaraChunkType;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed);
		const FNagaraTerrainSpec& S = T.Spec;
		TestEqual(FString::Printf(TEXT("seed %d: one start"), Seed), NagaraTerrain::CountSites(T, C::Start), 1);
		TestEqual(FString::Printf(TEXT("seed %d: one goal"), Seed), NagaraTerrain::CountSites(T, C::Goal), 1);
		const TPair<C, int32> Wanted[] = { { C::Elite, S.NumElite }, { C::Secret, S.NumSecret }, { C::Puzzle, S.NumPuzzle }, { C::Camp, S.NumCamp },
			{ C::TrapGround, S.NumTrapGround }, { C::Cache, S.NumCache }, { C::Ruin, S.NumRuin }, { C::Clearing, S.NumClearing } };
		for (const TPair<C, int32>& W : Wanted)
		{
			TestEqual(FString::Printf(TEXT("seed %d: sites of type %d"), Seed, int32(W.Key)), NagaraTerrain::CountSites(T, W.Key), W.Value);
		}
		TestEqual(FString::Printf(TEXT("seed %d: the start site is site StartSite"), Seed), int32(T.Sites[T.StartSite].Chunk.Type), int32(C::Start));
		TestEqual(FString::Printf(TEXT("seed %d: the goal site is site GoalSite"), Seed), int32(T.Sites[T.GoalSite].Chunk.Type), int32(C::Goal));
		// a warden waits on the way into the goal
		bool bGuarded = false;
		for (const FNagaraSite& Site : T.Sites)
		{
			bGuarded |= Site.Chunk.Type == C::Elite && FVector2D::Distance(Site.Local, T.Sites[T.GoalSite].Local) < 15000.f;
		}
		TestTrue(FString::Printf(TEXT("seed %d: an elite site within 150 m of the goal"), Seed), bGuarded);
		// harder further on
		const FNagaraSite& Start = T.Sites[T.StartSite];
		const FNagaraSite& Goal = T.Sites[T.GoalSite];
		TestTrue(FString::Printf(TEXT("seed %d: the goal is harder than the start (%d vs %d)"), Seed, Goal.Chunk.Difficulty, Start.Chunk.Difficulty), Goal.Chunk.Difficulty > Start.Chunk.Difficulty);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainValidatorTest, "Nagara.World.Terrain.Validator", NagaraTerrainTestFlags)
bool FNagaraTerrainValidatorTest::RunTest(const FString& Parameters)
{
	int32 Sound = 0;
	FString FirstProblems;
	for (int32 Seed = 1; Seed <= 100; ++Seed)
	{
		const FString Problem = NagaraTerrain::Validate(NagaraTerrain::Generate(Seed));
		Sound += Problem.IsEmpty() ? 1 : 0;
		if (!Problem.IsEmpty() && FirstProblems.Len() < 400)
		{
			FirstProblems += FString::Printf(TEXT("[%d: %s] "), Seed, *Problem);
		}
	}
	AddInfo(FString::Printf(TEXT("%d of seeds 1-100 valid. %s"), Sound, *FirstProblems));
	TestTrue(FString::Printf(TEXT("at least 80 of seeds 1-100 are valid (got %d)"), Sound), Sound >= 80);

	// level 4 (Deepwood): a biome with a lake, for the lake case below (the level-1 Highland has none)
	FNagaraTerrain Base = NagaraTerrain::Generate(1234, 4);
	const FString BaseProblem = NagaraTerrain::Validate(Base);
	TestTrue(FString::Printf(TEXT("seed 1234 level 4 is valid (%s)"), *BaseProblem), BaseProblem.IsEmpty());
	TestEqual(TEXT("seed 1234 level 4 has two separate routes"), NagaraTerrain::CountSeparateRoutes(Base), 2);
	const float Score = NagaraTerrain::Score(Base);
	TestTrue(FString::Printf(TEXT("score is within 0..1 (%.2f)"), Score), Score > 0.f && Score <= 1.f);

	// a site moved into a lake
	FVector2D LakeMiddle = FVector2D::ZeroVector;
	for (const FNagaraWaterBody& W : Base.Water)
	{
		if (W.bLake) { LakeMiddle = W.Course[0]; }
	}
	if (TestTrue(TEXT("seed 1234 level 4 has a lake"), !LakeMiddle.IsZero()))
	{
		FNagaraTerrain Drowned = Base;
		const int32 Moved = Drowned.Sites.Num() / 2;
		Drowned.Sites[Moved].Local = LakeMiddle;
		const FString Problem = NagaraTerrain::Validate(Drowned);
		TestTrue(FString::Printf(TEXT("a site in a lake fails as under water (%s)"), *Problem), Problem.Contains(TEXT("under water")));
	}

	// a sheer ridge across the whole level with one gap of 10 m: everything can still be reached, by one way only
	{
		FNagaraTerrain Ridged = Base;
		const float RidgeX = Ridged.SizeX * 0.5f;
		// sites the ridge would bury are taken away, so only the ridge itself is being tested
		Ridged.Sites.RemoveAll([&](const FNagaraSite& Site) { return FMath::Abs(Site.Local.X - RidgeX) < 4000.f; });
		for (int32 i = 0; i < Ridged.Sites.Num(); ++i)
		{
			if (Ridged.Sites[i].Chunk.Type == ENagaraChunkType::Start) { Ridged.StartSite = i; }
			if (Ridged.Sites[i].Chunk.Type == ENagaraChunkType::Goal) { Ridged.GoalSite = i; }
		}
		const int32 Column = FMath::RoundToInt(RidgeX / Ridged.Spec.CellSize);
		// The gap is cut where the ground through it can be walked: the nearest place to the middle where a 10 m width,
		// 20 m either side of the ridge, is walkable ground in the base world. (It used to be fixed at the middle; with
		// erosion the middle of this world is no longer walkable, which blocked the gap and tested nothing.)
		float GapY = BIG_NUMBER;
		for (int32 Y = 3; Y + 3 < Ridged.NumY; ++Y)
		{
			const float At = Ridged.SampleLocal(0, Y).Y;
			if (FMath::Abs(At) >= FMath::Abs(GapY))
			{
				continue;
			}
			bool bWalk = true;
			for (int32 DY = -3; DY <= 3 && bWalk; ++DY)
			{
				for (int32 X = Column - 10; X <= Column + 10 && bWalk; ++X)
				{
					bWalk = NagaraTerrain::ClassifyGround(Base, Base.SampleLocal(X, Y + DY)) == NagaraTerrain::EGround::Walk;
				}
			}
			if (bWalk)
			{
				GapY = At;
			}
		}
		TestTrue(TEXT("the ridge test found walkable ground for its gap"), GapY < BIG_NUMBER * 0.5f);
		for (int32 Y = 0; Y < Ridged.NumY; ++Y)
		{
			if (FMath::Abs(Ridged.SampleLocal(0, Y).Y - GapY) < 500.f)
			{
				continue; // the gap
			}
			for (int32 X = Column - 2; X <= Column + 2; ++X)
			{
				Ridged.Height[Ridged.Index(X, Y)] += 3000.f;
				Ridged.WaterSurface[Ridged.Index(X, Y)] = -BIG_NUMBER;
			}
		}
		TestEqual(TEXT("the ridge leaves one route"), NagaraTerrain::CountSeparateRoutes(Ridged), 1);
		const FString Problem = NagaraTerrain::Validate(Ridged);
		TestTrue(FString::Printf(TEXT("the ridge fails as fewer than two routes (%s)"), *Problem), Problem.Contains(TEXT("fewer than two routes")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainSightlineTest, "Nagara.World.Terrain.Sightline", NagaraTerrainTestFlags)
bool FNagaraTerrainSightlineTest::RunTest(const FString& Parameters)
{
	// a flat 1 km x 1 km land, 200 cm samples, with a wall across X at 100 m
	FNagaraTerrain T;
	T.Spec.CellSize = 200.f;
	T.SizeX = 100000.f;
	T.SizeY = 100000.f;
	T.NumX = 501;
	T.NumY = 501;
	T.Height.Init(0.f, T.NumX * T.NumY);
	// wall from x = 20000 cm (sample 100) on
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 100; X < T.NumX; ++X)
		{
			T.Height[T.Index(X, Y)] = 1000.f;
		}
	}
	const FVector2D From(5000.f, 0.f);
	const float Blocked = NagaraTerrain::LongestOpenRay(T, From, FVector2D(1.f, 0.f), 60000.f);
	TestTrue(FString::Printf(TEXT("a 10 m wall 150 m ahead stops the ray there (%.0f cm)"), Blocked), FMath::Abs(Blocked - 15000.f) <= 400.f);
	const float Back = NagaraTerrain::LongestOpenRay(T, From, FVector2D(-1.f, 0.f), 60000.f);
	TestTrue(FString::Printf(TEXT("the ray stops at the map's end behind (%.0f cm)"), Back), Back <= 5000.f && Back >= 4400.f);
	const float Side = NagaraTerrain::LongestOpenRay(T, From, FVector2D(0.f, 1.f), 30000.f);
	TestEqual(TEXT("open ground to the cap gives the cap"), Side, 30000.f);
	// a bump lower than the eye (170 cm) does not block; one above it does
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 100; X < T.NumX; ++X)
		{
			T.Height[T.Index(X, Y)] = 100.f;
		}
	}
	TestEqual(TEXT("a 1 m rise is below the eye line"), NagaraTerrain::LongestOpenRay(T, From, FVector2D(1.f, 0.f), 30000.f), 30000.f);
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 100; X < T.NumX; ++X)
		{
			T.Height[T.Index(X, Y)] = 300.f;
		}
	}
	TestTrue(TEXT("a 3 m rise blocks"), NagaraTerrain::LongestOpenRay(T, From, FVector2D(1.f, 0.f), 30000.f) < 15500.f);
	return true;
}

#endif
