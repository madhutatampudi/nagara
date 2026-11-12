// Copyright Epic Games, Inc. All Rights Reserved.
// NAGARA: extended with GTA-style camera tuning, sprint, zoom and per-device look sensitivity.

#include "NagaraCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "NagaraPlayerController.h"
#include "Nagara.h"

ANagaraCharacter::ANagaraCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement: snappy turning and stopping for touch play
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	Move->JumpZVelocity = 500.f;
	Move->AirControl = 0.35f;
	Move->MaxWalkSpeed = MovementTuning.JogSpeed;
	Move->MinAnalogWalkSpeed = MovementTuning.MinAnalogSpeed;
	Move->MaxAcceleration = 2400.f;
	Move->BrakingDecelerationWalking = 2400.f;
	Move->BrakingDecelerationFalling = 1500.0f;

	// GTA-style camera boom: behind and slightly above, smooth positional follow,
	// no rotation lag (keeps touch-look responsive), pulls in on wall collision.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = DefaultCameraDistance;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 60.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 12.f;
	CameraBoom->ProbeChannel = ECC_Camera;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->CameraLagMaxDistance = 120.f;
	CameraBoom->bEnableCameraRotationLag = false;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	DesiredCameraDistance = DefaultCameraDistance;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character)
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void ANagaraCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Blueprint values are applied after the constructor, so resync derived state here
	DesiredCameraDistance = FMath::Clamp(DefaultCameraDistance, MinCameraDistance, MaxCameraDistance);
	CameraBoom->TargetArmLength = DesiredCameraDistance;
	GetCharacterMovement()->MaxWalkSpeed = MovementTuning.JogSpeed;
	GetCharacterMovement()->MinAnalogWalkSpeed = MovementTuning.MinAnalogSpeed;
}

void ANagaraCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Touch controls get stick-hold sprint; keyboard would always be at full tilt, so it stays off there
	if (const ANagaraPlayerController* PC = Cast<ANagaraPlayerController>(GetController()))
	{
		bAutoSprintFromStick = PC->ShouldUseTouchControls();
	}
}

void ANagaraCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Last frame's consumed movement input works for every source (keys, gamepad, touch UI)
	const float Tilt = FMath::Min(GetLastMovementInputVector().Size2D(), 1.f);

	bIsSprinting = NagaraMovement::StepSprint(bIsSprinting, bSprintHeld, bAutoSprintFromStick, Tilt, DeltaSeconds,
		SprintHoldTimer, MovementTuning);
	GetCharacterMovement()->MaxWalkSpeed = NagaraMovement::GetMaxSpeed(bIsSprinting, MovementTuning);

	// Blend toward the zoom target. The spring arm still shortens itself on wall hits.
	if (!FMath::IsNearlyEqual(CameraBoom->TargetArmLength, DesiredCameraDistance, 0.5f))
	{
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, DesiredCameraDistance,
			DeltaSeconds, CameraZoomInterpSpeed);
	}
}

void ANagaraCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANagaraCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ANagaraCharacter::MouseLook);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANagaraCharacter::Look);

		// Sprinting (hold)
		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoSprintStart);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ANagaraCharacter::DoSprintEnd);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Canceled, this, &ANagaraCharacter::DoSprintEnd);
		}

		// Camera zoom
		if (ZoomAction)
		{
			EnhancedInputComponent->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &ANagaraCharacter::Zoom);
		}
	}
	else
	{
		UE_LOG(LogNagara, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ANagaraCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void ANagaraCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	ApplyLook(LookAxisVector.X, LookAxisVector.Y, GamepadLookSensitivity);
}

void ANagaraCharacter::MouseLook(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	ApplyLook(LookAxisVector.X, LookAxisVector.Y, MouseLookSensitivity);
}

void ANagaraCharacter::Zoom(const FInputActionValue& Value)
{
	DoZoom(Value.Get<float>());
}

void ANagaraCharacter::ApplyLook(float Yaw, float Pitch, float Sensitivity)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw * Sensitivity);
		AddControllerPitchInput(Pitch * Sensitivity * (bInvertLookY ? -1.f : 1.f));
	}
}

void ANagaraCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ANagaraCharacter::DoLook(float Yaw, float Pitch)
{
	// UI / touch entry point
	ApplyLook(Yaw, Pitch, TouchLookSensitivity);
}

void ANagaraCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void ANagaraCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void ANagaraCharacter::DoSprintStart()
{
	bSprintHeld = true;
}

void ANagaraCharacter::DoSprintEnd()
{
	bSprintHeld = false;
}

void ANagaraCharacter::DoZoom(float Amount)
{
	DesiredCameraDistance = NagaraMovement::StepCameraDistance(DesiredCameraDistance, Amount, CameraZoomStep,
		MinCameraDistance, MaxCameraDistance);
}
