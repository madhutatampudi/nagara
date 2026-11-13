// NAGARA - glowing relic the player touches: the end of a route, or a secret reward (heals the player).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraRouteGoal.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class ANagaraRouteGoal : public AActor
{
	GENERATED_BODY()

public:

	ANagaraRouteGoal();

	virtual void Tick(float DeltaSeconds) override;

	/** True = optional secret (counts and heals); false = completes the route */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Goal")
	bool bIsSecret = false;

	/** Shown when a secret is found */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Goal")
	FText RewardName;

	UFUNCTION(BlueprintPure, Category="Goal")
	bool IsCollected() const { return bCollected; }

	UStaticMeshComponent* GetRelic() const { return Relic; }

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Relic;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:

	bool bCollected = false;
};
