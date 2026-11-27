// NAGARA - the five hand-picked open-world layouts.
// Design: Docs/Design/2026-11-27-five-authored-worlds-design.md.

#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
#include "NagaraTerrain.h"
#include "NagaraWorlds.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraWorldsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsTableTest, "Nagara.World.Layouts.Table", NagaraWorldsTestFlags)
bool FNagaraWorldsTableTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("there are exactly five open-world layouts"), NagaraWorlds::Count, 5);
	TSet<TPair<int32, int32>> Terrains;
	for (int32 i = 1; i <= NagaraWorlds::Count; ++i)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(i);
		TestEqual(FString::Printf(TEXT("layout %d knows its own index"), i), W.Index, i);
		TestTrue(FString::Printf(TEXT("layout %d terrain level is a biome level 1..4 (got %d)"), i, W.TerrainLevel), W.TerrainLevel >= 1 && W.TerrainLevel <= 4);
		TestTrue(FString::Printf(TEXT("layout %d has a terrain seed"), i), W.TerrainSeed != 0);
		Terrains.Add(TPair<int32, int32>(W.TerrainSeed, W.TerrainLevel));
	}
	TestEqual(TEXT("no two layouts share the same land (seed and level)"), Terrains.Num(), NagaraWorlds::Count);
	TestEqual(TEXT("an index below 1 clamps to layout 1"), NagaraWorlds::Get(-3).Index, 1);
	TestEqual(TEXT("an index above 5 clamps to layout 5"), NagaraWorlds::Get(99).Index, NagaraWorlds::Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsJourneyTest, "Nagara.World.Layouts.Journey", NagaraWorldsTestFlags)
bool FNagaraWorldsJourneyTest::RunTest(const FString& Parameters)
{
	// goal reached: 1 -> 2 -> 3 -> 4 -> 5 -> 1
	int32 W = 1;
	TArray<int32> Seen;
	for (int32 Step = 0; Step < NagaraWorlds::Count; ++Step)
	{
		Seen.Add(W);
		W = NagaraWorlds::Next(W);
	}
	TestEqual(TEXT("after five goals the journey is back at layout 1"), W, 1);
	TestEqual(TEXT("the journey visits 1, 2, 3, 4, 5 in order"), Seen, TArray<int32>({ 1, 2, 3, 4, 5 }));

	// first pick and death pick stay in range; a death never repeats the world just played; every layout can come up
	TSet<int32> FirstPicks;
	for (uint32 E = 0; E < 500; ++E)
	{
		const int32 First = NagaraWorlds::PickFirst(E * 2654435761u);
		TestTrue(FString::Printf(TEXT("first pick %d is within 1..5"), First), First >= 1 && First <= NagaraWorlds::Count);
		FirstPicks.Add(First);
	}
	TestEqual(TEXT("every layout can be the first world of a session"), FirstPicks.Num(), NagaraWorlds::Count);
	for (int32 Current = 1; Current <= NagaraWorlds::Count; ++Current)
	{
		TSet<int32> Others;
		for (uint32 E = 0; E < 200; ++E)
		{
			const int32 Other = NagaraWorlds::PickOther(Current, E * 40503u + 7u);
			if (Other == Current || Other < 1 || Other > NagaraWorlds::Count)
			{
				AddError(FString::Printf(TEXT("after a death in layout %d the next world was %d (want another layout in 1..5)"), Current, Other));
				return false;
			}
			Others.Add(Other);
		}
		TestEqual(FString::Printf(TEXT("after a death in layout %d all four other layouts can come up"), Current), Others.Num(), NagaraWorlds::Count - 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsAllValidTest, "Nagara.World.Layouts.AllValid", NagaraWorldsTestFlags)
bool FNagaraWorldsAllValidTest::RunTest(const FString& Parameters)
{
	for (int32 i = 1; i <= NagaraWorlds::Count; ++i)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(i);
		const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel);
		const FString Problem = NagaraTerrain::Validate(T);
		TestTrue(FString::Printf(TEXT("layout %d (%s) passes the validator: %s"), i, W.Name, Problem.IsEmpty() ? TEXT("valid") : *Problem), Problem.IsEmpty());
		TestTrue(FString::Printf(TEXT("layout %d (%s) has two separate routes from start to goal"), i, W.Name), NagaraTerrain::CountSeparateRoutes(T) >= 2);
	}
	return true;
}

// Survey used to hand-pick the five layouts' terrain seeds: scores candidate seeds per biome level.
// Slow (minutes), so it only runs when the command line carries -NagaraSurvey (optionally -NagaraSurveySeeds=N).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsSeedSurveyTest, "Nagara.World.Layouts.SeedSurvey", NagaraWorldsTestFlags)
bool FNagaraWorldsSeedSurveyTest::RunTest(const FString& Parameters)
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("NagaraSurvey")))
	{
		AddInfo(TEXT("skipped: add -NagaraSurvey to run the layout seed survey"));
		return true;
	}
	int32 NumSeeds = 60;
	FParse::Value(FCommandLine::Get(), TEXT("NagaraSurveySeeds="), NumSeeds);
	for (int32 Level = 1; Level <= 4; ++Level)
	{
		for (int32 Seed = 1; Seed <= NumSeeds; ++Seed)
		{
			const double T0 = FPlatformTime::Seconds();
			const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level);
			const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
			const FString Problem = NagaraTerrain::Validate(T);
			const int32 Routes = Problem.IsEmpty() ? NagaraTerrain::CountSeparateRoutes(T) : 0;
			UE_LOG(LogTemp, Display, TEXT("NAGARA_SURVEY L%d seed %d ms %.0f valid %d score %.3f routes %d hills %d water %d landmarks %d sites %d | %s"),
				Level, Seed, Ms, Problem.IsEmpty() ? 1 : 0, NagaraTerrain::Score(T), Routes, T.Hills.Num(), T.Water.Num(),
				T.ScenicLandmarks.Num(), T.Sites.Num(), Problem.IsEmpty() ? *NagaraTerrain::Describe(T) : *Problem);
		}
	}
	return true;
}

#endif
