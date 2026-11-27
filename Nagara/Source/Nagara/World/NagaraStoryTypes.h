// NAGARA - pure types and deterministic rules for Story progression, checkpointing, death coaching, and 1-of-3 Specialist Boons.
// Draft NPC/relic/boon names are PROPOSED / PLACEHOLDER until owner review.
#pragma once

#include "CoreMinimal.h"
#include "NagaraCombatTypes.h"
#include "Math/RandomStream.h"
#include "NagaraStoryTypes.generated.h"

UENUM(BlueprintType)
enum class ENagaraPlayMode : uint8
{
	None,
	Story,
	OpenWorld
};

UENUM(BlueprintType)
enum class ENagaraBoonBranch : uint8
{
	Protector, // Guard, Block, Perfect Block, Bastion
	Scout,     // Dodge, Flank, Stagger bonus, Agility
	Worker,    // Heavy, Charge, Poise Shatter, Weight
	Scholar    // Astra energy, Finishers, Cooldowns
};

USTRUCT(BlueprintType)
struct FNagaraBoonDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") ENagaraBoonBranch Branch = ENagaraBoonBranch::Protector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") FText TagLine;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") int32 MaxRank = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") float BaseWeight = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boon") TArray<float> ValuesByRank;
};

struct FNagaraBoonDraftParams
{
	float SynergyWeightPerRank = 0.45f;
	int32 SynergyRankCap = 3;
	float EliteUpgradeBonus = 0.50f;
};

USTRUCT()
struct FNagaraStorySnapshot
{
	GENERATED_BODY()

	UPROPERTY() ENagaraPlayMode PlayMode = ENagaraPlayMode::None;
	UPROPERTY() int32 Chapter = 1;
	UPROPERTY() int32 MissionIndex = 1;
	UPROPERTY() int32 BeatIndex = 0;

	UPROPERTY() bool bHasCheckpoint = false;
	UPROPERTY() FName ActiveCheckpointId;
	UPROPERTY() FTransform CheckpointTransform = FTransform::Identity;

	UPROPERTY() bool bHasCamp = false;
	UPROPERTY() FName CampCheckpointId;
	UPROPERTY() FTransform CampTransform = FTransform::Identity;

	UPROPERTY() FText CurrentObjective;
	UPROPERTY() TSet<FName> WorldFlags;
	UPROPERTY() TSet<FName> ClearedEncounters;
	UPROPERTY() TSet<FName> CollectedRelics;
	UPROPERTY() TSet<FName> ReunitedSurvivors;
	UPROPERTY() TSet<FName> HeardLines;
	UPROPERTY() TMap<FName, int32> CheckpointDeaths;
	UPROPERTY() TMap<FName, int32> StoryBoonRanks;
};

namespace NagaraBoonRules
{
	inline const TArray<FNagaraBoonDef>& DefaultPool()
	{
		static const TArray<FNagaraBoonDef> Pool = {
			{ FName(TEXT("LightningRiposte")), ENagaraBoonBranch::Protector,
			  NSLOCTEXT("NagaraBoon", "LR_Title", "WARDEN'S COUNTER"),
			  NSLOCTEXT("NagaraBoon", "LR_Tag", "PROTECTOR · PARRY"),
			  NSLOCTEXT("NagaraBoon", "LR_Desc", "Perfect Block arcs a shock burst nearby and restores extra Astra energy."),
			  3, 10.f, { 16.f, 24.f, 34.f } },
			{ FName(TEXT("BastionEcho")), ENagaraBoonBranch::Protector,
			  NSLOCTEXT("NagaraBoon", "BE_Title", "BASTION PULSE"),
			  NSLOCTEXT("NagaraBoon", "BE_Tag", "PROTECTOR · GUARD"),
			  NSLOCTEXT("NagaraBoon", "BE_Desc", "Raising your guard emits a close-range shove that builds enemy posture."),
			  3, 10.f, { 12.f, 18.f, 26.f } },
			{ FName(TEXT("UnyieldingStance")), ENagaraBoonBranch::Protector,
			  NSLOCTEXT("NagaraBoon", "US_Title", "IRON STANCE"),
			  NSLOCTEXT("NagaraBoon", "US_Tag", "PROTECTOR · POISE"),
			  NSLOCTEXT("NagaraBoon", "US_Desc", "Reduces damage taken on block and reflects stagger onto attackers."),
			  3, 10.f, { 0.35f, 0.55f, 0.75f } },

			{ FName(TEXT("MirageSlash")), ENagaraBoonBranch::Scout,
			  NSLOCTEXT("NagaraBoon", "MS_Title", "MIRAGE EDGE"),
			  NSLOCTEXT("NagaraBoon", "MS_Tag", "SCOUT · DODGE"),
			  NSLOCTEXT("NagaraBoon", "MS_Desc", "Dodging through a strike deals a counter-cut to nearby foes."),
			  3, 10.f, { 18.f, 26.f, 36.f } },
			{ FName(TEXT("WindStep")), ENagaraBoonBranch::Scout,
			  NSLOCTEXT("NagaraBoon", "WS_Title", "PATHFINDER STRIDE"),
			  NSLOCTEXT("NagaraBoon", "WS_Tag", "SCOUT · AGILITY"),
			  NSLOCTEXT("NagaraBoon", "WS_Desc", "Increases sprint & dodge tempo across combat and trails."),
			  3, 10.f, { 0.12f, 0.22f, 0.32f } },
			{ FName(TEXT("VultureEdge")), ENagaraBoonBranch::Scout,
			  NSLOCTEXT("NagaraBoon", "VE_Title", "OPPORTUNIST STRIKE"),
			  NSLOCTEXT("NagaraBoon", "VE_Tag", "SCOUT · FLANK"),
			  NSLOCTEXT("NagaraBoon", "VE_Desc", "Boosts sword damage against staggered or flanked enemies."),
			  3, 10.f, { 0.25f, 0.40f, 0.55f } },

			{ FName(TEXT("ShatterWave")), ENagaraBoonBranch::Worker,
			  NSLOCTEXT("NagaraBoon", "SW_Title", "QUARRY BREAKER"),
			  NSLOCTEXT("NagaraBoon", "SW_Tag", "WORKER · HEAVY"),
			  NSLOCTEXT("NagaraBoon", "SW_Desc", "Charged Heavy & Earthshaker trigger a wider guard-cracking wave."),
			  3, 10.f, { 20.f, 30.f, 42.f } },
			{ FName(TEXT("SplinteringBlow")), ENagaraBoonBranch::Worker,
			  NSLOCTEXT("NagaraBoon", "SB_Title", "FELLING WEIGHT"),
			  NSLOCTEXT("NagaraBoon", "SB_Tag", "WORKER · STAGGER"),
			  NSLOCTEXT("NagaraBoon", "SB_Desc", "Heavy strikes deal bonus posture damage to break enemy guards faster."),
			  3, 10.f, { 0.35f, 0.55f, 0.75f } },
			{ FName(TEXT("HeavyMomentum")), ENagaraBoonBranch::Worker,
			  NSLOCTEXT("NagaraBoon", "HM_Title", "STEADY ANVIL"),
			  NSLOCTEXT("NagaraBoon", "HM_Tag", "WORKER · ENDURE"),
			  NSLOCTEXT("NagaraBoon", "HM_Desc", "Increases Max HP immediately and hardens defense against blows."),
			  3, 10.f, { 25.f, 45.f, 70.f } },

			{ FName(TEXT("AstraSurge")), ENagaraBoonBranch::Scholar,
			  NSLOCTEXT("NagaraBoon", "AS_Title", "ASTRA MENDING"),
			  NSLOCTEXT("NagaraBoon", "AS_Tag", "SCHOLAR · ASTRA"),
			  NSLOCTEXT("NagaraBoon", "AS_Desc", "Casting any Astra restores health and sharpens your next blows."),
			  3, 10.f, { 10.f, 16.f, 24.f } },
			{ FName(TEXT("ResonantEdge")), ENagaraBoonBranch::Scholar,
			  NSLOCTEXT("NagaraBoon", "RE_Title", "RESONANT STEEL"),
			  NSLOCTEXT("NagaraBoon", "RE_Tag", "SCHOLAR · FLOW"),
			  NSLOCTEXT("NagaraBoon", "RE_Desc", "Landing sword hits and blocks builds Astra energy significantly faster."),
			  3, 10.f, { 0.35f, 0.65f, 1.00f } },
			{ FName(TEXT("ConductiveField")), ENagaraBoonBranch::Scholar,
			  NSLOCTEXT("NagaraBoon", "CF_Title", "QUICKENED SIGN"),
			  NSLOCTEXT("NagaraBoon", "CF_Tag", "SCHOLAR · TEMPO"),
			  NSLOCTEXT("NagaraBoon", "CF_Desc", "Reduces Astra cooldowns across all four slots."),
			  3, 10.f, { 0.15f, 0.25f, 0.35f } },
		};
		return Pool;
	}

	inline const FNagaraBoonDef* FindDef(FName Id, const TArray<FNagaraBoonDef>& Pool = DefaultPool())
	{
		return Pool.FindByPredicate([Id](const FNagaraBoonDef& D) { return D.Id == Id; });
	}

	inline float GetValue(FName Id, int32 Rank, float DefaultVal = 0.f, const TArray<FNagaraBoonDef>& Pool = DefaultPool())
	{
		if (Rank <= 0) { return DefaultVal; }
		const FNagaraBoonDef* D = FindDef(Id, Pool);
		if (!D || D->ValuesByRank.Num() == 0) { return DefaultVal; }
		return D->ValuesByRank[FMath::Clamp(Rank - 1, 0, D->ValuesByRank.Num() - 1)];
	}

	inline int32 CountBranchRanks(ENagaraBoonBranch Branch, const TMap<FName, int32>& OwnedRanks, const TArray<FNagaraBoonDef>& Pool = DefaultPool())
	{
		int32 Sum = 0;
		for (const auto& KV : OwnedRanks)
		{
			if (KV.Value > 0)
			{
				if (const FNagaraBoonDef* D = FindDef(KV.Key, Pool))
				{
					if (D->Branch == Branch) { Sum += KV.Value; }
				}
			}
		}
		return Sum;
	}

	inline float ComputeWeight(const FNagaraBoonDef& Def, int32 CurrentRank, int32 BranchRankSum, bool bEliteSource, const FNagaraBoonDraftParams& Params = FNagaraBoonDraftParams())
	{
		if (CurrentRank >= Def.MaxRank)
		{
			return 0.f;
		}
		const float Syn = 1.f + Params.SynergyWeightPerRank * float(FMath::Min(BranchRankSum, Params.SynergyRankCap));
		const float Upg = (bEliteSource && CurrentRank > 0) ? (1.f + Params.EliteUpgradeBonus) : 1.f;
		return FMath::Max(0.f, Def.BaseWeight) * Syn * Upg;
	}

	inline TArray<FName> RollDraft(const TArray<FNagaraBoonDef>& Pool, const TMap<FName, int32>& OwnedRanks, bool bEliteSource, FRandomStream& Rng, int32 NumChoices = 3, const FNagaraBoonDraftParams& Params = FNagaraBoonDraftParams())
	{
		TArray<FName> Out;
		struct FCand { FName Id; float Weight; };
		TArray<FCand> Eligible;
		for (const FNagaraBoonDef& D : Pool)
		{
			const int32 CurRank = OwnedRanks.Contains(D.Id) ? OwnedRanks[D.Id] : 0;
			const int32 BranchSum = CountBranchRanks(D.Branch, OwnedRanks, Pool);
			const float W = ComputeWeight(D, CurRank, BranchSum, bEliteSource, Params);
			if (W > 0.f)
			{
				Eligible.Add({ D.Id, W });
			}
		}
		while (Out.Num() < NumChoices && Eligible.Num() > 0)
		{
			float TotalW = 0.f;
			for (const FCand& C : Eligible) { TotalW += C.Weight; }
			const float Pick = Rng.FRandRange(0.f, FMath::Max(TotalW, KINDA_SMALL_NUMBER));
			float Accum = 0.f;
			int32 Chosen = 0;
			for (int32 i = 0; i < Eligible.Num(); ++i)
			{
				Accum += Eligible[i].Weight;
				if (Pick <= Accum || i == Eligible.Num() - 1)
				{
					Chosen = i;
					break;
				}
			}
			Out.Add(Eligible[Chosen].Id);
			Eligible.RemoveAtSwap(Chosen);
		}
		return Out;
	}
}

namespace NagaraStoryRules
{
	/** True if a new checkpoint advance supersedes CurrentMission/CurrentBeat cleanly (no silent backtracking). */
	inline bool ShouldAdvanceCheckpoint(int32 CurrentMission, int32 CurrentBeat, int32 NewMission, int32 NewBeat, bool bHasCurrent, bool bAllowRevisit = false)
	{
		if (!bHasCurrent || bAllowRevisit)
		{
			return true;
		}
		return (NewMission > CurrentMission) || (NewMission == CurrentMission && NewBeat >= CurrentBeat);
	}

	/** Actionable, non-repeating coaching cue after defeat (never reveals loop lore in Story Mode). */
	inline FText PickDeathCoachingTip(ENagaraPlayMode Mode, ENagaraHitResult FatalResult, bool bWasGuardBreak, bool bWasSideHit, float RemainingAstraEnergy, bool bWasTrap)
	{
		if (bWasTrap)
		{
			return NSLOCTEXT("NagaraTip", "Trap", "Watch floor plates and swinging weights before committing to a sprint.");
		}
		if (bWasGuardBreak || FatalResult == ENagaraHitResult::GuardBroken)
		{
			return NSLOCTEXT("NagaraTip", "RedBreak", "Red-glowing swings shatter blocks — dodge sideways instead of holding guard.");
		}
		if (bWasSideHit)
		{
			return NSLOCTEXT("NagaraTip", "Flank", "Struck outside your guard cone — keep attackers in view or dodge when flanked.");
		}
		if (Mode == ENagaraPlayMode::OpenWorld && RemainingAstraEnergy >= 40.f)
		{
			return NSLOCTEXT("NagaraTip", "AstraUnused", "Your Astra energy was full — cast Vajra Breaker or Divine Bastion to break pressure.");
		}
		return NSLOCTEXT("NagaraTip", "Parry", "Tap Block just as a gold-flashing swing arrives to trigger a Perfect Block and Riposte.");
	}
}
