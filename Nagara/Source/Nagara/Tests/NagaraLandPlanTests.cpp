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
		FNagaraTerrainSpec Spec = NagaraWorlds::TerrainSpec();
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

#endif // WITH_DEV_AUTOMATION_TESTS
