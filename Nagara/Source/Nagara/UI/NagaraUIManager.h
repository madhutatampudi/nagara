// NAGARA - per-player UI entry point (local player subsystem) over the CommonUI root layout.
//
//  - Creates UNagaraRootLayout once per map and adds it to the player's screen.
//  - PushScreen puts a menu screen on the menu stack; PushDialog puts a dialog on the modal stack above it.
//  - CommonUI (the activatable widgets' input config) switches to menu input while a screen is active.
//  - ClearAll removes everything and, for New Run, hands input back to the game explicitly (game input config,
//    game-only input mode, cursor hidden), so the next map never starts with menu input.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "NagaraUIManager.generated.h"

class APlayerController;
class UCommonActivatableWidget;
class UNagaraRootLayout;
class UNagaraScreen;

UCLASS()
class UNagaraUIManager : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:

	static UNagaraUIManager* Get(const APlayerController* PC);

	/** Creates (or reuses from the stack's pool) a screen and activates it on top of the menu stack */
	UNagaraScreen* PushScreen(TSubclassOf<UNagaraScreen> ScreenClass);
	/** Same on the dialog layer; Init runs before the dialog is built and shown */
	UNagaraScreen* PushDialog(TSubclassOf<UNagaraScreen> DialogClass, TFunctionRef<void(UNagaraScreen&)> Init);
	/** A dialog closed: focus goes back to the menu under it */
	void NotifyDialogClosed();
	/** Removes every screen; with bRestoreGameInput input goes back to the game, cursor hidden */
	void ClearAll(bool bRestoreGameInput);

	APlayerController* GetPlayerController() const;

private:

	UNagaraRootLayout* EnsureLayout();

	TWeakObjectPtr<UNagaraRootLayout> Layout;
};
