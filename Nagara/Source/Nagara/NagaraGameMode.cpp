// Copyright Epic Games, Inc. All Rights Reserved.

#include "NagaraGameMode.h"
#include "NagaraHUD.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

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
		// launch switches for measuring: -NagaraFrameCap=N (0 = uncapped) and -NagaraScreenPct=N (render resolution %, the
		// engine's temporal upscaler fills the rest). Without them the game runs capped at FrameRateCap, native resolution.
		float Cap = FrameRateCap;
		FParse::Value(FCommandLine::Get(), TEXT("NagaraFrameCap="), Cap);
		GEngine->SetMaxFPS(Cap);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_RUN frame rate capped at %.0f FPS"), Cap);
		float ScreenPct = RenderScalePercent;
		FParse::Value(FCommandLine::Get(), TEXT("NagaraScreenPct="), ScreenPct);
		if (ScreenPct > 0.f)
		{
			if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
			{
				Var->Set(ScreenPct, ECVF_SetByCode);
			}
			UE_LOG(LogTemp, Display, TEXT("NAGARA_RUN screen percentage %.0f"), ScreenPct);
		}
	}
}
