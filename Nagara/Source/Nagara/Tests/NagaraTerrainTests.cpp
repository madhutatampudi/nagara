// NAGARA - map generation v2 unit tests: regions, the height field, water and sites of the continuous world.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md

#include "Misc/AutomationTest.h"
#include "NagaraTerrain.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraTerrainTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Longest run of border samples that stays on one row or column: a straight border the player would see */
	int32 LongestStraightRun(const FNagaraTerrain& T, const TArray<uint8>& Ids, FIntPoint* OutWhere = nullptr)
	{
		int32 Longest = 0;
		auto Note = [&](int32 Run, int32 X, int32 Y) { if (Run > Longest) { Longest = Run; if (OutWhere) { *OutWhere = FIntPoint(X, Y); } } };
		// a border between columns x and x+1, followed down the rows
		for (int32 X = 0; X + 1 < T.NumX; ++X)
		{
			int32 Run = 0;
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				Run = Ids[Y * T.NumX + X] != Ids[Y * T.NumX + X + 1] ? Run + 1 : 0;
				Note(Run, X, Y);
			}
		}
		// a border between rows y and y+1, followed along the columns
		for (int32 Y = 0; Y + 1 < T.NumY; ++Y)
		{
			int32 Run = 0;
			for (int32 X = 0; X < T.NumX; ++X)
			{
				Run = Ids[Y * T.NumX + X] != Ids[(Y + 1) * T.NumX + X] ? Run + 1 : 0;
				Note(Run, X, Y);
			}
		}
		return Longest;
	}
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
		const int32 Run = LongestStraightRun(T, T.RegionId, &Where);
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
				if (NagaraTerrain::SampleWaterDepth(T, P) > 0.f)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTerrainTimingTest, "Nagara.World.Terrain.Timing", NagaraTerrainTestFlags)
bool FNagaraTerrainTimingTest::RunTest(const FString& Parameters)
{
	for (int32 Level : { 1, 3 })
	{
		const double Start = FPlatformTime::Seconds();
		const FNagaraTerrain T = NagaraTerrain::Generate(4321, Level);
		const double Ms = (FPlatformTime::Seconds() - Start) * 1000.0;
		AddInfo(FString::Printf(TEXT("level %d: %d x %d samples generated in %.0f ms"), Level, T.NumX, T.NumY, Ms));
		TestTrue(FString::Printf(TEXT("level %d generates in under 3000 ms (took %.0f ms)"), Level, Ms), Ms < 3000.0);
		TestEqual(FString::Printf(TEXT("level %d is %d m longer"), Level, (Level - 1) * 60), T.SizeX, T.Spec.SizeX + T.Spec.LengthPerLevel * (Level - 1));
	}
	return true;
}

#endif
