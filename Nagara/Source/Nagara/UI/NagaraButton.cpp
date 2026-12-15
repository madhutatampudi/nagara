// NAGARA - CommonUI button with a C++ look. See the header.

#include "NagaraButton.h"
#include "NagaraGameUserSettings.h"
#include "NagaraAudioSubsystem.h"
#include "NagaraScreen.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Framework/Application/SlateApplication.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

// ======================================================================== style

UNagaraButtonStyle::UNagaraButtonStyle()
{
	// one transparent brush for every state: the button draws its own emerald focus and gold lines
	FSlateBrush None;
	None.DrawAs = ESlateBrushDrawType::NoDrawType;
	bSingleMaterial = true;
	SingleMaterialBrush = None;
	NormalBase = None; NormalHovered = None; NormalPressed = None;
	SelectedBase = None; SelectedHovered = None; SelectedPressed = None;
	Disabled = None;
	ButtonPadding = FMargin(0.f);
	CustomPadding = FMargin(0.f);
	MinWidth = 0;
	MinHeight = 0;
}

// ======================================================================== build

bool UNagaraButton::Initialize()
{
	// CommonUI wraps WidgetTree->RootWidget in its internal button during Super::Initialize (and binds the click only
	// when a root exists), so the frame of the look must exist first. Not for the class default object.
	if (!HasAnyFlags(RF_ClassDefaultObject) && !Box)
	{
		if (!WidgetTree)
		{
			WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
		}
		if (!WidgetTree->RootWidget)
		{
			BuildFrame();
		}
	}
	return Super::Initialize();
}

void UNagaraButton::BuildFrame()
{
	Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Content = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Content->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
	Box->AddChild(Content);
	WidgetTree->RootWidget = Box;
}

void UNagaraButton::Setup(UNagaraScreen* InOwner, ENagaraButtonKind InKind, const FText& InLabel, float InTextSize, int32 InId, bool bFocusStop)
{
	Owner = InOwner;
	Kind = InKind;
	Id = InId;
	TextSize = InTextSize;
	SetStyle(UNagaraButtonStyle::StaticClass());
	SetIsFocusable(bFocusStop);
	if (!Content || !WidgetTree)
	{
		return; // fail-closed: CommonUI still gives a working (if plain) button
	}

	auto Img = [this](const FSlateBrush& Brush, FVector2D Size)
	{
		UImage* I = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		FSlateBrush Sized = Brush;
		Sized.ImageSize = Size;
		I->SetBrush(Sized);
		I->SetDesiredSizeOverride(Size);
		I->SetVisibility(ESlateVisibility::HitTestInvisible);
		return I;
	};
	auto Fit = [](UOverlaySlot* S, EHorizontalAlignment H, EVerticalAlignment V)
	{
		if (S) { S->SetHorizontalAlignment(H); S->SetVerticalAlignment(V); }
	};
	auto Mid = [](UHorizontalBoxSlot* S, const FMargin& Pad = FMargin(0.f))
	{
		if (S) { S->SetVerticalAlignment(VAlign_Center); S->SetPadding(Pad); }
	};

	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(InLabel);
	Label->SetVisibility(ESlateVisibility::HitTestInvisible);

	Glow = Img(NagaraUI::SoftBrush(NagaraUI::FocusGlow()), FVector2D(8.f, 8.f));
	Glow->SetRenderOpacity(0.f);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Row->SetVisibility(ESlateVisibility::HitTestInvisible);

	switch (Kind)
	{
	case ENagaraButtonKind::Branch:
	{
		Box->SetHeightOverride(NagaraUI::RowHeight());
		Fit(Content->AddChildToOverlay(Glow), HAlign_Fill, VAlign_Fill);
		Joint = Img(NagaraUI::SolidBrush(FLinearColor::White), FVector2D(10.f, 10.f));
		Joint->SetRenderTransformAngle(45.f);
		Line = Img(NagaraUI::SolidBrush(FLinearColor::White), FVector2D(120.f, 2.f));
		Line->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
		Mid(Row->AddChildToHorizontalBox(Joint), FMargin(0.f, 0.f, 0.f, 0.f));
		Mid(Row->AddChildToHorizontalBox(Line));
		Mid(Row->AddChildToHorizontalBox(Label), FMargin(18.f, 0.f, 24.f, 0.f));
		Fit(Content->AddChildToOverlay(Row), HAlign_Left, VAlign_Center);
		break;
	}
	case ENagaraButtonKind::Rail:
	{
		Box->SetHeightOverride(NagaraUI::IsDesktop() ? 48.f : 72.f);
		Joint = Img(NagaraUI::SolidBrush(FLinearColor::White), FVector2D(8.f, 8.f));
		Joint->SetRenderTransformAngle(45.f);
		Line = Img(NagaraUI::SolidBrush(FLinearColor::White), FVector2D(28.f, 2.f));
		Line->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
		Mid(Row->AddChildToHorizontalBox(Joint));
		Mid(Row->AddChildToHorizontalBox(Line));
		Mid(Row->AddChildToHorizontalBox(Label), FMargin(12.f, 0.f, 12.f, 0.f));
		Fit(Content->AddChildToOverlay(Row), HAlign_Left, VAlign_Center);
		break;
	}
	case ENagaraButtonKind::Row:
	{
		Box->SetHeightOverride(NagaraUI::RowHeight());
		Fill = Img(NagaraUI::SolidBrush(FLinearColor::White), FVector2D(8.f, 8.f));
		Fit(Content->AddChildToOverlay(Fill), HAlign_Fill, VAlign_Fill);
		// the ledger rule under each row (thin gold hairline)
		Joint = Img(NagaraUI::SolidBrush(NagaraUI::GoldDim()), FVector2D(8.f, 1.f));
		Joint->SetRenderOpacity(0.45f);
		Fit(Content->AddChildToOverlay(Joint), HAlign_Fill, VAlign_Bottom);
		// emerald edge on the focused row
		Line = Img(NagaraUI::SolidBrush(NagaraUI::Emerald()), FVector2D(4.f, 8.f));
		Fit(Content->AddChildToOverlay(Line), HAlign_Left, VAlign_Fill);
		Mark = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Mark->SetText(LOCTEXT("ChangedMark", "\u25C6"));
		Mark->SetRenderOpacity(0.f);
		Value = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Value->SetJustification(ETextJustify::Right);
		USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ValueBox->SetWidthOverride(NagaraUI::IsDesktop() ? 300.f : 240.f);
		ValueBox->AddChild(Value);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(Label)) { Mid(S, FMargin(22.f, 0.f, 12.f, 0.f)); S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		Mid(Row->AddChildToHorizontalBox(Mark), FMargin(0.f, 0.f, 14.f, 0.f));
		Mid(Row->AddChildToHorizontalBox(ValueBox), FMargin(0.f, 0.f, 18.f, 0.f));
		Fit(Content->AddChildToOverlay(Row), HAlign_Fill, VAlign_Fill);
		break;
	}
	case ENagaraButtonKind::Plate:
	case ENagaraButtonKind::Tab:
	case ENagaraButtonKind::BackPlate:
	{
		const bool bPlate = Kind == ENagaraButtonKind::Plate;
		const bool bTab = Kind == ENagaraButtonKind::Tab;
		const FVector2D Sz = bPlate ? FVector2D(604.f, 158.f) : (bTab ? FVector2D(196.f, 58.f) : FVector2D(260.f, 75.f));
		Box->SetWidthOverride(Sz.X);
		Box->SetHeightOverride(Sz.Y);
		ImgIdle = Img(NagaraUI::ArtBrush(bPlate ? TEXT("BtnIdle") : (bTab ? TEXT("TabIdle") : TEXT("BtnBack"))), Sz);
		Fit(Content->AddChildToOverlay(ImgIdle), HAlign_Fill, VAlign_Fill);
		if (bPlate || bTab)
		{
			ImgLit = Img(NagaraUI::ArtBrush(bPlate ? TEXT("BtnFocus") : TEXT("TabActive")), Sz);
			ImgLit->SetRenderOpacity(0.f);
			Fit(Content->AddChildToOverlay(ImgLit), HAlign_Fill, VAlign_Fill);
		}
		Content->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Label->SetJustification(ETextJustify::Center);
		Fit(Content->AddChildToOverlay(Label), HAlign_Center, VAlign_Center);
		break;
	}
	case ENagaraButtonKind::Word:
	default:
	{
		Box->SetMinDesiredHeight(NagaraUI::IsDesktop() ? 44.f : 72.f);
		Content->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Fit(Content->AddChildToOverlay(Glow), HAlign_Fill, VAlign_Fill);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Col->SetVisibility(ESlateVisibility::HitTestInvisible);
		Label->SetJustification(ETextJustify::Center);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Label)) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(FMargin(18.f, 6.f, 18.f, 4.f)); }
		Line = Img(NagaraUI::SolidBrush(FLinearColor::White), FVector2D(8.f, 2.f));
		Line->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Line)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetPadding(FMargin(10.f, 0.f)); }
		Fit(Content->AddChildToOverlay(Col), HAlign_Center, VAlign_Center);
		break;
	}
	}

	RefreshFonts(1.f);
	bDirty = true;
	ApplyVisuals(true);
}

// ======================================================================== setters

void UNagaraButton::SetLabel(const FText& InLabel)
{
	if (Label) { Label->SetText(InLabel); }
}

void UNagaraButton::SetValueText(const FText& InValue)
{
	if (Value) { Value->SetText(InValue); }
}

void UNagaraButton::SetChangedMark(bool bChanged)
{
	if (Mark) { Mark->SetRenderOpacity(bChanged ? 1.f : 0.f); }
}

void UNagaraButton::SetActive(bool bInActive)
{
	if (bActive != bInActive) { bActive = bInActive; bDirty = true; ApplyVisuals(true); }
}

void UNagaraButton::SetAccent(bool bInAccent)
{
	if (bAccent != bInAccent) { bAccent = bInAccent; bDirty = true; ApplyVisuals(true); }
}

void UNagaraButton::SetRestColor(const FLinearColor& InColor)
{
	RestColor = InColor;
	bDirty = true;
	ApplyVisuals(true);
}

void UNagaraButton::RefreshFonts(float TextScale)
{
	const bool bBold = Kind != ENagaraButtonKind::Row;
	const bool bArt = Kind == ENagaraButtonKind::Plate || Kind == ENagaraButtonKind::Tab || Kind == ENagaraButtonKind::BackPlate;
	const int32 Spacing = bArt ? 60 : (Kind == ENagaraButtonKind::Branch ? 160 : (Kind == ENagaraButtonKind::Row ? 0 : 80));
	if (Label) { Label->SetFont(NagaraUI::Font(TextSize, bBold, TextScale, Spacing)); }
	if (Value) { Value->SetFont(NagaraUI::Font(TextSize, true, TextScale)); }
	if (Mark) { Mark->SetFont(NagaraUI::Font(14.f, false, TextScale)); Mark->SetColorAndOpacity(FSlateColor(NagaraUI::Gold())); }
}

void UNagaraButton::SetReveal(float Amount)
{
	Reveal = FMath::Clamp(Amount, 0.f, 1.f);
	bDirty = true;
	ApplyVisuals(true);
}

bool UNagaraButton::IsFocusedNow() const
{
	return HasAnyUserFocus() || HasFocusedDescendants();
}

bool UNagaraButton::IsReduceMotion() const
{
	const UNagaraGameUserSettings* S = UNagaraGameUserSettings::Get();
	return S && S->bReduceMotion;
}

// ======================================================================== input

void UNagaraButton::NativeOnHovered()
{
	Super::NativeOnHovered();
	NagaraAudio::Play(this, ENagaraSound::UiHover);
	// one highlight: the mouse takes the keyboard / gamepad focus with it
	if (ItemIndex != INDEX_NONE && GetIsEnabled() && !IsFocusedNow())
	{
		SetFocus();
	}
}

void UNagaraButton::NativeOnClicked()
{
	Super::NativeOnClicked();
	NagaraAudio::Play(this, ENagaraSound::UiClick);
	if (UNagaraScreen* O = Owner.Get())
	{
		O->HandleButtonClicked(this);
	}
}

FNavigationReply UNagaraButton::NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	// settings rows: Left / Right (keys, D-pad, stick) change the value instead of moving focus
	const EUINavigation Dir = InNavigationEvent.GetNavigationType();
	if (Kind == ENagaraButtonKind::Row && (Dir == EUINavigation::Left || Dir == EUINavigation::Right))
	{
		if (UNagaraScreen* O = Owner.Get())
		{
			const bool bFine = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().IsShiftDown();
			O->HandleItemAdjust(ItemIndex, Dir == EUINavigation::Left ? -1 : +1, bFine);
		}
		return FNavigationReply::Stop();
	}
	return Super::NativeOnNavigation(MyGeometry, InNavigationEvent, InDefaultReply);
}

// ======================================================================== motion

void UNagaraButton::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const float UiDt = FMath::Clamp(InDeltaTime, 0.f, 0.1f);
	Time += UiDt;

	const bool bFocused = IsFocusedNow();
	if (bFocused && !bWasFocused)
	{
		if (UNagaraScreen* O = Owner.Get())
		{
			O->HandleItemFocused(this);
		}
	}
	bWasFocused = bFocused;

	const bool bUsable = GetIsEnabled();
	const float TargetLit = (bUsable && (bFocused || IsHovered() || ((Kind == ENagaraButtonKind::Rail || Kind == ENagaraButtonKind::Tab) && bActive))) ? 1.f : 0.f;
	const float TargetPress = (bUsable && IsPressed()) ? 1.f : 0.f;
	const bool bCalm = IsReduceMotion();
	const bool bMoving = !FMath::IsNearlyEqual(Lit, TargetLit, 0.002f) || !FMath::IsNearlyEqual(Press, TargetPress, 0.002f);
	const bool bPulsing = !bCalm && TargetLit > 0.5f && Glow != nullptr && Kind != ENagaraButtonKind::Rail;
	if (!bDirty && !bMoving && !bPulsing)
	{
		return; // settled: no widget writes
	}
	Lit = bCalm ? TargetLit : FMath::Lerp(Lit, TargetLit, NagaraUI::Approach(UiDt, 14.f));
	Press = bCalm ? TargetPress : FMath::Lerp(Press, TargetPress, NagaraUI::Approach(UiDt, 28.f));
	if (!bMoving) { Lit = TargetLit; Press = TargetPress; }
	ApplyVisuals(false);
}

void UNagaraButton::ApplyVisuals(bool bForce)
{
	const bool bCalm = IsReduceMotion();
	const bool bUsable = GetIsEnabled();
	const float L = Lit;
	const float Breath = bCalm ? 1.f : 0.85f + 0.15f * FMath::Sin(Time * 2.4f);

	const bool bArt = Kind == ENagaraButtonKind::Plate || Kind == ENagaraButtonKind::Tab || Kind == ENagaraButtonKind::BackPlate;
	const FLinearColor LitText = bArt ? FLinearColor(0.90f, 1.00f, 0.95f) : NagaraUI::FocusText();
	FLinearColor Rest = NagaraUI::Parchment();
	switch (Kind)
	{
	case ENagaraButtonKind::Plate:     Rest = FLinearColor(0.88f, 0.74f, 0.46f); break;
	case ENagaraButtonKind::Tab:       Rest = bActive ? LitText : FLinearColor(0.80f, 0.70f, 0.52f); break;
	case ENagaraButtonKind::BackPlate: Rest = LitText; break;
	case ENagaraButtonKind::Branch: Rest = NagaraUI::Parchment(); break;
	case ENagaraButtonKind::Rail:   Rest = bActive ? NagaraUI::GoldBright() : NagaraUI::Muted(); break;
	case ENagaraButtonKind::Row:    Rest = NagaraUI::Parchment(); break;
	case ENagaraButtonKind::Word:   Rest = bAccent ? NagaraUI::Emerald() : NagaraUI::Gold(); break;
	}
	if (bLabelRest)
	{
		Rest = LabelRest;
	}
	if (Label)
	{
		Label->SetColorAndOpacity(FSlateColor(bUsable ? FMath::Lerp(Rest, LitText, L) : NagaraUI::Muted()));
	}
	if (Value)
	{
		Value->SetColorAndOpacity(FSlateColor(bUsable ? FMath::Lerp(NagaraUI::GoldBright(), NagaraUI::FocusText(), L) : NagaraUI::Muted()));
	}
	if (ImgIdle)
	{
		const float Br = Kind == ENagaraButtonKind::BackPlate ? 1.f + 0.35f * L : 1.f;
		ImgIdle->SetColorAndOpacity(FLinearColor(Br, Br, Br, bUsable ? 1.f : 0.5f));
	}
	if (ImgLit)
	{
		ImgLit->SetRenderOpacity(bUsable ? FMath::Max(Kind == ENagaraButtonKind::Tab && bActive ? 1.f : 0.f, L) : 0.f);
	}
	if (Glow)
	{
		Glow->SetRenderOpacity(L * Breath * (Kind == ENagaraButtonKind::Branch ? 0.35f : 0.25f));
	}
	if (Joint && Kind != ENagaraButtonKind::Row)
	{
		Joint->SetColorAndOpacity(FMath::Lerp(bActive ? NagaraUI::GoldBright() : NagaraUI::GoldDim(), NagaraUI::Emerald(), L));
	}
	if (Line)
	{
		switch (Kind)
		{
		case ENagaraButtonKind::Branch:
			Line->SetColorAndOpacity(FMath::Lerp(NagaraUI::GoldDim(), NagaraUI::Emerald(), L));
			// the branch grows with the intro and reaches further toward the focused word
			Line->SetRenderScale(FVector2D(FMath::Lerp(0.35f, 1.f, L) * Reveal, 1.f));
			break;
		case ENagaraButtonKind::Rail:
			Line->SetColorAndOpacity(FMath::Lerp(NagaraUI::GoldDim(), NagaraUI::Emerald(), L));
			Line->SetRenderScale(FVector2D(FMath::Lerp(0.5f, 1.f, L), 1.f));
			break;
		case ENagaraButtonKind::Row:
			Line->SetRenderOpacity(L);
			break;
		case ENagaraButtonKind::Word:
			Line->SetColorAndOpacity(FMath::Lerp(bAccent ? NagaraUI::Emerald() : NagaraUI::GoldDim(), NagaraUI::Emerald(), L));
			Line->SetRenderScale(FVector2D(FMath::Lerp(0.3f, 1.f, L), 1.f));
			break;
		}
	}
	if (Fill)
	{
		FLinearColor F = FMath::Lerp(RestColor, NagaraUI::FocusRowFill(), L);
		F.A = FMath::Min(1.f, F.A + 0.15f * Press);
		Fill->SetColorAndOpacity(F);
	}
	if (Content)
	{
		const bool bScales = !bCalm && (Kind == ENagaraButtonKind::Branch || Kind == ENagaraButtonKind::Word || Kind == ENagaraButtonKind::Plate || Kind == ENagaraButtonKind::BackPlate);
		const float Scale = bScales ? 1.f + 0.03f * L - 0.04f * Press : 1.f;
		Content->SetRenderScale(FVector2D(Scale, Scale));
		Content->SetRenderOpacity(Reveal);
		Content->SetRenderTranslation(FVector2D((1.f - Reveal) * -24.f, 0.f));
	}
	bDirty = false;
}

#undef LOCTEXT_NAMESPACE
