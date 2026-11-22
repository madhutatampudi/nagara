// NAGARA - heavy stone block the player pushes by walking into it. Slides without tipping over.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPushableBlock.generated.h"

class UStaticMeshComponent;
class UNagaraPhysicsObjectComponent;

UCLASS()
class ANagaraPushableBlock : public AActor
{
	GENERATED_BODY()

public:

	ANagaraPushableBlock();

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UNagaraPhysicsObjectComponent> PhysicsObject;

	/** Heavier = slower to push. Also what pressure plates weigh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=1, Units="kg"))
	float MassKg = 300.f;

	/** Speed the stone slides while the hero pushes it, in cm/s. Scripted, not physics force: a 300 kg body does
	 *  not move from an 80 kg walk (route check 2026-11-22). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=0, Units="cm/s"))
	float PushSpeed = 150.f;

	/** Distance from the stone's centre at which the hero can push it, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=0, Units="cm"))
	float PushReach = 170.f;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
};
