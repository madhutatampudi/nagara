// Copyright Epic Games, Inc. All Rights Reserved.

#include "NagaraGameMode.h"
#include "NagaraHUD.h"

ANagaraGameMode::ANagaraGameMode()
{
	// prototype combat HUD (health, Astra cooldown, controls)
	HUDClass = ANagaraHUD::StaticClass();
}
