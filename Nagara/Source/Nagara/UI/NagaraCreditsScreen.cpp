// NAGARA - credits. See the header.

#include "NagaraCreditsScreen.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Framework/Application/SlateApplication.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

namespace { constexpr int32 CreditsIdBack = 1001; }

void UNagaraCreditsScreen::BuildTree()
{
	const float TrunkX = NagaraUI::IsDesktop() ? 140.f : 56.f;
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Bg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Bg->SetBrushColor(NagaraUI::Backdrop());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Bg)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UImage* Trunk = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Trunk->SetBrush(NagaraUI::SolidBrush(NagaraUI::GoldDim()));
	Trunk->SetDesiredSizeOverride(FVector2D(2.f, 8.f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Trunk)) { S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Fill); S->SetPadding(FMargin(TrunkX + 12.f, 0.f, 0.f, 0.f)); }

	Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	Scroll->SetScrollBarVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* S = Root->AddChildToOverlay(Scroll))
	{
		S->SetHorizontalAlignment(HAlign_Left);
		S->SetVerticalAlignment(VAlign_Fill);
		S->SetPadding(FMargin(TrunkX + 60.f, 80.f, 64.f, 120.f));
	}
	UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(Col);

	auto Heading = [&](const FText& T)
	{
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(MakeText(T, 28.f, NagaraUI::Gold(), true, 160))) { S->SetPadding(FMargin(0.f, 40.f, 0.f, 10.f)); }
	};
	auto Line = [&](const FText& T)
	{
		UTextBlock* B = MakeText(T, NagaraUI::BodyTextSize, NagaraUI::Parchment());
		B->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(B)) { S->SetPadding(FMargin(0.f, 3.f)); }
	};

	Heading(LOCTEXT("CrTitle", "NAGARA: THE FORGOTTEN YUGA"));
	Line(LOCTEXT("CrWorking", "(working title)"));
	Heading(LOCTEXT("CrMaker", "MADE BY"));
	Line(LOCTEXT("CrMakerName", "Studio name to come (PLACEHOLDER)"));
	Heading(LOCTEXT("CrEngine", "MADE WITH UNREAL ENGINE"));
	Line(LOCTEXT("CrEngineNote", "Wording and logo to be checked against the Epic EULA before release (PLACEHOLDER)"));
	Heading(LOCTEXT("CrAssets", "THIRD-PARTY ASSETS"));
	Line(LOCTEXT("CrPolyHaven", "Poly Haven textures and models (CC0), listed per set"));
	Line(LOCTEXT("CrAssetsNote", "Full list generated from Docs/Assets before release (PLACEHOLDER)"));
	Heading(LOCTEXT("CrFonts", "FONTS"));
	Line(LOCTEXT("CrFontNote", "Roboto (engine default font); licence to be checked before release"));
	Heading(LOCTEXT("CrThanks", "THANK YOU FOR PLAYING"));

	UHorizontalBox* Foot = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Foot))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Bottom);
		S->SetPadding(FMargin(TrunkX + 44.f, 0.f, 64.f, 28.f));
	}
	UNagaraButton* Back = MakeButton(ENagaraButtonKind::Word, LOCTEXT("Back", "BACK"), CreditsIdBack, 20.f);
	if (Back) { Back->SetAccent(true); Foot->AddChildToHorizontalBox(Back); }
	PromptText = MakeText(FText::GetEmpty(), 16.f, NagaraUI::Muted());
	if (UHorizontalBoxSlot* S = Foot->AddChildToHorizontalBox(PromptText)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetHorizontalAlignment(HAlign_Right); S->SetVerticalAlignment(VAlign_Center); }
}

void UNagaraCreditsScreen::OnScreenActivated()
{
	Offset = 0.f;
	PauseAutoScroll = 1.5f;
	if (Scroll) { Scroll->SetScrollOffset(0.f); }
}

void UNagaraCreditsScreen::OnButtonClicked(int32 Id)
{
	if (Id == CreditsIdBack) { OnBack(); }
}

void UNagaraCreditsScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Scroll)
	{
		return;
	}
	if (PauseAutoScroll > 0.f)
	{
		PauseAutoScroll -= InDeltaTime;
		return;
	}
	const float End = Scroll->GetScrollOffsetOfEnd();
	if (Offset < End)
	{
		// Reduce motion: no auto-scroll, the reader scrolls
		if (!IsReduceMotion())
		{
			Offset = FMath::Min(End, Offset + 40.f * InDeltaTime);
			Scroll->SetScrollOffset(Offset);
		}
	}
}

FReply UNagaraCreditsScreen::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bUp = Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;
	const bool bDown = Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;
	if (Scroll && (bUp || bDown))
	{
		Offset = FMath::Clamp(Offset + (bDown ? 120.f : -120.f), 0.f, Scroll->GetScrollOffsetOfEnd());
		Scroll->SetScrollOffset(Offset);
		PauseAutoScroll = 2.f;
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FText UNagaraCreditsScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch)
	{
		return FText::GetEmpty();
	}
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("CrPad", "(D-pad) Scroll     (B) Back") : LOCTEXT("CrKeys", "Up/Down  Scroll     Esc  Back");
}

#undef LOCTEXT_NAMESPACE
