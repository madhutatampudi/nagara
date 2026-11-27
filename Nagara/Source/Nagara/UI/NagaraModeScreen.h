// NAGARA - game mode select, opened by START GAME on the title (owner request 2026-11-18).
//   STORY MODE  - placeholder, "COMING SOON", cannot be chosen
//   OPEN WORLD  - the procedural forest (Lvl_ForestWorldV2): shows the loading screen, then opens the level
//   BACK        - returns to the title
// Same gilded frame and plates as the title (art cut from the owner's reference images, Tools/UIArt).

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraModeScreen.generated.h"

class UImage;
class UWidget;

UCLASS()
class UNagaraModeScreen : public UNagaraScreen
{
	GENERATED_BODY()

protected:

	virtual void BuildTree() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual bool NativeOnHandleBackAction() override;

private:

	void BeginLoading(const FString& MapPath, bool bStoryMode);
	void OpenPendingMap();

	UPROPERTY() TObjectPtr<UWidget> FrameWidget = nullptr;
	UPROPERTY() TObjectPtr<UWidget> LoadingLayer = nullptr;
	UPROPERTY() TObjectPtr<UImage> LoadingBar = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> LoadingLabel = nullptr;
	FString PendingMap;
	bool bPendingStory = false;
	bool bLoading = false;
	int32 LoadTicks = 0;
	float LoadTime = 0.f;
};
