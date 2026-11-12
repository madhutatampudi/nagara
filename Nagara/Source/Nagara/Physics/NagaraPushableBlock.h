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

	virtual void BeginPlay() override;
};
