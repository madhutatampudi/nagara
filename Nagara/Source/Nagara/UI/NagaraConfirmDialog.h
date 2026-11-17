// NAGARA - shared yes/no dialog (design S11): quit, reset tab, apply-or-discard, keep display mode.
// Focus starts on the SAFE choice (No / Cancel). Plain wording that says what is lost.
// With a countdown (display-mode safety, design sec. 2 "15 s Keep these settings?") running out counts as No.
//
// Look: not a box. A full-width band across the middle of the screen, like a notice pinned across the trunk of
// the Great Tree: dim world above and below, gold hairlines on the band's edges, words left-aligned on the same
// line as the menus' trunk. Lives on the CommonUI modal stack, above the menu it belongs to.

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraConfirmDialog.generated.h"

class UTextBlock;

UCLASS()
class UNagaraConfirmDialog : public UNagaraScreen
{
	GENERATED_BODY()

public:

	/** Opens a dialog over the current screen. NoText empty = a single OK button. */
	static UNagaraConfirmDialog* Open(APlayerController* PC, const FText& Title, const FText& Body, const FText& YesText, const FText& NoText,
		TFunction<void()> OnYes, TFunction<void()> OnNo = nullptr, TFunction<void()> OnCancel = nullptr, float CountdownSeconds = 0.f);

	virtual void OnBack() override;

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	void Finish(int32 Choice); // 0 yes, 1 no, 2 cancel
	void UpdateBody();

	FText TitleText, BodyText, YesLabel, NoLabel;
	TFunction<void()> YesFn, NoFn, CancelFn;
	float Countdown = 0.f;
	float Appear = 0.f;
	bool bFinished = false;
	static constexpr int32 YesIndex = 0;
	static constexpr int32 NoIndex = 1;

	UPROPERTY() TObjectPtr<UWidget> Band = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> TitleBlock = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> BodyBlock = nullptr;
};
