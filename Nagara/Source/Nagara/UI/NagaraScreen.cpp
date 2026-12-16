// NAGARA - base menu screen (CommonUI). See the header.

#include "NagaraScreen.h"
#include "NagaraGameUserSettings.h"
#include "NagaraGloom.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Nagara.h"
#include "Blueprint/WidgetTree.h"
#include "CommonInputSubsystem.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

UNagaraScreen::UNagaraScreen(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsBackHandler = true;     // Back reaches NativeOnHandleBackAction
	bAutoActivate = false;     // the stack activates it
	SetIsFocusable(true);
}

// ======================================================================== lifecycle

TSharedRef<SWidget> UNagaraScreen::RebuildWidget()
{
	if (!bTreeBuilt && WidgetTree)
	{
		bTreeBuilt = true;
		BuildTree();
		LastTextScale = GetTextScale();
		RefreshFonts();
		if (IsActivated())
		{
			// activated before its first build: run the per-activation setup now that the widgets exist
			OnScreenActivated();
			RefreshPrompt();
		}
	}
	return Super::RebuildWidget();
}

void UNagaraScreen::NativeOnActivated()
{
	Super::NativeOnActivated();
	ScreenTime = 0.f;
	if (UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		if (!InputMethodHandle.IsValid())
		{
			InputMethodHandle = Input->OnInputMethodChangedNative.AddUObject(this, &UNagaraScreen::HandleInputMethodChanged);
		}
	}
	OnScreenActivated();
	RefreshPrompt();
	RestoreFocus();
	bFocusNextTick = true; // again once the Slate widgets surely exist
}

void UNagaraScreen::NativeOnDeactivated()
{
	if (UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		Input->OnInputMethodChangedNative.Remove(InputMethodHandle);
	}
	InputMethodHandle.Reset();
	Super::NativeOnDeactivated();
}

TOptional<FUIInputConfig> UNagaraScreen::GetDesiredInputConfig() const
{
	// menus own the input while active: UI only, the cursor stays free (design sec. 4)
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture, false);
}

UWidget* UNagaraScreen::NativeGetDesiredFocusTarget() const
{
	if (IsItemUsable(FocusIndex))
	{
		return Items[FocusIndex];
	}
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		if (IsItemUsable(i)) { return Items[i]; }
	}
	return nullptr;
}

void UNagaraScreen::RestoreFocus()
{
	if (UWidget* Target = NativeGetDesiredFocusTarget())
	{
		Target->SetFocus();
	}
	else
	{
		SetFocus(); // no items: the screen itself takes the keys (Back still works)
	}
}

bool UNagaraScreen::NativeOnHandleBackAction()
{
	OnBack();
	return true;
}

void UNagaraScreen::OnBack()
{
	CloseScreen();
}

void UNagaraScreen::CloseScreen()
{
	if (IsActivated())
	{
		DeactivateWidget();
	}
}

// ======================================================================== per frame / keys

void UNagaraScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	ScreenTime += InDeltaTime;
	if (bFocusNextTick && IsActivated())
	{
		bFocusNextTick = false;
		if (!HasAnyUserFocus() && !HasFocusedDescendants())
		{
			RestoreFocus();
		}
	}
	const float Scale = GetTextScale();
	if (!FMath::IsNearlyEqual(Scale, LastTextScale))
	{
		LastTextScale = Scale;
		RefreshFonts();
	}
}

FReply UNagaraScreen::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (IsActivated() && HandleExtraKey(Key))
	{
		return FReply::Handled();
	}
	// fallback Back: normally CommonUI's back action handles these before they get here; if the input data is
	// missing they arrive as plain keys (fail-closed)
	if (IsActivated() && (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Android_Back))
	{
		OnBack();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

// ======================================================================== buttons

void UNagaraScreen::HandleButtonClicked(UNagaraButton* Button)
{
	if (!Button || !IsActivated())
	{
		return;
	}
	if (Button->ItemIndex != INDEX_NONE)
	{
		FocusIndex = Button->ItemIndex;
		OnActivateItem(Button->ItemIndex);
	}
	else
	{
		OnButtonClicked(Button->GetId());
	}
}

void UNagaraScreen::HandleItemFocused(UNagaraButton* Button)
{
	if (Button && Button->ItemIndex != INDEX_NONE && Button->ItemIndex != FocusIndex)
	{
		FocusIndex = Button->ItemIndex;
		OnFocusChanged(FocusIndex);
	}
}

void UNagaraScreen::HandleItemAdjust(int32 Index, int32 Direction, bool bFine)
{
	if (IsActivated() && IsItemUsable(Index))
	{
		OnAdjustItem(Index, Direction, bFine);
	}
}

// ======================================================================== builders

UTextBlock* UNagaraScreen::MakeText(const FText& Text, float Size, const FLinearColor& Color, bool bBold, int32 LetterSpacing)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetText(Text);
	T->SetColorAndOpacity(FSlateColor(Color));
	T->SetFont(NagaraUI::Font(Size, bBold, GetTextScale(), LetterSpacing));
	T->SetVisibility(ESlateVisibility::HitTestInvisible);
	FNagaraScaledText& S = ScaledTexts.AddDefaulted_GetRef();
	S.Text = T;
	S.Size = Size;
	S.bBold = bBold;
	S.LetterSpacing = LetterSpacing;
	return T;
}

void UNagaraScreen::AddGloom(UOverlay* Root, float Dark)
{
	UNagaraGloom* Gloom = WidgetTree->ConstructWidget<UNagaraGloom>(UNagaraGloom::StaticClass());
	Gloom->Dark = Dark;
	if (UOverlaySlot* S = Root->AddChildToOverlay(Gloom)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }
}

UWidget* UNagaraScreen::MakeRule(float Width)
{
	UImage* Rule = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Rule->SetBrush(NagaraUI::RuleBrush(Width));
	Rule->SetVisibility(ESlateVisibility::HitTestInvisible);
	return Rule;
}

int32 UNagaraScreen::AddItem(UPanelWidget* Parent, ENagaraButtonKind Kind, const FText& Label, float Size)
{
	UNagaraButton* B = CreateWidget<UNagaraButton>(this, UNagaraButton::StaticClass());
	if (!B)
	{
		return INDEX_NONE;
	}
	B->Setup(this, Kind, Label, Size, 0, true);
	B->ItemIndex = Items.Add(B);
	if (UVerticalBox* VB = Cast<UVerticalBox>(Parent))
	{
		if (UVerticalBoxSlot* S = VB->AddChildToVerticalBox(B))
		{
			S->SetHorizontalAlignment(Kind == ENagaraButtonKind::Row ? HAlign_Fill : HAlign_Left);
		}
	}
	else if (UHorizontalBox* HB = Cast<UHorizontalBox>(Parent))
	{
		if (UHorizontalBoxSlot* S = HB->AddChildToHorizontalBox(B))
		{
			S->SetPadding(FMargin(8.f, 0.f));
		}
	}
	else if (Parent)
	{
		Parent->AddChild(B);
	}
	B->RefreshFonts(GetTextScale());
	return B->ItemIndex;
}

UNagaraButton* UNagaraScreen::MakeButton(ENagaraButtonKind Kind, const FText& Label, int32 Id, float Size)
{
	UNagaraButton* B = CreateWidget<UNagaraButton>(this, UNagaraButton::StaticClass());
	if (B)
	{
		B->Setup(this, Kind, Label, Size, Id, false);
		B->RefreshFonts(GetTextScale());
		Buttons.Add(B);
	}
	return B;
}

void UNagaraScreen::WrapNavigation(UWidget* List, bool bVertical)
{
	if (List)
	{
		List->SetNavigationRuleBase(bVertical ? EUINavigation::Up : EUINavigation::Left, EUINavigationRule::Wrap);
		List->SetNavigationRuleBase(bVertical ? EUINavigation::Down : EUINavigation::Right, EUINavigationRule::Wrap);
	}
}

void UNagaraScreen::ClearItems()
{
	for (UNagaraButton* B : Items)
	{
		if (B) { B->RemoveFromParent(); }
	}
	Items.Empty();
	FocusIndex = 0;
}

void UNagaraScreen::ForgetButtons(int32 MinId)
{
	Buttons.RemoveAll([MinId](const TObjectPtr<UNagaraButton>& B) { return !B || B->GetId() >= MinId; });
}

void UNagaraScreen::SetFocusIndex(int32 Index)
{
	if (IsItemUsable(Index))
	{
		FocusIndex = Index;
		Items[Index]->SetFocus();
		OnFocusChanged(Index);
	}
}

void UNagaraScreen::SetItemEnabled(int32 Index, bool bEnabled)
{
	if (UNagaraButton* B = GetItem(Index))
	{
		if (B->GetIsEnabled() != bEnabled)
		{
			B->SetIsEnabled(bEnabled);
		}
	}
}

void UNagaraScreen::SetItemVisible(int32 Index, bool bVisible)
{
	if (UNagaraButton* B = GetItem(Index))
	{
		B->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

bool UNagaraScreen::IsItemUsable(int32 Index) const
{
	const UNagaraButton* B = GetItem(Index);
	return B && B->GetIsEnabled() && B->GetVisibility() != ESlateVisibility::Collapsed && B->GetVisibility() != ESlateVisibility::Hidden;
}

// ======================================================================== prompts, fonts, helpers

FText UNagaraScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch)
	{
		return FText::GetEmpty(); // touch: the buttons are the prompts
	}
	return InputType == ECommonInputType::Gamepad
		? LOCTEXT("BasePad", "(A) Select     (B) Back")
		: LOCTEXT("BaseKeys", "Enter  Select     Esc  Back");
}

void UNagaraScreen::RefreshPrompt()
{
	if (PromptText)
	{
		PromptText->SetText(GetPromptText(GetInputType()));
	}
}

void UNagaraScreen::HandleInputMethodChanged(ECommonInputType NewType)
{
	RefreshPrompt();
}

void UNagaraScreen::RefreshFonts()
{
	const float Scale = GetTextScale();
	for (const FNagaraScaledText& S : ScaledTexts)
	{
		if (S.Text)
		{
			S.Text->SetFont(NagaraUI::Font(S.Size, S.bBold, Scale, S.LetterSpacing));
		}
	}
	for (UNagaraButton* B : Items) { if (B) { B->RefreshFonts(Scale); } }
	for (UNagaraButton* B : Buttons) { if (B) { B->RefreshFonts(Scale); } }
}

float UNagaraScreen::GetTextScale() const
{
	const UNagaraGameUserSettings* S = UNagaraGameUserSettings::Get();
	return S ? S->GetTextScale() : 1.f;
}

ECommonInputType UNagaraScreen::GetInputType() const
{
	const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer());
	if (Input)
	{
		return Input->GetCurrentInputType();
	}
	return NagaraUI::IsDesktop() ? ECommonInputType::MouseAndKeyboard : ECommonInputType::Touch;
}

UNagaraUIManager* UNagaraScreen::GetUIManager() const
{
	return UNagaraUIManager::Get(GetOwningPlayer());
}

bool UNagaraScreen::IsReduceMotion() const
{
	const UNagaraGameUserSettings* S = UNagaraGameUserSettings::Get();
	return S && S->bReduceMotion;
}

#undef LOCTEXT_NAMESPACE
