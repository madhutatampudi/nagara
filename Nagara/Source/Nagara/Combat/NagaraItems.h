// NAGARA - the four quick-slot items from the owner's HUD sheet (2026-11-28): Health Potion, Astra Elixir, Herb Pouch,
// Ration. Got only from drops; counts last for the run and are lost on death. Q picks a slot, G uses it.
// Effects and numbers are PROPOSED until the owner plays them. Design: Docs/Design/2026-11-28-hud-and-items-design.md

#pragma once

#include "CoreMinimal.h"
#include "NagaraItems.generated.h"

UENUM(BlueprintType)
enum class ENagaraItem : uint8
{
	HealthPotion,
	AstraElixir,
	/** PLACEHOLDER effect: the game has no stamina or ailments yet, so it speeds the hero for a while */
	HerbPouch,
	Ration,
	Count UMETA(Hidden)
};

/** The items' numbers (PROPOSED). Lives on the combat component so it can be tuned there. */
USTRUCT(BlueprintType)
struct FNagaraItemTuning
{
	GENERATED_BODY()

	/** Share of max health a Health Potion restores at once */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float PotionHealShare = 0.5f;
	/** Extra movement speed from a Herb Pouch (0.2 = +20%), and how long it lasts (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float HerbSpeedBonus = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float HerbDuration = 20.f;
	/** Share of max health a Ration gives back per second, how long it lasts (s), and how long a hit pauses it (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float RationHealSharePerSecond = 0.02f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float RationDuration = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float RationHitPause = 5.f;
	/** Shortest time between two item uses (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float UseCooldown = 1.f;
	/** Most of one item the hero can carry */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") int32 MaxCarry = 9;
	/** Chance a defeated enemy drops an item, and how many items a cleared camp gives (min, max) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") float EnemyDropChance = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") int32 CampItemsMin = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Items") int32 CampItemsMax = 3;
};

namespace NagaraItems
{
	constexpr int32 Count = int32(ENagaraItem::Count);

	/** Why an item cannot be used now (None: it can) */
	enum class EBlock : uint8 { None, Empty, Dead, Busy, Cooldown, Full };

	/** Display name, upper case ("HEALTH POTION") */
	NAGARA_API const TCHAR* Name(ENagaraItem Item);
	/** One line on what it does */
	NAGARA_API const TCHAR* Effect(ENagaraItem Item);
	/** Short reason for a refused use ("NONE LEFT"); empty for None */
	NAGARA_API const TCHAR* BlockText(EBlock Block);

	/** The slot Q or the D-pad picks next: Dir +1 or -1, wrapping through all four */
	NAGARA_API int32 CycleSlot(int32 Current, int32 Dir);
	/** Adds up to N to Held without going over MaxCarry; returns how many were taken */
	NAGARA_API int32 AddCapped(int32& Held, int32 N, int32 MaxCarry);
	/** Whether Item can be used now. A potion is not wasted at full health, nor an elixir at full energy. */
	NAGARA_API EBlock CanUse(ENagaraItem Item, int32 Held, bool bAlive, bool bBusy, float CooldownLeft, float HP, float MaxHP, float Energy, float MaxEnergy);
	/** Which item drops: potions and rations more often than elixirs and herbs */
	NAGARA_API ENagaraItem RollDrop(FRandomStream& Rng);
	/** Health a Ration gives back over DeltaSeconds: nothing within HitPause seconds of the last hit */
	NAGARA_API float RationHeal(float MaxHP, float SharePerSecond, float TimeSinceHit, float HitPause, float DeltaSeconds);
}
