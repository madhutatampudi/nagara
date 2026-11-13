// NAGARA - the loop. Lives on the game instance, so it survives the level reload that happens when a run ends:
// which loop this is, the seed, and what was gained this run. Death (or finishing) starts the next loop with a
// new seed. Narrative reasons for the loop are deliberately not decided here (Story Bible 2.4).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraRunSubsystem.generated.h"

UCLASS()
class UNagaraRunSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	/** Call when a generated level starts. Returns the seed to build from. FixedSeed != 0 forces it. */
	int32 BeginRun(int32 FixedSeed);

	/** Ends the run and reloads the level into the next loop after Delay seconds. Safe to call more than once. */
	void EndRun(UObject* WorldContext, bool bVictory, float Delay = 4.f);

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

	// ---------------- multi-seed check (-NagaraRunCheck) ----------------

	int32 CheckRunsTotal = 0;
	int32 CheckRunsDone = 0;
	TArray<FString> CheckRows;
	int32 CheckPassed = 0;
	int32 CheckFailed = 0;
	/** Loop number expected after the scripted death, 0 = not waiting for one */
	int32 CheckExpectLoopAfterDeath = 0;

private:

	void Reload();

	int32 Loop = 1;
	int32 Seed = 0;
	int32 Deaths = 0;
	int32 Completions = 0;
	bool bRunActive = false;
	bool bEnding = false;
	TMap<FString, int32> Buffs;
	TArray<FString> BuffOrder;
	FName ReloadLevel;
	FTimerHandle ReloadTimer;
};
