// NAGARA - pressure plate that activates linked actors when enough weight rests on it.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPressurePlate.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraPlateChanged, bool, bActive);

UCLASS()
class ANagaraPressurePlate : public AActor
{
	GENERATED_BODY()

public:

	ANagaraPressurePlate();

	/** Fired when the plate turns on or off */
	UPROPERTY(BlueprintAssignable, Category="Pressure Plate")
	FNagaraPlateChanged OnPlateChanged;

	UFUNCTION(BlueprintPure, Category="Pressure Plate")
	bool IsActive() const { return bActive; }

	UFUNCTION(BlueprintPure, Category="Pressure Plate")
	float GetMassOnPlate() const { return MassOnPlate; }

	/** Wires a gate or trap to this plate at runtime (generated rooms) */
	void AddTarget(AActor* Target, bool bLatchOn) { Targets.Add(Target); bLatch = bLatchOn; }

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> Root;

	/** Visual top plate; sinks when pressed */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Plate;

	/** Detection volume above the plate */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Trigger;

	/** Weight needed to press the plate. The default needs a block; the player alone is too light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure Plate", meta=(ClampMin=0, Units="kg"))
	float RequiredMassKg = 150.f;

	/** Weight a character counts as */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure Plate", meta=(ClampMin=0, Units="kg"))
	float CharacterMassKg = 80.f;

	/** Stay pressed forever once activated */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure Plate")
	bool bLatch = false;

	/** How far the plate sinks when pressed (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure Plate", meta=(Units="cm"))
	float PressDepth = 5.f;

	/** Actors implementing INagaraActivatable to switch (gates, traps) */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Pressure Plate")
	TArray<TObjectPtr<AActor>> Targets;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerOverlapChanged(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Recounts weight and switches state if needed */
	void Evaluate();

private:

	bool bActive = false;
	float MassOnPlate = 0.f;
	FVector PlateRestLocation = FVector::ZeroVector;
	FTimerHandle EvaluateTimer;
};
