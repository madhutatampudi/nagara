// NAGARA - placeholder blast effect: an expanding flat ring plus a light flash. Used by the Astra and perfect blocks.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraAstraBurst.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class ANagaraAstraBurst : public AActor
{
	GENERATED_BODY()

public:

	ANagaraAstraBurst();

	/** Starts the effect, expanding the ring to Radius (cm) */
	void Play(float Radius);

	virtual void Tick(float DeltaSeconds) override;

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Effect")
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Effect")
	TObjectPtr<UPointLightComponent> Flash;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effect", meta=(ClampMin=0.05, Units="s"))
	float Duration = 0.45f;

	/** Ring thickness as mesh Z scale */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effect", meta=(ClampMin=0.001))
	float RingHeightScale = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effect", meta=(ClampMin=0))
	float FlashIntensity = 60000.f;

private:

	float TargetRadius = 600.f;
	float Elapsed = 0.f;
};
