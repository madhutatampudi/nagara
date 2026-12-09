// NAGARA - Diablo-style gear for world 1 (design Docs/Design/2026-11-28-highland-missions-loot-cave-design.md, approved by
// the owner 2026-11-28; picks of 2026-11-30 in Docs/Decisions.md: tier colours, the first three legendary powers, three
// affix paths). Pure rules: no world access, unit tested (Nagara.Loot.*). Numbers are PROPOSED until the owner plays them;
// set and legendary names are PLACEHOLDER. Plan: Docs/Plans/2026-11-30-loot-core-plan.md

#pragma once

#include "CoreMinimal.h"
#include "NagaraLoot.generated.h"

UENUM(BlueprintType)
enum class ENagaraGearSlot : uint8 { Weapon, Armour, Helm, Amulet, Ring, Count UMETA(Hidden) };

UENUM(BlueprintType)
enum class ENagaraGearTier : uint8 { Common, Magic, Rare, Legendary, Set, Count UMETA(Hidden) };

/** The 13 affixes of the design. Values are percent, except Poise (points) and PerfectBlockWindow (milliseconds). */
UENUM(BlueprintType)
enum class ENagaraAffix : uint8
{
	Damage, MaxHealth, Poise, AstraCharge, AstraDamage, CritChance, CritDamage, Lifesteal, BlockReduction, PerfectBlockWindow,
	DodgeCost, MoveSpeed, PotionHealing, Count UMETA(Hidden)
};

/** Three build paths (2026-11-30): Guardian (block, poise, perfect block, health), Astra-weaver (Astras, potions),
 *  Duelist (damage, crit, dodge, speed, lifesteal) */
UENUM(BlueprintType)
enum class ENagaraAffixPath : uint8 { Guardian, AstraWeaver, Duelist, Count UMETA(Hidden) };

/** Legendary powers (PLACEHOLDER names, 2026-11-30): Executioner's Oath (an execution refills Astra and heals), Breaker's
 *  Weight (heavier posture damage from heavies, lighter lights), Astra Weave (an Astra right after a perfect block is free) */
UENUM(BlueprintType)
enum class ENagaraLegendary : uint8 { None, ExecutionersOath, BreakersWeight, AstraWeave, Count UMETA(Hidden) };

/** Who made a piece (PLACEHOLDER names, proposed 2026-12-01). The maker leans the affixes and gives the gear screen one line.
 *  Rootborn pieces never roll Astra affixes: whether the forest is a source of Astra is still OPEN. */
UENUM(BlueprintType)
enum class ENagaraGearMaker : uint8 { Kingdom, SaltCompany, AshVow, Tollkeeper, Rootborn, Count UMETA(Hidden) };

UENUM(BlueprintType)
enum class ENagaraDropSource : uint8 { Normal, Elite, Bounty, Cache, Boss };

USTRUCT(BlueprintType)
struct FNagaraAffixRoll
{
	GENERATED_BODY()
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") ENagaraAffix Affix = ENagaraAffix::Damage;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") float Value = 0.f;
};

/** One piece of gear. A USTRUCT so the profile save keeps it. Id 0 = no item. */
USTRUCT(BlueprintType)
struct FNagaraGearItem
{
	GENERATED_BODY()
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") int32 Id = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") ENagaraGearSlot Slot = ENagaraGearSlot::Weapon;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") ENagaraGearTier Tier = ENagaraGearTier::Common;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") int32 ItemLevel = 1;
	/** The slot's main stat(s), stored as affix rolls (a helm has two: health and poise) */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") TArray<FNagaraAffixRoll> Main;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") TArray<FNagaraAffixRoll> Affixes;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") ENagaraLegendary Legendary = ENagaraLegendary::None;
	/** PLACEHOLDER maker. Defaults to Kingdom so an older save still reads. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") ENagaraGearMaker Maker = ENagaraGearMaker::Kingdom;
	/** Set pieces: which set (0, 1) and which piece (0..3); -1 for none */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") int32 SetId = -1;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Loot") int32 SetPiece = -1;

	bool IsValid() const { return Id != 0; }
};

/** The worn gear added up, with the design's caps applied. Percent unless noted. */
USTRUCT(BlueprintType)
struct FNagaraGearStats
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category="Loot") TArray<float> Values;   // indexed by ENagaraAffix
	float Get(ENagaraAffix A) const { return Values.IsValidIndex(int32(A)) ? Values[int32(A)] : 0.f; }
};

/** Loot numbers (PROPOSED). Drop odds are the design's table; caps keep world 1 enemies a threat. */
USTRUCT(BlueprintType)
struct FNagaraLootTuning
{
	GENERATED_BODY()
	/** Chance a normal enemy drops gear */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float NormalDropChance = 0.12f;
	/** Each affix range grows by this share per item level above 1 (0.12 = +12% per level) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float AffixGrowthPerLevel = 0.12f;
	/** Caps on the worn total: damage %, health %, crit chance %, lifesteal %, move speed %, dodge cost %, perfect block ms */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapDamage = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapHealth = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapCritChance = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapLifesteal = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapMoveSpeed = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapDodgeCost = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") float CapPerfectBlockMs = 120.f;
};

namespace NagaraLoot
{
	constexpr int32 SlotCount = int32(ENagaraGearSlot::Count);
	constexpr int32 AffixCountAll = int32(ENagaraAffix::Count);
	constexpr int32 SetCount = 2;
	constexpr int32 PiecesPerSet = 4;

	/** Tier odds for a source, in tier order (sums to 1). Bounty uses the elite odds for its extra roll. */
	NAGARA_API TArray<float> TierOdds(ENagaraDropSource Source);
	NAGARA_API ENagaraGearTier RollTier(ENagaraDropSource Source, FRandomStream& Rng);
	/** How many affixes a tier rolls (Magic 1-2, Rare 3-4) */
	NAGARA_API int32 AffixCount(ENagaraGearTier Tier, FRandomStream& Rng);
	/** The value range of an affix at an item level (grows with the level) */
	NAGARA_API FVector2D AffixRange(ENagaraAffix Affix, int32 ItemLevel, const FNagaraLootTuning& T);
	NAGARA_API ENagaraAffixPath PathOf(ENagaraAffix Affix);
	/** The set's path: set 0 Guardian, set 1 Astra-weaver */
	NAGARA_API ENagaraAffixPath SetPath(int32 SetId);
	/** The slot a set piece goes in: pieces 0..3 = armour, helm, amulet, ring */
	NAGARA_API ENagaraGearSlot SetPieceSlot(int32 Piece);
	/** Bad-luck protection: a piece of the incomplete set with the most pieces owned, never one already owned.
	 *  OwnedMask holds 4 bits per set (bit Piece of set S at S * 4 + Piece). Returns false when every set is complete. */
	NAGARA_API bool PickSetPiece(uint32 OwnedMask, FRandomStream& Rng, int32& OutSet, int32& OutPiece);
	/** One item of a given tier (Set: a piece picked with PickSetPiece). Source chooses the maker. */
	NAGARA_API FNagaraGearItem RollItem(ENagaraGearTier Tier, int32 ItemLevel, uint32 OwnedSetMask, int32& NextId, FRandomStream& Rng,
		const FNagaraLootTuning& T, ENagaraDropSource Source = ENagaraDropSource::Normal);
	/** Which powers the worn list actually carries (a power works once, however many copies are worn) */
	struct FNagaraWornPowers
	{
		bool bExecutionersOath = false;
		bool bBreakersWeight = false;
		bool bAstraWeave = false;
	};
	NAGARA_API FNagaraWornPowers PowersOf(const TArray<FNagaraGearItem>& Worn);
	/** 1 + worn damage percent, after the cap inside SumStats */
	NAGARA_API float OutgoingDamageScale(const FNagaraGearStats& Stats);
	/** 1 + worn Astra damage percent */
	NAGARA_API float AstraDamageScale(const FNagaraGearStats& Stats);
	/** Breaker's Weight: lights deal this share of their damage (1 when the power is off) */
	NAGARA_API float LightDamageScale(const FNagaraWornPowers& Powers);
	/** Breaker's Weight: heavies deal this much extra posture (1 when the power is off) */
	NAGARA_API float HeavyPoiseScale(const FNagaraWornPowers& Powers);
	/** Executioner's Oath on a landed execution. Astra is a share of max Astra, Heal a share of max health. */
	struct FNagaraOathPay { float Astra = 0.f; float Heal = 0.f; };
	NAGARA_API FNagaraOathPay ExecutionPay(const FNagaraWornPowers& Powers, float MaxAstra, float MaxHealth);
	/** Astra Weave: free when the perfect block was within 1 s and the 6 s cooldown has elapsed */
	NAGARA_API bool AstraWeaveIsFree(const FNagaraWornPowers& Powers, double Now, double LastPerfectBlockTime, double LastFreeWeaveTime);
	/** Everything a source drops when it dies or opens (normal 12% one piece; elite 1-2; bounty one set piece + one elite roll;
	 *  cache one elite roll; boss 3 pieces with at least one Rare or better) */
	NAGARA_API TArray<FNagaraGearItem> RollDrops(ENagaraDropSource Source, int32 ItemLevel, uint32 OwnedSetMask, int32& NextId,
		FRandomStream& Rng, const FNagaraLootTuning& T);
	/** The worn gear added up, caps applied */
	NAGARA_API FNagaraGearStats SumStats(const TArray<FNagaraGearItem>& Worn, const FNagaraLootTuning& T);
	/** Death (owner's option C): the piece picked from worn + bag (worn first) is kept; worn and bag are emptied */
	NAGARA_API FNagaraGearItem DeathKeep(TArray<FNagaraGearItem>& Worn, TArray<FNagaraGearItem>& Bag, int32 PickIndex);
	/** Beam and name colour (2026-11-30): grey, blue, gold, pale gold, teal-white; never emerald (player) or red (danger) */
	NAGARA_API FLinearColor TierColour(ENagaraGearTier Tier);
	NAGARA_API const TCHAR* TierName(ENagaraGearTier Tier);
	NAGARA_API const TCHAR* AffixName(ENagaraAffix Affix);
	/** Gear screen words (2026-11-30): WEAPON, ARMOUR...; legendary names and one-line powers are PLACEHOLDER (Docs/Decisions.md) */
	NAGARA_API const TCHAR* SlotName(ENagaraGearSlot Slot);
	NAGARA_API const TCHAR* LegendaryName(ENagaraLegendary Legendary);
	NAGARA_API const TCHAR* LegendaryText(ENagaraLegendary Legendary);
	/** PLACEHOLDER. "KINGDOM", "SALT COMPANY", ... */
	NAGARA_API const TCHAR* MakerName(ENagaraGearMaker Maker);
	/** One sentence for the gear screen. PLACEHOLDER. Rootborn pieces have no words. */
	NAGARA_API FString StoryLine(const FNagaraGearItem& Item);
	/** "RARE HELM", "LEGENDARY WEAPON - EXECUTIONER'S OATH" */
	NAGARA_API FString ItemName(const FNagaraGearItem& Item);
	/** One stat as the player reads it: "+6.2% DAMAGE", "+4 POISE", "+18 MS PERFECT BLOCK WINDOW", "-5.1% DODGE COST"
	 *  (dodge cost values are a reduction, so a positive value reads as a minus) */
	NAGARA_API FString FormatAffix(ENagaraAffix Affix, float Value);
	/** Every stat an item gives, main and affixes added up, indexed by ENagaraAffix (an empty item gives zeros) */
	NAGARA_API TArray<float> ItemStats(const FNagaraGearItem& Item);
	/** New minus worn for each stat that differs, in affix order; a positive value is always better for the player */
	NAGARA_API TArray<FNagaraAffixRoll> CompareItems(const FNagaraGearItem& New, const FNagaraGearItem& Worn);
}
