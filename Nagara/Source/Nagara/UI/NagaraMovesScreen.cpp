// NAGARA - Moves & Controls screen implementation.

#include "NagaraMovesScreen.h"
#include "NagaraGameUserSettings.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SafeZone.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

void UNagaraMovesScreen::BuildTree()
{
	const float TrunkX = NagaraUI::IsDesktop() ? 110.f : 48.f;
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Bg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Bg->SetBrushColor(NagaraUI::Obsidian(0.92f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Bg)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UImage* Trunk = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Trunk->SetBrush(NagaraUI::SolidBrush(NagaraUI::GoldDim()));
	Trunk->SetDesiredSizeOverride(FVector2D(2.f, 8.f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Trunk)) { S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Fill); S->SetPadding(FMargin(TrunkX, 0.f, 0.f, 0.f)); }

	USafeZone* Safe = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Safe)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Safe->AddChild(Main);
	Main->SetRenderTranslation(FVector2D(0.f, 0.f));

	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(MakeText(LOCTEXT("MovesTitle", "MOVES & CONTROLS"), 32.f, NagaraUI::Gold(), true, 220)))
	{
		S->SetPadding(FMargin(TrunkX + 44.f, 44.f, 48.f, 16.f));
	}

	UScrollBox* BodyScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	BodyScroll->SetScrollBarVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(BodyScroll))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(TrunkX + 44.f, 0.f, 48.f, 12.f));
	}

	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	BodyScroll->AddChild(Columns);

	ControlsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = Columns->AddChildToHorizontalBox(ControlsBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(0.f, 0.f, 36.f, 0.f));
	}

	UVerticalBox* MovesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = Columns->AddChildToHorizontalBox(MovesBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(16.f, 0.f, 0.f, 0.f));
	}

	auto AddMoveLine = [&](const FText& Key, const FText& Desc)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* K = MakeText(Key, 15.f, NagaraUI::GoldBright(), true, 40);
		UTextBlock* D = MakeText(Desc, 15.f, NagaraUI::Parchment());
		D->SetAutoWrapText(true);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(K)) { S->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f)); }
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(D)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		if (UVerticalBoxSlot* S = MovesBox->AddChildToVerticalBox(Row)) { S->SetPadding(FMargin(0.f, 5.f)); }
	};

	if (UVerticalBoxSlot* S = MovesBox->AddChildToVerticalBox(MakeText(LOCTEXT("CombosHdr", "SWORD & ASTRA TECHNIQUES"), 18.f, NagaraUI::Gold(), true, 140)))
	{
		S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	}
	AddMoveLine(LOCTEXT("MvLight", "LIGHT STRING"), LOCTEXT("MvLightD", "Light x4 - fast slashing combo ending in a sweeping strike."));
	AddMoveLine(LOCTEXT("MvFinisher", "RISING FINISHER"), LOCTEXT("MvFinisherD", "Light, Light, Heavy, Light - launches and staggers nearby raiders."));
	AddMoveLine(LOCTEXT("MvHeavy", "CRUSHING STRING"), LOCTEXT("MvHeavyD", "Heavy x3 - Heavy -> Cleave -> Earthshaker ground slam."));
	AddMoveLine(LOCTEXT("MvCharged", "CHARGED BREAK"), LOCTEXT("MvChargedD", "Hold Heavy - shatters enemy shields (gold guard discs)."));
	AddMoveLine(LOCTEXT("MvParry", "PERFECT BLOCK"), LOCTEXT("MvParryD", "Raise Guard just before a gold-flashing swing lands; the attacker reels, open to an Execution."));
	AddMoveLine(LOCTEXT("MvExecution", "EXECUTION"), LOCTEXT("MvExecutionD", "Light on an enemy with the crimson mark: after a perfect block, a broken guard, or a full posture bar. Kills most foes."));
	AddMoveLine(LOCTEXT("MvRed", "DANGER TELLS"), LOCTEXT("MvRedD", "Gold flash can be parried. Crimson/Red strikes break guard - dodge instead."));
	AddMoveLine(LOCTEXT("MvAstra1", "VAJRA BREAKER [1]"), LOCTEXT("MvAstra1D", "Leaping thunder slam that shatters shields in a wide ring."));
	AddMoveLine(LOCTEXT("MvAstra2", "SERPENT'S REACH [2]"), LOCTEXT("MvAstra2D", "Forward emerald shockwave that pierces and knocks raiders back."));
	AddMoveLine(LOCTEXT("MvAstra3", "DIVINE BASTION [3]"), LOCTEXT("MvAstra3D", "Protective barrier absorbing incoming damage."));
	AddMoveLine(LOCTEXT("MvAstra4", "VAJRA STORM [4]"), LOCTEXT("MvAstra4D", "Electrifies blades and boosts attack damage briefly."));

	UVerticalBox* FooterNav = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(FooterNav))
	{
		S->SetPadding(FMargin(TrunkX + 44.f, 4.f, 48.f, 6.f));
	}
	HintsRowIndex = AddItem(FooterNav, ENagaraButtonKind::Row, LOCTEXT("ControlHintsRow", "CONTROL HINTS"), 18.f);

	UHorizontalBox* Foot = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Foot))
	{
		S->SetPadding(FMargin(TrunkX + 44.f, 4.f, 48.f, 22.f));
	}
	BackItemIndex = AddItem(Foot, ENagaraButtonKind::Word, LOCTEXT("Back", "BACK"), 20.f);
	if (UNagaraButton* BackBtn = GetItem(BackItemIndex)) { BackBtn->SetAccent(true); }

	PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
	if (UHorizontalBoxSlot* S = Foot->AddChildToHorizontalBox(PromptText))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetHorizontalAlignment(HAlign_Right);
		S->SetVerticalAlignment(VAlign_Center);
	}

	WrapNavigation(FooterNav, true);
	RebuildControlsColumn();
}

void UNagaraMovesScreen::OnScreenActivated()
{
	BuiltForInput = GetInputType();
	RebuildControlsColumn();
	if (UNagaraButton* HintsRow = GetItem(HintsRowIndex))
	{
		const int32 Mode = UNagaraGameUserSettings::Get() ? UNagaraGameUserSettings::Get()->ControlHints : NagaraDefaults::ControlHints;
		HintsRow->SetValueText(HintChoiceText(Mode));
	}
	FocusIndex = BackItemIndex;
}

void UNagaraMovesScreen::RebuildControlsColumn()
{
	if (!ControlsBox) { return; }
	ControlsBox->ClearChildren();

	const bool bPad = (BuiltForInput == ECommonInputType::Gamepad);
	const bool bTouch = (BuiltForInput == ECommonInputType::Touch);
	if (UVerticalBoxSlot* S = ControlsBox->AddChildToVerticalBox(MakeText(
		bPad ? LOCTEXT("CtrlPadHdr", "GAMEPAD CONTROLS") : (bTouch ? LOCTEXT("CtrlTouchHdr", "TOUCH CONTROLS") : LOCTEXT("CtrlKbmHdr", "KEYBOARD & MOUSE")),
		18.f, NagaraUI::Gold(), true, 140)))
	{
		S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	}

	auto AddBind = [&](const FText& Action, const FText& Input)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* A = MakeText(Action, 15.f, NagaraUI::Parchment());
		UTextBlock* B = MakeText(Input, 15.f, NagaraUI::GoldBright(), true, 40);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(A)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(B)) { S->SetHorizontalAlignment(HAlign_Right); }
		if (UVerticalBoxSlot* S = ControlsBox->AddChildToVerticalBox(Row)) { S->SetPadding(FMargin(0.f, 5.f)); }
	};

	if (bPad)
	{
		AddBind(LOCTEXT("ActMove", "Move / Camera"), LOCTEXT("PadMove", "Left Stick / Right Stick"));
		AddBind(LOCTEXT("ActSprint", "Sprint"), LOCTEXT("PadSprint", "Click Left Stick"));
		AddBind(LOCTEXT("ActLight", "Light Attack"), LOCTEXT("PadLight", "X"));
		AddBind(LOCTEXT("ActHeavy", "Heavy / Charged"), LOCTEXT("PadHeavy", "Y (Hold)"));
		AddBind(LOCTEXT("ActBlock", "Block / Perfect Block"), LOCTEXT("PadBlock", "LB"));
		AddBind(LOCTEXT("ActDodge", "Dodge"), LOCTEXT("PadDodge", "B"));
		AddBind(LOCTEXT("ActAstra", "Cast Astra / Switch"), LOCTEXT("PadAstra", "RB / D-Pad"));
		AddBind(LOCTEXT("ActInteract", "Interact / Talk"), LOCTEXT("PadInteract", "Y near prompt"));
		AddBind(LOCTEXT("ActPause", "Pause"), LOCTEXT("PadPause", "Menu"));
	}
	else if (bTouch)
	{
		AddBind(LOCTEXT("ActMove", "Move"), LOCTEXT("TouchMove", "Left Pad (Push far to Sprint)"));
		AddBind(LOCTEXT("ActCombat", "Attack / Guard / Dodge"), LOCTEXT("TouchCombat", "Right Action Buttons"));
		AddBind(LOCTEXT("ActAstra", "Astra"), LOCTEXT("TouchAstra", "Astra Wheel"));
		AddBind(LOCTEXT("ActPause", "Pause"), LOCTEXT("TouchPause", "Device Back"));
	}
	else
	{
		AddBind(LOCTEXT("ActMove", "Move / Camera"), LOCTEXT("KbmMove", "WASD / Mouse"));
		AddBind(LOCTEXT("ActSprint", "Sprint"), LOCTEXT("KbmSprint", "Left Shift"));
		AddBind(LOCTEXT("ActLight", "Light Attack"), LOCTEXT("KbmLight", "Left Click"));
		AddBind(LOCTEXT("ActHeavy", "Heavy / Charged Break"), LOCTEXT("KbmHeavy", "Right Click or F (Hold)"));
		AddBind(LOCTEXT("ActBlock", "Block / Perfect Block"), LOCTEXT("KbmBlock", "Q or Middle Mouse"));
		AddBind(LOCTEXT("ActDodge", "Dodge"), LOCTEXT("KbmDodge", "Space"));
		AddBind(LOCTEXT("ActAstra", "Cast / Switch Astra"), LOCTEXT("KbmAstra", "E / Keys 1-4"));
		AddBind(LOCTEXT("ActInteract", "Interact / Talk"), LOCTEXT("KbmInteract", "R"));
		AddBind(LOCTEXT("ActPause", "Pause"), LOCTEXT("KbmPause", "Esc"));
	}
}

FText UNagaraMovesScreen::HintChoiceText(int32 Mode) const
{
	switch (FMath::Clamp(Mode, 0, 2))
	{
	case 0: return LOCTEXT("HintsAlways", "Always");
	case 2: return LOCTEXT("HintsNever", "Never");
	default: return LOCTEXT("HintsAuto", "Automatic");
	}
}

void UNagaraMovesScreen::OnAdjustItem(int32 Index, int32 Direction, bool bFine)
{
	if (Index != HintsRowIndex) { return; }
	if (UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get())
	{
		Settings->ControlHints = (Settings->ControlHints + (Direction >= 0 ? 1 : 2)) % 3;
		Settings->ApplyRuntime(GetWorld());
		Settings->SaveSettings();
		if (UNagaraButton* HintsRow = GetItem(HintsRowIndex))
		{
			HintsRow->SetValueText(HintChoiceText(Settings->ControlHints));
		}
	}
}

void UNagaraMovesScreen::OnActivateItem(int32 Index)
{
	if (Index == HintsRowIndex)
	{
		OnAdjustItem(HintsRowIndex, 1, false);
	}
	else if (Index == BackItemIndex)
	{
		OnBack();
	}
}

FText UNagaraMovesScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType != BuiltForInput)
	{
		const_cast<UNagaraMovesScreen*>(this)->BuiltForInput = InputType;
		const_cast<UNagaraMovesScreen*>(this)->RebuildControlsColumn();
	}
	if (InputType == ECommonInputType::Touch) { return FText::GetEmpty(); }
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("MovesPad", "(A) Select     (B) Back") : LOCTEXT("MovesKeys", "Enter  Select     Esc  Back");
}

#undef LOCTEXT_NAMESPACE
