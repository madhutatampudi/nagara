// NAGARA - 1-of-3 Specialist Boon draft modal with 0.40s mash-lock and uniform card layout.
// Boon titles and copy are PLACEHOLDER until owner narrative lock.
#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraBoonScreen.generated.h"

class UImage;
class USizeBox;

UCLASS()
class UNagaraBoonScreen : public UNagaraScreen
{
	GENERATED_BODY()

public:

	static void OpenDraft(APlayerController* PC, const TArray<FName>& InChoices, const FText& InSourceTitle, bool bSaveToStory);

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual bool NativeOnHandleBackAction() override;
	virtual void OnBack() override {}
	virtual bool HandleExtraKey(const FKey& Key) override;
	virtual void OnActivateItem(int32 Index) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	void CommitChoice(int32 Index);
	void RefreshDraft();
	int32 CardUnder(const FPointerEvent& Event) const;

	UPROPERTY(Transient) TObjectPtr<UTextBlock> Heading;
	UPROPERTY(Transient) TArray<TObjectPtr<USizeBox>> Cards;
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> Edges;
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> Glows;
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> Gems;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> Tags;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> Titles;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> Ranks;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> Descriptions;
	TArray<float> Highlights;

	TArray<FName> Choices;
	FText SourceTitle;
	bool bPersistStory = false;
	float MashLockTimer = 0.40f;
};
