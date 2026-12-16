// Copyright Epic Games, Inc. All Rights Reserved.


#include "NagaraPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "Misc/CoreDelegates.h"
#include "Nagara.h"
#include "NagaraCharacter.h"
#include "NagaraCLI.h"
#include "NagaraCombatComponent.h"
#include "NagaraDeathScreen.h"
#include "NagaraPauseScreen.h"
#include "NagaraGearScreen.h"
#include "NagaraRunSubsystem.h"
#include "NagaraMapGenerator.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "NagaraUIManager.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "Camera/PlayerCameraManager.h"

void ANagaraPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// keep the orbit camera from flipping under the floor or straight overhead
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = CameraPitchMin;
		PlayerCameraManager->ViewPitchMax = CameraPitchMax;
	}

	if (IsLocalPlayerController())
	{
		if (UNagaraPlaytestLog* Log = UNagaraPlaytestLog::Get(this))
		{
			const TOptional<FVector> Pos = GetPawn() ? TOptional<FVector>(GetPawn()->GetActorLocation()) : TOptional<FVector>();
			Log->Log(this, TEXT("level_start"), Pos);
		}
		StuckRule.WindowSeconds = StuckWindowSeconds;
		StuckRule.MinMoveCm = StuckMinMoveCm;
		GetWorldTimerManager().SetTimer(StuckTimer, this, &ANagaraPlayerController::SampleStuck, 1.f, true);
		AppDeactivateHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &ANagaraPlayerController::HandleAppWillDeactivate);
	}

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogNagara, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ANagaraPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsLocalPlayerController())
	{
		if (UNagaraPlaytestLog* Log = UNagaraPlaytestLog::Get(this))
		{
			// Quit = the game closes (menu quit, window close); anything else is a level change or reload
			const TOptional<FVector> Pos = GetPawn() ? TOptional<FVector>(GetPawn()->GetActorLocation()) : TOptional<FVector>();
			Log->Log(this, EndPlayReason == EEndPlayReason::Quit ? TEXT("quit") : TEXT("level_end"), Pos);
		}
	}
	if (AppDeactivateHandle.IsValid())
	{
		FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(AppDeactivateHandle);
		AppDeactivateHandle.Reset();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StuckTimer);
		World->GetTimerManager().ClearTimer(DeathScreenTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void ANagaraPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (!IsLocalPlayerController())
	{
		return;
	}
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(InPawn))
	{
		if (UNagaraCombatComponent* Combat = Hero->GetCombat(); Combat && BoundCombat.Get() != Combat)
		{
			BoundCombat = Combat;
			Combat->OnDied.AddUObject(this, &ANagaraPlayerController::HandlePlayerDied);
		}
	}
}

void ANagaraPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
		if (InputComponent)
		{
			InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANagaraPlayerController::HandleEscape);
			InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ANagaraPlayerController::HandleEscape);
			InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ANagaraPlayerController::HandleInteractKey);
			InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ANagaraPlayerController::OpenGear);
			// quick-slot items (owner, 2026-11-28): Q picks, G uses; on a gamepad LB picks and RT uses (the D-pad is the
			// four Astras in IMC_Default; LB and RT were free there)
			InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ANagaraPlayerController::CycleItemNext);
			InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ANagaraPlayerController::UseSelectedItem);
			InputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &ANagaraPlayerController::CycleItemNext);
			InputComponent->BindKey(EKeys::Gamepad_RightTrigger, IE_Pressed, this, &ANagaraPlayerController::UseSelectedItem);
			// the full map (owner, 2026-11-28): Tab, or the gamepad's view button; the wheel zooms while it is open
			InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ANagaraPlayerController::ToggleFullMap);
			InputComponent->BindKey(EKeys::Gamepad_Special_Left, IE_Pressed, this, &ANagaraPlayerController::ToggleFullMap);
			// not consumed: with the map shut the wheel still zooms the camera (the character ignores it while the map is open)
			InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ANagaraPlayerController::MapZoomIn).bConsumeInput = false;
			InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ANagaraPlayerController::MapZoomOut).bConsumeInput = false;
		}
	}
}

void ANagaraPlayerController::TogglePause()
{
	if (NagaraCLI::IsAutomatedCheck())
	{
		return;
	}
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn());
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (Combat && !Combat->IsAlive())
	{
		return;
	}
	if (UNagaraUIManager* UI = UNagaraUIManager::Get(this); UI && !UI->HasActiveUI())
	{
		UNagaraPauseScreen::Open(this);
	}
}

void ANagaraPlayerController::OpenGear()
{
	if (NagaraCLI::IsAutomatedCheck() || bFullMapOpen)
	{
		return;
	}
	UNagaraGearScreen::Open(this);
}

void ANagaraPlayerController::HandleInteractKey()
{
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn()))
	{
		Hero->DoInteract();
	}
}

void ANagaraPlayerController::HandleEscape()
{
	// Esc closes the full map first; otherwise it pauses as before
	if (bFullMapOpen)
	{
		ToggleFullMap();
		return;
	}
	TogglePause();
}

void ANagaraPlayerController::CycleItemNext()
{
	if (UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr)
	{
		Run->CycleItemSlot(1);
	}
}

void ANagaraPlayerController::CycleItemPrev()
{
	if (UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr)
	{
		Run->CycleItemSlot(-1);
	}
}

void ANagaraPlayerController::UseSelectedItem()
{
	UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn());
	UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (!Run || !Combat || IsPaused() || bFullMapOpen) // the right trigger zooms the full map while it is open
	{
		return;
	}
	const ENagaraItem Item = ENagaraItem(Run->GetSelectedItemSlot());
	if (Combat->UseItem(Item, Run->GetItemCount(Item)) == NagaraItems::EBlock::None)
	{
		Run->ConsumeItem(Item);
	}
}

void ANagaraPlayerController::ToggleFullMap()
{
	const UNagaraUIManager* UI = UNagaraUIManager::Get(this);
	if (!bFullMapOpen && ((UI && UI->HasActiveUI()) || IsPaused()))
	{
		return; // not over a menu
	}
	if (!bFullMapOpen)
	{
		// only where there is an open-world map to show (not the old chunk map or a test arena)
		bool bHasMap = false;
		for (TActorIterator<ANagaraMapGenerator> It(GetWorld()); It && !bHasMap; ++It)
		{
			bHasMap = It->IsWorldV2() && It->GetTerrain() != nullptr;
		}
		if (!bHasMap)
		{
			return;
		}
	}
	bFullMapOpen = !bFullMapOpen;
	MapZoomSteps = 0.f;
	// the cursor shows while the map is open; the camera ignores the mouse (ANagaraCharacter checks IsFullMapOpen)
	SetShowMouseCursor(bFullMapOpen);
	if (bFullMapOpen)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void ANagaraPlayerController::MapZoomIn()
{
	if (bFullMapOpen)
	{
		MapZoomSteps += 1.f;
	}
}

void ANagaraPlayerController::MapZoomOut()
{
	if (bFullMapOpen)
	{
		MapZoomSteps -= 1.f;
	}
}

void ANagaraPlayerController::HandlePlayerDied()
{
	if (UNagaraPlaytestLog* Log = UNagaraPlaytestLog::Get(this))
	{
		const TOptional<FVector> Pos = GetPawn() ? TOptional<FVector>(GetPawn()->GetActorLocation()) : TOptional<FVector>();
		Log->Log(this, TEXT("death"), Pos);
	}
	if (NagaraCLI::IsAutomatedCheck() || !GetWorld())
	{
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(DeathScreenTimer, this, &ANagaraPlayerController::OpenDeathScreenAfterDelay, 1.5f, false);
}

void ANagaraPlayerController::SampleStuck()
{
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn());
	if (!Hero || !Hero->GetCharacterMovement() || IsPaused() || (Hero->GetCombat() && !Hero->GetCombat()->IsAlive()))
	{
		return;
	}
	const bool bInputHeld = Hero->GetCharacterMovement()->GetLastInputVector().SizeSquared() > 0.01f;
	const FVector Pos = Hero->GetActorLocation();
	if (StuckRule.Update(1.f, Pos, bInputHeld))
	{
		if (UNagaraPlaytestLog* Log = UNagaraPlaytestLog::Get(this))
		{
			Log->Log(this, TEXT("stuck"), Pos, FString::Printf(TEXT("held %.0fs within %.0fcm"), StuckRule.HeldSeconds, StuckRule.MinMoveCm));
		}
	}
}

void ANagaraPlayerController::OpenDeathScreenAfterDelay()
{
	if (NagaraCLI::IsAutomatedCheck())
	{
		return;
	}
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn());
	if (!Hero || !Hero->GetCombat() || Hero->GetCombat()->IsAlive())
	{
		return;
	}
	UNagaraDeathScreen::Open(this);
}

void ANagaraPlayerController::HandleAppWillDeactivate()
{
	if (NagaraCLI::IsAutomatedCheck() || !GetWorld() || GetWorld()->IsPaused())
	{
		return;
	}
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn());
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (!Combat || !Combat->IsAlive())
	{
		return;
	}
	if (UNagaraUIManager* UI = UNagaraUIManager::Get(this); UI && !UI->HasActiveUI())
	{
		UNagaraPauseScreen::Open(this);
	}
}

bool ANagaraPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
