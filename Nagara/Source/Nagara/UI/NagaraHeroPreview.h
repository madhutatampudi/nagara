// NAGARA - the hero as the inventory shows them: a copy of the hero's body and sword, far below the world, with three lights
// of its own, idling and filmed into a picture. Exists only while the inventory is open.
// Nothing in the level is drawn into it (show-only list), and it runs while the game is paused.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraHeroPreview.generated.h"

class ANagaraCharacter;
class UMaterialInstanceDynamic;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

UCLASS(NotPlaceable, Transient)
class ANagaraHeroPreview : public AActor
{
	GENERATED_BODY()

public:

	ANagaraHeroPreview();

	/** Null when the hero, or the picture's material, is missing: the page then simply has no figure */
	static ANagaraHeroPreview* Spawn(ANagaraCharacter* Hero);

	UMaterialInstanceDynamic* GetPicture() const { return Picture; }
	/** Once per UI frame while the figure is on screen: turns and films it */
	void Frame(float Dt);
	void SetSwordStyle(const struct FNagaraSwordStyle& Style);
	void SetSwordView(bool bEnabled);
	void Turn(float Degrees) { WantYaw += Degrees; }
	/** Degrees per second (right stick); 0 stops */
	void SetSpin(float DegreesPerSecond) { Spin = DegreesPerSecond; }

private:

	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Sword;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Target;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Picture;
	float Yaw = 0.f;
	float WantYaw = 0.f;
	float Spin = 0.f;
	float Age = 0.f;
	bool bSwordView = false;
	int32 LastStyle = -1;
	FName SwordSocket;
	FTransform SwordTransform;
	FVector Middle = FVector::ZeroVector;
};
