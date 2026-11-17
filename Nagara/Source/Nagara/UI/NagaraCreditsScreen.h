// NAGARA - credits (design S10), CommonUI. Scrolls on its own; Up / Down scroll it; Back or BACK leaves.
// Same trunk on the left as the title, the names hang beside it.
// Every name here is PLACEHOLDER until the owner gives the studio / maker name, and the asset list should be
// generated from Docs/Assets/*.md before release (design S10 rule: an asset must be in the credits to ship).

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraCreditsScreen.generated.h"

class UScrollBox;

UCLASS()
class UNagaraCreditsScreen : public UNagaraScreen
{
	GENERATED_BODY()

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void OnButtonClicked(int32 Id) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	UPROPERTY() TObjectPtr<UScrollBox> Scroll = nullptr;
	float Offset = 0.f;
	float PauseAutoScroll = 1.5f;
};
