// NAGARA - scripted runtime check of Phase 3 combat. Drives the player through its Do* entry points and
// a test enemy, then records PASS/FAIL rows. Runs when the game starts with -NagaraCombatCheck (or bRunInPlay).
// -NagaraAstraCheck (or bAstraOnly) runs only the four Astra checks.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraCombatCheck.generated.h"

class ANagaraCharacter;
class ANagaraEnemy;

UCLASS()
class ANagaraCombatCheck : public AActor
{
	GENERATED_BODY()

public:

	ANagaraCombatCheck();

	/** Enemy Blueprint used for the checks */
	UPROPERTY(EditAnywhere, Category="Check")
	TSubclassOf<ANagaraEnemy> EnemyClass;

	/** Loose props the Vajra Breaker / Vajra Storm checks expect to push */
	UPROPERTY(EditAnywhere, Category="Check")
	TArray<TObjectPtr<AActor>> AstraProps;

	/** Run when Play is pressed in the editor, too */
	UPROPERTY(EditAnywhere, Category="Check")
	bool bRunInPlay = false;

	/** Run only the four Astra checks (also enabled by -NagaraAstraCheck) */
	UPROPERTY(EditAnywhere, Category="Check")
	bool bAstraOnly = false;

	/** Quit the game when finished (only when launched from the command line) */
	UPROPERTY(EditAnywhere, Category="Check")
	bool bQuitWhenDone = true;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

private:

	enum class EStage : uint8
	{
		Warmup, LightCombo, MeleeSparks, Finisher, HeavyString, Charged, Block, PerfectBlock, GuardBreak, Dodge, PlainHit, Riposte, Astra, AstraSerpent, AstraBastion, AstraStorm, Death, AIFight, Done
	};

	struct FRow
	{
		FString Name;
		bool bPass = false;
		FString Detail;
	};

	void EnterStage(EStage NewStage);
	void Record(const FString& Name, bool bPass, const FString& Detail);
	void PlaceEnemyInFront(ANagaraEnemy* Enemy, float Distance);
	void FacePlayerToward(const FVector& Target);
	bool PlayerIdle() const;
	void Screenshot(const FString& Tag);
	void Finish();
	ANagaraEnemy* SpawnEnemy(const FVector& Location, bool bPassive);
	/** Fresh player and dummy, full Astra energy, all slots ready, dummy Distance cm in front */
	void PrepareAstra(float Distance);
	/** Damage one Astra hit of this slot should deal right now (spec damage x level x run multiplier x empower) */
	float ExpectedAstraDamage(int32 Slot, bool bSecondary) const;
	int32 CountMovedProps() const;

	bool bActive = false;
	bool bLaunchedFromCommandLine = false;
	EStage Stage = EStage::Warmup;
	double StageStart = 0.0;
	int32 Step = 0;
	FName LastSeenStep;

	TWeakObjectPtr<ANagaraCharacter> Player;
	TWeakObjectPtr<ANagaraEnemy> Enemy;
	TWeakObjectPtr<ANagaraEnemy> Fighter;
	FVector StartLocation = FVector::ZeroVector;
	FVector StartForward = FVector::ForwardVector;

	float EnemyHPBefore = 0.f;
	float PlayerHPBefore = 0.f;
	int32 StaggersBefore = 0;
	int32 HistoryBefore = 0;
	int32 SparkPeak = 0; // most live melee spark particles seen during the MeleeSparks stage
	FVector Mark = FVector::ZeroVector;
	TArray<FVector> PropStart;
	float ClosestFighter = 1.0e9f;
	float BarrierBefore = 0.f;
	double FinishTime = 0.0;

	TArray<FRow> Rows;
};
