// NAGARA - triangle hills of three sizes laid over the land, so hills hide what lies behind them.
// Design: Docs/Design/2026-11-14-handmade-pieces-map-design.md, sections 3.4 and 4.
// Plan: Docs/Plans/2026-11-14-map-pieces-part1-hills-erosion-outline.md, task 2.

#include "Misc/AutomationTest.h"
#include "NagaraTerrain.h"
#include "NagaraBiome.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraHillsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Share of the playable samples 100-400 m from the start (every 8 m) that an eye 170 cm above the start pad cannot
	 *  see. The target is 1 m above the ground there (something standing on it); water does not block the view. With
	 *  ConeDeg > 0 only the samples within that many degrees of the bearing to the goal count (logged only). */
	float HillsHiddenShare(const FNagaraTerrain& T, int32* OutTargets = nullptr, float ConeDeg = 0.f)
	{
		const FVector2D Eye2 = T.Sites[T.StartSite].Local;
		const FVector2D Ahead = (T.Sites[T.GoalSite].Local - Eye2).GetSafeNormal();
		const float ConeCos = FMath::Cos(FMath::DegreesToRadians(ConeDeg));
		const float EyeZ = NagaraTerrain::SampleHeight(T, Eye2) + 170.f;
		const float Step = T.Spec.CellSize;
		int32 Targets = 0, Hidden = 0;
		for (int32 Y = 0; Y < T.NumY; Y += 4)
		{
			for (int32 X = 0; X < T.NumX; X += 4)
			{
				const FVector2D P = T.SampleLocal(X, Y);
				const float Dist = FVector2D::Distance(P, Eye2);
				if (Dist < 10000.f || Dist > 40000.f || !T.IsPlayable(P))
				{
					continue;
				}
				if (ConeDeg > 0.f && FVector2D::DotProduct((P - Eye2) / Dist, Ahead) < ConeCos)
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
		if (OutTargets) { *OutTargets = Targets; }
		return Targets > 0 ? float(Hidden) / Targets : 0.f;
	}

	/** Steepest the hill's own height gets, over its footprint, on its steeper side and on its gentler side (degrees) */
	void HillsSteepest(const FNagaraHill& H, float& OutSteep, float& OutGentle)
	{
		OutSteep = OutGentle = 0.f;
		const FVector2D Across(-H.Crest.Y, H.Crest.X);
		const float D = 50.f;
		for (float U = -H.Radius; U <= H.Radius; U += 100.f)
		{
			for (float V = -H.Radius; V <= H.Radius; V += 100.f)
			{
				const FVector2D P = H.Centre + H.Crest * U + Across * V;
				const float DX = (NagaraTerrain::HillHeightAt(H, P + FVector2D(D, 0.f)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(D, 0.f))) / (2.f * D);
				const float DY = (NagaraTerrain::HillHeightAt(H, P + FVector2D(0.f, D)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(0.f, D))) / (2.f * D);
				const float Deg = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(DX * DX + DY * DY)));
				(V > 0.f ? OutSteep : OutGentle) = FMath::Max(V > 0.f ? OutSteep : OutGentle, Deg);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraHillsSizesTest, "Nagara.World.Hills.Sizes", NagaraHillsTestFlags)
bool FNagaraHillsSizesTest::RunTest(const FString& Parameters)
{
	// heights of the three sizes before the biome's scale (cm): small 4-8 m, medium 12-20 m, large 25-40 m
	const FVector2f Range[3] = { { 400.f, 800.f }, { 1200.f, 2000.f }, { 2500.f, 4000.f } };
	float WallMin = BIG_NUMBER, WallMax = 0.f;
	for (const int32 Level : { 1, 2, 4 })
	{
		FString Placed;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			// Hills as placed, before the rain: this test is about PlaceHills. Erosion (Task 3) wears small and medium
			// hills down on purpose; its own tests check what it must keep (large hills' walls and tops, HideView).
			FNagaraTerrainSpec AsPlaced;
			AsPlaced.bNoErosion = true;
			const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level, AsPlaced);
			// the effect, not the record: the ground at each hill's top stands about its height above the same world
			// without hills. A site's pad (in either world) flattens what is under it on purpose, so tops under a pad
			// are not counted; rivers and pit filling may still cut a few down.
			{
				FNagaraTerrainSpec Flat = AsPlaced;
				Flat.bNoHills = true;
				const FNagaraTerrain Without = NagaraTerrain::Generate(Seed, Level, Flat);
				const float Outer = T.Spec.PadRadius + T.Spec.PadBlend;
				auto UnderPad = [Outer](const FNagaraTerrain& W, const FVector2D& P)
				{
					for (const FNagaraSite& S : W.Sites) { if (FVector2D::Distance(S.Local, P) < Outer) { return true; } }
					return false;
				};
				int32 Raised = 0, Counted = 0;
				for (const FNagaraHill& H : T.Hills)
				{
					if (UnderPad(T, H.Centre) || UnderPad(Without, H.Centre)) { continue; }
					++Counted;
					Raised += NagaraTerrain::SampleHeight(T, H.Centre) - NagaraTerrain::SampleHeight(Without, H.Centre) >= 0.8f * H.Height ? 1 : 0;
				}
				if (T.Biome == ENagaraBiome::Wetlands)
				{
					// islands: a top that stands dry where the same world without hills has water
					int32 Islands = 0;
					for (const FNagaraHill& H : T.Hills)
					{
						Islands += NagaraTerrain::SampleWaterDepth(Without, H.Centre) > 0.f && NagaraTerrain::SampleWaterDepth(T, H.Centre) <= 0.f ? 1 : 0;
					}
					TestTrue(FString::Printf(TEXT("seed %d level %d: at least 80%% of the Wetlands hills are islands, dry tops in water (%d of %d)"), Seed, Level, Islands, T.Hills.Num()),
						Islands * 5 >= T.Hills.Num() * 4);
				}
				TestTrue(FString::Printf(TEXT("seed %d level %d: at least 80%% of hills clear of pads raise the ground at their top by 80%% of their height (%d of %d; %d hills)"),
					Seed, Level, Raised, Counted, T.Hills.Num()), Counted >= T.Hills.Num() / 2 && Raised * 5 >= Counted * 4);
			}
			const float Scale = NagaraBiome::Profile(T.Biome).HillScale;
			const bool bWet = T.Biome == ENagaraBiome::Wetlands;
			int32 Count[3] = { 0, 0, 0 };
			const FVector2D StartAt = T.Sites[T.StartSite].Local, GoalAt = T.Sites[T.GoalSite].Local;
			for (const FNagaraHill& H : T.Hills)
			{
				if (!TestTrue(FString::Printf(TEXT("seed %d level %d: a hill's size is 0, 1 or 2 (%d)"), Seed, Level, H.Size), H.Size <= 2)) { continue; }
				++Count[H.Size];
				const float Lo = Range[H.Size].X * Scale, Hi = Range[H.Size].Y * Scale;
				TestTrue(FString::Printf(TEXT("seed %d level %d: a size-%d hill is %.1f-%.1f m high (%.1f m)"), Seed, Level, H.Size, Lo / 100.f, Hi / 100.f, H.Height / 100.f),
					H.Height >= Lo - 1.f && H.Height <= Hi + 1.f);
				// placement rules
				TestTrue(FString::Printf(TEXT("seed %d level %d: a hill lies inside the outline by its radius (%.0f m in, radius %.0f m)"), Seed, Level,
					NagaraTerrain::SampleEdgeDistance(T, H.Centre) / 100.f, H.Radius / 100.f), NagaraTerrain::SampleEdgeDistance(T, H.Centre) >= H.Radius);
				const float ToEnd = FMath::Min(FVector2D::Distance(H.Centre, StartAt), FVector2D::Distance(H.Centre, GoalAt)) - H.Radius;
				TestTrue(FString::Printf(TEXT("seed %d level %d: a hill keeps 60 m clear of the start and the goal (%.0f m)"), Seed, Level, ToEnd / 100.f), ToEnd >= 6000.f - 1.f);
				if (H.Size == 2)
				{
					const float Line = FMath::Sqrt(FMath::PointDistToSegmentSquared(FVector(H.Centre, 0.f), FVector(StartAt, 0.f), FVector(GoalAt, 0.f)));
					TestTrue(FString::Printf(TEXT("seed %d level %d: a large hill stands within 150 m of the start-goal line (%.0f m)"), Seed, Level, Line / 100.f), Line <= 15000.f + 1.f);
				}
				// the triangle rule: small and medium hills are under 30 degrees on every side; a large hill has a wall up
				// to 50 degrees and a side under 28 that climbs it
				float Steep = 0.f, Gentle = 0.f;
				HillsSteepest(H, Steep, Gentle);
				if (H.Size < 2)
				{
					TestTrue(FString::Printf(TEXT("seed %d level %d: a size-%d hill is under 30 degrees on every side (%.1f, %.1f)"), Seed, Level, H.Size, Steep, Gentle), FMath::Max(Steep, Gentle) < 30.f);
				}
				else
				{
					TestTrue(FString::Printf(TEXT("seed %d level %d: a large hill's wall is at most 50 degrees (%.1f)"), Seed, Level, Steep), Steep <= 50.f);
					// and it reads as a wall: steeper than the hero and enemies walk
					TestTrue(FString::Printf(TEXT("seed %d level %d: a large hill's wall is at least %.0f degrees (%.1f)"), Seed, Level, T.Spec.MaxWalkSlopeDeg, Steep), Steep >= T.Spec.MaxWalkSlopeDeg);
					WallMin = FMath::Min(WallMin, Steep);
					WallMax = FMath::Max(WallMax, Steep);
					TestTrue(FString::Printf(TEXT("seed %d level %d: a large hill's gentle side is under 28 degrees (%.1f)"), Seed, Level, Gentle), Gentle < 28.f);
				}
				TestTrue(FString::Printf(TEXT("seed %d level %d: one side is steeper than the other (%.1f vs %.1f)"), Seed, Level, Steep, Gentle), Steep > Gentle);
			}
			// same-size spacing
			for (int32 i = 0; i < T.Hills.Num(); ++i)
			{
				for (int32 j = i + 1; j < T.Hills.Num(); ++j)
				{
					const FNagaraHill& A = T.Hills[i];
					const FNagaraHill& B = T.Hills[j];
					if (A.Size == B.Size)
					{
						TestTrue(FString::Printf(TEXT("seed %d level %d: two size-%d hills are 2.5 radii apart"), Seed, Level, A.Size),
							FVector2D::Distance(A.Centre, B.Centre) >= 2.5f * FMath::Max(A.Radius, B.Radius) - 1.f);
					}
				}
			}
			if (bWet)
			{
				TestTrue(FString::Printf(TEXT("seed %d level %d: the Wetlands have only small hills (islands): %d medium, %d large"), Seed, Level, Count[1], Count[2]), Count[1] == 0 && Count[2] == 0);
				TestTrue(FString::Printf(TEXT("seed %d level %d: the Wetlands have 10 or more small islands (%d)"), Seed, Level, Count[0]), Count[0] >= 10);
			}
			else
			{
				TestTrue(FString::Printf(TEXT("seed %d level %d: at least 1 large, 3 medium and 10 small hills (%d, %d, %d)"), Seed, Level, Count[2], Count[1], Count[0]),
					Count[2] >= 1 && Count[1] >= 3 && Count[0] >= 10);
			}
			// placed against wanted (26, 9 and 3 per 100 ha of playable land; small only in the Wetlands)
			int32 Inside = 0;
			for (const float E : T.EdgeDistance) { Inside += E > 0.f ? 1 : 0; }
			const float Hectares = Inside * FMath::Square(T.Spec.CellSize) / 1.0e8f;
			const int32 Want[3] = { FMath::RoundToInt(0.26f * Hectares), bWet ? 0 : FMath::RoundToInt(0.09f * Hectares), bWet ? 0 : FMath::RoundToInt(0.03f * Hectares) };
			Placed += FString::Printf(TEXT("%d: %d/%d %d/%d %d/%d  "), Seed, Count[0], Want[0], Count[1], Want[1], Count[2], Want[2]);
		}
		AddInfo(FString::Printf(TEXT("level %d hills placed/wanted small, medium, large by seed: %s"), Level, *Placed));
	}
	AddInfo(FString::Printf(TEXT("large hills' walls measured %.1f-%.1f degrees"), WallMin, WallMax));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraHillsHideTest, "Nagara.World.Hills.HideView", NagaraHillsTestFlags)
bool FNagaraHillsHideTest::RunTest(const FString& Parameters)
{
	// The owner's decision (2026-11-15): the hills hide the way ahead by structure. A large screening hill stands across
	// the straight line from the start to the goal, beyond the start's clear ground, and the ground over it rises above
	// the sight line from the start to the goal. How much of the view is hidden, with and without hills, is logged only.
	constexpr float StartClear = 6000.f; // the start's clear ground: no hill within 60 m
	constexpr float ConeDeg = 20.f;      // the way ahead, for the log
	for (const int32 Level : { 1, 3, 4 })
	{
		FString PerSeed;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			FNagaraTerrainSpec Flat;
			Flat.bNoHills = true;
			const FNagaraTerrain With = NagaraTerrain::Generate(Seed, Level);
			const FNagaraTerrain Without = NagaraTerrain::Generate(Seed, Level, Flat);
			int32 Targets = 0;
			const float HiddenWith = HillsHiddenShare(With, &Targets);
			const float HiddenWithout = HillsHiddenShare(Without);
			const float AheadWith = HillsHiddenShare(With, nullptr, ConeDeg);
			const float AheadWithout = HillsHiddenShare(Without, nullptr, ConeDeg);
			PerSeed += FString::Printf(TEXT("%d: %.1f/%.1f ahead %.1f/%.1f  "), Seed, HiddenWith * 100.f, HiddenWithout * 100.f, AheadWith * 100.f, AheadWithout * 100.f);

			// (a) a good share of the land around the start is out of sight
			TestTrue(FString::Printf(TEXT("seed %d level %d: a view is measured (%d targets)"), Seed, Level, Targets), Targets > 1000);
			TestTrue(FString::Printf(TEXT("seed %d level %d: at least 25%% of the land 100-400 m from the start is hidden (%.1f%%)"), Seed, Level, HiddenWith * 100.f), HiddenWith >= 0.25f);

			// (b) the screening hill exists and its footprint crosses the start-goal line ahead of the start, beyond the
			// start's clear ground (and not inside it)
			const FNagaraHill* Screen = nullptr;
			int32 Screens = 0;
			for (const FNagaraHill& H : With.Hills)
			{
				if (H.bScreen) { Screen = &H; ++Screens; }
			}
			if (!TestEqual(FString::Printf(TEXT("seed %d level %d: one screening hill"), Seed, Level), Screens, 1)) { continue; }
			TestEqual(FString::Printf(TEXT("seed %d level %d: the screening hill is large"), Seed, Level), int32(Screen->Size), 2);
			const FVector2D StartAt = With.Sites[With.StartSite].Local;
			const FVector2D GoalAt = With.Sites[With.GoalSite].Local;
			const float Length = FVector2D::Distance(StartAt, GoalAt);
			const FVector2D Dir = (GoalAt - StartAt) / Length;
			float CrossFrom = -1.f, CrossTo = -1.f;
			bool bInClear = false;
			for (float D = 0.f; D <= Length; D += 100.f)
			{
				if (NagaraTerrain::HillHeightAt(*Screen, StartAt + Dir * D) > 0.f)
				{
					bInClear |= D < StartClear;
					CrossFrom = CrossFrom < 0.f ? D : CrossFrom;
					CrossTo = D;
				}
			}
			TestTrue(FString::Printf(TEXT("seed %d level %d: the screening hill crosses the start-goal line ahead of the start (%.0f-%.0f m along)"), Seed, Level, CrossFrom / 100.f, CrossTo / 100.f),
				CrossFrom >= StartClear);
			TestFalse(FString::Printf(TEXT("seed %d level %d: the screening hill keeps off the start's 60 m of clear ground"), Seed, Level), bInClear);

			// (c) where the sight line from the start to the goal passes over the screening hill, the ground rises above it
			const float EyeZ = NagaraTerrain::SampleHeight(With, StartAt) + 170.f;
			const float GoalZ = NagaraTerrain::SampleHeight(With, GoalAt) + 100.f;
			float Above = -BIG_NUMBER;
			for (float D = FMath::Max(CrossFrom, 0.f); CrossFrom >= 0.f && D <= CrossTo; D += 100.f)
			{
				const FVector2D P = StartAt + Dir * D;
				if (NagaraTerrain::HillHeightAt(*Screen, P) > 0.f)
				{
					Above = FMath::Max(Above, NagaraTerrain::SampleHeight(With, P) - FMath::Lerp(EyeZ, GoalZ, D / Length));
				}
			}
			TestTrue(FString::Printf(TEXT("seed %d level %d: over the screening hill the ground rises above the sight line from the start to the goal, hiding the goal (by %.1f m)"), Seed, Level, Above / 100.f),
				Above > 0.f);
		}
		AddInfo(FString::Printf(TEXT("level %d hidden from the start, whole view with/without hills and the way ahead (20 degrees) with/without, by seed: %s"), Level, *PerSeed));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraHillsWalkTest, "Nagara.World.Hills.Walkable", NagaraHillsTestFlags)
bool FNagaraHillsWalkTest::RunTest(const FString& Parameters)
{
	// the hills must not cost the validator: at least 18 of 20 seeds per biome stay sound (the rate before hills)
	for (int32 Level = 1; Level <= 4; ++Level)
	{
		int32 Sound = 0, SoundWithout = 0;
		FString Failures;
		FNagaraTerrainSpec Flat;
		Flat.bNoHills = true;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			const FString Problem = NagaraTerrain::Validate(NagaraTerrain::Generate(Seed, Level));
			Sound += Problem.IsEmpty() ? 1 : 0;
			if (!Problem.IsEmpty()) { Failures += FString::Printf(TEXT("[seed %d: %s] "), Seed, *Problem); }
			SoundWithout += NagaraTerrain::Validate(NagaraTerrain::Generate(Seed, Level, Flat)).IsEmpty() ? 1 : 0;
		}
		AddInfo(FString::Printf(TEXT("level %d: %d of 20 sound with hills, %d without"), Level, Sound, SoundWithout));
		TestTrue(FString::Printf(TEXT("level %d: at least 18 of 20 worlds with hills validate (%d) %s"), Level, Sound, *Failures), Sound >= 18);
	}
	return true;
}

#endif
