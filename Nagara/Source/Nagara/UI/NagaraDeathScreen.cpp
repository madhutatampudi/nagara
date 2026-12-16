// NAGARA - Death screen implementation.

#include "NagaraDeathScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraCombatTypes.h"
#include "NagaraEncounter.h"
#include "NagaraRunSubsystem.h"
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
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

#include "NagaraGearScreen.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

void UNagaraDeathScreen::Open(APlayerController* PC)
{
	if (!PC) { return; }
	UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (!UI || UI->HasActiveUI()) { return; }

	UGameplayStatics::SetGamePaused(PC->GetWorld(), true);
	UI->SetAutoRestoreOnEmpty(true);
	UI->PushScreen(UNagaraDeathScreen::StaticClass());
	// open world death (owner's option C): keep one piece of the worn and carried gear first; the rest is lost
	const UNagaraStorySubsystem* Story = PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (!(Story && Story->IsStoryActive()))
	{
		UNagaraGearScreen::OpenDeathPick(PC);
	}
}

void UNagaraDeathScreen::BuildTree()
{
	UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	bStoryVariant = Story && Story->IsStoryActive();
	if (bStoryVariant)
	{
		Story->RecordCheckpointDeath();
	}

	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	const APlayerController* PC = GetOwningPlayer();
	const ANagaraCharacter* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr;
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;

	FNagaraDeathTelemetry Tel;
	float AstraRem = 0.f;
	if (Combat)
	{
		Tel = Combat->GetDeathTelemetry();
		AstraRem = Combat->GetAstraEnergy();
	}

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	AddGloom(Root, 0.88f);

	USafeZone* Safe = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Safe)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Safe->AddChild(Col);

	auto CenterAdd = [&](UWidget* W, const FMargin& Pad)
	{
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(W))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetPadding(Pad);
		}
	};

	UTextBlock* Title = MakeText(
		bStoryVariant ? LOCTEXT("StoryFallTitle", "DEFEATED") : LOCTEXT("LoopFallTitle", "YOU FELL"),
		84.f, FLinearColor(0.34f, 0.018f, 0.012f), true, 620);
	CenterAdd(Title, FMargin(32.f, 150.f, 32.f, 0.f));
	CenterAdd(MakeRule(1100.f), FMargin(0.f, 4.f, 0.f, 18.f));

	const FText SubText = bStoryVariant
		? (Tel.KillerName.IsEmpty() ? LOCTEXT("StorySubFallback", "Nothing is lost. Your footing awaits nearby.")
			: FText::Format(LOCTEXT("StorySubKiller", "Felled by {0}  ·  Nothing is lost."), Tel.KillerName))
		: LOCTEXT("LoopSub", "Time turns back...");
	UTextBlock* Sub = MakeText(SubText, 20.f, bStoryVariant ? NagaraUI::Parchment() : NagaraUI::EmeraldBright(), false, 140);
	CenterAdd(Sub, FMargin(32.f, 0.f, 32.f, 22.f));

	if (!bStoryVariant && Run)
	{
		const FString MetaStr = FString::Printf(TEXT("Loop %d  ·  Level %d  ·  Seed %d%s"),
			Run->GetLoop(), Run->GetLevel(), Run->GetSeed(),
			Tel.KillerName.IsEmpty() ? TEXT("") : *FString::Printf(TEXT("  ·  Felled by %s"), *Tel.KillerName.ToString()));
		UTextBlock* Meta = MakeText(FText::FromString(MetaStr), 15.f, NagaraUI::Muted());
		CenterAdd(Meta, FMargin(32.f, 0.f, 32.f, 8.f));

		const FString Buffs = Run->GetBuffSummary();
		if (!Buffs.IsEmpty())
		{
			CenterAdd(MakeText(FText::FromString(FString::Printf(TEXT("Buffs Carried: %s"), *Buffs)), 15.f, NagaraUI::Parchment()), FMargin(32.f, 0.f, 32.f, 18.f));
		}
	}

	const ENagaraPlayMode ModeEnum = bStoryVariant ? ENagaraPlayMode::Story : ENagaraPlayMode::OpenWorld;
	const FText Tip = NagaraStoryRules::PickDeathCoachingTip(ModeEnum, Tel.FatalHitResult, Tel.bWasGuardBreak, Tel.bWasSideHit, AstraRem, Tel.bWasTrap);
	UTextBlock* TipBlock = MakeText(FText::Format(LOCTEXT("CoachTip", "TIP: {0}"), Tip), 16.f, NagaraUI::GoldBright());
	TipBlock->SetAutoWrapText(true);
	TipBlock->SetJustification(ETextJustify::Center);
	CenterAdd(TipBlock, FMargin(72.f, 6.f, 72.f, 36.f));

	UVerticalBox* Choices = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	CenterAdd(Choices, FMargin(0.f, 0.f, 0.f, 24.f));

	AddItem(Choices, ENagaraButtonKind::Plate,
		bStoryVariant ? LOCTEXT("RetryCp", "CONTINUE FROM CHECKPOINT") : LOCTEXT("NextLoop", "BEGIN NEXT LOOP"), 26.f);
	AddItem(Choices, ENagaraButtonKind::BackPlate, LOCTEXT("RetTitle", "RETURN TO TITLE"), 22.f);
	for (int32 i = 0; i < NumItems(); ++i)
	{
		if (UVerticalBoxSlot* S = Cast<UVerticalBoxSlot>(GetItem(i)->Slot)) { S->SetHorizontalAlignment(HAlign_Center); }
	}
	WrapNavigation(Choices, true);

	PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
	CenterAdd(PromptText, FMargin(0.f, 18.f, 0.f, 0.f));
}

void UNagaraDeathScreen::OnScreenActivated()
{
	MashLockTimer = 0.35f;
	FocusIndex = 0;
}

void UNagaraDeathScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (MashLockTimer > 0.f)
	{
		MashLockTimer = FMath::Max(0.f, MashLockTimer - FMath::Clamp(InDeltaTime, 0.f, 0.1f));
	}
}

bool UNagaraDeathScreen::NativeOnHandleBackAction()
{
	return true; // explicit choice required on death screen
}

void UNagaraDeathScreen::OnActivateItem(int32 Index)
{
	if (MashLockTimer > 0.f) { return; }
	if (Index == 0)
	{
		if (bStoryVariant) { ContinueFromCheckpoint(); }
		else { BeginNextLoop(); }
	}
	else if (Index == 1)
	{
		ReturnToTitle();
	}
}

void UNagaraDeathScreen::ContinueFromCheckpoint()
{
	APlayerController* PC = GetOwningPlayer();
	CloseScreen();
	if (!PC) { return; }

	const UNagaraStorySubsystem* Story = PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(PC->GetPawn()))
	{
		if (Story && Story->HasCheckpoint())
		{
			Hero->SetActorLocationAndRotation(Story->GetCheckpointTransform().GetLocation(), Story->GetCheckpointTransform().Rotator(),
				false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			Combat->Respawn();
		}
	}
	for (TActorIterator<ANagaraEncounter> It(PC->GetWorld()); It; ++It)
	{
		if (*It) { It->ResetForCheckpoint(); }
	}
}

void UNagaraDeathScreen::BeginNextLoop()
{
	APlayerController* PC = GetOwningPlayer();
	CloseScreen();
	if (PC)
	{
		if (UNagaraRunSubsystem* Run = PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr)
		{
			Run->EndRun(PC->GetWorld(), false, 0.15f);
		}
	}
}

void UNagaraDeathScreen::ReturnToTitle()
{
	APlayerController* PC = GetOwningPlayer();
	if (PC)
	{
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
	}
}

FText UNagaraDeathScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch) { return FText::GetEmpty(); }
	return InputType == ECommonInputType::Gamepad ? LOCTEXT("DeathPad", "(A) Confirm") : LOCTEXT("DeathKeys", "Enter  Confirm");
}

#undef LOCTEXT_NAMESPACE
