// NAGARA - where world 1's side missions stand: the five kinds on the trail ends and the hidden caches off the trails.
// Design: Docs/Design/2026-11-28-highland-missions-loot-cave-design.md (section 2);
// plan: Docs/Plans/2026-11-28-highland-step1-trails-mission-sites.md (task 2).

#include "Misc/AutomationTest.h"
#include "NagaraMissionSites.h"
#include "NagaraTerrain.h"
#include "NagaraWorlds.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraMissionTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** The land of layout 1 as the game builds it, with the trail network of TrailSeed */
	FNagaraTerrain MissionBuildWorld1(int32 TrailSeed)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
		FNagaraTerrainSpec Spec = NagaraWorlds::TerrainSpec();
		Spec.Trails.Seed = TrailSeed;
		return NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	}

	/** Distance from P to the nearest trail centre line, over every segment (the trail map stops at 40 m) */
	float MissionDistToTrails(const FNagaraTerrain& T, const FVector2D& P)
	{
		float Best = BIG_NUMBER;
		for (const FNagaraTrail& Tr : T.Trails)
		{
			for (int32 i = 0; i + 1 < Tr.Points.Num(); ++i)
			{
				Best = FMath::Min(Best, FMath::Sqrt(FMath::PointDistToSegmentSquared(FVector(P, 0.f), FVector(Tr.Points[i], 0.f), FVector(Tr.Points[i + 1], 0.f))));
			}
		}
		return Best;
	}

	bool MissionSameSites(const TArray<FNagaraMissionSite>& A, const TArray<FNagaraMissionSite>& B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 i = 0; i < A.Num(); ++i)
		{
			if (A[i].Kind != B[i].Kind || A[i].Local != B[i].Local || A[i].TrailIndex != B[i].TrailIndex || A[i].ClueLocal != B[i].ClueLocal)
			{
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMissionsAssignTest, "Nagara.World.Missions.Assign", NagaraMissionTestFlags)
bool FNagaraMissionsAssignTest::RunTest(const FString& Parameters)
{
	// a new trail network each visit: every one of 50 must give all five kinds, two caches each a real walk off the trail
	for (int32 TrailSeed = 1; TrailSeed <= 50; ++TrailSeed)
	{
		const FNagaraTerrain T = MissionBuildWorld1(TrailSeed);
		const TArray<FNagaraMissionSite> Sites = NagaraMissions::AssignSites(T, TrailSeed);
		const FString Problem = NagaraMissions::Validate(T, Sites);
		const FString Where = FString::Printf(TEXT("layout 1, trail seed %d"), TrailSeed);
		TestTrue(FString::Printf(TEXT("%s: missions valid (%s) [%s]"), *Where, Problem.IsEmpty() ? TEXT("valid") : *Problem, *NagaraMissions::Describe(Sites)), Problem.IsEmpty());
		TestEqual(FString::Printf(TEXT("%s: six sites (four missions and two caches)"), *Where), Sites.Num(), 6);
		TArray<FVector2D> Caches;
		for (const FNagaraMissionSite& S : Sites)
		{
			if (S.Kind == ENagaraMissionKind::CacheHunt)
			{
				const float D = MissionDistToTrails(T, S.Local);
				TestTrue(FString::Printf(TEXT("%s: a cache 40-120 m from the nearest trail (%.0f m)"), *Where, D / 100.f), D >= 4000.f && D <= 12000.f);
				TestTrue(FString::Printf(TEXT("%s: a cache's clue stands on a trail"), *Where), MissionDistToTrails(T, S.ClueLocal) < 50.f);
				Caches.Add(S.Local);
			}
		}
		const TArray<bool> Reached = NagaraTerrain::ReachableFromStart(T, Caches);
		for (int32 i = 0; i < Reached.Num(); ++i)
		{
			TestTrue(FString::Printf(TEXT("%s: cache %d can be walked to from the start"), *Where, i), Reached[i]);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMissionsDeterminismTest, "Nagara.World.Missions.Determinism", NagaraMissionTestFlags)
bool FNagaraMissionsDeterminismTest::RunTest(const FString& Parameters)
{
	const FNagaraTerrain T1 = MissionBuildWorld1(1);
	const FNagaraTerrain T2 = MissionBuildWorld1(2);
	TestTrue(TEXT("the same trails and seed give the same sites"), MissionSameSites(NagaraMissions::AssignSites(T1, 1), NagaraMissions::AssignSites(T1, 1)));
	TestFalse(TEXT("another visit (trail seed) gives other sites"), MissionSameSites(NagaraMissions::AssignSites(T1, 1), NagaraMissions::AssignSites(T2, 2)));
	TestEqual(TEXT("a world without trails has no mission sites"), NagaraMissions::AssignSites(MissionBuildWorld1(0), 0).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMissionsFallbackTest, "Nagara.World.Missions.Fallback", NagaraMissionTestFlags)
bool FNagaraMissionsFallbackTest::RunTest(const FString& Parameters)
{
	// C71: one network once placed 1 of its 2 side-quest ends; the missions must still all find a place
	FNagaraTerrain T = MissionBuildWorld1(1);
	int32 Dropped = INDEX_NONE;
	for (int32 i = 0; i < T.Trails.Num() && Dropped == INDEX_NONE; ++i)
	{
		if (T.Trails[i].End == ENagaraTrailEnd::SideQuest)
		{
			T.Trails[i].End = ENagaraTrailEnd::None;
			Dropped = i;
		}
	}
	TestTrue(TEXT("trail seed 1 has a side-quest end to drop"), Dropped != INDEX_NONE);
	const TArray<FNagaraMissionSite> Sites = NagaraMissions::AssignSites(T, 1);
	const FString Problem = NagaraMissions::Validate(T, Sites);
	TestTrue(FString::Printf(TEXT("with one side-quest end missing the missions are still valid (%s) [%s]"), Problem.IsEmpty() ? TEXT("valid") : *Problem,
		*NagaraMissions::Describe(Sites)), Problem.IsEmpty());
	TestEqual(TEXT("the kind names read as in the log"), FString(NagaraMissions::KindName(ENagaraMissionKind::ShrineTrial)), FString(TEXT("ShrineTrial")));
	return true;
}

#endif
