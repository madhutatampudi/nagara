// NAGARA - data asset describing a weapon's combo string, so attacks are tuned without code changes.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NagaraCombatTypes.h"
#include "NagaraComboData.generated.h"

class UAnimMontage;

UCLASS(BlueprintType)
class UNagaraComboData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UNagaraComboData();

	/** All attacks. Steps reference each other by index (NextOnLight / NextOnHeavy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo")
	TArray<FNagaraAttackStep> Steps;

	/** Step a light input starts from idle */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo")
	int32 LightStart = 0;

	/** Step a tapped heavy input starts from idle (also used for a heavy inside a string) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo")
	int32 HeavyStart = 3;

	/** Step used when the heavy input is held through at least one charge loop */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo")
	int32 ChargedStep = 5;

	/** Light pressed while sprinting starts this step (-1 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers")
	int32 SprintStep = INDEX_NONE;

	/** Light pressed right after a dodge starts this step (-1 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers")
	int32 DodgeCounterStep = INDEX_NONE;

	/** Light pressed right after a perfect block starts this step (-1 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers")
	int32 RiposteStep = INDEX_NONE;

	/** The finisher's swing: Light on an enemy open to a finisher plays this step as the killing blow (-1 = no finishers) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers")
	int32 FinisherStep = NagaraCombat::SwordStep::Riposte;

	/** Seconds after a dodge in which Light becomes the dodge counter */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers", meta=(ClampMin=0, Units="s"))
	float DodgeCounterWindow = 0.45f;

	/** Seconds after a perfect block in which Light becomes the riposte */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers", meta=(ClampMin=0, Units="s"))
	float RiposteWindow = 1.0f;

	/** Ground speed above which Light counts as a sprint attack */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Openers", meta=(ClampMin=0, Units="cm/s"))
	float SprintAttackSpeed = 560.f;

	/** Rebuilds Steps and openers from the code default moveset (montages must be re-assigned afterwards) */
	UFUNCTION(CallInEditor, BlueprintCallable, Category="Combo")
	void ResetToDefaultCombo();

	/** Montage played when heavy is pressed from idle: windup, then a loop section while held, then the attack section */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Charge")
	TObjectPtr<UAnimMontage> ChargeMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Charge")
	FName ChargeLoopSection = TEXT("Charge");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Charge")
	FName ChargeAttackSection = TEXT("Attack");

	/** Max number of charge loops before the attack releases by itself */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combo|Charge", meta=(ClampMin=1))
	int32 MaxChargeLoops = 4;
};
