// NAGARA - game mode select, opened by START GAME on the title (owner request 2026-11-18).
//   STORY MODE  - placeholder, "COMING SOON", cannot be chosen
//   OPEN WORLD  - opens the world page: the five open-world layouts (NagaraWorlds) and RANDOM WORLD; picking one
//                 shows the loading screen, then opens Lvl_ForestWorldV2 in that world (owner 2026-11-28)
//   BACK        - returns to the title
// Same gilded frame and plates as the title (art cut from the owner's reference images, Tools/UIArt).

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraModeScreen.generated.h"

class UImage;
class UWidget;
class UPanelWidget;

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
	virtual void OnBack() override;

private:

	void BeginLoading(const FString& MapPath, bool bStoryMode);
	void OpenPendingMap();
	/** STORY MODE, OPEN WORLD, BACK */
	void ShowModePage();
	/** World 1..5, RANDOM WORLD, BACK */
	void ShowWorldPage();

	UPROPERTY() TObjectPtr<UWidget> FrameWidget = nullptr;
	UPROPERTY() TObjectPtr<UWidget> LoadingLayer = nullptr;
	UPROPERTY() TObjectPtr<UImage> LoadingBar = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> LoadingLabel = nullptr;
	UPROPERTY() TObjectPtr<UPanelWidget> ModePlates = nullptr;
	UPROPERTY() TObjectPtr<UPanelWidget> StoryRowPanel = nullptr;
	UPROPERTY() TObjectPtr<UWidget> StoryTagWidget = nullptr;
	UPROPERTY() TObjectPtr<UPanelWidget> WorldList = nullptr;
	bool bWorldPage = false;
	/** World chosen on the world page: 1..5, or 0 for a random world */
	int32 PendingWorld = 0;
	FString PendingMap;
	bool bPendingStory = false;
	bool bLoading = false;
	int32 LoadTicks = 0;
	float LoadTime = 0.f;
};
