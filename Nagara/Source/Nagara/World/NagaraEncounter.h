// NAGARA - a combat encounter: dormant enemies wake when the player steps in, lock gates close behind
// the player, and everything opens again once every enemy is defeated.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraEncounter.generated.h"

class UBoxComponent;
class ANagaraEnemy;

UENUM(BlueprintType)
enum class ENagaraEncounterState : uint8
{
	Dormant,
	Active,
	Cleared
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraEncounterChanged, ENagaraEncounterState, NewState);

UCLASS()
class ANagaraEncounter : public AActor
{
	GENERATED_BODY()

public:

	ANagaraEncounter();

	/** Enemies in this fight. They stay passive until the encounter starts. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Encounter")
	TArray<TObjectPtr<ANagaraEnemy>> Enemies;

	/** Open before the fight, closed during it, open after (INagaraActivatable: gates) */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Encounter")
	TArray<TObjectPtr<AActor>> LockGates;

	/** Closed until the fight is won */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Encounter")
	TArray<TObjectPtr<AActor>> RewardGates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
	FText StartTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
	FText StartObjective;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
	FText ClearedObjective;

	UPROPERTY(BlueprintAssignable, Category="Encounter")
	FNagaraEncounterChanged OnStateChanged;

	/** Starts the fight now (normally done by the trigger) */
	UFUNCTION(BlueprintCallable, Category="Encounter")
	void StartEncounter();

	/** Resets an active (uncleared) encounter cleanly back to Dormant when retrying a Story checkpoint */
	void ResetForCheckpoint();

	UFUNCTION(BlueprintPure, Category="Encounter")
	ENagaraEncounterState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Encounter")
	int32 CountAlive() const;

	UBoxComponent* GetTrigger() const { return Trigger; }

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Trigger;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:

	void Poll();
	void SetGates(const TArray<TObjectPtr<AActor>>& Gates, bool bOpen);
	void SetState(ENagaraEncounterState NewState);

	ENagaraEncounterState State = ENagaraEncounterState::Dormant;
	TArray<FTransform> InitialEnemyTransforms;
	FTimerHandle PollTimer;
};
