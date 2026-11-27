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
	/** Creates a menu screen and runs Init before building/activating it */
	UNagaraScreen* PushScreen(TSubclassOf<UNagaraScreen> ScreenClass, TFunctionRef<void(UNagaraScreen&)> Init);
	/** Same on the dialog layer; Init runs before the dialog is built and shown */
	UNagaraScreen* PushDialog(TSubclassOf<UNagaraScreen> DialogClass, TFunctionRef<void(UNagaraScreen&)> Init);
	/** A dialog closed: focus goes back to the menu under it */
	void NotifyDialogClosed();
	/** True when any menu or modal dialog is currently active */
	bool HasActiveUI() const;
	/** When enabled (gameplay HUD screens), closing the last UI stack item restores game input and unpauses */
	void SetAutoRestoreOnEmpty(bool bEnable) { bAutoRestoreOnEmpty = bEnable; }
	/** Removes every screen; with bRestoreGameInput input goes back to the game, cursor hidden */
	void ClearAll(bool bRestoreGameInput);

	APlayerController* GetPlayerController() const;

private:

	UNagaraRootLayout* EnsureLayout();
	void HandleStackDisplayedChanged(UCommonActivatableWidget* NewActive);

	TWeakObjectPtr<UNagaraRootLayout> Layout;
	bool bAutoRestoreOnEmpty = false;
	bool bClearing = false;
};
