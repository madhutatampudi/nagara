// NAGARA - ragdoll test dummy: stands animated, collapses into ragdoll on a strong impact, then gets back up.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraRagdollDummy.generated.h"

UCLASS()
class ANagaraRagdollDummy : public ACharacter, public INagaraImpactReceiver
{
	GENERATED_BODY()

public:

	ANagaraRagdollDummy();

	/** Switches to full ragdoll, pushed by Impulse (kg*cm/s) at Location */
	UFUNCTION(BlueprintCallable, Category="Ragdoll")
	void StartRagdoll(FVector Impulse, FVector Location);

	/** Returns to the standing, animated state at the original spot */
	UFUNCTION(BlueprintCallable, Category="Ragdoll")
	void ResetFromRagdoll();

	UFUNCTION(BlueprintPure, Category="Ragdoll")
	bool IsRagdolling() const { return bRagdolling; }

	virtual void ReceiveImpact_Implementation(const FVector& Impulse, const FVector& Location, AActor* Source) override;

protected:

	/** Impact strength that knocks the dummy down (kg*cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ragdoll", meta=(ClampMin=0))
	float RagdollImpulseThreshold = 20000.f;

	/** Get back up automatically after this many seconds (0 = stay down) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ragdoll", meta=(ClampMin=0, Units="s"))
	float AutoResetDelay = 6.f;

	/** Body mass used to turn an impulse into a launch speed (kg) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ragdoll", meta=(ClampMin=1, Units="kg"))
	float BodyMassKg = 80.f;

	virtual void BeginPlay() override;

private:

	bool bRagdolling = false;
	FTransform InitialActorTransform;
	FTransform InitialMeshRelative;
	FName InitialMeshProfile;
	FTimerHandle ResetTimer;
};
