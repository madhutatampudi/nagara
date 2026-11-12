// NAGARA - generic budget-managed physics prop (crates, pots, loose stones), boulders, and breakable debris pieces.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPhysicsProp.generated.h"

class UStaticMeshComponent;
class UNagaraPhysicsObjectComponent;

/** Loose physics object (crate, pot, stone) managed by the physics budget */
UCLASS()
class ANagaraPhysicsProp : public AActor
{
	GENERATED_BODY()

public:

	ANagaraPhysicsProp();

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UNagaraPhysicsObjectComponent> PhysicsObject;

	/** 0 = use mass computed from the mesh volume */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Prop", meta=(ClampMin=0, Units="kg"))
	float MassKg = 25.f;

	virtual void BeginPlay() override;
};

/** Rolling boulder. Reports strong hits to anything implementing INagaraImpactReceiver (walls, ragdoll dummies). */
UCLASS()
class ANagaraBoulder : public ANagaraPhysicsProp
{
	GENERATED_BODY()

public:

	ANagaraBoulder();

protected:

	/** Slower hits than this are ignored (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boulder", meta=(ClampMin=0, Units="cm/s"))
	float MinImpactSpeed = 250.f;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnBoulderHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

private:

	TWeakObjectPtr<AActor> LastReportedTarget;
	double LastReportTime = -1.0;
};

/** One piece of a broken object. Ignores the player and camera, and is cleaned up by the physics budget. */
UCLASS(NotBlueprintable)
class ANagaraDebrisPiece : public AActor
{
	GENERATED_BODY()

public:

	ANagaraDebrisPiece();

	UStaticMeshComponent* GetMesh() const { return Mesh; }

protected:

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;
};
