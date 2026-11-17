// NAGARA - confirm dialog (notice band). See the header.

#include "NagaraConfirmDialog.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

UNagaraConfirmDialog* UNagaraConfirmDialog::Open(APlayerController* PC, const FText& Title, const FText& Body, const FText& YesText, const FText& NoText,
	TFunction<void()> OnYes, TFunction<void()> OnNo, TFunction<void()> OnCancel, float CountdownSeconds)
{
	UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (!UI)
	{
		return nullptr;
	}
	UNagaraScreen* Screen = UI->PushDialog(UNagaraConfirmDialog::StaticClass(), [&](UNagaraScreen& W)
	{
		// runs before the dialog is built / re-activated (the stack may hand back a pooled instance)
		UNagaraConfirmDialog& D = static_cast<UNagaraConfirmDialog&>(W);
		D.TitleText = Title;
		D.BodyText = Body;
		D.YesLabel = YesText;
		D.NoLabel = NoText;
		D.YesFn = MoveTemp(OnYes);
		D.NoFn = MoveTemp(OnNo);
		D.CancelFn = MoveTemp(OnCancel);
		D.Countdown = CountdownSeconds;
		D.bFinished = false;
	});
	return Cast<UNagaraConfirmDialog>(Screen);
}

void UNagaraConfirmDialog::BuildTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	// dim the world (also blocks clicks on the menu behind)
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(NagaraUI::Obsidian(0.62f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Dim)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	// the band: hairline / body / hairline, full width
	UVerticalBox* BandBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Band = BandBox;
	BandBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	auto Hairline = [&]()
	{
		UImage* L = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		L->SetBrush(NagaraUI::SolidBrush(NagaraUI::GoldDim()));
		L->SetDesiredSizeOverride(FVector2D(8.f, 1.f));
		if (UVerticalBoxSlot* S = BandBox->AddChildToVerticalBox(L)) { S->SetHorizontalAlignment(HAlign_Fill); }
	};
	Hairline();
	UBorder* Body = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Body->SetBrushColor(NagaraUI::Charcoal(0.97f));
	Body->SetPadding(NagaraUI::IsDesktop() ? FMargin(236.f, 34.f, 120.f, 30.f) : FMargin(48.f, 28.f));
	if (UVerticalBoxSlot* S = BandBox->AddChildToVerticalBox(Body)) { S->SetHorizontalAlignment(HAlign_Fill); }
	Hairline();
	if (UOverlaySlot* S = Root->AddChildToOverlay(BandBox)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Center); }

	UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Body->SetContent(Col);
	TitleBlock = MakeText(FText::GetEmpty(), 30.f, NagaraUI::GoldBright(), true, 120);
	if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(TitleBlock)) { S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f)); }
	BodyBlock = MakeText(FText::GetEmpty(), NagaraUI::BodyTextSize, NagaraUI::Parchment());
	BodyBlock->SetAutoWrapText(true);
	if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(BodyBlock)) { S->SetPadding(FMargin(0.f, 0.f, 0.f, 22.f)); }

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Row)) { S->SetHorizontalAlignment(HAlign_Left); }
	AddItem(Row, ENagaraButtonKind::Word, FText::GetEmpty(), 20.f); // YesIndex 0
	AddItem(Row, ENagaraButtonKind::Word, FText::GetEmpty(), 20.f); // NoIndex 1
	WrapNavigation(Row, false);
	PromptText = MakeText(FText::GetEmpty(), 14.f, NagaraUI::Muted());
	if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(PromptText)) { S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(36.f, 0.f, 0.f, 0.f)); }
}

void UNagaraConfirmDialog::OnScreenActivated()
{
	bFinished = false;
	Appear = 0.f;
	if (TitleBlock) { TitleBlock->SetText(TitleText); }
	if (UNagaraButton* Yes = GetItem(YesIndex)) { Yes->SetLabel(YesLabel); }
	if (UNagaraButton* No = GetItem(NoIndex))
	{
		No->SetLabel(NoLabel);
		SetItemVisible(NoIndex, !NoLabel.IsEmpty());
	}
	// starting focus on the safe choice
	FocusIndex = NoLabel.IsEmpty() ? YesIndex : NoIndex;
	UpdateBody();
}

void UNagaraConfirmDialog::UpdateBody()
{
	if (!BodyBlock)
	{
		return;
	}
	if (Countdown > 0.f)
	{
		BodyBlock->SetText(FText::Format(LOCTEXT("CountdownBody", "{0}\nReverting in {1} s."), BodyText, FText::AsNumber(FMath::CeilToInt(Countdown))));
	}
	else
	{
		BodyBlock->SetText(BodyText);
	}
}

void UNagaraConfirmDialog::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// the band opens from its centre line (a quick fade with Reduce motion)
	if (Band && Appear < 1.f)
	{
		Appear = FMath::Min(1.f, Appear + InDeltaTime / (IsReduceMotion() ? 0.15f : 0.22f));
		const float E = NagaraUI::EaseOutCubic(Appear);
		Band->SetRenderOpacity(E);
		Band->SetRenderScale(FVector2D(1.f, IsReduceMotion() ? 1.f : FMath::Lerp(0.6f, 1.f, E)));
	}
	if (Countdown > 0.f && !bFinished)
	{
		Countdown -= FMath::Max(InDeltaTime, 0.f); // real time: the dialog may sit over a paused world
		if (Countdown <= 0.f)
		{
			Finish(1);
			return;
		}
		UpdateBody();
	}
}

void UNagaraConfirmDialog::OnActivateItem(int32 Index)
{
	Finish(Index == YesIndex ? 0 : 1);
}

void UNagaraConfirmDialog::OnBack()
{
	Finish(2);
}

FText UNagaraConfirmDialog::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch)
	{
		return FText::GetEmpty();
	}
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("DlgPad", "(A) Select   (B) Cancel") : LOCTEXT("DlgKeys", "Enter  Select   Esc  Cancel");
}

void UNagaraConfirmDialog::Finish(int32 Choice)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	// close first, so a callback that opens another dialog stacks correctly; then focus returns to the menu
	TFunction<void()> Fn = (Choice == 0) ? YesFn : (Choice == 1 ? NoFn : (CancelFn ? CancelFn : NoFn));
	YesFn = nullptr; NoFn = nullptr; CancelFn = nullptr; // a pooled instance must not keep old callbacks
	UNagaraUIManager* UI = GetUIManager();
	CloseScreen();
	if (UI)
	{
		UI->NotifyDialogClosed();
	}
	if (Fn)
	{
		Fn();
	}
}

#undef LOCTEXT_NAMESPACE
