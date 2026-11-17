// NAGARA - title map game mode. See the header.

#include "NagaraMenuGameMode.h"
#include "NagaraMenuPlayerController.h"
#include "GameFramework/HUD.h"

ANagaraMenuGameMode::ANagaraMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ANagaraMenuPlayerController::StaticClass();
	HUDClass = AHUD::StaticClass();
}
