// NAGARA - biome map generation tests: the journey's order, transitions between biomes, and sound ends.
// Design: Docs/Design/2026-11-14-biome-map-generation-design.md

#include "Misc/AutomationTest.h"
#include "NagaraBiome.h"
#include "NagaraTerrain.h"
#include "NagaraMapGenerator.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraBiomeTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	float MedianOnRing(const FNagaraTerrain& T, const FVector2D& C, float Radius)
	{
		TArray<float> H;
		for (int32 k = 0; k < 32; ++k)
		{
			const float A = 2.f * PI * k / 32;
			H.Add(NagaraTerrain::SampleHeight(T, C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Radius));
		}
		H.Sort();
		return H[H.Num() / 2];
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeOrderTest, "Nagara.World.Biome.Order", NagaraBiomeTestFlags)
bool FNagaraBiomeOrderTest::RunTest(const FString& Parameters)
{
	using B = ENagaraBiome;
	const B Expected[] = { B::Highland, B::Wetlands, B::Riverlands, B::Deepwood, B::Highland, B::Wetlands, B::Riverlands, B::Deepwood };
	for (int32 Level = 1; Level <= 8; ++Level)
	{
		TestEqual(FString::Printf(TEXT("level %d biome"), Level), int32(NagaraBiome::ForLevel(Level)), int32(Expected[Level - 1]));
	}
	TestFalse(TEXT("nothing follows a Deepwood (the forest's edge before the Nagara)"), NagaraBiome::Next(B::Deepwood).IsSet());
	TestEqual(TEXT("Highland leads into Wetlands"), int32(NagaraBiome::Next(B::Highland).Get(B::Deepwood)), int32(B::Wetlands));
	TestFalse(TEXT("level 1 carries nothing in"), NagaraBiome::Previous(1).IsSet());
	TestFalse(TEXT("level 5 (Highland again) starts fresh"), NagaraBiome::Previous(5).IsSet());
	TestEqual(TEXT("level 6 carries the Highland in"), int32(NagaraBiome::Previous(6).Get(B::Deepwood)), int32(B::Highland));
	const FNagaraTerrain W = NagaraTerrain::Generate(42, 2);
	TestEqual(TEXT("a level-2 world is Wetlands"), int32(W.Biome), int32(B::Wetlands));
	TestTrue(TEXT("Wetlands holds about 60% of the standard camps"), W.Spec.NumCamp == 24);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeBlendTest, "Nagara.World.Biome.Blend", NagaraBiomeTestFlags)
bool FNagaraBiomeBlendTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		for (int32 Level : { 1, 2, 4 })
		{
			const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level);
			float MaxFarOutside = 0.f, MinAtEdge = 1.f, MinNear = 0.f, MaxAbs = 0.f;
			for (int32 Y = 0; Y < T.NumY; Y += 5)
			{
				for (int32 X = 0; X < T.NumX; X += 5)
				{
					const float B = T.BiomeBlend[T.Index(X, Y)];
					const float Lx = X * T.Spec.CellSize;
					MaxAbs = FMath::Max(MaxAbs, FMath::Abs(B));
					if (Lx < T.SizeX - NagaraTerrain::BlendFar - 6000.f) { MaxFarOutside = FMath::Max(MaxFarOutside, B); }
				}
				MinAtEdge = FMath::Min(MinAtEdge, T.BiomeBlend[T.Index(T.NumX - 1, Y)]);
				MinNear = FMath::Min(MinNear, T.BiomeBlend[T.Index(0, Y)]);
			}
			if (Level == 4)
			{
				// a Deepwood carries the Riverlands in at its start, but blends into nothing at its far end
				float MaxPositive = 0.f;
				for (const float B : T.BiomeBlend) { MaxPositive = FMath::Max(MaxPositive, B); }
				TestTrue(FString::Printf(TEXT("seed %d level 4: no blend toward a next biome (max %.2f)"), Seed, MaxPositive), MaxPositive == 0.f);
				TestTrue(FString::Printf(TEXT("seed %d level 4: the Riverlands is carried in at the start (min %.2f)"), Seed, MinNear), MinNear < -0.95f);
				continue;
			}
			TestTrue(FString::Printf(TEXT("seed %d level %d: no blend more than 250 m (+ wobble) from the far end (max %.2f)"), Seed, Level, MaxFarOutside), MaxFarOutside <= 0.f);
			TestTrue(FString::Printf(TEXT("seed %d level %d: the blend reaches 1 at the far edge (min %.2f)"), Seed, Level, MinAtEdge), MinAtEdge > 0.95f);
			if (Level == 1)
			{
				TestTrue(FString::Printf(TEXT("seed %d: level 1 carries nothing in at its start"), Seed), MinNear == 0.f);
			}
			else
			{
				TestTrue(FString::Printf(TEXT("seed %d level %d: the previous biome is carried in at the start (min %.2f)"), Seed, Level, MinNear), MinNear < -0.95f);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeEndsSoundTest, "Nagara.World.Biome.EndsSound", NagaraBiomeTestFlags)
bool FNagaraBiomeEndsSoundTest::RunTest(const FString& Parameters)
{
	for (int32 Level = 1; Level <= 4; ++Level)
	{
		int32 Bad = 0;
		FString Notes;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level);
			for (const int32 S : { T.StartSite, T.GoalSite })
			{
				const FVector2D P = T.Sites[S].Local;
				const bool bDry = NagaraTerrain::SampleWaterDepth(T, P) <= 0.f;
				const bool bFlat = NagaraTerrain::SlopeDegAt(T, P) < 10.f;
				if (!bDry || !bFlat) { ++Bad; Notes += FString::Printf(TEXT("[seed %d site %d dry %d flat %d] "), Seed, S, bDry, bFlat); }
			}
			// the goal stands on a knoll: its pad well above the ground around it
			const float Lift = T.Sites[T.GoalSite].Height - MedianOnRing(T, T.Sites[T.GoalSite].Local, 8000.f);
			if (Lift < 300.f) { ++Bad; Notes += FString::Printf(TEXT("[seed %d goal only %.0f cm above its surroundings] "), Seed, Lift); }
		}
		TestEqual(FString::Printf(TEXT("level %d (%s): start and goal dry and flat, goal raised, on 20 seeds. %s"), Level, NagaraBiome::Profile(NagaraBiome::ForLevel(Level)).Name, *Notes), Bad, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeHighlandTest, "Nagara.World.Biome.Highland", NagaraBiomeTestFlags)
bool FNagaraBiomeHighlandTest::RunTest(const FString& Parameters)
{
	int32 Invalid = 0;
	FString Failures;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed, 1);
		const float Half = T.SizeY * 0.5f;
		// the valley's middle height, from its central band
		TArray<float> Valley;
		for (int32 Y = 0; Y < T.NumY; Y += 6)
		{
			for (int32 X = 0; X < T.NumX; X += 6)
			{
				if (FMath::Abs(T.SampleLocal(X, Y).Y) < Half * 0.4f) { Valley.Add(T.Height[T.Index(X, Y)]); }
			}
		}
		Valley.Sort();
		const float Median = Valley[Valley.Num() / 2];
		// each long side reaches 60 m above the valley along the main stretch of the level
		for (const float Side : { -1.f, 1.f })
		{
			int32 Stretches = 0, Tall = 0;
			for (float Lx = T.SizeX * 0.1f; Lx < T.SizeX * 0.7f; Lx += 10000.f)
			{
				float Top = -BIG_NUMBER;
				for (float D = 0.f; D <= 10000.f; D += 200.f)
				{
					Top = FMath::Max(Top, NagaraTerrain::SampleHeight(T, FVector2D(Lx, Side * (Half - D))));
				}
				++Stretches;
				Tall += Top - Median >= 6000.f ? 1 : 0;
			}
			TestTrue(FString::Printf(TEXT("seed %d: mountains along side %+.0f reach 60 m above the valley in %d of %d stretches (want 80%%)"), Seed, Side, Tall, Stretches), Tall * 5 >= Stretches * 4);
		}
		// the valley interior stays walkable
		int32 Inner = 0, Gentle = 0, WetWalls = 0;
		for (int32 Y = 0; Y < T.NumY; Y += 3)
		{
			for (int32 X = 0; X < T.NumX; X += 3)
			{
				const FVector2D L = T.SampleLocal(X, Y);
				if (NagaraTerrain::SampleWaterDepth(T, L) > 0.f)
				{
					WetWalls += NagaraTerrain::SlopeDegAt(T, L) >= T.Spec.MaxWalkSlopeDeg ? 1 : 0;
					continue;
				}
				if (FMath::Abs(L.Y) < Half - 26000.f)
				{
					++Inner;
					Gentle += NagaraTerrain::ClassifyGround(T, L) == NagaraTerrain::EGround::Walk ? 1 : 0;
				}
			}
		}
		TestTrue(FString::Printf(TEXT("seed %d: 85%% of the valley interior is walkable (got %.1f%%)"), Seed, 100.f * Gentle / FMath::Max(Inner, 1)), Gentle * 100 >= Inner * 85);
		TestEqual(FString::Printf(TEXT("seed %d: no water on a wall"), Seed), WetWalls, 0);
		const FString Problem = NagaraTerrain::Validate(T);
		if (!Problem.IsEmpty())
		{
			++Invalid;
			Failures += FString::Printf(TEXT("[seed %d: %s] "), Seed, *Problem);
		}
	}
	// The validator rejects a world it finds unsound and the seed pool keeps only sound seeds, so a rare rejected
	// world is the system working. 18 of 20 must pass. (Seed 14's two mountain pits, C17, now lie beyond the world's
	// outline under its bank, out of reach, so it validates; the pit filling itself is unchanged.)
	TestTrue(FString::Printf(TEXT("at least 18 of 20 Highland worlds validate (%d rejected) %s"), Invalid, *Failures), Invalid <= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeTrapsTest, "Nagara.World.Biome.Traps", NagaraBiomeTestFlags)
bool FNagaraBiomeTrapsTest::RunTest(const FString& Parameters)
{
	// pits are filled during generation; a world where some survive must be rejected by the validator (C17)
	int32 Trapped = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		const FNagaraTerrain W = NagaraTerrain::Generate(Seed, 1);
		if (NagaraTerrain::FindTrapPockets(W) > 0)
		{
			++Trapped;
			TestTrue(FString::Printf(TEXT("seed %d keeps a trap pocket and the validator rejects it"), Seed), NagaraTerrain::Validate(W).Contains(TEXT("trap")));
		}
	}
	TestTrue(FString::Printf(TEXT("at most 1 of 20 Highland worlds keeps a trap pocket (got %d)"), Trapped), Trapped <= 1);

	// a planted 20 x 20 m hole, 8 m deep, on walkable ground clear of every site: it must be found
	FNagaraTerrain T = NagaraTerrain::Generate(3, 1);
	FVector2D C = T.Sites[T.StartSite].Local + FVector2D(6000.f, 0.f);
	for (float Lx = T.SizeX * 0.15f; Lx < T.SizeX * 0.6f; Lx += 1000.f)
	{
		const FVector2D Try(Lx, 0.f);
		bool bClear = NagaraTerrain::ClassifyGround(T, Try) == NagaraTerrain::EGround::Walk && NagaraTerrain::SampleWaterDepth(T, Try) <= 0.f;
		for (const FNagaraSite& S : T.Sites) { bClear &= FVector2D::Distance(S.Local, Try) > 5000.f; }
		if (bClear) { C = Try; break; }
	}
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D D = T.SampleLocal(X, Y) - C;
			if (FMath::Abs(D.X) <= 1000.f && FMath::Abs(D.Y) <= 1000.f)
			{
				T.Height[T.Index(X, Y)] -= 800.f;
			}
		}
	}
	TestTrue(TEXT("a planted pit is found as a trap"), NagaraTerrain::FindTrapPockets(T) >= 1);
	const FString Problem = NagaraTerrain::Validate(T);
	TestTrue(FString::Printf(TEXT("and fails validation as a trap (%s)"), *Problem), Problem.Contains(TEXT("trap")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeWetlandsTest, "Nagara.World.Biome.Wetlands", NagaraBiomeTestFlags)
bool FNagaraBiomeWetlandsTest::RunTest(const FString& Parameters)
{
	int32 Invalid = 0;
	FString Failures;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed, 2);
		// inside the biome (away from the bands where it dries toward its neighbours)
		int32 Land = 0, Wet = 0, Wadeable = 0;
		float WorstStep = 0.f;
		for (int32 Y = 0; Y < T.NumY; Y += 2)
		{
			for (int32 X = 0; X + 2 < T.NumX; X += 2)
			{
				const int32 I = T.Index(X, Y);
				const float D = NagaraTerrain::SampleWaterDepth(T, T.SampleLocal(X, Y));
				WorstStep = FMath::Max(WorstStep, FMath::Abs(D - NagaraTerrain::SampleWaterDepth(T, T.SampleLocal(X + 1, Y))));
				// inner land: inside the biome and inside the world's outline (beyond it lies the deep water that closes
				// the Wetlands, not land)
				if (FMath::Abs(T.BiomeBlend[I]) > 0.2f || !T.IsPlayable(T.SampleLocal(X, Y)))
				{
					continue;
				}
				++Land;
				if (D > 0.f)
				{
					++Wet;
					Wadeable += D <= T.Spec.WadeDepth ? 1 : 0;
				}
			}
		}
		const float WetShare = float(Wet) / FMath::Max(Land, 1);
		TestTrue(FString::Printf(TEXT("seed %d: 30-50%% of the inner land is water (got %.0f%%)"), Seed, WetShare * 100.f), WetShare >= 0.3f && WetShare <= 0.5f);
		TestTrue(FString::Printf(TEXT("seed %d: over 80%% of the water can be waded (got %.0f%%)"), Seed, 100.f * Wadeable / FMath::Max(Wet, 1)), Wadeable * 10 > Wet * 8);
		TestTrue(FString::Printf(TEXT("seed %d: depth changes gently (worst %.0f cm between samples)"), Seed, WorstStep), WorstStep <= 80.f);
		int32 WetSites = 0;
		for (const FNagaraSite& S : T.Sites) { WetSites += NagaraTerrain::SampleWaterDepth(T, S.Local) > 0.f ? 1 : 0; }
		TestEqual(FString::Printf(TEXT("seed %d: every site on dry ground"), Seed), WetSites, 0);
		TestTrue(FString::Printf(TEXT("seed %d: about 60%% of the standard sites (%d)"), Seed, T.Sites.Num()), T.Sites.Num() >= 90 && T.Sites.Num() <= 115);
		const FString Problem = NagaraTerrain::Validate(T);
		if (!Problem.IsEmpty()) { ++Invalid; Failures += FString::Printf(TEXT("[seed %d: %s] "), Seed, *Problem); }
	}
	TestTrue(FString::Printf(TEXT("at least 18 of 20 Wetlands worlds validate (%d rejected) %s"), Invalid, *Failures), Invalid <= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeSeamTest, "Nagara.World.Biome.Seam", NagaraBiomeTestFlags)
bool FNagaraBiomeSeamTest::RunTest(const FString& Parameters)
{
	// where a Highland turns into the Wetlands, the mountain walls have faded before any water begins
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		const FNagaraTerrain T = NagaraTerrain::Generate(Seed, 1);
		int32 Close = 0;
		for (int32 Y = 0; Y < T.NumY; Y += 3)
		{
			for (int32 X = 0; X < T.NumX; X += 3)
			{
				const FVector2D L = T.SampleLocal(X, Y);
				if (T.BiomeBlend[T.Index(X, Y)] <= 0.f || NagaraTerrain::SampleWaterDepth(T, L) <= 0.f)
				{
					continue;
				}
				for (float A = 0.f; A < 360.f; A += 45.f)
				{
					const FVector2D Q = L + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * 3000.f;
					Close += NagaraTerrain::ClassifyGround(T, Q) == NagaraTerrain::EGround::Wall ? 1 : 0;
				}
			}
		}
		TestEqual(FString::Printf(TEXT("seed %d: no mountain wall within 30 m of water in the Highland's far band"), Seed), Close, 0);
		// and the Wetlands begin dry where the Highland is carried in
		const FNagaraTerrain W = NagaraTerrain::Generate(Seed, 2);
		// every playable sample where the Highland is still carried in (blend under -0.5): the outline closes round
		// behind the start, and beyond it is the deep water that closes the Wetlands, not land
		int32 WetAtStart = 0, Checked = 0;
		for (int32 Y = 0; Y < W.NumY; Y += 4)
		{
			for (int32 X = 0; X < W.NumX / 4; X += 2)
			{
				const FVector2D P = W.SampleLocal(X, Y);
				if (W.IsPlayable(P) && W.BiomeBlend[W.Index(X, Y)] < -0.5f)
				{
					++Checked;
					WetAtStart += NagaraTerrain::SampleWaterDepth(W, P) > 0.f ? 1 : 0;
				}
			}
		}
		TestTrue(FString::Printf(TEXT("seed %d: the Wetlands' first metres are checked at 20 samples or more (%d)"), Seed, Checked), Checked >= 20);
		TestEqual(FString::Printf(TEXT("seed %d: the Wetlands' first metres are dry ground"), Seed), WetAtStart, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeLongerLevelsTest, "Nagara.World.Biome.LongerLevels", NagaraBiomeTestFlags)
bool FNagaraBiomeLongerLevelsTest::RunTest(const FString& Parameters)
{
	// a second-round Highland is 240 m longer; its blend still covers only the last 250 m
	const FNagaraTerrain T = NagaraTerrain::Generate(9, 5);
	TestEqual(TEXT("level 5 is a Highland"), int32(T.Biome), int32(ENagaraBiome::Highland));
	TestEqual(TEXT("level 5 is 2040 m long"), T.SizeX, 204000.f);
	float FirstBlend = T.SizeX;
	for (int32 X = 0; X < T.NumX; ++X)
	{
		if (T.BiomeBlend[T.Index(X, T.NumY / 2)] > 0.f) { FirstBlend = X * T.Spec.CellSize; break; }
	}
	TestTrue(FString::Printf(TEXT("the blend begins within the last 250 m (+ wobble): at %.0f m of %.0f m"), FirstBlend / 100.f, T.SizeX / 100.f),
		FirstBlend >= T.SizeX - NagaraTerrain::BlendFar - 6000.f);
	TestTrue(TEXT("level 5 validates"), NagaraTerrain::Validate(T).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBiomeGroundMatTest, "Nagara.World.Biome.GroundMaterial", NagaraBiomeTestFlags)
bool FNagaraBiomeGroundMatTest::RunTest(const FString&)
{
	// each biome gets its own entry of the list; a missing or empty entry falls back to the single material
	UMaterialInterface* Fallback = UMaterial::GetDefaultMaterial(MD_Surface);
	TArray<TObjectPtr<UMaterialInterface>> Mats;
	for (int32 i = 0; i < 4; ++i) { Mats.Add(NewObject<UMaterial>()); }
	for (int32 i = 0; i < 4; ++i)
	{
		TestTrue(FString::Printf(TEXT("biome %d picks its own material"), i), ANagaraMapGenerator::PickBiomeMaterial(Mats, i, Fallback) == Mats[i].Get());
	}
	Mats[2] = nullptr;
	TestTrue(TEXT("an empty entry falls back"), ANagaraMapGenerator::PickBiomeMaterial(Mats, 2, Fallback) == Fallback);
	TestTrue(TEXT("an index past the list falls back"), ANagaraMapGenerator::PickBiomeMaterial(Mats, 7, Fallback) == Fallback);
	TestTrue(TEXT("an empty list falls back"), ANagaraMapGenerator::PickBiomeMaterial(TArray<TObjectPtr<UMaterialInterface>>(), 0, Fallback) == Fallback);
	return true;
}

#endif
