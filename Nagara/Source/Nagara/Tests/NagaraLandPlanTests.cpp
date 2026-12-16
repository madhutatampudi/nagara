// NAGARA - world 1's land rebuilt from a hand-made plan.
// Plan: Docs/Plans/2026-11-28-highland-land-step1-plan.md (Task 0: pin worlds 2-5 and story mode).

#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "NagaraCityLayout.h"
#include "NagaraMissionSites.h"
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

	/** Land the hero can reach from the start at his climbing limit (ClimbSlopeDeg), on a 400 cm grid: dry or wading depth */
	struct FClimbReach
	{
		float Cell = 400.f;
		int32 NX = 0, NY = 0;
		float HalfY = 0.f;
		TArray<uint8> Seen;
		/** Whether the cell at P or one beside it is reached */
		bool Near(const FVector2D& P) const
		{
			const int32 CX = FMath::RoundToInt(P.X / Cell), CY = FMath::RoundToInt((P.Y + HalfY) / Cell);
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					if (CX + DX >= 0 && CY + DY >= 0 && CX + DX < NX && CY + DY < NY && Seen[(CY + DY) * NX + CX + DX])
					{
						return true;
					}
				}
			}
			return false;
		}
	};

	FClimbReach BuildClimbReach(const FNagaraTerrain& T)
	{
		FClimbReach R;
		R.NX = FMath::FloorToInt(T.SizeX / R.Cell) + 1;
		R.NY = FMath::FloorToInt(T.SizeY / R.Cell) + 1;
		R.HalfY = T.SizeY * 0.5f;
		R.Seen.SetNumZeroed(R.NX * R.NY);
		const auto Walk = [&](int32 X, int32 Y)
		{
			const FVector2D P(X * R.Cell, -R.HalfY + Y * R.Cell);
			return NagaraTerrain::SampleWaterDepth(T, P) <= T.Spec.WadeDepth && NagaraTerrain::SlopeDegAt(T, P) < T.Spec.ClimbSlopeDeg;
		};
		const FVector2D From = T.Sites[T.StartSite].Local;
		TArray<FIntPoint> Queue = { FIntPoint(FMath::RoundToInt(From.X / R.Cell), FMath::RoundToInt((From.Y + R.HalfY) / R.Cell)) };
		R.Seen[Queue[0].Y * R.NX + Queue[0].X] = 1;
		for (int32 q = 0; q < Queue.Num(); ++q)
		{
			for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const FIntPoint N = Queue[q] + D;
				if (N.X >= 0 && N.Y >= 0 && N.X < R.NX && N.Y < R.NY && !R.Seen[N.Y * R.NX + N.X] && Walk(N.X, N.Y))
				{
					R.Seen[N.Y * R.NX + N.X] = 1;
					Queue.Add(N);
				}
			}
		}
		return R;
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
	// the hill city is world 1's alone: worlds 2-5 and story mode carry none, and their land is pinned above
	for (int32 World = 2; World <= 5; ++World)
	{
		TestFalse(FString::Printf(TEXT("world %d has no city"), World), NagaraWorlds::WorldSpec(World).Plan.City.bSet);
	}
	TestFalse(TEXT("story mode has no city"), FNagaraTerrainSpec().Plan.City.bSet);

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

	for (const ENagaraLandmarkId Id : { ENagaraLandmarkId::Waterfall, ENagaraLandmarkId::Watchtower, ENagaraLandmarkId::StoneCircle, ENagaraLandmarkId::HillCity, ENagaraLandmarkId::RaidersKeep })
	{
		int32 Found = 0;
		for (const FNagaraPlannedLandmark& L : Plan.Landmarks)
		{
			Found += L.Id == Id ? 1 : 0;
		}
		TestEqual(FString::Printf(TEXT("exactly one landmark with id %d"), int32(Id)), Found, 1);
	}

	// the first three landmarks at least 400 m apart; the hill city keeps 140 m from each (its approved spacing, hill city
	// design section 12, 2026-12-01: it stands between the tower and the waterfall)
	const FVector2D Scale(Spec.SizeX, Spec.SizeY);
	for (int32 a = 0; a < Plan.Landmarks.Num(); ++a)
	{
		for (int32 b = a + 1; b < Plan.Landmarks.Num(); ++b)
		{
			const float D = FVector2D::Distance(Plan.Landmarks[a].Spot * Scale, Plan.Landmarks[b].Spot * Scale);
			// the hill city and the Raiders' Keep keep the places design's 140 m; the first three landmarks 400 m
			const auto Near = [&](int32 i) { return Plan.Landmarks[i].Id == ENagaraLandmarkId::HillCity || Plan.Landmarks[i].Id == ENagaraLandmarkId::RaidersKeep; };
			const float Need = Near(a) || Near(b) ? 14000.f : 40000.f;   // cm
			TestTrue(FString::Printf(TEXT("landmarks %d and %d are at least %.0f m apart (%.0f cm)"), a, b, Need / 100.f, D), D >= Need);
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
		P.Waterfall.Drop = 3100.f;
		TestNotEqual(TEXT("a 3100 cm drop is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
		P.Waterfall.Drop = Good.Waterfall.Drop;
		P.Waterfall.Width = 2.f * P.Waterfall.PoolRadius + 1.f;
		TestNotEqual(TEXT("a waterfall wider than its plunge pool is refused"), NagaraTerrain::ValidatePlan(P, Spec), FString());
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

	// the edge is not parallel to the drawn line: along every drawn edge of at least 100 m, the real outline's offset from
	// the line (outward, in cm, read every 10 m) ranges over at least 800 cm. The ends of each edge (30 m, where the
	// neighbouring edge is near) and the stretches within 130 m of the start and goal (where the bays fade) are skipped.
	float SmallestRange = BIG_NUMBER;
	int32 EdgesChecked = 0;
	{
		TArray<FVector2D> Poly;
		for (const FVector2D& F : Plan.Outline)
		{
			Poly.Add(F * Scale);
		}
		const FVector2D StartAt = T.Regions[T.StartRegion].Seed, GoalAt = T.Regions[T.GoalRegion].Seed;
		const auto Inside = [&Poly](const FVector2D& P)
		{
			bool bIn = false;
			for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
			{
				if ((Poly[i].Y > P.Y) != (Poly[j].Y > P.Y) && P.X < (Poly[j].X - Poly[i].X) * (P.Y - Poly[i].Y) / (Poly[j].Y - Poly[i].Y) + Poly[i].X)
				{
					bIn = !bIn;
				}
			}
			return bIn;
		};
		for (int32 i = 0; i < Poly.Num(); ++i)
		{
			const FVector2D A = Poly[i], B = Poly[(i + 1) % Poly.Num()];
			const float Length = float(FVector2D::Distance(A, B));
			if (Length < 10000.f)
			{
				continue;
			}
			const FVector2D Dir = (B - A) / Length;
			FVector2D Out(-Dir.Y, Dir.X);
			if (Inside(A + Dir * 0.5f * Length + Out * 50.f))
			{
				Out = -Out; // whichever way the polygon winds
			}
			float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
			int32 Samples = 0;
			for (float Along = 3000.f; Along <= Length - 3000.f; Along += 1000.f)
			{
				const FVector2D P = A + Dir * Along;
				if (FVector2D::Distance(P, StartAt) < 13000.f || FVector2D::Distance(P, GoalAt) < 13000.f)
				{
					continue;
				}
				// walk outward from 30 m inside the line to the first place the land ends (linear between 50 cm steps)
				float Prev = NagaraTerrain::SampleEdgeDistance(T, P - Out * 3000.f);
				for (float Off = -2950.f; Off <= 8000.f; Off += 50.f)
				{
					const float Now = NagaraTerrain::SampleEdgeDistance(T, P + Out * Off);
					if (Prev > 0.f && Now <= 0.f)
					{
						const float Offset = Off - 50.f + 50.f * Prev / (Prev - Now);
						Lo = FMath::Min(Lo, Offset);
						Hi = FMath::Max(Hi, Offset);
						++Samples;
						break;
					}
					Prev = Now;
				}
			}
			if (Samples >= 5)
			{
				++EdgesChecked;
				SmallestRange = FMath::Min(SmallestRange, Hi - Lo);
				TestTrue(FString::Printf(TEXT("edge %d is not parallel to its drawn line: offset ranges %.0f cm over %d samples (wanted 800)"), i, Hi - Lo, Samples), Hi - Lo >= 800.f);
			}
		}
		TestTrue(TEXT("most long edges were measured"), EdgesChecked >= 8);
	}
	AddInfo(FString::Printf(TEXT("PlanOutline min landmark edge distance %.0f cm, narrowest column %.0f cm, smallest edge offset range %.0f cm over %d edges"), MinLandmark, Narrowest, SmallestRange, EdgesChecked));
	return true;
}

// ---- Task 3: ridges, knolls, hilltop, hollows; bumps by noise

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanLandformsTest, "Nagara.World.Plan.Landforms", NagaraLandPlanTestFlags)
bool FNagaraPlanLandformsTest::RunTest(const FString& Parameters)
{
	FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	Spec.Trails.Seed = 7;
	// the landforms are measured as designed: the natural relief (task 4) is added on top and has its own test (Plan.Relief)
	Spec.Plan.ReliefScale = 0.f;
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	const FNagaraLandPlan& Plan = NagaraWorlds::LandPlan(1);
	// the numbers go to the test report and to the log
	const auto Report = [this](const FString& Line)
	{
		AddInfo(Line);
		UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	};

	const FNagaraPlannedLandform* Tower = nullptr;
	const FNagaraPlannedLandform* Circle = nullptr;
	for (const FNagaraPlannedLandform& L : Plan.Landforms)
	{
		if (L.Kind == ENagaraLandformKind::Knoll && L.Line.Num() == 1 && FMath::IsNearlyEqual(L.Line[0].X, 0.44) && FMath::IsNearlyEqual(L.Line[0].Y, -0.20))
		{
			Tower = &L;
		}
		if (L.Kind == ENagaraLandformKind::Hilltop && FMath::IsNearlyEqual(L.Line[0].X, 0.27)) // the Keep's terrace is a Hilltop too
		{
			Circle = &L;
		}
	}
	if (!TestNotNull(TEXT("the plan has the tower knoll"), Tower) || !TestNotNull(TEXT("the plan has the circle hilltop"), Circle))
	{
		return false;
	}
	const FVector2D TowerAt = NagaraTerrain::PlanToLocal(T, Tower->Line[0]);
	const FVector2D CircleAt = NagaraTerrain::PlanToLocal(T, Circle->Line[0]);

	// tower knoll: its centre stands 2500-3500 cm above the mean ground on a 120 m ring (dry ring points inside the outline)
	{
		float Sum = 0.f;
		int32 Count = 0;
		for (int32 i = 0; i < 72; ++i)
		{
			const float A = 2.f * PI * i / 72.f;
			const FVector2D P = TowerAt + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 12000.f;
			if (NagaraTerrain::SampleEdgeDistance(T, P) > 0.f && NagaraTerrain::SampleWaterDepth(T, P) <= 0.f)
			{
				Sum += NagaraTerrain::SampleHeight(T, P);
				++Count;
			}
		}
		TestTrue(TEXT("most of the ring is dry land"), Count >= 36);
		const float Above = NagaraTerrain::SampleHeight(T, TowerAt) - Sum / FMath::Max(Count, 1);
		Report(FString::Printf(TEXT("PlanLandforms tower knoll stands %.0f cm above the ring mean (%d ring points)"), Above, Count));
		TestTrue(FString::Printf(TEXT("the tower knoll stands 2500-3500 cm above the ring (%.0f)"), Above), Above >= 2500.f && Above <= 3500.f);
	}

	// flat tops: within 0.8 of the flat radius the height range is at most 60 cm
	const auto FlatRange = [&T](const FVector2D& C, float Flat)
	{
		float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
		const float R = 0.8f * Flat;
		for (float X = -R; X <= R; X += 100.f)
		{
			for (float Y = -R; Y <= R; Y += 100.f)
			{
				if (X * X + Y * Y <= R * R)
				{
					const float H = NagaraTerrain::SampleHeight(T, C + FVector2D(X, Y));
					Lo = FMath::Min(Lo, H);
					Hi = FMath::Max(Hi, H);
				}
			}
		}
		return Hi - Lo;
	};
	const float TowerRange = FlatRange(TowerAt, Tower->FlatTopRadius);
	const float CircleRange = FlatRange(CircleAt, Circle->FlatTopRadius);
	Report(FString::Printf(TEXT("PlanLandforms flat-top height range: tower %.1f cm, circle %.1f cm"), TowerRange, CircleRange));
	TestTrue(FString::Printf(TEXT("the tower's top is level (range %.1f cm)"), TowerRange), TowerRange <= 60.f);
	TestTrue(FString::Printf(TEXT("the circle's top is level (range %.1f cm)"), CircleRange), CircleRange <= 60.f);

	// a walk from 80 m out on the approach side reaches the Watchtower and the StoneCircle spots
	for (const FNagaraPlannedLandmark& M : Plan.Landmarks)
	{
		if (M.Id != ENagaraLandmarkId::Watchtower && M.Id != ENagaraLandmarkId::StoneCircle)
		{
			continue;
		}
		const FVector2D Spot = NagaraTerrain::PlanToLocal(T, M.Spot);
		const FVector2D Approach = NagaraTerrain::PlanToLocal(T, M.Approach);
		const FVector2D From = Approach + (Approach - Spot).GetSafeNormal() * 8000.f;
		const TArray<FVector2D> Path = NagaraTerrain::FindWalkPath(T, From, Spot);
		TestTrue(FString::Printf(TEXT("landmark %d: a walk from 80 m out on the approach side reaches the spot (%d points)"), int32(M.Id), Path.Num()), Path.Num() > 1);
	}

	// the tower's wall: 15 m beyond its flat top toward its steep side the slope is at least 38 degrees
	{
		const FVector2D Face = Tower->SteepSide.GetSafeNormal();
		const FVector2D P = TowerAt + Face * (Tower->FlatTopRadius + 1500.f);
		const float D = 50.f;
		const float DX = (NagaraTerrain::SampleHeight(T, P + FVector2D(D, 0.f)) - NagaraTerrain::SampleHeight(T, P - FVector2D(D, 0.f))) / (2.f * D);
		const float DY = (NagaraTerrain::SampleHeight(T, P + FVector2D(0.f, D)) - NagaraTerrain::SampleHeight(T, P - FVector2D(0.f, D))) / (2.f * D);
		const float Deg = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(DX * DX + DY * DY)));
		Report(FString::Printf(TEXT("PlanLandforms tower wall slope 15 m past the flat top: %.1f degrees"), Deg));
		TestTrue(FString::Printf(TEXT("the tower's wall is at least 38 degrees (%.1f)"), Deg), Deg >= 38.f);
	}

	// no stamping: the bumps (size-0 hills) per hectare of playable land, over a 6 x 4 grid, vary a lot from cell to cell
	{
		constexpr int32 Cols = 6, Rows = 4;
		TArray<int32> Bumps;
		TArray<int32> Playable;
		Bumps.SetNumZeroed(Cols * Rows);
		Playable.SetNumZeroed(Cols * Rows);
		const auto CellOf = [&T](const FVector2D& P)
		{
			return FMath::Clamp(int32(P.X / T.SizeX * Cols), 0, Cols - 1) + Cols * FMath::Clamp(int32((P.Y / T.SizeY + 0.5f) * Rows), 0, Rows - 1);
		};
		for (const FNagaraHill& H : T.Hills)
		{
			Bumps[CellOf(H.Centre)] += H.Size == 0 ? 1 : 0;
		}
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				Playable[CellOf(T.SampleLocal(X, Y))] += T.EdgeDistance[T.Index(X, Y)] > 0.f ? 1 : 0;
			}
		}
		const float CellSamples = float(T.NumX) * T.NumY / (Cols * Rows);
		TArray<float> Density;
		for (int32 i = 0; i < Cols * Rows; ++i)
		{
			// cells that are mostly outside the outline say nothing about stamping
			if (Playable[i] >= 0.25f * CellSamples)
			{
				Density.Add(Bumps[i] / float(Playable[i]));
			}
		}
		float Mean = 0.f, Var = 0.f;
		for (const float D : Density)
		{
			Mean += D / Density.Num();
		}
		for (const float D : Density)
		{
			Var += FMath::Square(D - Mean) / Density.Num();
		}
		const float CV = Mean > 0.f ? FMath::Sqrt(Var) / Mean : 0.f;
		int32 Total = 0;
		for (const int32 B : Bumps)
		{
			Total += B;
		}
		int32 PlayableSamples = 0;
		for (const int32 P : Playable)
		{
			PlayableSamples += P;
		}
		const float Hectares = PlayableSamples * FMath::Square(T.Spec.CellSize) / 1.0e8f;
		Report(FString::Printf(TEXT("PlanLandforms bump density: %d bumps on %.0f ha (plan rate %.0f per 100 ha), %d of %d cells counted, coefficient of variation %.2f"), Total, Hectares, Plan.BumpsPer100Ha, Density.Num(), Cols * Rows, CV));
		const float WantedBumps = Plan.BumpsPer100Ha * Hectares / 100.f;
		Report(FString::Printf(TEXT("PlanLandforms bumps placed %d of %.1f wanted (at least half needed)"), Total, WantedBumps));
		TestTrue(FString::Printf(TEXT("bumps are clustered by noise, not stamped (CV %.2f, wanted 0.6)"), CV), CV >= 0.6f);
		TestTrue(FString::Printf(TEXT("at least half the wanted bumps were placed (%d of %.1f)"), Total, WantedBumps), Total >= 0.5f * WantedBumps);
	}

	// ---- the hills' own shapes (HillHeightAt of T.Hills, not the eroded land)
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed, GoalAt = T.Regions[T.GoalRegion].Seed;
	// (a hill's steeper side is the whole half on the face's side of its crest, so the "opposite side" is the other half)
	// steepest slope (degrees) of one hill's own height on a 2 m grid, over the points the filter accepts
	const auto SteepestSlope = [](const FNagaraHill& H, const TFunctionRef<bool(const FVector2D&)>& Accept)
	{
		float Best = 0.f;
		for (float X = -H.Radius; X <= H.Radius; X += 200.f)
		{
			for (float Y = -H.Radius; Y <= H.Radius; Y += 200.f)
			{
				const FVector2D Off(X, Y);
				if (!Accept(Off))
				{
					continue;
				}
				const FVector2D P = H.Centre + Off;
				const float DX = (NagaraTerrain::HillHeightAt(H, P + FVector2D(50.f, 0.f)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(50.f, 0.f))) / 100.f;
				const float DY = (NagaraTerrain::HillHeightAt(H, P + FVector2D(0.f, 50.f)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(0.f, 50.f))) / 100.f;
				Best = FMath::Max(Best, FMath::Sqrt(DX * DX + DY * DY));
			}
		}
		return FMath::RadiansToDegrees(FMath::Atan(Best));
	};
	const auto FindHillAt = [&T](const FVector2D& C, uint8 Size) -> const FNagaraHill*
	{
		for (const FNagaraHill& H : T.Hills)
		{
			if (H.Size == Size && FVector2D::Distance(H.Centre, C) < 50.f)
			{
				return &H;
			}
		}
		return nullptr;
	};
	int32 Knolls = 0, Ridges = 0;
	for (const FNagaraPlannedLandform& L : Plan.Landforms)
	{
		if (L.Line.Num() == 0)
		{
			continue;
		}
		const FVector2D C = NagaraTerrain::PlanToLocal(T, L.Line[0]);
		if (L.Kind == ENagaraLandformKind::Knoll)
		{
			const FNagaraHill* H = FindHillAt(C, 2);
			if (!TestNotNull(TEXT("a knoll is a size-2 hill"), H))
			{
				continue;
			}
			++Knolls;
			const FVector2D Face = L.SteepSide.GetSafeNormal();
			const float Far = SteepestSlope(*H, [&Face](const FVector2D& Off) { return Off.IsNearlyZero() || FVector2D::DotProduct(Off.GetSafeNormal(), Face) < 0.f; });
			const float Wall = SteepestSlope(*H, [&Face](const FVector2D& Off) { return FVector2D::DotProduct(Off, Face) > 0.f; });
			Report(FString::Printf(TEXT("PlanLandforms knoll at (%.2f, %.2f): wall %.1f deg, side opposite the face %.1f deg, flat top %.0f cm"), L.Line[0].X, L.Line[0].Y, Wall, Far, H->FlatTopRadius));
			TestTrue(FString::Printf(TEXT("knoll (%.2f, %.2f): its sides away from the face are under 28 degrees (%.1f)"), L.Line[0].X, L.Line[0].Y, Far), Far < 28.f);
			TestTrue(FString::Printf(TEXT("knoll (%.2f, %.2f): its wall is 40-48 degrees (%.1f)"), L.Line[0].X, L.Line[0].Y, Wall), Wall >= 40.f && Wall <= 48.f);
			TestEqual(TEXT("a knoll has its flat top"), H->FlatTopRadius, L.FlatTopRadius);
		}
		else if (L.Kind == ENagaraLandformKind::Hilltop)
		{
			const FNagaraHill* H = FindHillAt(C, 2);
			if (!TestNotNull(TEXT("the hilltop is a size-2 hill"), H))
			{
				continue;
			}
			const float All = SteepestSlope(*H, [](const FVector2D&) { return true; });
			Report(FString::Printf(TEXT("PlanLandforms hilltop: steepest side %.1f deg, flat top %.0f cm"), All, H->FlatTopRadius));
			TestTrue(FString::Printf(TEXT("the hilltop is under 21 degrees on every side (%.1f)"), All), All < 21.f);
			TestEqual(TEXT("the hilltop has its flat top"), H->FlatTopRadius, L.FlatTopRadius);
		}
		else if (L.Kind == ENagaraLandformKind::Ridge)
		{
			++Ridges;
			if (L.bSpine)
			{
				// a natural spine (task 1 of the lively-land plan): no round hills; the crest stands well over the land
				// either side, its crest dips at least once to a saddle (a crossing), and nothing on it is steeper than 50 degrees
				float Dist = 0.f;
				TArray<float> Top; // highest ground within 0.4 of the half-width of the line, each 200 cm along it
				TArray<float> Foot; // mean ground 1.5 half-widths either side
				float Steepest = 0.f;
				FVector2D SaddleP(0.f, 0.f), SaddleSide(0.f, 1.f);
				float SaddleTop = BIG_NUMBER;
				for (int32 i = 0; i + 1 < L.Line.Num(); ++i)
				{
					const FVector2D A = NagaraTerrain::PlanToLocal(T, L.Line[i]), B = NagaraTerrain::PlanToLocal(T, L.Line[i + 1]);
					const FVector2D Dir = (B - A).GetSafeNormal(), Side(-Dir.Y, Dir.X);
					for (float D = 0.f; D < FVector2D::Distance(A, B); D += 200.f)
					{
						const FVector2D P = A + Dir * D;
						float Best = -BIG_NUMBER;
						for (float V = -0.4f * L.Radius; V <= 0.4f * L.Radius; V += 200.f)
						{
							Best = FMath::Max(Best, NagaraTerrain::SampleHeight(T, P + Side * V));
						}
						Top.Add(Best);
						if (Best < SaddleTop) { SaddleTop = Best; SaddleP = P; SaddleSide = Side; }
						Foot.Add(0.5f * (NagaraTerrain::SampleHeight(T, P + Side * 1.5f * L.Radius) + NagaraTerrain::SampleHeight(T, P - Side * 1.5f * L.Radius)));
						Steepest = FMath::Max(Steepest, NagaraTerrain::SlopeDegAt(T, P));
					}
					Dist += float(FVector2D::Distance(A, B));
				}
				float TopMax = -BIG_NUMBER, TopMin = BIG_NUMBER, FootMean = 0.f;
				for (int32 i = 0; i < Top.Num(); ++i) { TopMax = FMath::Max(TopMax, Top[i]); TopMin = FMath::Min(TopMin, Top[i]); FootMean += Foot[i] / Top.Num(); }
				// the slope a trail meets going over the lowest saddle: steepest 200 cm step on the cross profile
				float SaddleSlope = 0.f;
				for (float V = -1.5f * L.Radius; V < 1.5f * L.Radius; V += 200.f)
				{
					const float Rise = NagaraTerrain::SampleHeight(T, SaddleP + SaddleSide * (V + 200.f)) - NagaraTerrain::SampleHeight(T, SaddleP + SaddleSide * V);
					SaddleSlope = FMath::Max(SaddleSlope, FMath::RadiansToDegrees(FMath::Atan(FMath::Abs(Rise) / 200.f)));
				}
				Report(FString::Printf(TEXT("PlanLandforms spine %d: %.0f m long, crest %.1f m over its foot, lowest saddle %.1f m, steepest on the line %.1f deg, slope across the lowest saddle %.1f deg"), Ridges, Dist / 100.f, (TopMax - FootMean) / 100.f, (TopMin - FootMean) / 100.f, Steepest, SaddleSlope));
				TestTrue(FString::Printf(TEXT("spine %d: slope across its lowest saddle is at most 25 degrees (%.1f)"), Ridges, SaddleSlope), SaddleSlope <= 25.f);
				TestTrue(FString::Printf(TEXT("spine %d: the crest stands at least 15 m over the land either side (%.1f m)"), Ridges, (TopMax - FootMean) / 100.f), TopMax - FootMean >= 1500.f);
				TestTrue(FString::Printf(TEXT("spine %d: it dips to a saddle at most 70%% of the crest height (%.1f of %.1f m)"), Ridges, (TopMin - FootMean) / 100.f, (TopMax - FootMean) / 100.f), TopMin - FootMean <= 0.7f * (TopMax - FootMean));
				TestTrue(FString::Printf(TEXT("spine %d: no ground steeper than 50 degrees on its line (%.1f)"), Ridges, Steepest), Steepest <= 50.f);
				continue;
			}
			TArray<FVector2D> Line;
			TArray<float> Cum;
			float Length = 0.f;
			for (int32 i = 0; i < L.Line.Num(); ++i)
			{
				Line.Add(NagaraTerrain::PlanToLocal(T, L.Line[i]));
				Cum.Add(Length);
				Length += i + 1 < L.Line.Num() ? float(FVector2D::Distance(NagaraTerrain::PlanToLocal(T, L.Line[i]), NagaraTerrain::PlanToLocal(T, L.Line[i + 1]))) : 0.f;
			}
			// the ridge's hills: size-1 hills standing on its line (in the order they were made), with their place along it
			TArray<const FNagaraHill*> Hs;
			TArray<float> Along;
			for (const FNagaraHill& H : T.Hills)
			{
				if (H.Size != 1)
				{
					continue;
				}
				for (int32 i = 0; i + 1 < Line.Num(); ++i)
				{
					const FVector2D Q = FMath::ClosestPointOnSegment2D(H.Centre, Line[i], Line[i + 1]);
					if (FVector2D::Distance(Q, H.Centre) < 50.f)
					{
						Hs.Add(&H);
						Along.Add(Cum[i] + float(FVector2D::Distance(Line[i], Q)));
						break;
					}
				}
			}
			if (!TestTrue(FString::Printf(TEXT("ridge %d has 3-6 hills (%d)"), Ridges, Hs.Num()), Hs.Num() >= 3 && Hs.Num() <= 6))
			{
				continue;
			}
			// reach: one hill's own reach at the ridge's drawn height (the tallest hill's, scaled to it; reach grows with height)
			const FNagaraHill* Tall = Hs[0];
			const FNagaraHill* Short = Hs[0];
			for (const FNagaraHill* H : Hs)
			{
				Tall = H->Height > Tall->Height ? H : Tall;
				Short = H->Height < Short->Height ? H : Short;
			}
			const float Reach = Tall->Radius * L.Height / Tall->Height;
			float MinRatio = BIG_NUMBER, MaxRatio = -BIG_NUMBER;
			for (int32 n = 0; n + 1 < Hs.Num(); ++n)
			{
				const float Ratio = (Along[n + 1] - Along[n]) / Reach;
				MinRatio = FMath::Min(MinRatio, Ratio);
				MaxRatio = FMath::Max(MaxRatio, Ratio);
			}
			const float Tallness = Tall->Height / Short->Height;
			Report(FString::Printf(TEXT("PlanLandforms ridge %d: %d hills, spacing %.2f-%.2f of reach %.0f cm, tallest/shortest %.2f"), Ridges, Hs.Num(), MinRatio, MaxRatio, Reach, Tallness));
			// 5% slack: the reach is read back from a hill with its own noise, so it is the nominal one only to a few percent
			TestTrue(FString::Printf(TEXT("ridge %d: neighbouring hills stand 0.6-0.9 of the reach apart (%.2f-%.2f)"), Ridges, MinRatio, MaxRatio), MinRatio >= 0.57f && MaxRatio <= 0.945f);
			TestTrue(FString::Printf(TEXT("ridge %d: its tallest hill is at least 1.2 times its shortest (%.2f)"), Ridges, Tallness), Tallness >= 1.2f);
		}
	}
	TestEqual(TEXT("the plan has two knolls"), Knolls, 2);
	TestEqual(TEXT("the plan has five ridges"), Ridges, 5);

	// bumps keep clear of every planned hill, hollow, landmark, the start and the goal (6000 = the hills' end clearance)
	{
		int32 Bumps = 0, Touching = 0;
		float Tightest = BIG_NUMBER;
		for (const FNagaraHill& B : T.Hills)
		{
			if (B.Size != 0)
			{
				continue;
			}
			++Bumps;
			float Gap = FMath::Min(FVector2D::Distance(B.Centre, StartAt), FVector2D::Distance(B.Centre, GoalAt)) - 6000.f - B.Radius;
			// a planned hill's footprint is where it rises: none of it may lie on the bump's disc (centre, then two rings of 24)
			for (const FNagaraHill& P : T.Hills)
			{
				bool bRises = P.Size != 0 && NagaraTerrain::HillHeightAt(P, B.Centre) > 0.f;
				for (int32 i = 0; P.Size != 0 && !bRises && i < 72; ++i)
				{
					const float A = 2.f * PI * (i % 24) / 24.f;
					bRises = NagaraTerrain::HillHeightAt(P, B.Centre + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (B.Radius * (i < 24 ? 0.5f : i < 48 ? 1.f : 0.25f))) > 0.f;
				}
				Gap = bRises ? FMath::Min(Gap, -1.f) : Gap;
			}
			for (const FNagaraPlannedLandmark& M : Plan.Landmarks)
			{
				Gap = FMath::Min(Gap, float(FVector2D::Distance(B.Centre, NagaraTerrain::PlanToLocal(T, M.Spot))) - M.FootprintRadius - B.Radius);
			}
			for (const FNagaraPlannedLandform& L : Plan.Landforms)
			{
				if (L.Kind == ENagaraLandformKind::Hollow && L.Line.Num() > 0)
				{
					Gap = FMath::Min(Gap, float(FVector2D::Distance(B.Centre, NagaraTerrain::PlanToLocal(T, L.Line[0]))) - L.Radius - B.Radius);
				}
			}
			Tightest = FMath::Min(Tightest, Gap);
			Touching += Gap < 0.f ? 1 : 0;
		}
		Report(FString::Printf(TEXT("PlanLandforms bump clearance: %d bumps, tightest gap to a landmark, hollow, start or goal (a planned hill's rise counts as -1) %.0f cm, %d overlapping"), Bumps, Tightest, Touching));
		TestEqual(TEXT("no bump touches a planned hill, landmark, hollow, the start or the goal"), Touching, 0);
	}
	return true;
}

// ---- Task 4: the planned river, its gorge and end pool, and the waterfall step

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanReliefTest, "Nagara.World.Plan.Relief", NagaraLandPlanTestFlags)
bool FNagaraPlanReliefTest::RunTest(const FString& Parameters)
{
	// task 4 of the lively-land plan: natural relief over the whole outline. Measured on the dry playable land, every 400 cm.
	struct FStats { float Steep35 = 0.f; float MeanRelief = 0.f; int32 Cells = 0; };
	const auto Measure = [](float ReliefScale)
	{
		FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
		Spec.Trails.Seed = 7;
		Spec.Plan.ReliefScale = ReliefScale;
		const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
		const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
		FStats S;
		int32 Steep = 0, Blocks = 0;
		double Relief = 0.0;
		// local relief: highest minus lowest ground in each 100 m block
		for (float BY = -T.SizeY * 0.5f; BY + 10000.f < T.SizeY * 0.5f; BY += 10000.f)
		{
			for (float BX = 0.f; BX + 10000.f < T.SizeX; BX += 10000.f)
			{
				float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
				bool bAll = true;
				for (float DY = 0.f; DY <= 10000.f; DY += 400.f)
				{
					for (float DX = 0.f; DX <= 10000.f; DX += 400.f)
					{
						const FVector2D P(BX + DX, BY + DY);
						bAll = bAll && NagaraTerrain::SampleEdgeDistance(T, P) > 2000.f && NagaraTerrain::SampleWaterDepth(T, P) <= 0.f;
						Lo = FMath::Min(Lo, NagaraTerrain::SampleHeight(T, P));
						Hi = FMath::Max(Hi, NagaraTerrain::SampleHeight(T, P));
					}
				}
				if (bAll)
				{
					Relief += Hi - Lo;
					++Blocks;
				}
			}
		}
		for (float Y = -T.SizeY * 0.5f; Y < T.SizeY * 0.5f; Y += 400.f)
		{
			for (float X = 0.f; X < T.SizeX; X += 400.f)
			{
				const FVector2D P(X, Y);
				if (NagaraTerrain::SampleEdgeDistance(T, P) > 2000.f && NagaraTerrain::SampleWaterDepth(T, P) <= 0.f)
				{
					++S.Cells;
					Steep += NagaraTerrain::SlopeDegAt(T, P) > 35.f ? 1 : 0;
				}
			}
		}
		S.Steep35 = S.Cells > 0 ? float(Steep) / S.Cells : 0.f;
		S.MeanRelief = Blocks > 0 ? float(Relief / Blocks) : 0.f;
		return S;
	};
	const FStats Flat = Measure(0.f);
	const FStats Rel = Measure(1.f);
	const FString Line = FString::Printf(TEXT("PlanRelief: share of dry land over 35 deg %.1f%% (without relief %.1f%%); mean relief per 100 m block %.1f m (without %.1f m); %d cells"), Rel.Steep35 * 100.f, Flat.Steep35 * 100.f, Rel.MeanRelief / 100.f, Flat.MeanRelief / 100.f, Rel.Cells);
	AddInfo(Line);
	UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	TestTrue(FString::Printf(TEXT("under 8%% of the dry land is steeper than 35 degrees (%.1f%%)"), Rel.Steep35 * 100.f), Rel.Steep35 < 0.08f);
	TestTrue(FString::Printf(TEXT("relief per 100 m block is at least 1.3x the land without it (%.1f vs %.1f m)"), Rel.MeanRelief / 100.f, Flat.MeanRelief / 100.f), Rel.MeanRelief >= 1.3f * Flat.MeanRelief);
	TestTrue(FString::Printf(TEXT("the mean 100 m block has at least 15 m of relief (%.1f m)"), Rel.MeanRelief / 100.f), Rel.MeanRelief >= 1500.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanReliefSightTest, "Nagara.World.Plan.ReliefSight", NagaraLandPlanTestFlags)
bool FNagaraPlanReliefSightTest::RunTest(const FString& Parameters)
{
	// the map check's sightline survey on world 1's own map (trail seed 1234); lists the trunk points with 5 or more open rays (a diagnostic, no assertion: the map check owns the limit)
	FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	Spec.Trails.Seed = 1234;
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	const NagaraTerrain::FNagaraSightlines S = NagaraTerrain::SurveySightlines(T);
	const auto Report = [this](const FString& Line)
	{
		AddInfo(Line);
		UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	};
	Report(FString::Printf(TEXT("PlanReliefSight: %.1f%% of %d rays past 100 m, longest %.0f m"), S.ShareOver100m() * 100.f, S.Rays, S.LongestCm / 100.f));
	const TArray<FVector2D>& Trunk = T.Trails[0].Points;
	float Length = 0.f;
	for (int32 i = 1; i < Trunk.Num(); ++i) { Length += float(FVector2D::Distance(Trunk[i - 1], Trunk[i])); }
	for (int32 n = 0; n < 40; ++n)
	{
		float At = Length * (n + 0.5f) / 40.f, Acc = 0.f;
		FVector2D P = Trunk[0];
		for (int32 i = 1; i < Trunk.Num(); ++i)
		{
			const float Seg = float(FVector2D::Distance(Trunk[i - 1], Trunk[i]));
			if (Acc + Seg >= At) { P = FMath::Lerp(Trunk[i - 1], Trunk[i], (At - Acc) / FMath::Max(Seg, 1.f)); break; }
			Acc += Seg;
		}
		FString Open;
		int32 Count = 0;
		for (int32 k = 0; k < 16; ++k)
		{
			const float A = 360.f * k / 16;
			const float L = NagaraTerrain::LongestOpenRay(T, P, FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))), 60000.f);
			if (L > 10000.f) { ++Count; Open += FString::Printf(TEXT(" %.0f:%.0f"), A, L / 100.f); }
		}
		if (Count >= 5) 		Report(FString::Printf(TEXT("PlanReliefSight point %d at (%.0f, %.0f) m ground %.1f m: %d open:%s"), n, P.X / 100.f, P.Y / 100.f, NagaraTerrain::SampleHeight(T, P) / 100.f, Count, *Open));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanWaterTest, "Nagara.World.Plan.Water", NagaraLandPlanTestFlags)
bool FNagaraPlanWaterTest::RunTest(const FString& Parameters)
{
	FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	Spec.Trails.Seed = 7;
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	const FNagaraLandPlan& Plan = NagaraWorlds::LandPlan(1);
	const auto Report = [this](const FString& Line)
	{
		AddInfo(Line);
		UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	};

	// exactly one river, plus its end pool, and nothing else
	const FNagaraWaterBody* River = nullptr;
	const FNagaraWaterBody* Pool = nullptr;
	int32 Rivers = 0, Lakes = 0;
	for (const FNagaraWaterBody& B : T.Water)
	{
		Rivers += B.bLake ? 0 : 1;
		Lakes += B.bLake ? 1 : 0;
		River = B.bLake ? River : &B;
		Pool = B.bLake ? &B : Pool;
	}
	TestEqual(TEXT("one river"), Rivers, 1);
	TestEqual(TEXT("one end pool and no other lake"), Lakes, 1);
	if (!River || !Pool || River->Course.Num() < 20)
	{
		return false;
	}

	// the course passes within 20 m of every control point
	for (const FVector2D& F : Plan.River)
	{
		const FVector2D P = NagaraTerrain::PlanToLocal(T, F);
		float Closest = BIG_NUMBER;
		for (const FVector2D& C : River->Course)
		{
			Closest = FMath::Min(Closest, float(FVector2D::Distance(C, P)));
		}
		Report(FString::Printf(TEXT("PlanWater river passes %.0f cm from control point (%.3f, %.3f)"), Closest, F.X, F.Y));
		TestTrue(FString::Printf(TEXT("the river passes within 2000 cm of control point (%.3f, %.3f): %.0f"), F.X, F.Y, Closest), Closest <= 2000.f);
	}

	// its surface never rises downstream
	float Rise = 0.f;
	for (int32 i = 1; i < River->Surface.Num(); ++i)
	{
		Rise = FMath::Max(Rise, River->Surface[i] - River->Surface[i - 1]);
	}
	TestTrue(FString::Printf(TEXT("the river's surface never rises downstream (largest rise %.1f cm)"), Rise), Rise <= 0.f);

	// the end pool: 2500-4000 cm in radius, at the river's end, holding water
	{
		const float Radius = Pool->Width[0] * 0.5f;
		const float Gap = FVector2D::Distance(Pool->Course[0], River->Course.Last());
		const float Depth = NagaraTerrain::SampleWaterDepth(T, Pool->Course[0]);
		Report(FString::Printf(TEXT("PlanWater end pool radius %.0f cm, %.0f cm from the river's last point, water depth at its centre %.0f cm"), Radius, Gap, Depth));
		TestTrue(FString::Printf(TEXT("the end pool is 2500-4000 cm in radius (%.0f)"), Radius), Radius >= 2500.f && Radius <= 4000.f);
		TestTrue(FString::Printf(TEXT("the end pool sits at the river's end (%.0f cm)"), Gap), Gap <= 800.f);
		TestTrue(FString::Printf(TEXT("the end pool holds water at its centre (%.0f cm)"), Depth), Depth > 100.f);
	}

	// The whole tall cascade is backed by terrain, with water at the base and a dry approach.
	if (!TestEqual(TEXT("one scenic landmark"), T.ScenicLandmarks.Num(), 1))
	{
		return false;
	}
	const FNagaraScenicLandmark& Lm = T.ScenicLandmarks[0];
	TestTrue(TEXT("it is a waterfall"), Lm.Kind == ENagaraLandmarkKind::Waterfall);
	TestEqual(TEXT("the waterfall uses the plan's drop"), Lm.DropHeight, Plan.Waterfall.Drop);
	TestEqual(TEXT("the waterfall uses the plan's width"), Lm.Width, Plan.Waterfall.Width);
	const FVector2D Lip = NagaraTerrain::PlanToLocal(T, Plan.Waterfall.Lip);
	const FVector2D PoolAt = NagaraTerrain::PlanToLocal(T, Plan.Waterfall.Pool);
	const float Fall = NagaraTerrain::SampleHeight(T, Lip) - Lm.PoolSurface;
	Report(FString::Printf(TEXT("PlanWater ground at the lip minus pool surface: %.0f cm; landmark drop %.0f cm, pool radius %.0f cm, surface %.0f"), Fall, Lm.DropHeight, Lm.PoolRadius, Lm.PoolSurface));
	TestTrue(FString::Printf(TEXT("the shaped lip matches the tall fall to within 1 m (%.0f cm)"), Fall), FMath::Abs(Fall - Lm.DropHeight) <= 100.f);
	TestTrue(FString::Printf(TEXT("the pool holds water (depth %.0f cm)"), NagaraTerrain::SampleWaterDepth(T, PoolAt)), NagaraTerrain::SampleWaterDepth(T, PoolAt) > 0.f);
	TestTrue(TEXT("the river starts at the pool's own level"), FMath::Abs(River->Surface[0] - Lm.PoolSurface) <= 40.f);

	// the Spot on the pool's downstream shore is dry
	FVector2D SpotAt = FVector2D::ZeroVector;
	for (const FNagaraPlannedLandmark& M : Plan.Landmarks)
	{
		SpotAt = M.Id == ENagaraLandmarkId::Waterfall ? NagaraTerrain::PlanToLocal(T, M.Spot) : SpotAt;
	}
	const float SpotDepth = NagaraTerrain::SampleWaterDepth(T, SpotAt);
	Report(FString::Printf(TEXT("PlanWater water depth at the waterfall spot: %.0f cm"), SpotDepth));
	TestTrue(FString::Printf(TEXT("the waterfall's Spot is dry (%.0f cm)"), SpotDepth), SpotDepth <= 0.f);

	// the gorge: 500 cm of walkable ledge on the south side, a wall on both banks
	{
		float NarrowestLedge = BIG_NUMBER, LowestSouthWall = BIG_NUMBER, LowestNorthWall = BIG_NUMBER;
		int32 Stations = 0, SealedStations = 0;
		const FClimbReach Climb = BuildClimbReach(T);
		for (int32 i = 5; i <= 12; ++i) // 2000-4800 cm below the pool
		{
			const FVector2D C = River->Course[i];
			const FVector2D Dir = (River->Course[i + 1] - River->Course[i - 1]).GetSafeNormal();
			FVector2D South(-Dir.Y, Dir.X);
			South = South.Y > 0.f ? -South : South;
			const float Level = River->Surface[i];
			for (const float Sign : { 1.f, -1.f })
			{
				const FVector2D Out = South * Sign;
				float At = 0.f;
				while (At < 4000.f && NagaraTerrain::SampleWaterDepth(T, C + Out * At) > 0.f)
				{
					At += 50.f;
				}
				const float Edge = At;
				float Wall = 0.f;
				for (float D = Edge; D < Edge + 3500.f; D += 50.f)
				{
					Wall = FMath::Max(Wall, NagaraTerrain::SampleHeight(T, C + Out * D) - Level);
				}
				// the ledge: ground out from the water's edge while no 50 cm step along is steeper than 45 degrees
				float Ledge = 0.f;
				while (Ledge < 3000.f && NagaraTerrain::SampleWaterDepth(T, C + Out * (Edge + Ledge)) <= 0.f
					&& NagaraTerrain::SampleHeight(T, C + Out * (Edge + Ledge + 50.f)) - NagaraTerrain::SampleHeight(T, C + Out * (Edge + Ledge)) <= 50.f)
				{
					Ledge += 50.f;
				}
				if (Sign > 0.f)
				{
					// the hero can walk out of the ledge: its middle is reached from the start at his climbing limit
					const FVector2D LedgeMid = C + Out * (Edge + Ledge * 0.5f);
					if (!Climb.Near(LedgeMid))
					{
						++SealedStations;
					}
					NarrowestLedge = FMath::Min(NarrowestLedge, Ledge);
					LowestSouthWall = FMath::Min(LowestSouthWall, Wall);
				}
				else
				{
					LowestNorthWall = FMath::Min(LowestNorthWall, Wall);
				}
			}
			++Stations;
		}
		Report(FString::Printf(TEXT("PlanWater gorge over %d stations: narrowest south ledge %.0f cm, lowest south wall %.0f cm, lowest north wall %.0f cm above the water"), Stations, NarrowestLedge, LowestSouthWall, LowestNorthWall));
		TestEqual(TEXT("no south ledge station is sealed from the start at the hero's climbing limit"), SealedStations, 0);
		// every cell of the pool and gorge area the hero could stand on (dry or wading, under the climbing slope) is reached
		{
			TArray<FVector2D> Line;
			for (const FVector2D& F : Plan.River)
			{
				Line.Add(NagaraTerrain::PlanToLocal(T, F));
			}
			const FVector2D PoolMid = NagaraTerrain::PlanToLocal(T, Plan.Waterfall.Pool);
			int32 Sealed = 0, Looked = 0;
			FString First;
			for (int32 CY = 0; CY < Climb.NY; ++CY)
			{
				for (int32 CX = 0; CX < Climb.NX; ++CX)
				{
					const FVector2D P(CX * Climb.Cell, -Climb.HalfY + CY * Climb.Cell);
					if (FVector2D::Distance(P, PoolMid) > 9000.f)
					{
						continue;
					}
					float Best = BIG_NUMBER;
					for (int32 k = 0; k + 1 < Line.Num(); ++k)
					{
						Best = FMath::Min(Best, FMath::Sqrt(FMath::PointDistToSegmentSquared(FVector(P, 0.f), FVector(Line[k], 0.f), FVector(Line[k + 1], 0.f))));
					}
					if (Best > 9000.f || NagaraTerrain::SampleWaterDepth(T, P) > Spec.WadeDepth || NagaraTerrain::SlopeDegAt(T, P) >= Spec.ClimbSlopeDeg)
					{
						continue;
					}
					++Looked;
					if (!Climb.Seen[CY * Climb.NX + CX])
					{
						First = Sealed == 0 ? FString::Printf(TEXT(" (first at %.0f, %.0f)"), P.X, P.Y) : First;
						++Sealed;
					}
				}
			}
			Report(FString::Printf(TEXT("PlanWater gorge and pool area: %d walkable cells at the climbing limit, %d sealed from the start%s"), Looked, Sealed, *First));
			TestTrue(TEXT("the area has walkable cells at all"), Looked > 200);
			TestEqual(FString::Printf(TEXT("no walkable cell of the pool and gorge area is sealed from the start%s"), *First), Sealed, 0);
		}
		TestEqual(TEXT("the land has no trap pockets"), NagaraTerrain::FindTrapPockets(T), 0);
		TestTrue(FString::Printf(TEXT("the gorge keeps a south ledge at least 500 cm wide (%.0f)"), NarrowestLedge), NarrowestLedge >= 500.f);
		TestTrue(FString::Printf(TEXT("the gorge's south wall stands at least 700 cm above the water (%.0f)"), LowestSouthWall), LowestSouthWall >= 700.f);
		TestTrue(FString::Printf(TEXT("the gorge's north wall stands at least 700 cm above the water (%.0f)"), LowestNorthWall), LowestNorthWall >= 700.f);
	}

	// where the river crosses the trunk (its line cutting the river's course), the trail wades no deeper than WadeDepth:
	// every trunk point within 30 m of a crossing is looked at, wet or graded dry
	if (TestTrue(TEXT("there is a trunk"), T.Trails.Num() > 0))
	{
		const TArray<FVector2D>& Pts = T.Trails[0].Points;
		TArray<FVector2D> Crossings;
		for (int32 i = 0; i + 1 < Pts.Num(); ++i)
		{
			for (int32 k = 0; k + 1 < River->Course.Num(); ++k)
			{
				FVector At;
				if (FMath::SegmentIntersection2D(FVector(Pts[i], 0.0), FVector(Pts[i + 1], 0.0), FVector(River->Course[k], 0.0), FVector(River->Course[k + 1], 0.0), At))
				{
					Crossings.Add(FVector2D(At.X, At.Y));
				}
			}
		}
		float Deepest = 0.f;
		int32 Looked = 0;
		for (const FVector2D& P : Pts)
		{
			for (const FVector2D& X : Crossings)
			{
				if (FVector2D::Distance(P, X) <= 3000.f)
				{
					Deepest = FMath::Max(Deepest, NagaraTerrain::SampleWaterDepth(T, P));
					++Looked;
					break;
				}
			}
		}
		Report(FString::Printf(TEXT("PlanWater trunk crosses the river %d times; %d trunk points within 30 m of a crossing, deepest water under them %.0f cm (wade %.0f)%s"), Crossings.Num(), Looked, Deepest, Spec.WadeDepth,
			Crossings.Num() > 0 ? *FString::Printf(TEXT(", first crossing at (%.0f, %.0f)"), Crossings[0].X, Crossings[0].Y) : TEXT("")));
		TestTrue(FString::Printf(TEXT("the trunk crosses the river (%d crossings)"), Crossings.Num()), Crossings.Num() > 0);
		TestTrue(FString::Printf(TEXT("the trunk wades no deeper than %.0f cm where it crosses (%.0f)"), Spec.WadeDepth, Deepest), Deepest <= Spec.WadeDepth);
	}
	return true;
}

// Task 5: each planned landmark is the end of exactly one trail, and sites keep clear of the landmarks.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanLandmarkTrailsTest, "Nagara.World.Plan.LandmarkTrails", NagaraLandPlanTestFlags)
bool FNagaraPlanLandmarkTrailsTest::RunTest(const FString& Parameters)
{
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	const FNagaraLandPlan& Plan = NagaraWorlds::LandPlan(1);
	TArray<int32> Failed;
	float DeepestWaterfallApproach = 0.f;   // cm of water at the waterfall's Approach, the worst over the seeds
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
		Spec.Trails.Seed = Seed;
		const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
		TArray<FString> Problems;
		for (const FNagaraPlannedLandmark& M : Plan.Landmarks)
		{
			if (M.Id == ENagaraLandmarkId::Waterfall)
			{
				DeepestWaterfallApproach = FMath::Max(DeepestWaterfallApproach, NagaraTerrain::SampleWaterDepth(T, NagaraTerrain::PlanToLocal(T, M.Approach)));
			}
		}
		const FString Trails = NagaraTerrain::ValidateTrails(T);
		if (!Trails.IsEmpty())
		{
			Problems.Add(FString::Printf(TEXT("ValidateTrails: %s"), *Trails));
		}
		const FString Land = NagaraTerrain::Validate(T);
		if (!Land.IsEmpty())
		{
			Problems.Add(FString::Printf(TEXT("Validate: %s"), *Land));
		}
		int32 Ends = 0;
		for (const FNagaraTrail& Tr : T.Trails)
		{
			Ends += Tr.End == ENagaraTrailEnd::Landmark ? 1 : 0;
		}
		if (Ends != Plan.Landmarks.Num())
		{
			Problems.Add(FString::Printf(TEXT("%d landmark ends, wanted %d"), Ends, Plan.Landmarks.Num()));
		}
		for (int32 L = 0; L < Plan.Landmarks.Num(); ++L)
		{
			const FNagaraPlannedLandmark& M = Plan.Landmarks[L];
			const FVector2D Spot = NagaraTerrain::PlanToLocal(T, M.Spot), Approach = NagaraTerrain::PlanToLocal(T, M.Approach);
			int32 Count = 0;
			for (const FNagaraTrail& Tr : T.Trails)
			{
				if (Tr.End != ENagaraTrailEnd::Landmark || Tr.Landmark != L || Tr.Points.Num() < 2)
				{
					continue;
				}
				++Count;
				float Closest = BIG_NUMBER;
				for (int32 i = 0; i + 1 < Tr.Points.Num(); ++i)
				{
					Closest = FMath::Min(Closest, FMath::Sqrt(FMath::PointDistToSegmentSquared(FVector(Approach, 0.f), FVector(Tr.Points[i], 0.f), FVector(Tr.Points[i + 1], 0.f))));
				}
				if (Closest > 1000.f)
				{
					Problems.Add(FString::Printf(TEXT("landmark %d trail passes %.0f cm from its Approach"), L, Closest));
				}
				if (FVector2D::Distance(Tr.Points.Last(), Spot) > 100.f)
				{
					Problems.Add(FString::Printf(TEXT("landmark %d trail ends %.0f cm from its Spot"), L, FVector2D::Distance(Tr.Points.Last(), Spot)));
				}
				if (NagaraTerrain::SampleWaterDepth(T, Tr.Points.Last()) > 0.f)
				{
					Problems.Add(FString::Printf(TEXT("landmark %d trail ends in water (%.0f cm)"), L, NagaraTerrain::SampleWaterDepth(T, Tr.Points.Last())));
				}
			}
			if (Count != 1)
			{
				Problems.Add(FString::Printf(TEXT("landmark %d is the end of %d trails"), L, Count));
			}
			for (int32 s = 0; s < T.Sites.Num(); ++s)
			{
				const float D = FVector2D::Distance(T.Sites[s].Local, Spot);
				if (D < M.FootprintRadius + LandmarkKeepClearExtra)
				{
					Problems.Add(FString::Printf(TEXT("site %d is %.0f cm from landmark %d's Spot (keep %.0f)"), s, D, L, M.FootprintRadius + LandmarkKeepClearExtra));
				}
			}
		}
		for (int32 s = 0; s < T.Sites.Num(); ++s)
		{
			for (const FNagaraHill& H : T.Hills)
			{
				if (H.Size == 2 && FVector2D::Distance(T.Sites[s].Local, H.Centre) < H.Radius)
				{
					Problems.Add(FString::Printf(TEXT("site %d is inside the footprint of the knoll or hilltop at (%.0f, %.0f)"), s, H.Centre.X, H.Centre.Y));
				}
			}
		}
		// hill city: a trail ends within 10 m of the market (the main gate)
		{
			const FVector2D CityMarket = NagaraTerrain::PlanToLocal(T, Plan.City.Market);
			float NearestEnd = BIG_NUMBER;
			for (const FNagaraTrail& Tr : T.Trails)
			{
				NearestEnd = Tr.Points.Num() > 0 ? FMath::Min(NearestEnd, float(FVector2D::Distance(Tr.Points.Last(), CityMarket))) : NearestEnd;
			}
			if (!Plan.City.bSet || NearestEnd > 1000.f)
			{
				Problems.Add(FString::Printf(TEXT("no trail ends within 10 m of the city market (city set %d, nearest end %.0f cm)"), int32(Plan.City.bSet), NearestEnd));
			}
			// no trail runs through the city (its wall closes it); only a trail's last point may touch the market edge
			int32 Through = 0;
			for (const FNagaraTrail& Tr : T.Trails)
			{
				for (int32 k = 0; k + 1 < Tr.Points.Num(); ++k)
				{
					Through += NagaraTerrain::IsInsideCity(T, Tr.Points[k]) ? 1 : 0;
				}
			}
			if (Through > 0)
			{
				Problems.Add(FString::Printf(TEXT("%d trail points inside the city footprint"), Through));
			}
		}
		const FString Missions = NagaraMissions::Validate(T, NagaraMissions::AssignSites(T, Seed));
		if (!Missions.IsEmpty())
		{
			Problems.Add(FString::Printf(TEXT("missions: %s"), *Missions));
		}
		if (Problems.Num() > 0)
		{
			Failed.Add(Seed);
			AddError(FString::Printf(TEXT("trail seed %d: %s"), Seed, *FString::Join(Problems, TEXT("; "))));
		}
	}
	TestEqual(TEXT("trail seeds failing"), Failed.Num(), 0);
	AddInfo(FString::Printf(TEXT("waterfall Approach: deepest water over 50 trail seeds %.1f cm"), DeepestWaterfallApproach));
	TestEqual(TEXT("the waterfall's Approach is dry (cm of water, worst over 50 trail seeds)"), DeepestWaterfallApproach, 0.f);
	return true;
}

// Hill city Task 3 (Docs/Plans/2026-12-01-world1-hill-city-plan.md): world 1's city ground at terrain seed 1 is terraced
// inside its footprint, blended over the band, and untouched beyond it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanCityTerracesTest, "Nagara.World.Plan.CityTerraces", NagaraLandPlanTestFlags)
bool FNagaraPlanCityTerracesTest::RunTest(const FString& Parameters)
{
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
	Spec.Trails.Seed = 7;
	const FNagaraPlannedCity& City = Spec.Plan.City;
	TestEqual(TEXT("world 1 uses terrain seed 1"), W.TerrainSeed, 1);
	if (!TestTrue(TEXT("world 1's plan has a city with at least 2 terraces"), City.bSet && City.Terraces.Num() >= 2))
	{
		return true;
	}
	const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	// The build to compare with: the same plan with the city's terracing off. The brief named City.bSet = false, but the
	// trails keep off a set city (its footprint plus band), so bSet = false also moves trails, and their grading, all over
	// world 1. bNoCityTerraces keeps everything but the terrace pass, which is what "the terraces touch nothing beyond the
	// band" needs.
	FNagaraTerrainSpec BareSpec = Spec;
	BareSpec.bNoCityTerraces = true;
	const FNagaraTerrain N = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, BareSpec);

	const FVector2D Market = NagaraTerrain::PlanToLocal(T, City.Market), Summit = NagaraTerrain::PlanToLocal(T, City.Summit);
	const FVector2D Axis = (Summit - Market).GetSafeNormal(), Across(-Axis.Y, Axis.X);
	const float Length = NagaraTerrain::CityLength(T);
	const auto At = [&](float Along, float Side) { return Market + Axis * Along + Across * Side; };
	const float MarketH = NagaraTerrain::SampleHeight(T, Market);

	// survey of the natural ground (the build without the city) along the axis, every 10 m
	FString Survey;
	for (float A = 0.f; A <= Length + 1.f; A += 1000.f)
	{
		Survey += FString::Printf(TEXT(" %.0f"), NagaraTerrain::SampleHeight(N, At(A, 0.f)) - NagaraTerrain::SampleHeight(N, Market));
	}
	AddInfo(FString::Printf(TEXT("CitySurvey natural rise from the market every 10 m up the axis (cm):%s"), *Survey));
	AddInfo(FString::Printf(TEXT("CitySurvey natural summit minus market %.0f cm; terraced %.0f cm; footprint %.0f x %.0f cm"),
		NagaraTerrain::SampleHeight(N, Summit) - NagaraTerrain::SampleHeight(N, Market), NagaraTerrain::SampleHeight(T, Summit) - MarketH, Length, City.Width));

	// each terrace is level (within 30 cm of its height) away from its edges
	constexpr float EdgeMargin = 400.f;   // cm kept from a terrace's edges (two height cells, for the bilinear sample)
	constexpr float LevelTolerance = 30.f; // cm
	for (int32 i = 0; i < City.Terraces.Num(); ++i)
	{
		const float From = City.Terraces[i].Along + EdgeMargin;
		const float To = (i + 1 < City.Terraces.Num() ? City.Terraces[i + 1].Along - City.Terraces[i + 1].Bank : Length) - EdgeMargin;
		TestTrue(FString::Printf(TEXT("terrace %d has level ground (%.0f..%.0f cm along)"), i, From, To), To > From);
		float Worst = 0.f;
		for (float A = From; A <= To; A += 200.f)
		{
			for (float S = -City.Width * 0.5f + EdgeMargin; S <= City.Width * 0.5f - EdgeMargin; S += 200.f)
			{
				Worst = FMath::Max(Worst, FMath::Abs(NagaraTerrain::SampleHeight(T, At(A, S)) - MarketH - City.Terraces[i].Height));
			}
		}
		TestTrue(FString::Printf(TEXT("terrace %d is level within %.0f cm of +%.0f cm (worst %.1f)"), i, LevelTolerance, City.Terraces[i].Height, Worst), Worst <= LevelTolerance);
	}

	// summit minus market 25-30 m
	const float Rise = NagaraTerrain::SampleHeight(T, Summit) - MarketH;
	TestTrue(FString::Printf(TEXT("summit minus market is 2500-3000 cm (%.0f)"), Rise), Rise >= 2500.f && Rise <= 3000.f);

	// the market's level ground runs 30-40 m up the axis from the gate
	float MarketAcross = 0.f;
	while (MarketAcross < Length && FMath::Abs(NagaraTerrain::SampleHeight(T, At(MarketAcross + 100.f, 0.f)) - MarketH) <= LevelTolerance)
	{
		MarketAcross += 100.f;
	}
	TestTrue(FString::Printf(TEXT("the market terrace is 3000-4000 cm across (%.0f)"), MarketAcross), MarketAcross >= 3000.f && MarketAcross <= 4000.f);

	// every footprint sample is inside the outline and dry; no site stands in the footprint or its band
	int32 InFootprint = 0, Outside = 0, Wet = 0, Changed = 0, ChangedBeyond = 0;
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D P = T.SampleLocal(X, Y);
			const int32 I = T.Index(X, Y);
			if (NagaraTerrain::IsInsideCity(T, P))
			{
				++InFootprint;
				Outside += T.EdgeDistance[I] > 0.f ? 0 : 1;
				Wet += NagaraTerrain::SampleWaterDepth(T, P) > 0.f ? 1 : 0;
			}
			if (T.Height[I] != N.Height[I])
			{
				++Changed;
				ChangedBeyond += NagaraTerrain::IsInsideCity(T, P, City.BlendBand) ? 0 : 1;
			}
		}
	}
	AddInfo(FString::Printf(TEXT("CityTerraces: %d footprint samples, %d samples changed by the terraces"), InFootprint, Changed));
	TestTrue(TEXT("the footprint has samples"), InFootprint > 1000);
	TestTrue(TEXT("the terraces change the ground (the comparison build left it natural)"), Changed > 0);
	TestEqual(TEXT("footprint samples outside the outline"), Outside, 0);
	TestEqual(TEXT("footprint samples in water"), Wet, 0);
	// beyond the footprint plus the blend band the heights equal the build without the city, exactly
	TestEqual(TEXT("samples changed beyond the footprint plus the blend band"), ChangedBeyond, 0);
	for (int32 s = 0; s < T.Sites.Num(); ++s)
	{
		TestFalse(FString::Printf(TEXT("site %d is outside the city and its band"), s), NagaraTerrain::IsInsideCity(T, T.Sites[s].Local, City.BlendBand));
	}

	// the city's landmark: Spot at the market, 140 m or more from every other landmark
	const FNagaraLandPlan& Plan = NagaraWorlds::LandPlan(1);
	int32 CityLandmark = INDEX_NONE;
	for (int32 L = 0; L < Plan.Landmarks.Num(); ++L)
	{
		CityLandmark = Plan.Landmarks[L].Id == ENagaraLandmarkId::HillCity ? L : CityLandmark;
	}
	if (TestTrue(TEXT("the plan has a HillCity landmark"), CityLandmark != INDEX_NONE))
	{
		const FNagaraPlannedLandmark& C = Plan.Landmarks[CityLandmark];
		TestTrue(TEXT("the city landmark's Spot is the market"), C.Spot.Equals(City.Market, 1e-6));
		for (int32 L = 0; L < Plan.Landmarks.Num(); ++L)
		{
			const float D = FVector2D::Distance(NagaraTerrain::PlanToLocal(T, Plan.Landmarks[L].Spot), Market);
			TestTrue(FString::Printf(TEXT("landmark %d is 14000 cm or more from the city (%.0f)"), L, D), L == CityLandmark || D >= 14000.f);
		}
	}

	// the frame: origin at the market's ground, +X up the axis
	const FTransform Frame = NagaraTerrain::CityLocalFrame(T);
	TestTrue(TEXT("the city frame's origin is the market at ground height"), Frame.GetLocation().Equals(FVector(Market, MarketH), 1.f));
	TestTrue(TEXT("the city frame's +X points to the summit"), Frame.GetUnitAxis(EAxis::X).Equals(FVector(Axis, 0.f), 1e-3));
	return true;
}

// The hill city's spawn rules: over trail seeds 1-20 no site (camps, encounters and traps stand on sites) lies within
// 1000 cm of the city's footprint, and the climb picker returns 2-4 distinct points of the candidates, the same every time.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanCitySpawnsTest, "Nagara.World.Plan.CitySpawns", NagaraLandPlanTestFlags)
bool FNagaraPlanCitySpawnsTest::RunTest(const FString& Parameters)
{
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
		Spec.Trails.Seed = Seed;
		const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
		for (int32 s = 0; s < T.Sites.Num(); ++s)
		{
			TestFalse(FString::Printf(TEXT("seed %d: site %d is 1000 cm or more from the city"), Seed, s), NagaraTerrain::IsInsideCity(T, T.Sites[s].Local, 1000.f));
		}
		const TArray<int32> Pick = NagaraCity::PickClimbSpawns(7, Seed);
		TestTrue(FString::Printf(TEXT("seed %d: %d climb spawns (want 2-4)"), Seed, Pick.Num()), Pick.Num() >= 2 && Pick.Num() <= 4);
		TSet<int32> Distinct(Pick);
		TestEqual(FString::Printf(TEXT("seed %d: the climb spawns are distinct"), Seed), Distinct.Num(), Pick.Num());
		for (int32 i : Pick) { TestTrue(TEXT("a climb spawn is a candidate"), i >= 0 && i < 7); }
		TestTrue(FString::Printf(TEXT("seed %d: the picker is deterministic"), Seed), Pick == NagaraCity::PickClimbSpawns(7, Seed));
	}
	TestEqual(TEXT("no candidates, no spawns"), NagaraCity::PickClimbSpawns(0, 1).Num(), 0);
	TestEqual(TEXT("one candidate, one spawn"), NagaraCity::PickClimbSpawns(1, 1).Num(), 1);
	return true;
}

// Survey, not a gate: set NAGARA_LANDMARK_SURVEY=N (N trail seeds, 1..N) to build world 1 for each and count the ones the
// trail and land validators refuse, with the reasons. Slow (minutes), so it does nothing otherwise.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanLandmarkSurveyTest, "Nagara.World.Plan.LandmarkSurvey", NagaraLandPlanTestFlags)
bool FNagaraPlanLandmarkSurveyTest::RunTest(const FString& Parameters)
{
	const int32 Count = FCString::Atoi(*FPlatformMisc::GetEnvironmentVariable(TEXT("NAGARA_LANDMARK_SURVEY")));
	if (Count <= 0)
	{
		AddWarning(TEXT("skipped: set NAGARA_LANDMARK_SURVEY=<number of trail seeds> to run"));
		return true;
	}
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	int32 Failed = 0;
	for (int32 Seed = 1; Seed <= Count; ++Seed)
	{
		FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
		Spec.Trails.Seed = Seed;
		const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
		FString Problem = NagaraTerrain::ValidateTrails(T);
		if (Problem.IsEmpty())
		{
			Problem = NagaraTerrain::Validate(T);
		}
		if (!Problem.IsEmpty())
		{
			++Failed;
			UE_LOG(LogTemp, Display, TEXT("LANDMARK_SURVEY seed %d FAIL: %s"), Seed, *Problem);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("LANDMARK_SURVEY %d of %d trail seeds fail"), Failed, Count);
	AddInfo(FString::Printf(TEXT("survey: %d of %d trail seeds fail"), Failed, Count));
	return true;
}

// Build time of world 1: the land and its trails (seed 7) with the planned-world bank easing off and on, median of five.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlanBuildTimeTest, "Nagara.World.Plan.BuildTime", NagaraLandPlanTestFlags)
bool FNagaraPlanBuildTimeTest::RunTest(const FString& Parameters)
{
	const FNagaraWorldLayout& W = NagaraWorlds::Get(1);
	const auto MedianMs = [&](bool bEase)
	{
		TArray<double> Ms;
		for (int32 Run = 0; Run < 5; ++Run)
		{
			FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(1);
			Spec.Trails.Seed = 7;
			Spec.Trails.bBankEase = bEase;
			const double T0 = FPlatformTime::Seconds();
			const FNagaraTerrain T = NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
			Ms.Add((FPlatformTime::Seconds() - T0) * 1000.0);
		}
		Ms.Sort();
		return Ms[2];
	};
	const double Off = MedianMs(false), On = MedianMs(true);
	const FString Line = FString::Printf(TEXT("PlanBuildTime world 1 Generate with trails, median of 5: %.0f ms with the bank easing off, %.0f ms on (easing costs %.0f ms)"), Off, On, On - Off);
	AddInfo(Line);
	UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	// a loose ceiling, not the 5.5 s budget: today's median is about 2340 ms with the easing on
	constexpr double GenerateCeilingMs = 3500.0;   // ms
	TestTrue(FString::Printf(TEXT("world 1 Generate median with the bank easing on is at most %.0f ms (%.0f)"), GenerateCeilingMs, On), On <= GenerateCeilingMs);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
