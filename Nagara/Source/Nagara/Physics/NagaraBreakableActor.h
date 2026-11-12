// NAGARA - breakable wall/barrier. Mesh-swap destruction: the intact mesh is hidden and replaced by
// a grid of physics pieces that the budget cleans up. Cheap and predictable compared with
// Chaos Geometry Collections, which are evaluated separately.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraBreakableActor.generated.h"

class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNagaraBroken);

UCLASS()
class ANagaraBreakableActor : public AActor, public INagaraImpactReceiver
{
	GENERATED_BODY()

public:

	ANagaraBreakableActor();

	/** Breaks the object outward from Origin. Safe to call more than once. */
	UFUNCTION(BlueprintCallable, Category="Breakable")
	void Break(FVector Origin, FVector Impulse);

	/** Restores the intact object (test arena / benchmark loops) */
	UFUNCTION(BlueprintCallable, Category="Breakable")
	void Restore();

	UFUNCTION(BlueprintPure, Category="Breakable")
	bool IsBroken() const { return bBroken; }

	UPROPERTY(BlueprintAssignable, Category="Breakable")
	FNagaraBroken OnBroken;

	virtual void ReceiveImpact_Implementation(const FVector& Impulse, const FVector& Location, AActor* Source) override;

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Intact;

	/** Impact strength needed to break (kg*cm/s). Measured: a 150 kg boulder off the arena ramp arrives at ~38000. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Breakable", meta=(ClampMin=0))
	float BreakImpulseThreshold = 30000.f;

	/** Upper limit on pieces spawned */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Breakable", meta=(ClampMin=1, ClampMax=128))
	int32 MaxPieces = 24;

	/** Approximate edge length of a piece (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Breakable", meta=(ClampMin=5, Units="cm"))
	float TargetPieceSize = 75.f;

	/** Outward speed given to pieces (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Breakable", meta=(ClampMin=0, Units="cm/s"))
	float PieceBurstSpeed = 350.f;

private:

	bool bBroken = false;
};
