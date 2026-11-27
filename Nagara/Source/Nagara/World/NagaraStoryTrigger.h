// NAGARA - non-blocking Story whisper / objective trigger zone (fires once per line/beat).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraStoryTrigger.generated.h"

class UBoxComponent;

UCLASS()
class ANagaraStoryTrigger : public AActor
{
	GENERATED_BODY()

public:

	ANagaraStoryTrigger();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FName TriggerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FName RequireFlag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FName SetFlag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FText WhisperSpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FText WhisperLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	float WhisperDuration = 4.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FText BannerTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FText BannerSubtitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FText NewObjective;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	bool bUpdateGuideTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FVector GuideTarget = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Trigger")
	FVector BoxExtent = FVector(320.f, 320.f, 180.f);

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Trigger;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
