// NAGARA - the loop. Lives on the game instance, so it survives the level reload that happens when a run ends:
// which loop this is, the seed, and what was gained this run. Death (or finishing) starts the next loop with a
// new seed. Narrative reasons for the loop are deliberately not decided here (Story Bible 2.4).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraItems.h"
#include "NagaraRunSubsystem.generated.h"

UCLASS()
class UNagaraRunSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	/** Call when a generated level starts. Returns the seed to build from. FixedSeed != 0 forces it. */
	int32 BeginRun(int32 FixedSeed);

	/** Open world only, after BeginRun: which of the five hand-picked layouts to build (NagaraWorlds), 1..5.
	 *  -NagaraWorld=N forces one; -NagaraSeed=N (an old seed reproduced for a check) returns 0 = build from the seed. */
	int32 BeginWorld();
	/** The menu's world choice for the next open-world run: 1..NagaraWorlds::Count, or 0 for a random world.
	 *  Replaces any world carried over from an earlier run this session. */
	void ChooseWorld(int32 Index);

	/** The open-world layout being played (1..5), or 0 when the world comes from a raw seed */
	UFUNCTION(BlueprintPure, Category="Nagara|Run") int32 GetWorldIndex() const { return FMath::Max(WorldIndex, 0); }

	/** Ends the run and reloads the level into the next loop after Delay seconds. Safe to call more than once. */
	void EndRun(UObject* WorldContext, bool bVictory, float Delay = 4.f);

	/** What the hero keeps from one level to the next within a loop */
	struct FCarry
	{
		bool bValid = false;
		float DamageMultiplier = 1.f;
		float DamageTakenMultiplier = 1.f;
		float SpeedMultiplier = 1.f;
		float HP = 0.f;
		/** Opening/elite boons owned (id -> rank): re-applied on the next level, lost on death */
		TMap<FName, int32> Boons;
	};

	/** Goal reached: go on to the next, harder level of this loop, keeping power-ups and health */
	void AdvanceLevel(UObject* WorldContext, const FCarry& InCarry, float Delay = 6.f);

	UFUNCTION(BlueprintPure, Category="Nagara|Run") int32 GetLevel() const { return Level; }
	const FCarry& GetCarry() const { return Carry; }

	/** Records a temporary run reward for the HUD ("Might", "Ward"...) */
	void AddBuff(const FString& Name);

	UFUNCTION(BlueprintPure, Category="Nagara|Run") bool IsRunActive() const { return bRunActive; }
	UFUNCTION(BlueprintPure, Category="Nagara|Run") int32 GetLoop() const { return Loop; }
	UFUNCTION(BlueprintPure, Category="Nagara|Run") int32 GetSeed() const { return Seed; }
	UFUNCTION(BlueprintPure, Category="Nagara|Run") int32 GetDeaths() const { return Deaths; }
	UFUNCTION(BlueprintPure, Category="Nagara|Run") int32 GetCompletions() const { return Completions; }
	bool IsEnding() const { return bEnding; }

	/** e.g. "Might x2   Ward" */
	FString GetBuffSummary() const;

	/** Power-ups gained this run, in the order they were first picked up */
	void GetBuffs(TArray<TPair<FString, int32>>& Out) const;

	// ---------------- open-world boon offers (NagaraBoonOffer): once per run, cleared when the run ends ----------------

	bool IsOpeningBoonOffered() const { return bOpeningBoonOffered; }
	void MarkOpeningBoonOffered() { bOpeningBoonOffered = true; }
	int32 GetEliteBoonLevel() const { return EliteBoonLevel; }
	void MarkEliteBoonOffered() { EliteBoonLevel = Level; }
	/** Scripted check only: the boon the auto-pick took, so the check can follow it through a level change and a death */
	FName CheckBoonId;

	// ---------------- quick-slot items (drops only; kept from level to level, lost on death) ----------------

	int32 GetItemCount(ENagaraItem Item) const;
	/** Adds up to N, never over MaxCarry; returns how many were taken */
	int32 AddItem(ENagaraItem Item, int32 N, int32 MaxCarry);
	/** Takes one; false when there was none */
	bool ConsumeItem(ENagaraItem Item);
	int32 GetSelectedItemSlot() const { return SelectedItemSlot; }
	/** Q / D-pad: the next (+1) or previous (-1) slot */
	void CycleItemSlot(int32 Dir);

	// ---------------- multi-seed check (-NagaraRunCheck) ----------------

	int32 CheckRunsTotal = 0;
	int32 CheckRunsDone = 0;
	TArray<FString> CheckRows;
	int32 CheckPassed = 0;
	int32 CheckFailed = 0;
	/** Level number and buff count expected after the scripted goal, 0 = not waiting */
	int32 CheckExpectLevel = 0;
	float CheckExpectDamageMultiplier = 0.f;
	/** Loop number expected after the scripted death, 0 = not waiting for one */
	int32 CheckExpectLoopAfterDeath = 0;
	/** Video memory seen by the map check (C30): the highest use in loop 1, the highest in later loops, the worst overflow */
	float CheckGpuPeakLoop1MB = 0.f;
	float CheckGpuPeakLaterMB = 0.f;
	float CheckGpuWorstOverMB = 0.f;

private:

	void Reload();

	int32 Loop = 1;
	int32 Level = 1;
	FCarry Carry;
	int32 Seed = 0;
	/** 0 until the open world first asks (BeginWorld); -1 = raw-seed mode for the session */
	int32 WorldIndex = 0;
	int32 Deaths = 0;
	int32 Completions = 0;
	bool bRunActive = false;
	bool bEnding = false;
	bool bOpeningBoonOffered = false;
	int32 EliteBoonLevel = 0;
	TMap<FString, int32> Buffs;
	TArray<FString> BuffOrder;
	int32 ItemCounts[NagaraItems::Count] = { 0, 0, 0, 0 };
	int32 SelectedItemSlot = 0;
	FName ReloadLevel;
	FTimerHandle ReloadTimer;
};
