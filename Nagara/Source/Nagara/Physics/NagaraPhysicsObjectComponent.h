// NAGARA - marks an actor's physics body as managed by the physics budget.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NagaraPhysicsObjectComponent.generated.h"

class UPrimitiveComponent;

/**
 *  Add to any actor with a simulating body. The physics subsystem wakes it when the player is near
 *  and there is budget, and freezes it (simulation off) when it is far, idle or over budget.
 *  The managed body is the first primitive on the owner that is set to simulate physics.
 */
UCLASS(ClassGroup=(Nagara), meta=(BlueprintSpawnableComponent))
class UNagaraPhysicsObjectComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UNagaraPhysicsObjectComponent();

	/** Higher priority bodies keep their simulation slot first (puzzle pieces > props) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics Budget")
	int32 Priority = 0;

	/** Always simulate regardless of distance (still counts toward the cap) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics Budget")
	bool bAlwaysActive = false;

	/** A body moving faster than this is never frozen mid-motion (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics Budget", meta=(ClampMin=0, Units="cm/s"))
	float FreezeSpeedThreshold = 10.f;

	/** The body being managed (resolved at BeginPlay) */
	UPrimitiveComponent* GetManagedBody() const { return ManagedBody.Get(); }

	/** Whether the budget currently allows this body to simulate */
	bool IsBudgetActive() const { return bBudgetActive; }

	/**
	 *  Called by the subsystem. Returns true if the simulation state actually changed.
	 *  Moving bodies are not frozen unless bForce (hard cap exceeded).
	 */
	bool ApplyBudgetState(bool bShouldSimulate, bool bForce = false);

	/** World location used for distance checks */
	FVector GetBodyLocation() const;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	TWeakObjectPtr<UPrimitiveComponent> ManagedBody;
	bool bBudgetActive = true;
};
