// NAGARA - small interfaces that let physics actors talk to each other without hard dependencies.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NagaraPhysicsInterfaces.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UNagaraActivatable : public UInterface
{
	GENERATED_BODY()
};

/** Something a switch (pressure plate, lever) can turn on and off: gates, traps, bridges */
class INagaraActivatable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Nagara|Activation")
	void SetActivated(bool bActive, AActor* ActivatedBy);
};

UINTERFACE(MinimalAPI, Blueprintable)
class UNagaraImpactReceiver : public UInterface
{
	GENERATED_BODY()
};

/** Reacts to strong physical impacts (boulders now; heavy attacks and Astra blasts later) */
class INagaraImpactReceiver
{
	GENERATED_BODY()

public:
	/** Impulse is in kg*cm/s along the push direction; Location is the world-space contact point */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Nagara|Impact")
	void ReceiveImpact(const FVector& Impulse, const FVector& Location, AActor* Source);
};
