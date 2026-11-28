// NAGARA - world 1's land rebuilt from a hand-made plan.
// Plan: Docs/Plans/2026-11-28-highland-land-step1-plan.md (Task 0: pin worlds 2-5 and story mode).

#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "NagaraTerrain.h"
#include "NagaraWorlds.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraLandPlanTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** The land of layout World as the game builds it (trail network seed 7, as the trails tests do) */
	FNagaraTerrain BuildLand(int32 World)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(World);
		FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(World);
		Spec.Trails.Seed = 7;
		return NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	}

	/** CRC32 over every height (whole cm), every site's Local (cm), then each trail's point count and last point (cm) */
	uint32 LandChecksum(const FNagaraTerrain& T)
	{
		TArray<int32> Values;
		for (const float H : T.Height)
		{
			Values.Add(FMath::RoundToInt(H));
		}
		for (const FNagaraSite& S : T.Sites)
		{
			Values.Add(FMath::RoundToInt(S.Local.X));
			Values.Add(FMath::RoundToInt(S.Local.Y));
		}
		for (const FNagaraTrail& Tr : T.Trails)
		{
			Values.Add(Tr.Points.Num());
			if (Tr.Points.Num() > 0)
			{
				Values.Add(FMath::RoundToInt(Tr.Points.Last().X));
				Values.Add(FMath::RoundToInt(Tr.Points.Last().Y));
			}
		}
		return FCrc::MemCrc32(Values.GetData(), Values.Num() * sizeof(int32));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanOthersUnchangedTest, "Nagara.World.Plan.OthersUnchanged", NagaraLandPlanTestFlags)
bool FNagaraPlanOthersUnchangedTest::RunTest(const FString& Parameters)
{
	struct FPinned { const TCHAR* Name; uint32 Expected; };
	// Recorded before world 1's land was rebuilt; worlds 2-5 and story mode must not move.
	const FPinned Pinned[5] = {
		{ TEXT("World 2"), 2645726371u },
		{ TEXT("World 3"), 888122515u },
		{ TEXT("World 4"), 3882885953u },
		{ TEXT("World 5"), 1031272887u },
		{ TEXT("Story"), 2512598714u },
	};

	uint32 Actual[5];
	for (int32 World = 2; World <= 5; ++World)
	{
		Actual[World - 2] = LandChecksum(BuildLand(World));
	}
	Actual[4] = LandChecksum(NagaraTerrain::Generate(1, 1));

	for (int32 i = 0; i < 5; ++i)
	{
		AddInfo(FString::Printf(TEXT("LandChecksum %s = %u"), Pinned[i].Name, Actual[i]));
		if (Pinned[i].Expected == 0)
		{
			AddError(FString::Printf(TEXT("record the checksums: %s is %u"), Pinned[i].Name, Actual[i]));
		}
		else
		{
			TestEqual(FString::Printf(TEXT("%s land is unchanged"), Pinned[i].Name), Actual[i], Pinned[i].Expected);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanWorld1DataTest, "Nagara.World.Plan.World1Data", NagaraLandPlanTestFlags)
bool FNagaraPlanWorld1DataTest::RunTest(const FString& Parameters)
{
	const FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	const FNagaraLandPlan& Plan = NagaraWorlds::LandPlan(1);

	TestTrue(TEXT("world 1 has a plan"), Plan.IsSet());
	TestEqual(TEXT("world 1's plan is sound"), NagaraTerrain::ValidatePlan(Plan, Spec), FString());
	TestTrue(TEXT("outline has 12-20 points"), Plan.Outline.Num() >= 12 && Plan.Outline.Num() <= 20);

	for (const ENagaraLandmarkId Id : { ENagaraLandmarkId::Waterfall, ENagaraLandmarkId::Watchtower, ENagaraLandmarkId::StoneCircle })
	{
		int32 Found = 0;
		for (const FNagaraPlannedLandmark& L : Plan.Landmarks)
		{
			Found += L.Id == Id ? 1 : 0;
		}
		TestEqual(FString::Printf(TEXT("exactly one landmark with id %d"), int32(Id)), Found, 1);
	}

	// landmarks at least 400 m apart
	const FVector2D Scale(Spec.SizeX, Spec.SizeY);
	for (int32 a = 0; a < Plan.Landmarks.Num(); ++a)
	{
		for (int32 b = a + 1; b < Plan.Landmarks.Num(); ++b)
		{
			const float D = FVector2D::Distance(Plan.Landmarks[a].Spot * Scale, Plan.Landmarks[b].Spot * Scale);
			TestTrue(FString::Printf(TEXT("landmarks %d and %d are at least 400 m apart (%.0f cm)"), a, b, D), D >= 40000.f);
		}
	}

	// no two Ridge/Knoll/Hilltop landforms look alike (within 10% in both height and radius)
	const auto Close = [](float A, float B) { return FMath::Abs(A - B) <= 0.1f * FMath::Max(A, B); };
	for (int32 a = 0; a < Plan.Landforms.Num(); ++a)
	{
		for (int32 b = a + 1; b < Plan.Landforms.Num(); ++b)
		{
			const FNagaraPlannedLandform& A = Plan.Landforms[a];
			const FNagaraPlannedLandform& B = Plan.Landforms[b];
			if (A.Kind == ENagaraLandformKind::Hollow || B.Kind == ENagaraLandformKind::Hollow)
			{
				continue;
			}
			TestFalse(FString::Printf(TEXT("landforms %d and %d differ in height or radius by over 10%%"), a, b),
				Close(A.Height, B.Height) && Close(A.Radius, B.Radius));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanOnlyWorld1Test, "Nagara.World.Plan.OnlyWorld1", NagaraLandPlanTestFlags)
bool FNagaraPlanOnlyWorld1Test::RunTest(const FString& Parameters)
{
	for (const int32 i : { 2, 3, 4, 5, 0, -1 })
	{
		TestFalse(FString::Printf(TEXT("world %d has no plan"), i), NagaraWorlds::LandPlan(i).IsSet());
	}
	TestFalse(TEXT("story mode spec has no plan"), NagaraWorlds::WorldSpec(0).Plan.IsSet());
	TestFalse(TEXT("raw-seed spec has no plan"), NagaraWorlds::WorldSpec(-1).Plan.IsSet());
	TestEqual(TEXT("world 1 spurs are off"), NagaraWorlds::WorldSpec(1).SpurSpacing, 0.f);
	TestEqual(TEXT("world 2 keeps the spurs"), NagaraWorlds::WorldSpec(2).SpurSpacing, NagaraWorlds::SpurSpacing);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanValidateRulesTest, "Nagara.World.Plan.ValidateRules", NagaraLandPlanTestFlags)
bool FNagaraPlanValidateRulesTest::RunTest(const FString& Parameters)
{
	const FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	const FNagaraLandPlan Good = NagaraWorlds::LandPlan(1);
	TestEqual(TEXT("the good plan passes"), NagaraTerrain::ValidatePlan(Good, Spec), FString());

	{
		FNagaraLandPlan P = Good;
		P.Outline.SetNum(11);
		TestNotEqual(TEXT("11 outline points are refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		Swap(P.Outline[3], P.Outline[4]); // swapping neighbours makes the polygon cross itself
		Swap(P.Outline[9], P.Outline[10]);
		TestNotEqual(TEXT("a self-crossing outline is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		P.Outline[0] = FVector2D(0.09, -0.07); // pulls the west edge onto the start point
		TestNotEqual(TEXT("an outline that crowds the start is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		P.Landmarks[0].Spot = FVector2D(1.5, 0.0);
		TestNotEqual(TEXT("a landmark outside the outline is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		P.Landmarks[0].Approach = FVector2D(-0.5, 0.0);
		TestNotEqual(TEXT("an approach outside the outline is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		P.River.SetNum(3);
		TestNotEqual(TEXT("a 3-point river is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		P.River[0] += FVector2D(0.05, 0.0);
		TestNotEqual(TEXT("a river that starts away from the pool is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	{
		FNagaraLandPlan P = Good;
		P.Waterfall.Drop = 700.f;
		TestNotEqual(TEXT("a 700 cm drop is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
		P.Waterfall.Drop = 1600.f;
		TestNotEqual(TEXT("a 1600 cm drop is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
