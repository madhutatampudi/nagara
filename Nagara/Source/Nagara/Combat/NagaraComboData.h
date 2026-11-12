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
