// NAGARA - Death screen with 0.35s mash-lock and Story vs Open World separation.
// Story Mode retries calmly from the last checkpoint with zero loop lore/text; Open World turns time back.
#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraDeathScreen.generated.h"

UCLASS()
class UNagaraDeathScreen : public UNagaraScreen
{
	GENERATED_BODY()

public:

	static void Open(APlayerController* PC);
	bool IsStoryVariant() const { return bStoryVariant; }
	void ContinueFromCheckpoint();

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual bool NativeOnHandleBackAction() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	void BeginNextLoop();
	void ReturnToTitle();

	float MashLockTimer = 0.35f;
	bool bStoryVariant = false;
};
