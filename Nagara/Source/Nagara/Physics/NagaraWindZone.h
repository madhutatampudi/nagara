// NAGARA - wind/force volume. Pushes simulating bodies, ragdolls and characters along the actor's forward axis.
// Prototype for a future Vayu-inspired Astra.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraWindZone.generated.h"

class UBoxComponent;
class UArrowComponent;

UCLASS()
class ANagaraWindZone : public AActor
{
	GENERATED_BODY()

public:

	ANagaraWindZone();

	virtual void Tick(float DeltaSeconds) override;

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Volume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UArrowComponent> Direction;

	/** Acceleration applied to physics bodies (cm/s^2). Gravity is 980. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind", meta=(ClampMin=0))
	float BodyAcceleration = 1200.f;

	/** Acceleration applied to characters (cm/s^2) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind", meta=(ClampMin=0))
	float CharacterAcceleration = 900.f;

	/** 0 = steady wind, 1 = strength swings between 0 and 2x */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind", meta=(ClampMin=0, ClampMax=1))
	float GustAmount = 0.4f;

	/** Gust cycles per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind", meta=(ClampMin=0, Units="Hz"))
	float GustFrequency = 0.5f;
};
