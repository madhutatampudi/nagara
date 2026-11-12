// NAGARA - hinged door that swings when pushed, using a physics constraint with swing limits.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPhysicsDoor.generated.h"

class UStaticMeshComponent;
class UPhysicsConstraintComponent;
class UNagaraPhysicsObjectComponent;

UCLASS()
class ANagaraPhysicsDoor : public AActor
{
	GENERATED_BODY()

public:

	ANagaraPhysicsDoor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UStaticMeshComponent* GetLeaf() const { return Leaf; }

protected:

	/** The hinge (actor root). Its location is the hinge line; the door leaf hangs off it along +Y. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPhysicsConstraintComponent> Hinge;

	/** The swinging leaf (simulates physics) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Leaf;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UNagaraPhysicsObjectComponent> PhysicsObject;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin=1, Units="kg"))
	float MassKg = 60.f;

	/** Gap between the hinge line and the leaf edge, so the leaf corner can't catch the frame (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin=0, Units="cm"))
	float HingeClearance = 3.f;

	/** Gap under the leaf so it doesn't drag on the floor (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin=0, Units="cm"))
	float FloorClearance = 2.f;

	virtual void BeginPlay() override;
};
