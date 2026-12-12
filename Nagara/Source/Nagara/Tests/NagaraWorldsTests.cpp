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

	/** Share of the playable samples 100-1000 m away (every 32 m) that an eye 170 cm above site Site's pad cannot see;
	 *  the target is 1 m above its ground. */
	float SiteHiddenShare(const FNagaraTerrain& T, int32 Site)
	{
		const FVector2D Eye2 = T.Sites[Site].Local;
		const float EyeZ = NagaraTerrain::SampleHeight(T, Eye2) + 170.f;
		const float Step = T.Spec.CellSize;
		int32 Targets = 0, Hidden = 0;
		for (int32 Y = 0; Y < T.NumY; Y += 16)
		{
			for (int32 X = 0; X < T.NumX; X += 16)
			{
				const FVector2D P = T.SampleLocal(X, Y);
				const float Dist = FVector2D::Distance(P, Eye2);
				if (Dist < 10000.f || Dist > 100000.f || !T.IsPlayable(P))
				{
					continue;
				}
				++Targets;
				const float TargetZ = NagaraTerrain::SampleHeight(T, P) + 100.f;
				bool bBlocked = false;
				for (float S = Step; S < Dist - Step && !bBlocked; S += Step)
				{
					const float A = S / Dist;
					bBlocked = NagaraTerrain::SampleHeight(T, FMath::Lerp(Eye2, P, A)) > FMath::Lerp(EyeZ, TargetZ, A);
				}
				Hidden += bBlocked ? 1 : 0;
			}
		}
		return Targets > 0 ? float(Hidden) / Targets : 0.f;
	}

	/** How closed a layout is along the way: SiteHiddenShare averaged over every site, the places the hero walks to */
	float LayoutHiddenShare(const FNagaraTerrain& T)
	{
		float Sum = 0.f;
		for (int32 i = 0; i < T.Sites.Num(); ++i)
		{
			Sum += SiteHiddenShare(T, i);
		}
		return T.Sites.Num() > 0 ? Sum / T.Sites.Num() : 0.f;
	}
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

// Highland step 1 (Docs/Plans/2026-11-28-highland-step1-trails-mission-sites.md, task 3): only world 1 has side missions
// for now (owner 2026-11-28: "only focus on Highland Valley, world one"); the other worlds keep their trail lining
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsMissionsWorld1OnlyTest, "Nagara.World.Layouts.MissionsWorld1Only", NagaraWorldsTestFlags)
bool FNagaraWorldsMissionsWorld1OnlyTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("layout 1 (Highland Valley) has side missions"), NagaraWorlds::Get(1).bMissions);
	for (int32 i = 2; i <= NagaraWorlds::Count; ++i)
	{
		TestFalse(FString::Printf(TEXT("layout %d has no side missions yet"), i), NagaraWorlds::Get(i).bMissions);
	}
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
		// the land as the game builds it: closed in by ridge spurs (true for worlds 2-5 only; world 1 is planned and has none)
		const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, NagaraWorlds::WorldSpec(i));
		const FString Problem = NagaraTerrain::Validate(T);
		TestTrue(FString::Printf(TEXT("layout %d (%s) passes the validator: %s"), i, W.Name, Problem.IsEmpty() ? TEXT("valid") : *Problem), Problem.IsEmpty());
		TestTrue(FString::Printf(TEXT("layout %d (%s) has two separate routes from start to goal"), i, W.Name), NagaraTerrain::CountSeparateRoutes(T) >= 2);
	}
	return true;
}

// "A bit closed" (owner, 2026-11-27): ridge spurs reach in from alternating sides so the far land is hidden.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsClosedTest, "Nagara.World.Layouts.Closed", NagaraWorldsTestFlags)
bool FNagaraWorldsClosedTest::RunTest(const FString& Parameters)
{
	// story mode and raw-seed checks build with the default spec: no spurs, so their land is unchanged
	const FNagaraTerrain Story = NagaraTerrain::Generate(1, 1);
	TestEqual(TEXT("the default spec (story mode) cuts no ridge spurs"), Story.SpurTips.Num(), 0);
	TestEqual(TEXT("the default spec (story mode) has no spur mask"), Story.SpurMask.Num(), 0);
	for (int32 i = 1; i <= NagaraWorlds::Count; ++i)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(i);
		const FNagaraTerrain Open = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel);
		const FNagaraTerrainSpec ClosedSpec = NagaraWorlds::WorldSpec(i);
		const FNagaraTerrain Closed = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, ClosedSpec);
		if (ClosedSpec.Plan.IsSet())
		{
			// The approved design removes the ridge spurs for a planned world (WorldSpec turns them off): its drawn ridges
			// close the land instead. So no spurs are cut, and the plan's ridges must hide more of the far land from its
			// sites than the same plan without them.
			TestEqual(FString::Printf(TEXT("layout %d (%s) cuts no spurs"), i, W.Name), Closed.SpurTips.Num(), 0);
			TestEqual(FString::Printf(TEXT("layout %d (%s) has no spur mask"), i, W.Name), Closed.SpurMask.Num(), 0);
			FNagaraTerrainSpec BareSpec = ClosedSpec;
			BareSpec.Plan.Landforms.RemoveAll([](const FNagaraPlannedLandform& L) { return L.Kind == ENagaraLandformKind::Ridge; });
			// the bare plan has no natural relief either (task 4 of the lively-land plan): relief closes the land too, so the ridges alone no longer tell
			BareSpec.Plan.ReliefScale = 0.f;
			const FNagaraTerrain Bare = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, BareSpec);
			const float HiddenWith = LayoutHiddenShare(Closed);
			const float HiddenBare = LayoutHiddenShare(Bare);
			// information for the owner: the land world 1 had before the plan, with its ridge spurs
			const float HiddenOldSpurs = LayoutHiddenShare(NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, NagaraWorlds::TerrainSpec()));
			AddInfo(FString::Printf(TEXT("layout %d (%s): hidden from its sites on average %.0f%% default spec, %.0f%% planned without ridges, %.0f%% planned, %.0f%% old spur land (information only)"),
				i, W.Name, LayoutHiddenShare(Open) * 100.f, HiddenBare * 100.f, HiddenWith * 100.f, HiddenOldSpurs * 100.f));
			TestTrue(FString::Printf(TEXT("layout %d (%s): the plan's ridges and relief hide more of the far land from its sites (%.3f without, %.3f with)"), i, W.Name, HiddenBare, HiddenWith),
				HiddenWith > HiddenBare);
			continue;
		}
		// a spur every 300 m: at least three in the shortest (1.8 km) level
		TestTrue(FString::Printf(TEXT("layout %d (%s) has at least 3 ridge spurs (got %d)"), i, W.Name, Closed.SpurTips.Num()), Closed.SpurTips.Num() >= 3);
		int32 SpurCells = 0, Raised = 0;
		for (int32 k = 0; k < Closed.SpurMask.Num(); ++k)
		{
			if (Closed.SpurMask[k])
			{
				++SpurCells;
				// spur ground stands above the land beside it: it is a wall, not a hole or a lake
				Raised += Closed.WaterSurface[k] <= -BIG_NUMBER * 0.5f ? 1 : 0;
			}
		}
		TestTrue(FString::Printf(TEXT("layout %d (%s) has spur ground"), i, W.Name), SpurCells > 0);
		TestTrue(FString::Printf(TEXT("layout %d (%s): at least 90%% of spur ground is dry rising bank (%d of %d)"), i, W.Name, Raised, SpurCells),
			SpurCells > 0 && Raised >= SpurCells * 9 / 10);
		const float HiddenOpen = LayoutHiddenShare(Open);
		const float HiddenClosed = LayoutHiddenShare(Closed);
		AddInfo(FString::Printf(TEXT("layout %d (%s): %d spurs; hidden from its sites on average %.0f%% open -> %.0f%% closed"), i, W.Name,
			Closed.SpurTips.Num(), HiddenOpen * 100.f, HiddenClosed * 100.f));
		TestTrue(FString::Printf(TEXT("layout %d (%s): the spurs hide more of the far land from its sites (%.2f open, %.2f closed)"), i, W.Name, HiddenOpen, HiddenClosed),
			HiddenClosed > HiddenOpen);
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
	// -NagaraSurveyLevel=N surveys one biome level only; -NagaraSurveyClosed builds the land as the layouts are (spurs)
	int32 OnlyLevel = 0;
	FParse::Value(FCommandLine::Get(), TEXT("NagaraSurveyLevel="), OnlyLevel);
	const FNagaraTerrainSpec Spec = FParse::Param(FCommandLine::Get(), TEXT("NagaraSurveyClosed")) ? NagaraWorlds::TerrainSpec() : FNagaraTerrainSpec();
	for (int32 Level = 1; Level <= 4; ++Level)
	{
		if (OnlyLevel > 0 && Level != OnlyLevel)
		{
			continue;
		}
		for (int32 Seed = 1; Seed <= NumSeeds; ++Seed)
		{
			const double T0 = FPlatformTime::Seconds();
			const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level, Spec);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsLooksDifferTest, "Nagara.World.Layouts.LooksDiffer", NagaraWorldsTestFlags)
bool FNagaraWorldsLooksDifferTest::RunTest(const FString& Parameters)
{
	// owner 2026-11-28: each world must look different. Worlds 1 and 5 share the Highland biome, so the look has to
	// separate them: every pair differs clearly in fog colour, sun colour, fog density or sun height.
	for (int32 A = 1; A <= NagaraWorlds::Count; ++A)
	{
		const FNagaraBiomeProfile PA = NagaraWorlds::ApplyLook(NagaraBiome::Profile(NagaraBiome::ForLevel(NagaraWorlds::Get(A).TerrainLevel)), A);
		for (int32 B = A + 1; B <= NagaraWorlds::Count; ++B)
		{
			const FNagaraBiomeProfile PB = NagaraWorlds::ApplyLook(NagaraBiome::Profile(NagaraBiome::ForLevel(NagaraWorlds::Get(B).TerrainLevel)), B);
			const float FogC = FVector(PA.FogColor.R - PB.FogColor.R, PA.FogColor.G - PB.FogColor.G, PA.FogColor.B - PB.FogColor.B).Size();
			const float SunC = FVector(PA.SunColor.R - PB.SunColor.R, PA.SunColor.G - PB.SunColor.G, PA.SunColor.B - PB.SunColor.B).Size();
			const bool bDiffer = FogC > 0.04f || SunC > 0.06f || FMath::Abs(PA.FogDensity - PB.FogDensity) > 0.01f
				|| FMath::Abs(PA.SunElevation - PB.SunElevation) > 5.f;
			TestTrue(FString::Printf(TEXT("worlds %d and %d look different (fog colour %.3f, sun colour %.3f apart)"), A, B, FogC, SunC), bDiffer);
		}
	}
	TestEqual(TEXT("story mode (world 0) keeps its biome's fog"), NagaraWorlds::ApplyLook(NagaraBiome::Profile(ENagaraBiome::Deepwood), 0).FogDensity,
		NagaraBiome::Profile(ENagaraBiome::Deepwood).FogDensity);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraWorldsWorld1ClearLightTest, "Nagara.World.Layouts.World1ClearLight", NagaraWorldsTestFlags)
bool FNagaraWorldsWorld1ClearLightTest::RunTest(const FString& Parameters)
{
	// owner 2026-11-30: "improve the lighting ... it should look visually eye pleasing". World 1 (the warm gold meadow)
	// read as a flat beige haze: the Highland biome's sky haze x4.5, sky blue x0.35 and a fog that barely thins with height
	// covered the sky. The new look keeps the warm low sun but clears the sky and lays the fog in the valley.
	const FNagaraBiomeProfile Biome = NagaraBiome::Profile(NagaraBiome::ForLevel(NagaraWorlds::Get(1).TerrainLevel));
	const FNagaraBiomeProfile New = NagaraWorlds::ApplyLook(Biome, 1);
	TestTrue(FString::Printf(TEXT("sky haze at most x2 (is x%.2f)"), New.SkyHaze), New.SkyHaze <= 2.f);
	TestTrue(FString::Printf(TEXT("sky blue at least x0.7 (is x%.2f)"), New.SkyBlue), New.SkyBlue >= 0.7f);
	TestTrue(FString::Printf(TEXT("fog lies low: height falloff at least 0.2 (is %.2f)"), New.FogFalloff), New.FogFalloff >= 0.2f);
	TestTrue(FString::Printf(TEXT("fog thinner than 0.03 (is %.3f)"), New.FogDensity), New.FogDensity < 0.03f);
	TestTrue(TEXT("the sun stays low and warm (golden hour)"), New.SunElevation <= 22.f && New.SunColor.R > New.SunColor.B + 0.2f);
	// round 9b (2026-12-10 lead): the glow toward the sun is deliberately COOL (teal mist look), so the assertion is that it exists and is cool, not warm
	TestTrue(TEXT("a cool glow in the fog toward the sun (round 9b look)"), New.SunGlow.B > New.SunGlow.R && New.SunGlow.B > 0.f);
	// -NagaraOldLight brings the old look back to compare
	const FNagaraBiomeProfile Old = NagaraWorlds::ApplyLook(Biome, 1, true);
	TestEqual(TEXT("old light keeps the biome's sky haze"), Old.SkyHaze, Biome.SkyHaze);
	TestEqual(TEXT("old light keeps the old fog density"), Old.FogDensity, 0.030f);
	TestEqual(TEXT("old light has no sun glow of its own"), Old.SunGlow, FLinearColor::Black);
	// world 5 shares the Highland biome and keeps its own sky: the pass touches world 1 only
	const FNagaraBiomeProfile W5 = NagaraWorlds::ApplyLook(NagaraBiome::Profile(NagaraBiome::ForLevel(NagaraWorlds::Get(5).TerrainLevel)), 5, false);
	TestEqual(TEXT("world 5 keeps its biome's sky haze"), W5.SkyHaze, NagaraBiome::Profile(NagaraBiome::ForLevel(NagaraWorlds::Get(5).TerrainLevel)).SkyHaze);
	TestEqual(TEXT("world 5 keeps neutral contrast"), W5.Contrast, 1.f);
	return true;
}
