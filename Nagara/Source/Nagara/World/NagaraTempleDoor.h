// NAGARA - the temple's back door (PLACEHOLDER): a slab filling the doorway at the back of the boss hall. Closed it blocks
// the way and the navmesh; Open() makes it walkable. Nothing opens it yet: the boss design wires the trigger.
// Plan: Docs/Plans/2026-12-01-world1-hill-city-plan.md, Task 6.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraTempleDoor.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;

UCLASS()
class NAGARA_API ANagaraTempleDoor : public AActor
{
	GENERATED_BODY()

public:
	ANagaraTempleDoor();

	/** Fills the doorway: Size is the slab's full size in cm (X through the wall, Y across, Z up); the actor stands on the sill */
	void Setup(UStaticMesh* Cube, UMaterialInterface* Material, const FVector& Size);

	UFUNCTION(BlueprintCallable, Category="Temple") void Open();
	UFUNCTION(BlueprintCallable, Category="Temple") bool IsOpen() const { return bOpen; }
	/** Shuts the doorway again: collision back on, visible (the boss hall's front seal closes when the fight starts; the back door re-closes for checks) */
	UFUNCTION(BlueprintCallable, Category="Temple") void Close();
	/** A front seal is opened by the boss fight, never by nagara.OpenBackDoor */
	void SetFrontSeal(bool bSeal) { bFrontSeal = bSeal; }
	bool IsFrontSeal() const { return bFrontSeal; }

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Slab;
	bool bOpen = false;
	bool bFrontSeal = false;
};
