// NAGARA - animated title / main menu ("Beneath the Great Tree"). See the header.

#include "NagaraTitleScreen.h"
#include "NagaraConfirmDialog.h"
#include "NagaraCreditsScreen.h"
#include "NagaraModeScreen.h"
#include "NagaraSettingsScreen.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Nagara.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

namespace
{
	constexpr float IntroTrunk = 0.6f;        // the trunk grows up
	constexpr float IntroTitleDelay = 0.35f;
	constexpr float IntroTitleLen = 0.6f;
	constexpr float IntroBranchDelay = 0.6f;  // then the branches grow out
	constexpr float IntroBranchStep = 0.09f;
	constexpr float IntroBranchLen = 0.35f;
	constexpr float IntroEnd = 1.5f;
	constexpr float CalmFade = 0.25f;
	constexpr float TurnPeriod = 14.f;        // the "time turns back" moment
	constexpr float TurnLength = 1.4f;
	constexpr float TrunkWidth = 26.f;        // vein 2 + bark 22 + vein 2
}

float UNagaraTitleScreen::TrunkX() const
{
	return NagaraUI::IsDesktop() ? 140.f : 56.f;
}

// ======================================================================== build

void UNagaraTitleScreen::BuildTree()
{
	Rng.Initialize(0x4E414741); // fixed seed: the same calm pattern every boot
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;
	auto FillSlot = [](UOverlaySlot* S) { if (S) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); } };

	// 1. backdrop: dark green mist (art cut from the owner's reference; plain near-black if the texture is missing)
	UImage* Backdrop = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	FSlateBrush BackdropBrush = NagaraUI::ArtBrush(TEXT("Backdrop"));
	if (BackdropBrush.DrawAs == ESlateBrushDrawType::NoDrawType) { BackdropBrush = NagaraUI::SolidBrush(NagaraUI::Backdrop()); }
	Backdrop->SetBrush(BackdropBrush);
	Backdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
	FillSlot(Root->AddChildToOverlay(Backdrop));

	// 2. a few drifting gold motes (never takes clicks)
	Ambient = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Ambient->SetVisibility(ESlateVisibility::HitTestInvisible);
	FillSlot(Root->AddChildToOverlay(Ambient));
	Motes.SetNum(FMath::Min(NagaraUI::MaxMotes(), 14));
	for (int32 i = 0; i < Motes.Num(); ++i)
	{
		UImage* Img = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Img->SetBrush(NagaraUI::SoftBrush(NagaraUI::Mote(1.f)));
		Img->SetRenderOpacity(0.f);
		if (UCanvasPanelSlot* S = Ambient->AddChildToCanvas(Img)) { S->SetPosition(FVector2D::ZeroVector); S->SetSize(FVector2D(4.f, 4.f)); }
		MoteImages.Add(Img);
	}

	// 3. game name above the frame
	UVerticalBox* TitleCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TitleBlock = TitleCol;
	TitleCol->SetVisibility(ESlateVisibility::HitTestInvisible);
	TitleText = MakeText(LOCTEXT("Title", "NAGARA"), 40.f, NagaraUI::Gold(), true, 500); // PLACEHOLDER title
	TitleText->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* S = TitleCol->AddChildToVerticalBox(TitleText)) { S->SetHorizontalAlignment(HAlign_Center); }
	UTextBlock* Sub = MakeText(LOCTEXT("Subtitle", "THE FORGOTTEN YUGA"), 14.f, NagaraUI::GoldDim(), true, 380);
	if (UVerticalBoxSlot* S = TitleCol->AddChildToVerticalBox(Sub)) { S->SetHorizontalAlignment(HAlign_Center); }
	if (UOverlaySlot* S = Root->AddChildToOverlay(TitleCol)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Top); S->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f)); }

	// 4. the gilded frame (reference art) with the three plates inside it
	USizeBox* FrameBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	FrameBox->SetWidthOverride(890.f);
	FrameBox->SetHeightOverride(770.f);
	UOverlay* FrameOv = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	FrameBox->AddChild(FrameOv);
	UImage* Frame = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Frame->SetBrush(NagaraUI::ArtBrush(TEXT("TitleFrame")));
	Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
	FillSlot(FrameOv->AddChildToOverlay(Frame));
	UVerticalBox* Plates = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* S = FrameOv->AddChildToOverlay(Plates)) { S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Top); S->SetPadding(FMargin(143.f, 149.f, 0.f, 0.f)); }
	if (UOverlaySlot* S = Root->AddChildToOverlay(FrameBox)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(0.f, 36.f, 0.f, 0.f)); }
	Trunk = FrameBox; // the whole frame is what the intro reveals

	Entries.Add(EEntry::Start);
	AddItem(Plates, ENagaraButtonKind::Plate, LOCTEXT("Start", "START GAME"), 30.f);
	Entries.Add(EEntry::Settings);
	AddItem(Plates, ENagaraButtonKind::Plate, LOCTEXT("Settings", "SETTINGS"), 30.f);
	if (NagaraUI::IsDesktop())
	{
		Entries.Add(EEntry::Quit);
		AddItem(Plates, ENagaraButtonKind::Plate, LOCTEXT("Quit", "QUIT"), 30.f);
	}
	WrapNavigation(Plates, true);
	FocusIndex = 0; // START GAME

	// 5. version bottom left, prompts bottom right
	UHorizontalBox* Foot = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Footer = Foot;
	if (UOverlaySlot* S = Root->AddChildToOverlay(Foot))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Bottom);
		S->SetPadding(FMargin(48.f, 0.f, 64.f, 26.f));
	}
	UTextBlock* Version = MakeText(FText::Format(LOCTEXT("Version", "build {0}"), FText::FromString(FApp::GetBuildVersion())), 12.f, NagaraUI::Muted());
	if (UHorizontalBoxSlot* S = Foot->AddChildToHorizontalBox(Version)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetVerticalAlignment(VAlign_Bottom); }
	PromptText = MakeText(FText::GetEmpty(), 16.f, NagaraUI::Parchment());
	if (UHorizontalBoxSlot* S = Foot->AddChildToHorizontalBox(PromptText)) { S->SetVerticalAlignment(VAlign_Bottom); }

	// Everything is built fully visible. The first tick hides it and the intro reveals it (fail-closed: static if ticking fails).
	IntroTime = 0.f;
	bIntroDone = false;
}

void UNagaraTitleScreen::OnScreenActivated()
{
	// back from Settings / Credits (or a dialog): no second intro
	if (IntroTime > 0.f)
	{
		SkipIntro();
	}
}

// ======================================================================== motion

void UNagaraTitleScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const float UiDt = FMath::Clamp(InDeltaTime, 0.f, 0.1f); // a hitch never teleports anything
	const bool bCalm = IsReduceMotion();
	TickIntro(UiDt, bCalm);

	FVector2D LocalCursor = MyGeometry.GetLocalSize() * 0.5f;
	if (FSlateApplication::IsInitialized() && GetInputType() == ECommonInputType::MouseAndKeyboard)
	{
		LocalCursor = MyGeometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
	}
	TickAmbient(MyGeometry.GetLocalSize(), LocalCursor, UiDt, bCalm);
}

void UNagaraTitleScreen::TickIntro(float UiDt, bool bCalm)
{
	if (bIntroDone)
	{
		return;
	}
	IntroTime += UiDt;
	if (bCalm)
	{
		// reduce motion: one short fade of the whole screen, nothing moves
		const float A = FMath::Clamp(IntroTime / CalmFade, 0.f, 1.f);
		if (UWidget* Root = WidgetTree ? WidgetTree->RootWidget.Get() : nullptr) { Root->SetRenderOpacity(A); }
		if (Trunk) { Trunk->SetRenderScale(FVector2D(1.f, 1.f)); Trunk->SetRenderOpacity(1.f); }
		if (TitleBlock) { TitleBlock->SetRenderOpacity(1.f); TitleBlock->SetRenderTranslation(FVector2D::ZeroVector); }
		for (int32 i = 0; i < NumItems(); ++i) { if (UNagaraButton* B = GetItem(i)) { B->SetReveal(1.f); } }
		bIntroDone = A >= 1.f;
		return;
	}
	if (UWidget* Root = WidgetTree ? WidgetTree->RootWidget.Get() : nullptr) { Root->SetRenderOpacity(1.f); }
	const float T = NagaraUI::EaseOutCubic(IntroTime / IntroTrunk);
	if (Trunk) { Trunk->SetRenderOpacity(T); Trunk->SetRenderScale(FVector2D(0.96f + 0.04f * T, 0.96f + 0.04f * T)); }
	const float H = NagaraUI::EaseOutCubic((IntroTime - IntroTitleDelay) / IntroTitleLen);
	if (TitleBlock)
	{
		TitleBlock->SetRenderOpacity(H);
		TitleBlock->SetRenderTranslation(FVector2D(0.f, (1.f - H) * -14.f));
	}
	if (Footer) { Footer->SetRenderOpacity(H); }
	int32 Shown = 0;
	for (int32 i = 0; i < NumItems(); ++i)
	{
		UNagaraButton* B = GetItem(i);
		if (!B || B->GetVisibility() == ESlateVisibility::Collapsed)
		{
			continue;
		}
		B->SetReveal(NagaraUI::EaseOutCubic((IntroTime - IntroBranchDelay - IntroBranchStep * Shown) / IntroBranchLen));
		++Shown;
	}
	bIntroDone = IntroTime >= IntroEnd;
}

void UNagaraTitleScreen::RespawnMote(int32 Index, const FVector2D& Size, bool bAnywhere)
{
	FMote& M = Motes[Index];
	// most seed-lights rise near the trunk (from the roots), a few anywhere in the clearing
	const bool bNearTrunk = false;
	const float X = bNearTrunk ? TrunkX() + TrunkWidth * 0.5f + Rng.FRandRange(-90.f, 220.f) : Rng.FRandRange(0.f, Size.X);
	M.Pos = FVector2D(X, bAnywhere ? Rng.FRandRange(Size.Y * 0.2f, Size.Y) : Size.Y + Rng.FRandRange(0.f, 40.f));
	M.Speed = Rng.FRandRange(16.f, 42.f);
	M.Size = Rng.FRandRange(2.f, 5.f);
	M.Phase = Rng.FRandRange(0.f, 2.f * PI);
	M.MaxLife = Rng.FRandRange(6.f, 12.f);
	M.Life = bAnywhere ? Rng.FRandRange(0.f, M.MaxLife) : 0.f;
	M.bLive = true;
	if (MoteImages.IsValidIndex(Index) && MoteImages[Index])
	{
		if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(MoteImages[Index]->Slot))
		{
			S->SetSize(FVector2D(M.Size, M.Size));
		}
	}
}

void UNagaraTitleScreen::TickAmbient(const FVector2D& Size, const FVector2D& LocalCursor, float UiDt, bool bCalm)
{
	if (!Ambient || Size.X < 1.f || Size.Y < 1.f)
	{
		return;
	}
	const float Time = GetScreenTime() + LoopClock;

	// the tree breathes: veins and title swell between dim and bright gold (about 5 s), not with Reduce motion
	if (!bCalm)
	{
		const float Breath = 0.5f + 0.5f * FMath::Sin(Time * 1.25f);
		for (UImage* Vein : Veins) { if (Vein) { Vein->SetColorAndOpacity(FMath::Lerp(NagaraUI::GoldDim(), NagaraUI::Gold(), Breath)); } }
		if (TitleText) { TitleText->SetColorAndOpacity(FSlateColor(FMath::Lerp(NagaraUI::Gold(), NagaraUI::GoldBright(), Breath))); }
	}

	// mist: slow drift + parallax against the mouse (laid out once, then still, with Reduce motion)
	if (!bCalm || !bLaidOut || !Size.Equals(LastSize, 1.f))
	{
		const FVector2D Target = bCalm ? FVector2D::ZeroVector : (LocalCursor / Size) - FVector2D(0.5f, 0.5f);
		Parallax = FMath::Lerp(Parallax, Target, bCalm ? 1.f : NagaraUI::Approach(UiDt, 2.5f));
		for (int32 i = 0; i < HazeImages.Num(); ++i)
		{
			if (!HazeImages[i]) { continue; }
			const FVector2D Drift = bCalm ? FVector2D::ZeroVector
				: FVector2D(FMath::Sin(Time * 0.07f + i * 2.1f) * 50.f, FMath::Cos(Time * 0.05f + i * 1.3f) * 14.f);
			const FVector2D Centre = HazeBase[i] * Size + Drift - Parallax * HazeDepth[i] * 2.f;
			HazeImages[i]->SetRenderTranslation(Centre - HazeSize[i] * 0.5f);
		}
		bLaidOut = true;
		LastSize = Size;
	}

	if (bCalm)
	{
		for (UImage* Img : MoteImages) { if (Img && Img->GetRenderOpacity() > 0.f) { Img->SetRenderOpacity(0.f); } }
		return;
	}

	// "time turns back": every TurnPeriod s the rise slows, sinks gently, then resumes (PROPOSED flavour)
	LoopClock += UiDt;
	float TimeDir = 1.f;
	const float InTurn = FMath::Fmod(LoopClock, TurnPeriod) - (TurnPeriod - TurnLength);
	if (InTurn > 0.f)
	{
		TimeDir = (FMath::Cos(2.f * PI * InTurn / TurnLength) * 0.5f + 0.5f) * 1.6f - 0.6f; // 1 -> -0.6 -> 1
	}

	for (int32 i = 0; i < Motes.Num(); ++i)
	{
		FMote& M = Motes[i];
		if (!M.bLive)
		{
			RespawnMote(i, Size, true);
		}
		M.Life += UiDt * FMath::Max(TimeDir, 0.2f);
		M.Pos.Y -= M.Speed * UiDt * TimeDir;
		if (M.Life >= M.MaxLife || M.Pos.Y < -20.f)
		{
			RespawnMote(i, Size, false);
		}
		const float Sway = FMath::Sin(Time * 0.8f + M.Phase) * 12.f;
		const float A = FMath::Sin(PI * FMath::Clamp(M.Life / M.MaxLife, 0.f, 1.f)) * 0.75f;
		if (UImage* Img = MoteImages.IsValidIndex(i) ? MoteImages[i].Get() : nullptr)
		{
			Img->SetRenderOpacity(A);
			Img->SetRenderTranslation(FVector2D(M.Pos.X + Sway, M.Pos.Y) - Parallax * 6.f);
		}
	}
}

// ======================================================================== input

FReply UNagaraTitleScreen::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!bIntroDone) { SkipIntro(); } // any key finishes the intro; the key still does its job
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply UNagaraTitleScreen::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bIntroDone) { SkipIntro(); }
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNagaraTitleScreen::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	if (!bIntroDone) { SkipIntro(); }
	return Super::NativeOnTouchStarted(InGeometry, InGestureEvent);
}

FText UNagaraTitleScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch)
	{
		return FText::GetEmpty();
	}
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("TitlePad", "(A) Select     (B) Quit") : LOCTEXT("TitleKeys", "Enter  Select     Esc  Quit");
}

void UNagaraTitleScreen::OnActivateItem(int32 Index)
{
	if (!Entries.IsValidIndex(Index))
	{
		return;
	}
	switch (Entries[Index])
	{
	case EEntry::Start:    OpenModes(); break;
	case EEntry::Settings: OpenSettings(); break;
	case EEntry::Credits:  OpenCredits(); break;
	case EEntry::Quit:     AskQuit(); break;
	}
}

void UNagaraTitleScreen::OnBack()
{
	// on the title, Back asks to quit (PC); Android Back does the same (design sec. 4.4). Never closes the title itself.
	AskQuit();
}

// ======================================================================== actions

void UNagaraTitleScreen::OpenModes()
{
	if (UNagaraUIManager* UI = GetUIManager())
	{
		UI->PushScreen(UNagaraModeScreen::StaticClass());
	}
}

void UNagaraTitleScreen::OpenSettings()
{
	if (UNagaraUIManager* UI = GetUIManager())
	{
		UI->PushScreen(UNagaraSettingsScreen::StaticClass());
	}
}

void UNagaraTitleScreen::OpenCredits()
{
	if (UNagaraUIManager* UI = GetUIManager())
	{
		UI->PushScreen(UNagaraCreditsScreen::StaticClass());
	}
}

void UNagaraTitleScreen::AskQuit()
{
	TWeakObjectPtr<APlayerController> WeakPC = GetOwningPlayer();
	UNagaraConfirmDialog::Open(GetOwningPlayer(), LOCTEXT("QuitTitle", "Leave the forest?"), LOCTEXT("QuitBody", "The game will close."),
		LOCTEXT("QuitYes", "QUIT"), LOCTEXT("QuitNo", "STAY"),
		[WeakPC]()
		{
			if (APlayerController* P = WeakPC.Get())
			{
				UKismetSystemLibrary::QuitGame(P, P, EQuitPreference::Quit, false);
			}
		});
}

#undef LOCTEXT_NAMESPACE
