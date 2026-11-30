// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NagaraPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;

/**
 *  Basic PlayerController class for a third person game
 *  Manages input mappings
 */
UCLASS(abstract)
class ANagaraPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Most downward look, degrees (negative = camera above the player looking down) */
	UPROPERTY(EditAnywhere, Category="Camera", meta=(ClampMin=-89, ClampMax=0))
	float CameraPitchMin = -60.f;

	/** Most upward look, degrees (positive = camera low, looking up) */
	UPROPERTY(EditAnywhere, Category="Camera", meta=(ClampMin=0, ClampMax=89))
	float CameraPitchMax = 35.f;

	/** Gameplay initialization */
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

public:

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

	UFUNCTION(BlueprintCallable, Category="Input|UI")
	void TogglePause();
	/** I: the gear screen (worn, bag, compare); gamepads reach it from the pause menu */
	void OpenGear();

	UFUNCTION(BlueprintCallable, Category="Input|Interact")
	void HandleInteractKey();

	/** Quick-slot items: Q / D-pad right picks the next slot, D-pad left the previous, G / D-pad up uses it */
	void UseSelectedItem();

	/** Tab: the full map (drag with the left mouse button, zoom with the wheel; Tab or Esc closes it) */
	void ToggleFullMap();
	bool IsFullMapOpen() const { return bFullMapOpen; }
	/** The wheel's zoom steps since the HUD last asked (the HUD reads and clears it) */
	float ConsumeMapZoomSteps() { const float Z = MapZoomSteps; MapZoomSteps = 0.f; return Z; }

private:

	void CycleItemNext();
	void CycleItemPrev();
	void MapZoomIn();
	void MapZoomOut();
	void HandleEscape();
	bool bFullMapOpen = false;
	float MapZoomSteps = 0.f;

	void HandlePlayerDied();
	void OpenDeathScreenAfterDelay();
	void HandleAppWillDeactivate();

	FDelegateHandle AppDeactivateHandle;
	FTimerHandle DeathScreenTimer;
	TWeakObjectPtr<class UNagaraCombatComponent> BoundCombat;
};
