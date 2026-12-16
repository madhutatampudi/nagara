// NAGARA - base class for every menu screen (CommonUI activatable widget).
//
// Screens live in the CommonUI activatable stacks of UNagaraRootLayout (menus below, dialogs above). CommonUI gives:
//  - one active screen at a time with focus restored when the one above closes (stack + GetDesiredFocusTarget);
//  - menu input mode while a screen is active (GetDesiredInputConfig), so a menu press can never swing the sword;
//  - Back through the CommonUI back action (Esc / gamepad B / Android Back, from UNagaraUIInputData), with a plain
//    key fallback here in case the input data table is missing (fail-closed);
//  - the current input method (mouse and keyboard / gamepad / touch) for the prompt line, from UCommonInputSubsystem.
// Navigation between buttons is Slate's own (real focus, D-pad / stick / arrows / Tab); lists wrap at the ends.
// The whole tree is built in C++ (BuildTree) when CommonUI first asks for the Slate widget; screens may be pooled
// and re-activated, so per-activation setup goes in OnScreenActivated.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonInputTypeEnum.h"
#include "NagaraButton.h"
#include "NagaraScreen.generated.h"

class UOverlay;
class UPanelWidget;
class UTextBlock;
class UNagaraUIManager;

USTRUCT()
struct FNagaraScaledText
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UTextBlock> Text = nullptr;
	float Size = 16.f;
	bool bBold = false;
	int32 LetterSpacing = 0;
};

UCLASS(Abstract)
class UNagaraScreen : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:

	UNagaraScreen(const FObjectInitializer& ObjectInitializer);

	/** Back / Esc / B / Android Back. Default: close this screen. */
	virtual void OnBack();
	/** Closes this screen (CommonUI removes it from its stack and re-activates the one below) */
	void CloseScreen();
	/** Puts focus back on the remembered item (after a dialog on the other layer closes) */
	void RestoreFocus();

	// ---- called by UNagaraButton
	void HandleButtonClicked(UNagaraButton* Button);
	void HandleItemFocused(UNagaraButton* Button);
	void HandleItemAdjust(int32 Index, int32 Direction, bool bFine);

protected:

	// ---- UUserWidget / CommonUI
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual bool NativeOnHandleBackAction() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	// ---- for subclasses
	/** Build the widget tree here (WidgetTree->RootWidget must be set) */
	virtual void BuildTree() {}
	/** Every activation, including re-activation after the screen above closed or a pooled reuse */
	virtual void OnScreenActivated() {}
	virtual void OnActivateItem(int32 Index) {}
	virtual void OnAdjustItem(int32 Index, int32 Direction, bool bFine) {}
	/** Extra keys (tabs, Apply, Reset). Return true when handled. */
	virtual bool HandleExtraKey(const FKey& Key) { return false; }
	/** Non-item buttons (footer, tabs, arrows) report their id here */
	virtual void OnButtonClicked(int32 Id) {}
	virtual void OnFocusChanged(int32 NewIndex) {}
	/** Prompt line text for the current input method */
	virtual FText GetPromptText(ECommonInputType InputType) const;

	// ---- builders (all text goes through FText / NSLOCTEXT: UI rule)
	UTextBlock* MakeText(const FText& Text, float Size, const FLinearColor& Color, bool bBold = false, int32 LetterSpacing = 0);
	/** The living background (NagaraGloom): smoke, embers, black edges. Dark = how much of what is behind is blacked out. */
	void AddGloom(UOverlay* Root, float Dark);
	/** A worn tapered line across a column */
	UWidget* MakeRule(float Width);
	/** A focus stop. Adds it to Parent (vertical / horizontal box or any panel) and returns the item index. */
	int32 AddItem(UPanelWidget* Parent, ENagaraButtonKind Kind, const FText& Label, float Size = 22.f);
	/** A mouse / touch button with its own hotkey (not a focus stop); clicks go to OnButtonClicked(Id) */
	UNagaraButton* MakeButton(ENagaraButtonKind Kind, const FText& Label, int32 Id, float Size = 18.f);
	/** Wrap Up / Down (or Left / Right) navigation inside a list (design sec. 4: lists wrap at the ends) */
	void WrapNavigation(UWidget* List, bool bVertical);
	/** Drops the items (settings tabs rebuild their rows) */
	void ClearItems();
	/** Forgets non-item buttons with Id >= MinId (row arrows rebuilt with the rows) */
	void ForgetButtons(int32 MinId);

	void SetFocusIndex(int32 Index);
	void SetItemEnabled(int32 Index, bool bEnabled);
	void SetItemVisible(int32 Index, bool bVisible);
	bool IsItemUsable(int32 Index) const;
	UNagaraButton* GetItem(int32 Index) const { return Items.IsValidIndex(Index) ? Items[Index].Get() : nullptr; }
	int32 NumItems() const { return Items.Num(); }

	void RefreshPrompt();
	void RefreshFonts();
	float GetTextScale() const;
	ECommonInputType GetInputType() const;
	UNagaraUIManager* GetUIManager() const;
	/** Settings > Accessibility > Reduce motion */
	bool IsReduceMotion() const;
	/** Seconds since this screen was last activated (drives pulses and intros) */
	float GetScreenTime() const { return ScreenTime; }

	/** Prompt line; subclasses place it */
	UPROPERTY() TObjectPtr<UTextBlock> PromptText = nullptr;
	int32 FocusIndex = 0;

private:

	void HandleInputMethodChanged(ECommonInputType NewType);

	UPROPERTY() TArray<TObjectPtr<UNagaraButton>> Items;
	UPROPERTY() TArray<TObjectPtr<UNagaraButton>> Buttons;
	UPROPERTY() TArray<FNagaraScaledText> ScaledTexts;

	FDelegateHandle InputMethodHandle;
	float ScreenTime = 0.f;
	float LastTextScale = 1.f;
	bool bTreeBuilt = false;
	bool bFocusNextTick = false;
};
