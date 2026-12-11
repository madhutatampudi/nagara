// NAGARA - the branching trail network of the open worlds.
// Design: Docs/Design/2026-11-28-branching-trails-design.md (owner's sketch beside it).

#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "NagaraTerrain.h"
#include "NagaraWorlds.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraTrailsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** The land of layout World as the game builds it, with the trail network of TrailSeed (0: none) */
	FNagaraTerrain BuildWorld(int32 World, int32 TrailSeed)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(World);
		FNagaraTerrainSpec Spec = NagaraWorlds::WorldSpec(World);
		Spec.Trails.Seed = TrailSeed;
		return NagaraTerrain::Generate(W.TerrainSeed, W.TerrainLevel, Spec);
	}

	int32 DeepestTrail(const FNagaraTerrain& T)
	{
		int32 Deepest = 0;
		for (const FNagaraTrail& Tr : T.Trails)
		{
			Deepest = FMath::Max(Deepest, Tr.Depth);
		}
		return Deepest;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTrailsOffByDefaultTest, "Nagara.World.Trails.OffByDefault", NagaraTrailsTestFlags)
bool FNagaraTrailsOffByDefaultTest::RunTest(const FString& Parameters)
{
	// story mode, raw-seed checks and the plain layouts build with Trails.Seed 0: no network, nothing graded
	const FNagaraTerrain Story = NagaraTerrain::Generate(1, 1);
	TestEqual(TEXT("the default spec (story mode) plans no trails"), Story.Trails.Num(), 0);
	TestEqual(TEXT("the default spec keeps no trail distance map"), Story.TrailCentreDistance.Num(), 0);
	TestEqual(TEXT("with no trails every point is a long way from one"), NagaraTerrain::SampleTrailEdgeDistance(Story, FVector2D(5000.f, 0.f)), BIG_NUMBER);
	TestTrue(TEXT("no trails is valid when the network is off"), NagaraTerrain::ValidateTrails(Story).IsEmpty());
	const FNagaraTerrain Plain = BuildWorld(1, 0);
	TestEqual(TEXT("layout 1 without a trail seed plans no trails"), Plain.Trails.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTrailsDeterminismTest, "Nagara.World.Trails.Determinism", NagaraTrailsTestFlags)
bool FNagaraTrailsDeterminismTest::RunTest(const FString& Parameters)
{
	const FNagaraTerrain Plain = BuildWorld(1, 0);
	const FNagaraTerrain A = BuildWorld(1, 77);
	const FNagaraTerrain B = BuildWorld(1, 77);
	const FNagaraTerrain C = BuildWorld(1, 78);
	TestTrue(TEXT("layout 1 with trail seed 77 has a network"), A.Trails.Num() > 1);
	TestEqual(TEXT("the same trail seed gives the same number of trails"), A.Trails.Num(), B.Trails.Num());
	bool bSame = A.Trails.Num() == B.Trails.Num();
	for (int32 i = 0; bSame && i < A.Trails.Num(); ++i)
	{
		bSame = A.Trails[i].Points == B.Trails[i].Points && A.Trails[i].Parent == B.Trails[i].Parent && A.Trails[i].End == B.Trails[i].End;
	}
	TestTrue(TEXT("the same trail seed gives the same trails, point for point"), bSame);
	TestTrue(TEXT("the same trail seed gives the same graded heights"), A.Height == B.Height);
	// the trail seed matters (a world now keeps one fixed trail seed, owner 2026-12-12; endless mode will vary it)
	TestTrue(TEXT("another trail seed gives another trunk"), A.Trails.Num() > 0 && C.Trails.Num() > 0 && A.Trails[0].Points != C.Trails[0].Points);
	bool bSameSites = Plain.Sites.Num() == A.Sites.Num() && A.Sites.Num() == C.Sites.Num();
	for (int32 i = 0; bSameSites && i < A.Sites.Num(); ++i)
	{
		bSameSites = Plain.Sites[i].Local == A.Sites[i].Local && A.Sites[i].Local == C.Sites[i].Local;
	}
	TestTrue(TEXT("the sites are the same with no trails and with either trail seed (the land is drawn first)"), bSameSites);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTrailsNetworkTest, "Nagara.World.Trails.Network", NagaraTrailsTestFlags)
bool FNagaraTrailsNetworkTest::RunTest(const FString& Parameters)
{
	// every layout with its own fixed trail seed (one map per world, owner 2026-12-12) plus other seeds (kept for the
	// future endless mode): the network is sound and the land still passes
	for (int32 World = 1; World <= NagaraWorlds::Count; ++World)
	{
		for (const int32 TrailSeed : { NagaraWorlds::Get(World).TrailSeed, 11, 222, 3333, 40404 })
		{
			const double Start = FPlatformTime::Seconds();
			const FNagaraTerrain T = BuildWorld(World, TrailSeed);
			const double Ms = (FPlatformTime::Seconds() - Start) * 1000.0;
			const FString Where = FString::Printf(TEXT("layout %d (%s), trail seed %d"), World, NagaraWorlds::Get(World).Name, TrailSeed);
			const FString TrailProblem = NagaraTerrain::ValidateTrails(T);
			const FString LandProblem = NagaraTerrain::Validate(T);
			AddInfo(FString::Printf(TEXT("%s: %s; built in %.0f ms"), *Where, *NagaraTerrain::DescribeTrails(T), Ms));
			TestTrue(FString::Printf(TEXT("%s: the network is sound (%s)"), *Where, TrailProblem.IsEmpty() ? TEXT("valid") : *TrailProblem), TrailProblem.IsEmpty());
			TestTrue(FString::Printf(TEXT("%s: the land still passes the validator (%s)"), *Where, LandProblem.IsEmpty() ? TEXT("valid") : *LandProblem), LandProblem.IsEmpty());
			TestTrue(FString::Printf(TEXT("%s: trails branch off branches, at least 2 levels deep (deepest %d)"), *Where, DeepestTrail(T)), DeepestTrail(T) >= 2);
			int32 Branches = 0;
			for (const FNagaraTrail& Tr : T.Trails)
			{
				Branches += Tr.Depth == 1 ? 1 : 0;
			}
			TestTrue(FString::Printf(TEXT("%s: at least 4 branches leave the trunk (got %d)"), *Where, Branches), Branches >= 4);
			TestTrue(FString::Printf(TEXT("%s: at most 1 trunk + %d trails (got %d)"), *Where, T.Spec.Trails.MaxEnds, T.Trails.Num()), T.Trails.Num() <= 1 + T.Spec.Trails.MaxEnds);
			TestTrue(FString::Printf(TEXT("%s: the trail map marks the trunk's middle as on a trail"), *Where),
				T.Trails.Num() > 0 && NagaraTerrain::SampleTrailEdgeDistance(T, T.Trails[0].Points[T.Trails[0].Points.Num() / 2]) < 0.f);
		}
	}
	return true;
}

// Trails step 2 (Docs/Plans/2026-11-28-highland-step1-trails-mission-sites.md, task 1): rock clusters stand beside the
// trails at bends and forks, never on a tread, in water, on a steep face, by the outline or in an end's clearing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTrailsRockClustersTest, "Nagara.World.Trails.RockClusters", NagaraTrailsTestFlags)
bool FNagaraTrailsRockClustersTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("no trails, no rock clusters"), NagaraTerrain::TrailRockClusterSpots(BuildWorld(1, 0)).Num(), 0);
	for (const int32 TrailSeed : { 1, 2, 3, 3333 })
	{
		const FNagaraTerrain T = BuildWorld(1, TrailSeed);
		const FString Where = FString::Printf(TEXT("layout 1, trail seed %d"), TrailSeed);
		const TArray<FNagaraRockClusterSpot> Spots = NagaraTerrain::TrailRockClusterSpots(T);
		int32 Bends = 0, Forks = 0;
		for (const FNagaraRockClusterSpot& S : Spots)
		{
			(S.Kind == ENagaraRockSpotKind::Fork ? Forks : Bends) += 1;
		}
		AddInfo(FString::Printf(TEXT("%s: %d spots (%d forks, %d bends)"), *Where, Spots.Num(), Forks, Bends));
		TestTrue(FString::Printf(TEXT("%s: 4 to 40 spots (got %d)"), *Where, Spots.Num()), Spots.Num() >= 4 && Spots.Num() <= 40);
		TestTrue(FString::Printf(TEXT("%s: some spots at bends (got %d)"), *Where, Bends), Bends >= 1);

		const float EndClear = T.Spec.Trails.EndClearingRadius + T.Spec.Trails.EndClearingBlend;
		int32 OnTread = 0, Wet = 0, Steep = 0, Crowded = 0, InClearing = 0, BadSize = 0, OnPad = 0;
		for (int32 i = 0; i < Spots.Num(); ++i)
		{
			const FNagaraRockClusterSpot& S = Spots[i];
			OnTread += NagaraTerrain::SampleTrailEdgeDistance(T, S.Local) < 100.f ? 1 : 0;
			Wet += NagaraTerrain::SampleWaterDepth(T, S.Local) > 0.f ? 1 : 0;
			Steep += NagaraTerrain::SlopeDegAt(T, S.Local) > 35.f ? 1 : 0;
			BadSize += (S.Radius < 150.f || S.Radius > 300.f || !FMath::IsNearlyEqual(S.Outward.Size(), 1.f, 0.01f)) ? 1 : 0;
			for (int32 j = i + 1; j < Spots.Num(); ++j)
			{
				Crowded += FVector2D::Distance(S.Local, Spots[j].Local) < 1500.f ? 1 : 0;
			}
			for (const FNagaraTrail& Tr : T.Trails)
			{
				InClearing += Tr.Points.Num() > 0 && FVector2D::Distance(S.Local, Tr.Points.Last()) < EndClear ? 1 : 0;
			}
			// a site's pad holds its content (a camp, a trap, a ruin): no rocks on it (look review 2026-11-28)
			for (const FNagaraSite& Site : T.Sites)
			{
				OnPad += FVector2D::Distance(S.Local, Site.Local) < T.Spec.PadRadius ? 1 : 0;
			}
		}
		TestEqual(FString::Printf(TEXT("%s: spots on a trail's tread"), *Where), OnTread, 0);
		TestEqual(FString::Printf(TEXT("%s: spots in water"), *Where), Wet, 0);
		TestEqual(FString::Printf(TEXT("%s: spots steeper than 35 degrees"), *Where), Steep, 0);
		TestEqual(FString::Printf(TEXT("%s: pairs of spots closer than 15 m"), *Where), Crowded, 0);
		TestEqual(FString::Printf(TEXT("%s: spots inside an end's clearing"), *Where), InClearing, 0);
		TestEqual(FString::Printf(TEXT("%s: spots on a site's pad"), *Where), OnPad, 0);
		TestEqual(FString::Printf(TEXT("%s: spots with a radius outside 150-300 cm or a bad outward direction"), *Where), BadSize, 0);

		// a fork whose junction lies on a site's pad is marked by the site's own content and cannot hold rocks
		int32 Branches = 0, Marked = 0, OnPadForks = 0;
		for (const FNagaraTrail& Tr : T.Trails)
		{
			if (Tr.Parent == INDEX_NONE || Tr.Points.Num() == 0)
			{
				continue;
			}
			bool bJunctionOnPad = false;
			for (const FNagaraSite& Site : T.Sites)
			{
				bJunctionOnPad |= FVector2D::Distance(Tr.Points[0], Site.Local) < T.Spec.PadRadius;
			}
			if (bJunctionOnPad)
			{
				++OnPadForks;
				continue;
			}
			++Branches;
			for (const FNagaraRockClusterSpot& S : Spots)
			{
				if (S.Kind == ENagaraRockSpotKind::Fork && FVector2D::Distance(S.Local, Tr.Points[0]) < 1500.f)
				{
					++Marked;
					break;
				}
			}
		}
		AddInfo(FString::Printf(TEXT("%s: %d forks on a site's pad, %d of %d others marked"), *Where, OnPadForks, Marked, Branches));
		TestTrue(FString::Printf(TEXT("%s: at least 80%% of the %d forks off the pads have a cluster within 15 m (got %d)"), *Where, Branches, Marked),
			Branches > 0 && Marked * 5 >= Branches * 4);

		const TArray<FNagaraRockClusterSpot> Again = NagaraTerrain::TrailRockClusterSpots(T);
		bool bSame = Again.Num() == Spots.Num();
		for (int32 i = 0; bSame && i < Spots.Num(); ++i)
		{
			bSame = Again[i].Local == Spots[i].Local && Again[i].Radius == Spots[i].Radius && Again[i].Kind == Spots[i].Kind;
		}
		TestTrue(FString::Printf(TEXT("%s: the same land gives the same spots"), *Where), bSame);
	}
	return true;
}

// A top-down picture of a layout's trails, to compare with the owner's sketch. It writes a file, so it only runs when
// the command line carries -NagaraTrailShot (optionally -NagaraTrailWorld=N and -NagaraTrailSeed=N).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTrailsShotTest, "Nagara.World.Trails.Shot", NagaraTrailsTestFlags)
bool FNagaraTrailsShotTest::RunTest(const FString& Parameters)
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("NagaraTrailShot")))
	{
		AddWarning(TEXT("skipped: run with -NagaraTrailShot to write the picture"));
		return true;
	}
	int32 World = 1, TrailSeed = 11;
	FParse::Value(FCommandLine::Get(), TEXT("NagaraTrailWorld="), World);
	FParse::Value(FCommandLine::Get(), TEXT("NagaraTrailSeed="), TrailSeed);
	for (int32 W = (World > 0 ? World : 1); W <= (World > 0 ? World : NagaraWorlds::Count); ++W)
	{
		const FNagaraTerrain T = BuildWorld(W, TrailSeed);
		const int32 Step = FMath::Max(1, T.NumX / 1000);
		const int32 PW = T.NumX / Step, PH = T.NumY / Step;
		float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
		for (const float H : T.Height) { Lo = FMath::Min(Lo, H); Hi = FMath::Max(Hi, H); }
		const FColor TrailColour[4] = { FColor(255, 240, 150), FColor(255, 150, 40), FColor(230, 60, 40), FColor(170, 30, 120) };
		TArray<FColor> Pixels;
		Pixels.SetNumUninitialized(PW * PH);
		for (int32 PY = 0; PY < PH; ++PY)
		{
			for (int32 PX = 0; PX < PW; ++PX)
			{
				const int32 X = PX * Step, Y = PY * Step;
				const FVector2D P = T.SampleLocal(X, Y);
				// hill shading lit from the upper left, darker beyond the outline
				const float H = T.Height[T.Index(X, Y)];
				const float HX = T.Height[T.Index(FMath::Min(X + 1, T.NumX - 1), Y)] - H;
				const float HY = T.Height[T.Index(X, FMath::Min(Y + 1, T.NumY - 1))] - H;
				const float Shade = FMath::Clamp(0.55f + 0.35f * (H - Lo) / FMath::Max(Hi - Lo, 1.f) - 0.004f * (HX + HY), 0.f, 1.f);
				FLinearColor C = FLinearColor(0.32f, 0.5f, 0.3f) * (0.4f + Shade);
				if (NagaraTerrain::SlopeDegAt(T, P) >= T.Spec.MaxWalkSlopeDeg)
				{
					C = FLinearColor(0.45f, 0.42f, 0.4f) * (0.5f + Shade * 0.6f);
				}
				if (NagaraTerrain::SampleWaterDepth(T, P) > 0.f)
				{
					C = FLinearColor(0.15f, 0.35f, 0.65f);
				}
				if (!T.IsPlayable(P))
				{
					C *= 0.45f;
				}
				FColor Out = C.ToFColor(false);
				const int32 I = T.Index(X, Y);
				if (T.TrailCentreDistance.IsValidIndex(I) && T.TrailCentreDistance[I] <= T.TrailHalfWidth[I] + Step * T.Spec.CellSize)
				{
					// colour by the depth of the nearest trail: trunk pale yellow, branches orange, sub-branches red
					float Best = BIG_NUMBER;
					int32 Depth = 0;
					for (const FNagaraTrail& Tr : T.Trails)
					{
						for (int32 k = 0; k + 1 < Tr.Points.Num(); ++k)
						{
							const FVector2D AB = Tr.Points[k + 1] - Tr.Points[k];
							const float U = FMath::Clamp(FVector2D::DotProduct(P - Tr.Points[k], AB) / FMath::Max(AB.SizeSquared(), 1.f), 0.f, 1.f);
							const float D = FVector2D::Distance(P, Tr.Points[k] + AB * U) - Tr.HalfWidth;
							if (D < Best) { Best = D; Depth = Tr.Depth; }
						}
					}
					Out = Best < 600.f ? TrailColour[FMath::Clamp(Depth, 0, 3)] : FColor(250, 250, 250);
				}
				Pixels[PY * PW + PX] = Out;
			}
		}
		auto Disc = [&](const FVector2D& P, float RadiusCm, const FColor& Colour)
		{
			const int32 CX = FMath::RoundToInt(P.X / T.Spec.CellSize / Step);
			const int32 CY = FMath::RoundToInt((P.Y + T.SizeY * 0.5f) / T.Spec.CellSize / Step);
			const int32 R = FMath::Max(2, FMath::RoundToInt(RadiusCm / T.Spec.CellSize / Step));
			for (int32 DY = -R; DY <= R; ++DY)
			{
				for (int32 DX = -R; DX <= R; ++DX)
				{
					if (DX * DX + DY * DY <= R * R && CX + DX >= 0 && CY + DY >= 0 && CX + DX < PW && CY + DY < PH)
					{
						Pixels[(CY + DY) * PW + CX + DX] = Colour;
					}
				}
			}
		};
		for (const FNagaraSite& Site : T.Sites)
		{
			Disc(Site.Local, 700.f, FColor(20, 20, 20));
		}
		Disc(T.Sites[T.StartSite].Local, 1100.f, FColor(40, 220, 80));
		Disc(T.Sites[T.GoalSite].Local, 1100.f, FColor(250, 200, 20));
		for (const FNagaraTrail& Tr : T.Trails)
		{
			if (Tr.End == ENagaraTrailEnd::SideQuest) { Disc(Tr.Points.Last(), 1000.f, FColor(240, 60, 240)); }
			if (Tr.End == ENagaraTrailEnd::Dungeon) { Disc(Tr.Points.Last(), 1000.f, FColor(60, 230, 240)); }
		}
		// the planned outline as a black line (stepped at half a pixel)
		const TArray<FVector2D>& Outline = T.Spec.Plan.Outline;
		for (int32 k = 0; k < Outline.Num(); ++k)
		{
			const FVector2D A = NagaraTerrain::PlanToLocal(T, Outline[k]);
			const FVector2D B = NagaraTerrain::PlanToLocal(T, Outline[(k + 1) % Outline.Num()]);
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(A, B) / (T.Spec.CellSize * Step * 0.5f)));
			for (int32 s = 0; s <= Steps; ++s)
			{
				const FVector2D P = FMath::Lerp(A, B, float(s) / Steps);
				const int32 PXi = FMath::RoundToInt(P.X / T.Spec.CellSize / Step);
				const int32 PYi = FMath::RoundToInt((P.Y + T.SizeY * 0.5f) / T.Spec.CellSize / Step);
				if (PXi >= 0 && PYi >= 0 && PXi < PW && PYi < PH)
				{
					Pixels[PYi * PW + PXi] = FColor(0, 0, 0);
				}
			}
		}
		// the planned landmarks (PLACEHOLDER names): tower gold, circle white, waterfall cyan; world 1 only
		if (W == 1)
		{
			for (const FNagaraPlannedLandmark& Lm : T.Spec.Plan.Landmarks)
			{
				const FColor Colour = Lm.Id == ENagaraLandmarkId::Watchtower ? FColor(250, 200, 20)
					: Lm.Id == ENagaraLandmarkId::StoneCircle ? FColor(255, 255, 255) : FColor(0, 255, 255);
				Disc(NagaraTerrain::PlanToLocal(T, Lm.Spot), 6.f * T.Spec.CellSize * Step, Colour);
			}
		}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(PW, PH, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), Png);
		FString File = FPaths::ProjectSavedDir() / TEXT("Profiling") / FString::Printf(TEXT("TrailShot_W%d_S%d.png"), W, TrailSeed);
		FString OutPath;
		if (FParse::Value(FCommandLine::Get(), TEXT("NagaraTrailOut="), OutPath) && !OutPath.IsEmpty())
		{
			File = OutPath;
		}
		TestTrue(FString::Printf(TEXT("wrote %s"), *File), FFileHelper::SaveArrayToFile(Png, *File));
		AddInfo(FString::Printf(TEXT("layout %d: %s -> %s"), W, *NagaraTerrain::DescribeTrails(T), *FPaths::ConvertRelativePathToFull(File)));
	}
	return true;
}

#endif
