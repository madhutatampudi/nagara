// NAGARA - Automated runtime Story Act I verification (-NagaraStoryCheck on Lvl_Mission1).

#include "NagaraStoryCheck.h"
#include "NagaraCharacter.h"
#include "NagaraCheckpoint.h"
#include "NagaraCombatComponent.h"
#include "NagaraCombatTypes.h"
#include "NagaraDeathScreen.h"
#include "NagaraEncounter.h"
#include "NagaraEnemy.h"
#include "NagaraGate.h"
#include "NagaraInteractable.h"
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRunSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraStoryCheck, Log, All);

ANagaraStoryCheck::ANagaraStoryCheck()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ANagaraStoryCheck::BeginPlay()
{
	Super::BeginPlay();
	StageStart = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void ANagaraStoryCheck::Record(const TCHAR* Name, bool bPass, const FString& Detail)
{
	if (bPass) { ++PassCount; }
	else { ++FailCount; }
	UE_LOG(LogNagaraStoryCheck, Display, TEXT("NAGARA_CHECK [%s] %s: %s"),
		bPass ? TEXT("PASS") : TEXT("FAIL"), Name, *Detail);
}

void ANagaraStoryCheck::NextStage(EStage NewStage)
{
	Stage = NewStage;
	Step = 0;
	StageStart = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void ANagaraStoryCheck::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World || Stage == EStage::Done)
	{
		return;
	}

	const double T = World->GetTimeSeconds() - StageStart;
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
	APlayerController* PC = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;

	auto FindInteractable = [&](FName Id) -> ANagaraInteractable*
	{
		for (TActorIterator<ANagaraInteractable> It(World); It; ++It)
		{
			if (*It && It->InteractId == Id) { return *It; }
		}
		return nullptr;
	};
	auto FindCheckpoint = [&](FName Id) -> ANagaraCheckpoint*
	{
		for (TActorIterator<ANagaraCheckpoint> It(World); It; ++It)
		{
			if (*It && It->CheckpointId == Id) { return *It; }
		}
		return nullptr;
	};
	auto ClosestGateTo = [&](const FVector& Loc) -> ANagaraGate*
	{
		ANagaraGate* Best = nullptr;
		float BestDist = MAX_flt;
		for (TActorIterator<ANagaraGate> It(World); It; ++It)
		{
			if (*It)
			{
				const float D = FVector::Dist2D(Loc, It->GetActorLocation());
				if (D < BestDist) { BestDist = D; Best = *It; }
			}
		}
		return Best;
	};

	switch (Stage)
	{
	case EStage::Warmup:
		if (T > 2.5)
		{
			const bool bOk = Hero && PC && Combat && Story && Run && Story->IsStoryActive() && Story->GetCheckpointId() == TEXT("M1_Trailhead");
			Record(TEXT("StorySessionInit"), bOk, FString::Printf(TEXT("active=%d cp=%s"),
				Story && Story->IsStoryActive() ? 1 : 0, Story ? *Story->GetCheckpointId().ToString() : TEXT("none")));
			NextStage(bOk ? EStage::TorvanBoon : EStage::Done);
		}
		break;

	case EStage::TorvanBoon:
		if (Step == 0)
		{
			if (ANagaraInteractable* Torvan = FindInteractable(TEXT("M1_TorvanBoon")))
			{
				Hero->GetCharacterMovement()->StopMovementImmediately();
				Hero->SetActorLocation(Torvan->GetActorLocation() + FVector(0.f, 0.f, 92.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Step = 1;
		}
		else if (Step == 1 && T > 0.25)
		{
			Hero->DoInteract();
			Step = 2;
		}
		else if (Step == 2 && T > 0.5)
		{
			const bool bOk = Combat->GetActiveBoons().Num() >= 1
				&& Story->HasFlag(TEXT("MetTorvan"))
				&& Story->IsSurvivorReunited(TEXT("Torvan"));
			Record(TEXT("StoryTorvanBoon"), bOk, FString::Printf(TEXT("boons=%d metTorvan=%d reunited=%d"),
				Combat->GetActiveBoons().Num(), Story->HasFlag(TEXT("MetTorvan")) ? 1 : 0, Story->IsSurvivorReunited(TEXT("Torvan")) ? 1 : 0));
			NextStage(EStage::BridgeCheckpointAndRetry);
		}
		break;

	case EStage::BridgeCheckpointAndRetry:
		if (Step == 0)
		{
			if (ANagaraCheckpoint* BridgeCp = FindCheckpoint(TEXT("M1_BridgeApproach")))
			{
				Hero->GetCharacterMovement()->StopMovementImmediately();
				Hero->SetActorLocation(BridgeCp->GetActorLocation() + FVector(0.f, 0.f, 92.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Step = 1;
		}
		else if (Step == 1 && T > 0.25)
		{
			for (TActorIterator<ANagaraEncounter> It(World); It; ++It)
			{
				if (*It)
				{
					Hero->SetActorLocation(It->GetActorLocation() + FVector(0.f, 0.f, 40.f), false, nullptr, ETeleportType::TeleportPhysics);
					break;
				}
			}
			Step = 2;
		}
		else if (Step == 2 && T > 0.6)
		{
			FNagaraHit Lethal;
			Lethal.Damage = 9999.f;
			Hero->ReceiveCombatHit(Lethal);
			if (!Combat->IsAlive())
			{
				UNagaraDeathScreen::Open(PC);
			}
			Step = 3;
		}
		else if (Step == 3 && T > 0.9)
		{
			UNagaraDeathScreen* ActiveDeath = nullptr;
			for (TObjectIterator<UNagaraDeathScreen> It; It; ++It)
			{
				if (*It && (*It)->GetWorld() == World && (*It)->IsActivated())
				{
					ActiveDeath = *It;
					break;
				}
			}
			const bool bDeathUiStory = ActiveDeath && ActiveDeath->IsStoryVariant();
			const int32 CpDeaths = Story->GetCheckpointDeaths(TEXT("M1_BridgeApproach"));
			if (ActiveDeath)
			{
				ActiveDeath->ContinueFromCheckpoint();
			}
			const ANagaraCheckpoint* BridgeCp = FindCheckpoint(TEXT("M1_BridgeApproach"));
			const float DistToCp = BridgeCp ? FVector::Dist2D(Hero->GetActorLocation(), BridgeCp->GetActorLocation()) : 99999.f;
			const bool bOk = bDeathUiStory
				&& CpDeaths >= 1
				&& Combat->IsAlive()
				&& Combat->GetHP() >= Combat->GetMaxHP() * 0.99f
				&& Combat->GetActiveBoons().Num() >= 1
				&& Run->GetLoop() == 1
				&& Story->GetCheckpointId() == TEXT("M1_BridgeApproach")
				&& DistToCp < 260.f;
			Record(TEXT("StoryCheckpointRetry"), bOk, FString::Printf(TEXT("storyDeathUI=%d cpDeaths=%d hp=%.0f/%.0f boons=%d loop=%d dist=%.0f"),
				bDeathUiStory ? 1 : 0, CpDeaths, Combat->GetHP(), Combat->GetMaxHP(), Combat->GetActiveBoons().Num(), Run->GetLoop(), DistToCp));
			NextStage(EStage::BridgeRaidersClear);
		}
		break;

	case EStage::BridgeRaidersClear:
		if (Step == 0)
		{
			for (TActorIterator<ANagaraEncounter> It(World); It; ++It)
			{
				if (*It)
				{
					Hero->SetActorLocation(It->GetActorLocation() + FVector(0.f, 0.f, 40.f), false, nullptr, ETeleportType::TeleportPhysics);
					Step = 1;
					break;
				}
			}
		}
		else if (Step == 1 && T > 0.25)
		{
			for (TActorIterator<ANagaraEncounter> It(World); It; ++It)
			{
				if (*It)
				{
					for (ANagaraEnemy* E : It->Enemies)
					{
						if (E)
						{
							FNagaraHit KillHit;
							KillHit.Damage = 9999.f;
							E->ReceiveCombatHit(KillHit);
						}
					}
					break;
				}
			}
			Step = 2;
		}
		else if (Step == 2 && T > 0.8)
		{
			ANagaraGate* BridgeGate = nullptr;
			for (TActorIterator<ANagaraEncounter> It(World); It; ++It)
			{
				if (*It) { BridgeGate = ClosestGateTo(It->GetActorLocation()); break; }
			}
			const bool bOk = BridgeGate && BridgeGate->IsOpen();
			Record(TEXT("StoryBridgeEncounter"), bOk, FString::Printf(TEXT("bridgeGateOpen=%d"), bOk ? 1 : 0));
			NextStage(EStage::CourtyardPuzzle);
		}
		break;

	case EStage::CourtyardPuzzle:
		if (Step == 0)
		{
			ANagaraPressurePlate* Plate = nullptr;
			for (TActorIterator<ANagaraPressurePlate> It(World); It; ++It) { if (*It) { Plate = *It; break; } }
			ANagaraPushableBlock* Block = nullptr;
			for (TActorIterator<ANagaraPushableBlock> It(World); It; ++It) { if (*It) { Block = *It; break; } }
			if (Plate && Block)
			{
				Block->SetActorLocation(Plate->GetActorLocation() + FVector(0.f, 0.f, 76.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Step = 1;
		}
		else if (Step == 1 && T > 0.9)
		{
			ANagaraPressurePlate* Plate = nullptr;
			for (TActorIterator<ANagaraPressurePlate> It(World); It; ++It) { if (*It) { Plate = *It; break; } }
			ANagaraGate* CourtGate = Plate ? ClosestGateTo(Plate->GetActorLocation()) : nullptr;
			const bool bOk = CourtGate && CourtGate->IsOpen();
			Record(TEXT("StoryCourtyardGate"), bOk, FString::Printf(TEXT("courtGateOpen=%d"), bOk ? 1 : 0));
			NextStage(EStage::EmberCampAndPortal);
		}
		break;

	case EStage::EmberCampAndPortal:
		if (Step == 0)
		{
			FNagaraHit Chip;
			Chip.Damage = 25.f;
			Hero->ReceiveCombatHit(Chip);
			if (ANagaraInteractable* Hearth = FindInteractable(TEXT("M1_CampHearth")))
			{
				Hero->SetActorLocation(Hearth->GetActorLocation() + FVector(0.f, 0.f, 92.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Step = 1;
		}
		else if (Step == 1 && T > 0.25)
		{
			Hero->DoInteract();
			if (ANagaraInteractable* Maren = FindInteractable(TEXT("M1_MarenNPC")))
			{
				Hero->SetActorLocation(Maren->GetActorLocation() + FVector(0.f, 0.f, 92.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Step = 2;
		}
		else if (Step == 2 && T > 0.5)
		{
			Hero->DoInteract();
			Step = 3;
		}
		else if (Step == 3 && T > 0.75)
		{
			const ANagaraInteractable* Portal = FindInteractable(TEXT("M1_EastArchPortal"));
			const bool bPortalValid = Portal
				&& Portal->Kind == ENagaraInteractKind::TravelMap
				&& Portal->DestinationMap == TEXT("/Game/Maps/Lvl_ForgottenForest")
				&& FPackageName::DoesPackageExist(Portal->DestinationMap);
			const bool bOk = Combat->GetHP() >= Combat->GetMaxHP() * 0.99f
				&& Story->HasFlag(TEXT("MetMaren"))
				&& Story->IsSurvivorReunited(TEXT("Maren"))
				&& bPortalValid;
			Record(TEXT("StoryEmberCampAndPortal"), bOk, FString::Printf(TEXT("hp=%.0f/%.0f metMaren=%d portalValid=%d"),
				Combat->GetHP(), Combat->GetMaxHP(), Story->HasFlag(TEXT("MetMaren")) ? 1 : 0, bPortalValid ? 1 : 0));
			NextStage(EStage::Done);
		}
		break;

	case EStage::Done:
		break;
	}

	if (Stage == EStage::Done)
	{
		UE_LOG(LogNagaraStoryCheck, Display, TEXT("NAGARA_CHECK [SUMMARY] StoryCheck: %d passed, %d failed"), PassCount, FailCount);
		FPlatformMisc::RequestExit(false, TEXT("NagaraStoryCheck"));
	}
}
