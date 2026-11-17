// NAGARA - Settings (design S4, sec. 2 and wireframe sec. 3.2): tabs Graphics, Audio, Controls, Gameplay, Accessibility.
//
//  - Graphics is STAGED: changes wait for Apply (F / gamepad X). Leaving with unapplied changes asks Apply or Discard.
//    A display-mode or resolution change asks "Keep these display settings?" and reverts after 15 s with no answer.
//  - The other tabs are LIVE: they take effect as you change them and are saved when you leave the tab or the screen.
//  - A gold diamond marks any option that differs from its default. Reset tab: R / gamepad Y, then confirm.
//  - The right-hand pane explains the focused option, what it costs, and whether it needs a restart.
//  - Rows marked PC-only are hidden on Android / iOS.
// Q / E or LB / RB switch tabs. Left / Right change a value; click or tap a row to step a list, or use its arrows.
//
// Layout "the ledger beside the trunk" (CommonUI; own design, see INTEGRATION.md sec. 5): the Great Tree's trunk runs
// down the left edge as on the title; the five tabs branch off it; the options are ruled ledger lines (label left,
// value right); a gold hairline separates the description; Apply / Reset tab / BACK sit bottom right, BACK in
// emerald as the way out. No framed panel.

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraGameUserSettings.h"
#include "NagaraSettingsScreen.generated.h"

class UScrollBox;
class UTextBlock;
class UVerticalBox;

/** One settings row (plain C++; not reflected) */
struct FNagaraSettingOption
{
	FText Label;
	FText Description;
	FText Cost;                 // e.g. "Effect on frame rate: large"
	bool bRestart = false;
	bool bStaged = false;       // Graphics: waits for Apply
	bool bPCOnly = false;
	TArray<FText> Choices;      // empty = slider
	float Min = 0.f, Max = 100.f, Step = 5.f, FineStep = 1.f;
	float Default = 0.f;
	TFunction<float()> Get;
	TFunction<void(float)> Set;
	TFunction<bool()> IsEnabled;     // optional
	TFunction<FText(float)> Format;  // optional slider label
	bool bWrap = true;               // lists wrap with Left / Right; long lists (resolution) do not
};

enum class ENagaraSettingsTab : uint8 { Graphics, Audio, Controls, Gameplay, Accessibility, Num };

UCLASS()
class UNagaraSettingsScreen : public UNagaraScreen
{
	GENERATED_BODY()

public:

	virtual void OnBack() override;

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual void OnAdjustItem(int32 Index, int32 Direction, bool bFine) override;
	virtual bool HandleExtraKey(const FKey& Key) override;
	virtual void OnButtonClicked(int32 Id) override;
	virtual void OnFocusChanged(int32 NewIndex) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	void BuildOptions(ENagaraSettingsTab Tab, TArray<FNagaraSettingOption>& Out);
	void BuildResolutionList();
	void RebuildRows();
	void RefreshRows();
	void UpdateDescription();
	void UpdateTabBar();

	void ChangeValue(int32 Index, int32 Direction, bool bFine, bool bForceWrap);
	void SwitchTab(int32 Delta);
	void SwitchTabTo(int32 NewTab);
	/** Runs Next now, or after Apply / Discard when Graphics has unapplied changes */
	void LeaveGraphicsThen(TFunction<void()> Next);
	void ApplyGraphicsNow(TFunction<void()> Then);
	void DiscardGraphics();
	void AskResetTab();
	void ResetTab();
	void SaveLive();
	FText FormatValue(const FNagaraSettingOption& O, float V) const;
	bool IsGraphicsTab() const { return TabIndex == static_cast<int32>(ENagaraSettingsTab::Graphics); }

	TArray<FNagaraSettingOption> Options;
	TWeakObjectPtr<UNagaraGameUserSettings> Settings;
	int32 TabIndex = 0;
	bool bGraphicsDirty = false;
	FNagaraGraphicsSnapshot AppliedSnapshot;
	TArray<FIntPoint> Resolutions;

	UPROPERTY() TArray<TObjectPtr<UNagaraButton>> TabButtons;
	UPROPERTY() TObjectPtr<UVerticalBox> RowsBox = nullptr;
	UPROPERTY() TObjectPtr<UScrollBox> RowsScroll = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> DescTitle = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> DescBody = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> DescCost = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> DescApply = nullptr;
	UPROPERTY() TObjectPtr<UNagaraButton> ApplyButton = nullptr;
};
