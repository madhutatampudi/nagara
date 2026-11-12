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

protected:

	/** The hinge. Its location is the hinge line, and the door leaf hangs off it along +Y. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPhysicsConstraintComponent> Hinge;

	/** The swinging leaf (simulates physics) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Leaf;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UNagaraPhysicsObjectComponent> PhysicsObject;

	/** Maximum swing each way (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin=1, ClampMax=170, Units="deg"))
	float MaxSwingAngle = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(ClampMin=1, Units="kg"))
	float MassKg = 60.f;

	virtual void BeginPlay() override;
};
