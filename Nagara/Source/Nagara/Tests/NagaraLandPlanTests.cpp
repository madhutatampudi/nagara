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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanOutlineTest, "Nagara.World.Plan.Outline", NagaraLandPlanTestFlags)
bool FNagaraPlanOutlineTest::RunTest(const FString& Parameters)
{
	FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	Spec.Trails.Seed = 7;
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	const FNagaraLandPlan& Plan = NagaraWorlds::LandPlan(1);
	const FVector2D Scale(Spec.SizeX, Spec.SizeY);

	TestEqual(TEXT("a planned world has no ridge spurs"), T.SpurMask.Num(), 0);

	// inside at the polygon's centroid and well inside at every landmark Spot and Approach (at least 40 m)
	FVector2D Centroid = FVector2D::ZeroVector;
	for (const FVector2D& F : Plan.Outline)
	{
		Centroid += F * Scale;
	}
	Centroid /= Plan.Outline.Num();
	TestTrue(TEXT("the polygon's centroid is inside the land"), NagaraTerrain::SampleEdgeDistance(T, Centroid) > 0.f);
	float MinLandmark = BIG_NUMBER;
	for (const FNagaraPlannedLandmark& L : Plan.Landmarks)
	{
		for (const FVector2D& F : { L.Spot, L.Approach })
		{
			const float D = NagaraTerrain::SampleEdgeDistance(T, F * Scale);
			MinLandmark = FMath::Min(MinLandmark, D);
			TestTrue(FString::Printf(TEXT("landmark %d point (%.2f, %.2f) is at least 4000 cm inside (%.0f)"), int32(L.Id), F.X, F.Y, D), D >= 4000.f);
		}
	}
	TestTrue(TEXT("outside the drawn land at the long sides"),
		NagaraTerrain::SampleEdgeDistance(T, FVector2D(0.5, 0.45) * Scale) < 0.f && NagaraTerrain::SampleEdgeDistance(T, FVector2D(0.5, -0.45) * Scale) < 0.f);

	// the land follows the drawn polygon: beyond the bays' reach (2500 + 200 cm of wobble, so 3500 cm) of its edge, a
	// point inside the polygon is land and a point outside is not (either winding)
	{
		TArray<FVector2D> Poly;
		for (const FVector2D& F : Plan.Outline)
		{
			Poly.Add(F * Scale);
		}
		int32 Checked = 0, Wrong = 0;
		for (float X = 0.f; X <= T.SizeX; X += 1000.f)
		{
			for (float Y = -0.5f * T.SizeY; Y <= 0.5f * T.SizeY; Y += 1000.f)
			{
				const FVector2D P(X, Y);
				bool bIn = false;
				float Edge = BIG_NUMBER;
				for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
				{
					if ((Poly[i].Y > P.Y) != (Poly[j].Y > P.Y) && P.X < (Poly[j].X - Poly[i].X) * (P.Y - Poly[i].Y) / (Poly[j].Y - Poly[i].Y) + Poly[i].X)
					{
						bIn = !bIn;
					}
					Edge = FMath::Min(Edge, float(FVector2D::Distance(P, FMath::ClosestPointOnSegment2D(P, Poly[j], Poly[i]))));
				}
				if (Edge > 3500.f)
				{
					++Checked;
					Wrong += (NagaraTerrain::SampleEdgeDistance(T, P) > 0.f) != bIn ? 1 : 0;
				}
			}
		}
		TestTrue(TEXT("the grid check ran"), Checked > 1000);
		TestEqual(TEXT("points clear of the polygon's edge are on the polygon's side"), Wrong, 0);
	}

	// playable width of every column between X 0.05 and 0.95
	float Narrowest = BIG_NUMBER;
	const int32 X0 = FMath::CeilToInt(0.05f * T.SizeX / Spec.CellSize), X1 = FMath::FloorToInt(0.95f * T.SizeX / Spec.CellSize);
	for (int32 X = X0; X <= X1 && X < T.NumX; ++X)
	{
		int32 Count = 0;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			Count += T.EdgeDistance[T.Index(X, Y)] > 0.f ? 1 : 0;
		}
		Narrowest = FMath::Min(Narrowest, Count * Spec.CellSize);
	}
	TestTrue(FString::Printf(TEXT("every column is at least %.0f cm wide (narrowest %.0f)"), Spec.MinPlayableWidth, Narrowest), Narrowest >= Spec.MinPlayableWidth);

	// the wobble moved the edge off the drawn polygon: along 70% of each edge it lies over 300 cm from the straight line
	float LeastShare = 1.f;
	for (int32 i = 0; i < Plan.Outline.Num(); ++i)
	{
		const FVector2D A = Plan.Outline[i] * Scale, B = Plan.Outline[(i + 1) % Plan.Outline.Num()] * Scale;
		int32 Moved = 0;
		const int32 Steps = 100;
		for (int32 s = 0; s < Steps; ++s)
		{
			const FVector2D P = FMath::Lerp(A, B, (s + 0.5f) / Steps);
			Moved += FMath::Abs(NagaraTerrain::SampleEdgeDistance(T, P)) > 300.f ? 1 : 0;
		}
		LeastShare = FMath::Min(LeastShare, float(Moved) / Steps);
		TestTrue(FString::Printf(TEXT("edge %d is wobbled along 70%% of its length (%d%%)"), i, Moved), Moved >= 70);
	}
	AddInfo(FString::Printf(TEXT("PlanOutline min landmark edge distance %.0f cm, narrowest column %.0f cm, least wobbled share %.0f%%"), MinLandmark, Narrowest, LeastShare * 100.f));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
