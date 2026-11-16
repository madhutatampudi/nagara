// Copyright Epic Games, Inc. All Rights Reserved.

#include "NagaraGameMode.h"
#include "NagaraHUD.h"

ANagaraGameMode::ANagaraGameMode()
{
	// prototype combat HUD (health, Astra cooldown, controls)
	HUDClass = ANagaraHUD::StaticClass();
}

void ANagaraGameMode::StartPlay()
{
	Super::StartPlay();
	if (GEngine)
	{
		GEngine->SetMaxFPS(FrameRateCap);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_RUN frame rate capped at %.0f FPS"), FrameRateCap);
	}
}
