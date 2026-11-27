// NAGARA - Story Mode safe-footing checkpoint / ember stone volume (never leaks loop logic).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraCheckpoint.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class ANagaraCheckpoint : public AActor
{
	GENERATED_BODY()

public:

	ANagaraCheckpoint();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FName CheckpointId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	int32 MissionIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	int32 BeatIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	bool bIsCampHub = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	bool bAllowRevisit = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FVector RespawnOffset = FVector(0.f, 0.f, 92.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FText ObjectiveAfter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FText BannerTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FText BannerSubtitle;

	/** Optional world coordinate for next compass guide marker once reached */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	bool bUpdateGuideTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FVector NextGuideTarget = FVector::ZeroVector;

	/** Optional world flag to mark on first trigger */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Checkpoint")
	FName SetWorldFlag;

	void ConfigureVisualMarker(bool bShowEmberStone);

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> MarkerStone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> MarkerGlow;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:

	bool bActivated = false;
};
