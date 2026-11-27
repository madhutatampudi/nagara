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
#include "NagaraUIManager.h"
#include "TimerManager.h"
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
	if (AppDeactivateHandle.IsValid())
	{
		FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(AppDeactivateHandle);
		AppDeactivateHandle.Reset();
	}
	if (UWorld* World = GetWorld())
	{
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
			InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANagaraPlayerController::TogglePause);
			InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ANagaraPlayerController::TogglePause);
			InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ANagaraPlayerController::HandleInteractKey);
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

void ANagaraPlayerController::HandleInteractKey()
{
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetPawn()))
	{
		Hero->DoInteract();
	}
}

void ANagaraPlayerController::HandlePlayerDied()
{
	if (NagaraCLI::IsAutomatedCheck() || !GetWorld())
	{
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(DeathScreenTimer, this, &ANagaraPlayerController::OpenDeathScreenAfterDelay, 1.5f, false);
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
