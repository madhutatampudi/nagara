// NAGARA - Moves & Controls reference screen, pushed above Pause (Esc/B closes back to Pause).
#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraMovesScreen.generated.h"

class UVerticalBox;

UCLASS()
class UNagaraMovesScreen : public UNagaraScreen
{
	GENERATED_BODY()

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual void OnAdjustItem(int32 Index, int32 Direction, bool bFine) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	void RebuildControlsColumn();
	FText HintChoiceText(int32 Mode) const;

	UPROPERTY() TObjectPtr<UVerticalBox> ControlsBox = nullptr;
	int32 HintsRowIndex = INDEX_NONE;
	int32 BackItemIndex = INDEX_NONE;
	ECommonInputType BuiltForInput = ECommonInputType::MouseAndKeyboard;
};
