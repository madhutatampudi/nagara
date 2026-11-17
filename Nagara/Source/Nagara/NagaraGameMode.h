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

	/** Share of the output resolution the world is drawn at (percent); the engine's temporal upscaler (TSR) fills in the rest.
	 *  67 came from the 2026-11-17 measurement: uncapped, levels 2 and 4 rose from 40-48 FPS at 100 to 61-77 at 67, and the
	 *  picture held up. 100 = native. Overridden by -NagaraScreenPct=N. */
	UPROPERTY(EditAnywhere, Category="Performance", meta=(ClampMin=50, ClampMax=100, Units="Percent"))
	float RenderScalePercent = 67.f;
};



