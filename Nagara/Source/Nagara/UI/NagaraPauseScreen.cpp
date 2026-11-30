// NAGARA - Pause screen implementation.

#include "NagaraPauseScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraConfirmDialog.h"
#include "NagaraEncounter.h"
#include "NagaraMovesScreen.h"
#include "NagaraGearScreen.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraSettingsScreen.h"
#include "NagaraStorySubsystem.h"
#include "NagaraStoryTypes.h"
#include "NagaraTitleScreen.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SafeZone.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/PackageName.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

void UNagaraPauseScreen::Open(APlayerController* PC)
{
	if (!PC) { return; }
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
	UI->PushScreen(UNagaraPauseScreen::StaticClass());
}

void UNagaraPauseScreen::BuildTree()
{
	const float TrunkX = NagaraUI::IsDesktop() ? 130.f : 56.f;
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Bg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Bg->SetBrushColor(NagaraUI::Obsidian(0.84f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Bg)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UImage* Trunk = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Trunk->SetBrush(NagaraUI::SolidBrush(NagaraUI::GoldDim()));
	Trunk->SetDesiredSizeOverride(FVector2D(2.f, 8.f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Trunk)) { S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Fill); S->SetPadding(FMargin(TrunkX, 0.f, 0.f, 0.f)); }

	USafeZone* Safe = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Safe)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UOverlay* Inner = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Safe->AddChild(Inner);

	UHorizontalBox* Split = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UOverlaySlot* S = Inner->AddChildToOverlay(Split))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(TrunkX + 42.f, 40.f, 72.f, 64.f));
	}

	UVerticalBox* LeftCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = Split->AddChildToHorizontalBox(LeftCol))
	{
		S->SetPadding(FMargin(0.f, 0.f, 64.f, 0.f));
		S->SetVerticalAlignment(VAlign_Center);
	}

	if (UVerticalBoxSlot* S = LeftCol->AddChildToVerticalBox(MakeText(LOCTEXT("PausedHdr", "PAUSED"), 36.f, NagaraUI::Gold(), true, 320)))
	{
		S->SetPadding(FMargin(16.f, 0.f, 0.f, 22.f));
	}

	UVerticalBox* NavCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftCol->AddChildToVerticalBox(NavCol);

	auto AddBranch = [&](EPauseItem ItemType, const FText& Label)
	{
		Entries.Add(ItemType);
		AddItem(NavCol, ENagaraButtonKind::Branch, Label, 24.f);
	};

	const UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	const bool bStory = Story && Story->IsStoryActive();

	AddBranch(EPauseItem::Resume, LOCTEXT("PauseResume", "RESUME"));
	AddBranch(EPauseItem::Gear, LOCTEXT("PauseGear", "GEAR"));
	AddBranch(EPauseItem::Moves, LOCTEXT("PauseMoves", "MOVES & CONTROLS"));
	AddBranch(EPauseItem::Settings, LOCTEXT("PauseSettings", "SETTINGS"));
	AddBranch(EPauseItem::Restart, bStory ? LOCTEXT("PauseCheckpoint", "RESTART CHECKPOINT") : LOCTEXT("PauseAbandon", "ABANDON RUN"));
	AddBranch(EPauseItem::Title, LOCTEXT("PauseTitle", "RETURN TO TITLE"));
	if (NagaraUI::IsDesktop())
	{
		AddBranch(EPauseItem::Quit, LOCTEXT("PauseQuit", "QUIT GAME"));
	}
	WrapNavigation(NavCol, true);

	TrackerBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = Split->AddChildToHorizontalBox(TrackerBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(24.f, 0.f, 0.f, 0.f));
	}

	PromptText = MakeText(FText::GetEmpty(), 16.f, NagaraUI::Muted());
	if (UOverlaySlot* S = Inner->AddChildToOverlay(PromptText))
	{
		S->SetHorizontalAlignment(HAlign_Right);
		S->SetVerticalAlignment(VAlign_Bottom);
		S->SetPadding(FMargin(0.f, 0.f, 64.f, 26.f));
	}
}

void UNagaraPauseScreen::OnScreenActivated()
{
	FocusIndex = 0;
	RefreshTracker();
}

void UNagaraPauseScreen::RefreshTracker()
{
	if (!TrackerBox) { return; }
	TrackerBox->ClearChildren();

	auto AddHeader = [&](const FText& T)
	{
		if (UVerticalBoxSlot* S = TrackerBox->AddChildToVerticalBox(MakeText(T, 22.f, NagaraUI::Gold(), true, 160)))
		{
			S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}
	};
	auto AddBody = [&](const FText& T, const FLinearColor& Col)
	{
		UTextBlock* B = MakeText(T, 16.f, Col);
		B->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = TrackerBox->AddChildToVerticalBox(B))
		{
			S->SetPadding(FMargin(0.f, 4.f));
		}
	};

	const UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	const UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr;
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	const APlayerController* PC = GetOwningPlayer();
	const ANagaraCharacter* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr;
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;

	if (Story && Story->IsStoryActive())
	{
		AddHeader(FText::Format(LOCTEXT("StoryCh", "CHAPTER {0}  ·  THE BROKEN RUINS"), FText::AsNumber(Story->GetChapter())));
		const FText& Obj = (Route && !Route->GetObjective().IsEmpty()) ? Route->GetObjective() : Story->GetStoredObjective();
		if (!Obj.IsEmpty())
		{
			AddBody(FText::Format(LOCTEXT("ObjLine", "Objective: {0}"), Obj), NagaraUI::Parchment());
		}
		if (Story->HasCheckpoint())
		{
			AddBody(FText::Format(LOCTEXT("CpLine", "Last Footing: {0}"), FText::FromName(Story->GetCheckpointId())), NagaraUI::Muted());
		}
		AddBody(FText::Format(LOCTEXT("SurvLine", "Survivors at Ember Camp: {0}"), FText::AsNumber(Story->GetReunitedSurvivors().Num())), NagaraUI::GoldBright());
	}
	else if (Run)
	{
		AddHeader(FText::Format(LOCTEXT("RunHdr", "OPEN WORLD  ·  LOOP {0}  ·  LEVEL {1}"),
			FText::AsNumber(Run->GetLoop()), FText::AsNumber(Run->GetLevel())));
		AddBody(FText::Format(LOCTEXT("SeedLine", "World Seed: {0}"), FText::AsNumber(Run->GetSeed())), NagaraUI::Muted());
		const FString Buffs = Run->GetBuffSummary();
		AddBody(Buffs.IsEmpty() ? LOCTEXT("NoBuffs", "Active Buffs: None yet")
			: FText::FromString(FString::Printf(TEXT("Active Buffs: %s"), *Buffs)), NagaraUI::Parchment());
	}

	if (Combat)
	{
		AddBody(FText::FromString(FString::Printf(TEXT("Vitality: %.0f / %.0f    Astra Energy: %.0f / %.0f"),
			Combat->GetHP(), Combat->GetMaxHP(), Combat->GetAstraEnergy(), Combat->GetMaxAstraEnergy())), NagaraUI::Parchment());

		const TMap<FName, int32>& Boons = Combat->GetActiveBoons();
		if (Boons.Num() > 0)
		{
			if (UVerticalBoxSlot* S = TrackerBox->AddChildToVerticalBox(MakeText(LOCTEXT("BoonsHdr", "ACTIVE SPECIALIST BOONS"), 16.f, NagaraUI::Gold(), true, 120)))
			{
				S->SetPadding(FMargin(0.f, 14.f, 0.f, 6.f));
			}
			for (const auto& KV : Boons)
			{
				if (const FNagaraBoonDef* Def = NagaraBoonRules::FindDef(KV.Key))
				{
					AddBody(FText::FromString(FString::Printf(TEXT("· %s  (Rank %d)"), *Def->Title.ToString(), KV.Value)), NagaraUI::EmeraldBright());
				}
			}
		}
	}
}

void UNagaraPauseScreen::OnActivateItem(int32 Index)
{
	if (!Entries.IsValidIndex(Index)) { return; }
	switch (Entries[Index])
	{
	case EPauseItem::Resume:
		CloseScreen();
		break;
	case EPauseItem::Gear:
		UNagaraGearScreen::OpenFromMenu(GetOwningPlayer());   // sets gear mode (a pooled screen may last have been the stash)
		break;
	case EPauseItem::Moves:
		if (UNagaraUIManager* UI = GetUIManager()) { UI->PushScreen(UNagaraMovesScreen::StaticClass()); }
		break;
	case EPauseItem::Settings:
		if (UNagaraUIManager* UI = GetUIManager()) { UI->PushScreen(UNagaraSettingsScreen::StaticClass()); }
		break;
	case EPauseItem::Restart:
		AskRestartOrAbandon();
		break;
	case EPauseItem::Title:
		AskReturnToTitle();
		break;
	case EPauseItem::Quit:
		AskQuit();
		break;
	}
}

void UNagaraPauseScreen::AskRestartOrAbandon()
{
	const UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	const bool bStory = Story && Story->IsStoryActive();
	TWeakObjectPtr<APlayerController> WeakPC = GetOwningPlayer();

	UNagaraConfirmDialog::Open(GetOwningPlayer(),
		bStory ? LOCTEXT("RetryCpTitle", "Return to checkpoint?") : LOCTEXT("AbandonTitle", "Abandon this run?"),
		bStory ? LOCTEXT("RetryCpBody", "You will return to your last safe footing. Progress before it stays intact.")
		       : LOCTEXT("AbandonBody", "Time will turn back to the start of the next loop."),
		bStory ? LOCTEXT("RetryCpYes", "RESTART CHECKPOINT") : LOCTEXT("AbandonYes", "ABANDON RUN"),
		LOCTEXT("CancelNo", "STAY"),
		[WeakPC, bStory]()
		{
			APlayerController* PC = WeakPC.Get();
			if (!PC) { return; }
			if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->ClearAll(true); }
			UGameplayStatics::SetGamePaused(PC->GetWorld(), false);

			if (bStory)
			{
				const UNagaraStorySubsystem* S = PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
				if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(PC->GetPawn()))
				{
					if (S && S->HasCheckpoint())
					{
						Hero->SetActorLocationAndRotation(S->GetCheckpointTransform().GetLocation(), S->GetCheckpointTransform().Rotator(),
							false, nullptr, ETeleportType::TeleportPhysics);
					}
					if (UNagaraCombatComponent* Combat = Hero->GetCombat()) { Combat->Respawn(); }
				}
				for (TActorIterator<ANagaraEncounter> It(PC->GetWorld()); It; ++It)
				{
					if (*It) { It->ResetForCheckpoint(); }
				}
			}
			else if (UNagaraRunSubsystem* Run = PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr)
			{
				Run->EndRun(PC->GetWorld(), false, 0.25f);
			}
		});
}

void UNagaraPauseScreen::AskReturnToTitle()
{
	TWeakObjectPtr<APlayerController> WeakPC = GetOwningPlayer();
	UNagaraConfirmDialog::Open(GetOwningPlayer(),
		LOCTEXT("ToTitleHdr", "Return to Title?"),
		LOCTEXT("ToTitleBody", "Session progress in this map will be closed."),
		LOCTEXT("ToTitleYes", "RETURN TO TITLE"),
		LOCTEXT("CancelNo", "STAY"),
		[WeakPC]()
		{
			APlayerController* PC = WeakPC.Get();
			if (!PC) { return; }
			if (UNagaraStorySubsystem* S = PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr)
			{
				S->ResetSession();
			}
			if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->ClearAll(true); }
			UGameplayStatics::SetGamePaused(PC->GetWorld(), false);
			const FString TitleMap = TEXT("/Game/Maps/Lvl_Title");
			if (FPackageName::DoesPackageExist(TitleMap))
			{
				UGameplayStatics::OpenLevel(PC, FName(*TitleMap));
			}
		});
}

void UNagaraPauseScreen::AskQuit()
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

FText UNagaraPauseScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch) { return FText::GetEmpty(); }
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("PausePad", "(A) Select     (B) Resume") : LOCTEXT("PauseKeys", "Enter  Select     Esc  Resume");
}

#undef LOCTEXT_NAMESPACE
