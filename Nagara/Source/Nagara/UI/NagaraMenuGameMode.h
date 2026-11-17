// NAGARA - game mode for the title map (Lvl_Title): no pawn, no HUD, a controller that opens the title menu.
// Picked for Lvl_Title by its World Settings (Tools/Python/ui_setup_assets.py) and, as a backstop, by a
// GameModeMapPrefixes entry (INTEGRATION.md). Gameplay maps keep ANagaraGameMode and its 30 FPS cap.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NagaraMenuGameMode.generated.h"

UCLASS()
class ANagaraMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANagaraMenuGameMode();
};
