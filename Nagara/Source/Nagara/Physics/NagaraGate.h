// NAGARA - sliding gate opened by a switch (pressure plate, lever).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraGate.generated.h"

class UStaticMeshComponent;

UCLASS()
class ANagaraGate : public AActor, public INagaraActivatable
{
	GENERATED_BODY()

public:

	ANagaraGate();

	virtual void Tick(float DeltaSeconds) override;

	virtual void SetActivated_Implementation(bool bActive, AActor* ActivatedBy) override;

	UFUNCTION(BlueprintPure, Category="Gate")
	bool IsOpen() const { return bOpen; }

	/** 0 = fully closed, 1 = fully open: where the door actually is, not just where it was told to go */
	UFUNCTION(BlueprintPure, Category="Gate")
	float GetOpenAlpha() const;

	void SetGateMaterial(class UMaterialInterface* Mat);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Door;

	/** Where the door moves when open, relative to its closed position (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Gate")
	FVector OpenOffset = FVector(0.f, 0.f, 320.f);

	/** Movement speed (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Gate", meta=(ClampMin=1, Units="cm/s"))
	float Speed = 250.f;

	virtual void BeginPlay() override;

private:

	bool bOpen = false;
	FVector ClosedLocation = FVector::ZeroVector;
};
