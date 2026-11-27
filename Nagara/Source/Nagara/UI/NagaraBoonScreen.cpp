// NAGARA - Specialist Boon selection screen implementation.

#include "NagaraBoonScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraStorySubsystem.h"
#include "NagaraStoryTypes.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SafeZone.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

void UNagaraBoonScreen::OpenDraft(APlayerController* PC, const TArray<FName>& InChoices, const FText& InSourceTitle, bool bSaveToStory)
{
	if (!PC || InChoices.Num() == 0) { return; }
	UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (!UI || UI->HasActiveUI()) { return; }

	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(PC->GetPawn()))
	{
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			Combat->ResetHeldInputs();
		}
	}
	UGameplayStatics::SetGamePaused(PC->GetWorld(), true);
	UI->SetAutoRestoreOnEmpty(true);
	UI->PushScreen(UNagaraBoonScreen::StaticClass(), [&](UNagaraScreen& S)
	{
		UNagaraBoonScreen& Boon = static_cast<UNagaraBoonScreen&>(S);
		Boon.Choices = InChoices;
		Boon.SourceTitle = InSourceTitle;
		Boon.bPersistStory = bSaveToStory;
	});
}

void UNagaraBoonScreen::BuildTree()
{
	const APlayerController* PC = GetOwningPlayer();
	const ANagaraCharacter* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr;
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Bg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Bg->SetBrushColor(NagaraUI::Obsidian(0.88f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Bg)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	USafeZone* Safe = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Safe)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Safe->AddChild(Main);

	UTextBlock* Header = MakeText(SourceTitle.IsEmpty() ? LOCTEXT("BoonTitleDef", "SPECIALIST BOON") : SourceTitle, 32.f, NagaraUI::Gold(), true, 240);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Header))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 70.f, 24.f, 6.f));
	}
	UTextBlock* Sub = MakeText(LOCTEXT("BoonSub", "CHOOSE ONE TECHNIQUE"), 15.f, NagaraUI::Muted(), true, 180);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Sub))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 0.f, 24.f, 34.f));
	}

	UHorizontalBox* CardsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(CardsRow))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(40.f, 0.f, 40.f, 24.f));
	}

	for (int32 i = 0; i < Choices.Num(); ++i)
	{
		const FNagaraBoonDef* Def = NagaraBoonRules::FindDef(Choices[i]);
		if (!Def) { continue; }
		const int32 CurRank = Combat ? Combat->GetBoonRank(Def->Id) : 0;
		const int32 NextRank = FMath::Min(CurRank + 1, Def->MaxRank);

		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(340.f);
		CardSize->SetHeightOverride(300.f);
		if (UHorizontalBoxSlot* S = CardsRow->AddChildToHorizontalBox(CardSize))
		{
			S->SetPadding(FMargin(14.f, 0.f));
		}

		UBorder* CardFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		CardFrame->SetBrushColor(NagaraUI::Charcoal(0.96f));
		CardFrame->SetPadding(FMargin(18.f));
		CardSize->AddChild(CardFrame);

		UVerticalBox* CardCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		CardFrame->SetContent(CardCol);

		if (UVerticalBoxSlot* S = CardCol->AddChildToVerticalBox(MakeText(Def->TagLine, 12.f, NagaraUI::GoldDim(), true, 160)))
		{
			S->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}

		const FText RankBadge = CurRank == 0
			? LOCTEXT("RankNew", "NEW TECHNIQUE")
			: FText::FromString(FString::Printf(TEXT("RANK %d -> %d"), CurRank, NextRank));
		if (UVerticalBoxSlot* S = CardCol->AddChildToVerticalBox(MakeText(RankBadge, 13.f, NagaraUI::EmeraldBright(), true, 120)))
		{
			S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}

		UTextBlock* Desc = MakeText(Def->Description, 15.f, NagaraUI::Parchment());
		Desc->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = CardCol->AddChildToVerticalBox(Desc))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(0.f, 4.f, 0.f, 14.f));
		}

		AddItem(CardCol, ENagaraButtonKind::Plate, Def->Title, 20.f);
	}

	// Explicitly chain card buttons Left/Right across nested card containers so gamepad/keyboard wrap cleanly
	const int32 N = NumItems();
	for (int32 i = 0; i < N; ++i)
	{
		if (UNagaraButton* Btn = GetItem(i))
		{
			UNagaraButton* LeftBtn = GetItem((i + N - 1) % N);
			UNagaraButton* RightBtn = GetItem((i + 1) % N);
			if (LeftBtn) { Btn->SetNavigationRuleExplicit(EUINavigation::Left, LeftBtn); }
			if (RightBtn) { Btn->SetNavigationRuleExplicit(EUINavigation::Right, RightBtn); }
		}
	}

	PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(PromptText))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f));
	}
}

void UNagaraBoonScreen::OnScreenActivated()
{
	MashLockTimer = 0.40f;
	FocusIndex = 0;
}

void UNagaraBoonScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (MashLockTimer > 0.f)
	{
		MashLockTimer = FMath::Max(0.f, MashLockTimer - FMath::Clamp(InDeltaTime, 0.f, 0.1f));
	}
}

bool UNagaraBoonScreen::NativeOnHandleBackAction()
{
	return true; // drafting requires selecting one boon
}

bool UNagaraBoonScreen::HandleExtraKey(const FKey& Key)
{
	if (MashLockTimer > 0.f) { return true; }
	if (Key == EKeys::One && Choices.IsValidIndex(0)) { CommitChoice(0); return true; }
	if (Key == EKeys::Two && Choices.IsValidIndex(1)) { CommitChoice(1); return true; }
	if (Key == EKeys::Three && Choices.IsValidIndex(2)) { CommitChoice(2); return true; }
	return false;
}

void UNagaraBoonScreen::OnActivateItem(int32 Index)
{
	if (MashLockTimer > 0.f) { return; }
	CommitChoice(Index);
}

void UNagaraBoonScreen::CommitChoice(int32 Index)
{
	if (!Choices.IsValidIndex(Index)) { return; }
	const FName PickedId = Choices[Index];
	APlayerController* PC = GetOwningPlayer();
	if (ANagaraCharacter* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr)
	{
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			Combat->ApplyBoon(PickedId);
		}
	}
	if (bPersistStory)
	{
		if (UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr)
		{
			Story->AddStoryBoon(PickedId);
		}
	}
	CloseScreen();
}

FText UNagaraBoonScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch) { return FText::GetEmpty(); }
	return InputType == ECommonInputType::Gamepad
		? LOCTEXT("BoonPad", "Left / Right  Choose     (A) Accept")
		: LOCTEXT("BoonKeys", "Left / Right or 1-3  Choose     Enter  Accept");
}

#undef LOCTEXT_NAMESPACE
