// NAGARA - biome map generation tests: the journey's order, transitions between biomes, and sound ends.
// Design: Docs/Design/2026-11-14-biome-map-generation-design.md

#include "Misc/AutomationTest.h"
#include "NagaraBiome.h"
#include "NagaraTerrain.h"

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

#endif
