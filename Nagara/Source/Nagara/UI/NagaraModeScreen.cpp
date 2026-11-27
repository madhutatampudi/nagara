// NAGARA - game mode select. See the header.

#include "NagaraModeScreen.h"
#include "NagaraConfirmDialog.h"
#include "NagaraStorySubsystem.h"
#include "NagaraTitleScreen.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Nagara.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

void UNagaraModeScreen::BuildTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;
	auto FillSlot = [](UOverlaySlot* S) { if (S) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); } };

	UImage* Backdrop = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	FSlateBrush BackdropBrush = NagaraUI::ArtBrush(TEXT("Backdrop"));
	if (BackdropBrush.DrawAs == ESlateBrushDrawType::NoDrawType) { BackdropBrush = NagaraUI::SolidBrush(NagaraUI::Backdrop()); }
	Backdrop->SetBrush(BackdropBrush);
	FillSlot(Root->AddChildToOverlay(Backdrop));

	// frame + three plates
	USizeBox* FrameBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	FrameBox->SetWidthOverride(890.f);
	FrameBox->SetHeightOverride(770.f);
	FrameWidget = FrameBox;
	UOverlay* FrameOv = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	FrameBox->AddChild(FrameOv);
	UImage* Frame = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Frame->SetBrush(NagaraUI::ArtBrush(TEXT("TitleFrame")));
	Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
	FillSlot(FrameOv->AddChildToOverlay(Frame));
	UVerticalBox* Plates = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* S = FrameOv->AddChildToOverlay(Plates)) { S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Top); S->SetPadding(FMargin(143.f, 149.f, 0.f, 0.f)); }
	if (UOverlaySlot* S = Root->AddChildToOverlay(FrameBox)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(0.f, 36.f, 0.f, 0.f)); }

	// STORY MODE (now playable: Chapter I continuous trail & Ember Camp)
	UOverlay* StoryRow = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Plates->AddChildToVerticalBox(StoryRow);
	AddItem(StoryRow, ENagaraButtonKind::Plate, LOCTEXT("Story", "STORY MODE"), 30.f);
	UTextBlock* StoryTag = MakeText(LOCTEXT("StoryChapterTag", "CHAPTER I  ·  THE RUINS"), 12.f, NagaraUI::Gold(), true, 240);
	StoryTag->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UOverlaySlot* S = StoryRow->AddChildToOverlay(StoryTag)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Bottom); S->SetPadding(FMargin(0.f, 0.f, 0.f, 32.f)); }

	AddItem(Plates, ENagaraButtonKind::Plate, LOCTEXT("OpenWorld", "OPEN WORLD"), 30.f);
	AddItem(Plates, ENagaraButtonKind::Plate, LOCTEXT("Back", "BACK"), 30.f);
	WrapNavigation(Plates, true);
	FocusIndex = 0; // STORY MODE

	PromptText = MakeText(FText::GetEmpty(), 16.f, NagaraUI::Parchment());
	if (UOverlaySlot* S = Root->AddChildToOverlay(PromptText)) { S->SetHorizontalAlignment(HAlign_Right); S->SetVerticalAlignment(VAlign_Bottom); S->SetPadding(FMargin(0.f, 0.f, 64.f, 26.f)); }

	// loading screen (hidden until Open World is chosen)
	UOverlay* Loading = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	LoadingLayer = Loading;
	UImage* LoadBg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	LoadBg->SetBrush(BackdropBrush);
	FillSlot(Loading->AddChildToOverlay(LoadBg));
	UVerticalBox* LoadCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* LoadTitle = MakeText(LOCTEXT("Loading", "LOADING"), 40.f, NagaraUI::Gold(), true, 500);
	LoadTitle->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* S = LoadCol->AddChildToVerticalBox(LoadTitle)) { S->SetHorizontalAlignment(HAlign_Center); }
	LoadingLabel = MakeText(LOCTEXT("LoadingSub", "Entering the forest..."), 16.f, NagaraUI::Muted(), false, 120);
	if (UVerticalBoxSlot* S = LoadCol->AddChildToVerticalBox(LoadingLabel)) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(FMargin(0.f, 8.f, 0.f, 26.f)); }
	USizeBox* BarTrack = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BarTrack->SetWidthOverride(480.f);
	BarTrack->SetHeightOverride(6.f);
	UOverlay* TrackOv = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	BarTrack->AddChild(TrackOv);
	UImage* TrackBg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	TrackBg->SetBrush(NagaraUI::SolidBrush(FLinearColor(0.f, 0.f, 0.f, 0.6f)));
	FillSlot(TrackOv->AddChildToOverlay(TrackBg));
	LoadingBar = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	LoadingBar->SetBrush(NagaraUI::SolidBrush(NagaraUI::Emerald()));
	LoadingBar->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
	FillSlot(TrackOv->AddChildToOverlay(LoadingBar));
	if (UVerticalBoxSlot* S = LoadCol->AddChildToVerticalBox(BarTrack)) { S->SetHorizontalAlignment(HAlign_Center); }
	if (UOverlaySlot* S = Loading->AddChildToOverlay(LoadCol)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); }
	Loading->SetVisibility(ESlateVisibility::Collapsed);
	FillSlot(Root->AddChildToOverlay(Loading));
}

FText UNagaraModeScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch) { return FText::GetEmpty(); }
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("ModePad", "(A) Select     (B) Back") : LOCTEXT("ModeKeys", "Enter  Select     Esc  Back");
}

bool UNagaraModeScreen::NativeOnHandleBackAction()
{
	return bLoading ? true : Super::NativeOnHandleBackAction(); // no way out once loading has begun
}

void UNagaraModeScreen::OnActivateItem(int32 Index)
{
	if (bLoading) { return; }
	const UNagaraTitleScreen* Defaults = GetDefault<UNagaraTitleScreen>();
	switch (Index)
	{
	case 0: BeginLoading(Defaults->StoryModeMap, true); break;
	case 1: BeginLoading(Defaults->NewRunMap, false); break;
	case 2: CloseScreen(); break;
	}
}

void UNagaraModeScreen::BeginLoading(const FString& MapPath, bool bStoryMode)
{
	// fail-closed: a wrong map path shows a message instead of loading nothing
	if (MapPath.IsEmpty() || !FPackageName::DoesPackageExist(MapPath))
	{
		UE_LOG(LogNagara, Error, TEXT("NAGARA_UI Mode Select: level %s not found"), *MapPath);
		UNagaraConfirmDialog::Open(GetOwningPlayer(), LOCTEXT("NoMapTitle", "Cannot start"), LOCTEXT("NoMapBody", "The selected level could not be found. Nothing was changed."),
			LOCTEXT("Ok", "OK"), FText::GetEmpty(), nullptr);
		return;
	}
	PendingMap = MapPath;
	bPendingStory = bStoryMode;
	if (LoadingLabel)
	{
		LoadingLabel->SetText(bStoryMode
			? LOCTEXT("LoadingStorySub", "Entering the broken outer trail...")
			: LOCTEXT("LoadingSub", "Entering the forest..."));
	}
	bLoading = true;
	LoadTicks = 0;
	LoadTime = 0.f;
	if (LoadingLayer) { LoadingLayer->SetVisibility(ESlateVisibility::Visible); } // covers everything and blocks clicks
	if (FrameWidget) { FrameWidget->SetVisibility(ESlateVisibility::Collapsed); }
}

void UNagaraModeScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bLoading) { return; }
	LoadTime += FMath::Clamp(InDeltaTime, 0.f, 0.1f);
	if (LoadingBar)
	{
		// a short sweep, so the screen is visibly alive while the level loads
		const float P = FMath::Frac(LoadTime * 0.8f);
		LoadingBar->SetRenderScale(FVector2D(0.25f, 1.f));
		LoadingBar->SetRenderTranslation(FVector2D(P * 480.f - 120.f, 0.f));
	}
	if (++LoadTicks == 6) // let the loading screen paint before the (blocking) level load starts
	{
		OpenPendingMap();
	}
}

void UNagaraModeScreen::OpenPendingMap()
{
	APlayerController* PC = GetOwningPlayer();
	if (UGameInstance* GI = PC ? PC->GetGameInstance() : GetGameInstance())
	{
		if (UNagaraStorySubsystem* Story = GI->GetSubsystem<UNagaraStorySubsystem>())
		{
			if (bPendingStory)
			{
				Story->StartStorySession(1);
			}
			else
			{
				Story->StartOpenWorldSession();
			}
		}
	}
	UE_LOG(LogNagara, Display, TEXT("NAGARA_UI %s -> %s"), bPendingStory ? TEXT("Story Mode") : TEXT("Open World"), *PendingMap);
	if (UNagaraUIManager* UI = GetUIManager())
	{
		UI->ClearAll(true); // game input before the level loads
	}
	UGameplayStatics::OpenLevel(PC ? static_cast<UObject*>(PC) : static_cast<UObject*>(this), FName(*PendingMap));
}

#undef LOCTEXT_NAMESPACE
