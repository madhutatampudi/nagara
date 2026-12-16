// NAGARA - interactable NPC / Boon / Transition arch actor ([R] or gamepad prompt).
// Draft NPC names and lines are PLACEHOLDER until owner review.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraInteractable.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UPointLightComponent;
class UAnimationAsset;
class ANagaraCharacter;

UENUM(BlueprintType)
enum class ENagaraInteractKind : uint8
{
	Talk,
	OfferBoon,
	HealCamp,
	TravelMap,
	/** The stash chest (loot core task 5, PLACEHOLDER chest): opens the stash screen */
	OpenStash
};

UCLASS()
class ANagaraInteractable : public AActor
{
	GENERATED_BODY()

public:

	ANagaraInteractable();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FName InteractId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	ENagaraInteractKind Kind = ENagaraInteractKind::Talk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FText PromptLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FText DialogueLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FText FollowupObjective;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FName SurvivorToReunite;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FName FlagToMark;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FString DestinationMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	int32 DestinationMission = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	bool bReusable = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	bool bEliteBoonPool = false;

	/** The open-world opening-boon shrine (NagaraBoonOffer): drafts from the run seed, once per run */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	bool bRunShrine = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	float InteractRadius = 240.f;

	/** Optional world guide coordinate to set after interacting */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	bool bUpdateGuideTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Story|Interact")
	FVector GuideTarget = FVector::ZeroVector;

	void SetVisualMeshAndColor(UStaticMesh* Mesh, const FLinearColor& LightColor, float ScaleZ = 1.6f);
	void SetNpcCharacter(USkeletalMesh* Mesh, UAnimationAsset* IdleAnim = nullptr, UMaterialInterface* BodyMat = nullptr);
	/** One of the World 1 villagers (Torvan, Maren, Ysa, Kavi, Haddu, Nesh, Oru, Surveyor), standing idle. A missing body leaves a mannequin. */
	void SetVillager(const TCHAR* Who);
	bool CanInteractNow() const { return !bConsumed || bReusable; }
	void Interact(ANagaraCharacter* Hero);

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> NpcVisual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> Beacon;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:

	bool bConsumed = false;
	bool bBoonGranted = false;
};
