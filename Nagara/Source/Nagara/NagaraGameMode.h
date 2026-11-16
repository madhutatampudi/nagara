// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NagaraGameMode.generated.h"

/**
 *  Simple GameMode for a third person game
 */
UCLASS(abstract)
class ANagaraGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	
	/** Constructor */
	ANagaraGameMode();

	virtual void StartPlay() override;

	/** Frames per second the game is held to (owner's request 2026-11-16: 30 on the RTX 3050 Ti laptop); 0 = no cap.
	 *  Set here rather than in an ini, because the saved user settings' FrameRateLimit replaces the ini's t.MaxFPS. */
	UPROPERTY(EditAnywhere, Category="Performance", meta=(ClampMin=0, ClampMax=240))
	float FrameRateCap = 30.f;
};



