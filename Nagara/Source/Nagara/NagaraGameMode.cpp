// Copyright Epic Games, Inc. All Rights Reserved.

#include "NagaraGameMode.h"
#include "NagaraHUD.h"
#include "UI/NagaraGameUserSettings.h"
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
		// The player's saved choice owns the cap (owner decision 2026-11-17, game-shell design Q1-b: 30 default; 30/60/120/
		// uncapped). Scripted checks and measurements (any -Nagara* switch) keep FrameRateCap, so their results never
		// depend on a player's saved 60. Without the Nagara settings class this stays exactly as before (30).
		const UNagaraGameUserSettings* PlayerSettings = UNagaraGameUserSettings::Get();
		const bool bPlayerOwnsVideo = PlayerSettings && !NagaraSettingsMath::IsMeasurementRun(FCommandLine::Get());
		float Cap = bPlayerOwnsVideo ? NagaraSettingsMath::SnapFrameCap(PlayerSettings->GetFrameRateLimit()) : FrameRateCap;
		FParse::Value(FCommandLine::Get(), TEXT("NagaraFrameCap="), Cap);
		GEngine->SetMaxFPS(Cap);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_RUN frame rate capped at %.0f FPS"), Cap);
		// Render resolution: Settings > Graphics owns it for players (0 = leave the saved value alone); checks keep RenderScalePercent.
		float ScreenPct = bPlayerOwnsVideo ? 0.f : RenderScalePercent;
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
