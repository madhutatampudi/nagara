// NAGARA - the one full-screen UI root per player: two CommonUI activatable stacks.
//   MenuStack  - title, settings, credits (only the top one shows)
//   ModalStack - confirm dialogs, drawn above the menu they belong to
// Built in C++ (no Blueprint). Stack transitions are off: each screen animates itself.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NagaraRootLayout.generated.h"

class UCommonActivatableWidgetStack;

UCLASS()
class UNagaraRootLayout : public UUserWidget
{
	GENERATED_BODY()

public:

	/** Builds the stacks if needed (safe to call before the widget is on screen) */
	void EnsureBuilt();

	UCommonActivatableWidgetStack* GetMenuStack() { EnsureBuilt(); return MenuStack; }
	UCommonActivatableWidgetStack* GetModalStack() { EnsureBuilt(); return ModalStack; }

protected:

	virtual TSharedRef<SWidget> RebuildWidget() override;

private:

	UPROPERTY() TObjectPtr<UCommonActivatableWidgetStack> MenuStack = nullptr;
	UPROPERTY() TObjectPtr<UCommonActivatableWidgetStack> ModalStack = nullptr;
};
