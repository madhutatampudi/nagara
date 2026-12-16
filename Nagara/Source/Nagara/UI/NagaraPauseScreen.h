// NAGARA - In-game Pause menu (mode-aware tracker + Resume, Moves & Controls, Settings, Restart/Abandon, Title, Quit).
#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraPauseScreen.generated.h"

class UVerticalBox;

UCLASS()
class UNagaraPauseScreen : public UNagaraScreen
{
	GENERATED_BODY()

public:

	static void Open(APlayerController* PC);

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void OnActivateItem(int32 Index) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	void RefreshTracker();
	void AskRestartOrAbandon();
	void AskReturnToTitle();
	void AskQuit();

	enum class EPauseItem : uint8 { Resume, Gear, Moves, Settings, Restart, Title, Quit };
	TArray<EPauseItem> Entries;

	UPROPERTY() TObjectPtr<UVerticalBox> TrackerBox = nullptr;
	UPROPERTY() TObjectPtr<UWidget> Ledger = nullptr;
	bool bSettled = false;
};
