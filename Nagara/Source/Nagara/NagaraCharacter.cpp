// Copyright Epic Games, Inc. All Rights Reserved.
// NAGARA: extended with GTA-style camera tuning, sprint, zoom and per-device look sensitivity.

#include "NagaraCharacter.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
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
#include "NagaraCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UnrealType.h"
#include "Nagara.h"
#include "NagaraAstraTypes.h"
#include "Misc/App.h"
#include "Components/MeshComponent.h"
#include "EngineUtils.h"
#include "NagaraEnemy.h"
#include "NagaraHeroAnimInstance.h"
#include "NagaraAudioSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Engine/SkeletalMesh.h"
#include "NagaraInteractable.h"
#include "NagaraNpcAnimInstance.h"
#include "Camera/CameraActor.h"
#include "NagaraGameUserSettings.h"

ANagaraCharacter::ANagaraCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule (ignore Camera so SpringArm never pulls inside the hero)
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	if (GetMesh())
	{
		GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement: snappy turning and stopping for touch play
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	// Humanized momentum (2026-11-17): a body builds up speed over ~0.25 s and carries a little momentum into a stop,
	// and turns in an arc instead of snapping round. Was: rotation 720, accel 2400, braking 2400 x friction factor 2.
	Move->RotationRate = FRotator(0.0f, 440.0f, 0.0f);  // 540 before the 2026-12-10 walk pass: a 90 deg turn took 0.17 s
	// Hero walk pass (2026-12-10): 1800/1600 reached full speed in ~0.15 s and stopped as fast, which read as a snap. Softer
	// numbers give a visible 0.3-0.4 s build-up and a short run-out; still well inside a combat game's responsiveness.
	// Lead review: 1100 measured 0.42 s to 90% of jog, floaty for a sword game; 1400 is about 0.33 s.
	Move->MaxAcceleration = 1400.f;
	Move->BrakingDecelerationWalking = 1100.f;
	Move->GroundFriction = 8.f;
	Move->BrakingFrictionFactor = 0.5f;
	// Gravity: 15% heavier, jump velocity raised so the apex stays ~127 cm (500^2/(2*980) = 536^2/(2*980*1.15)),
	// which keeps every authored jump reachable while the arc reads weightier and lands sooner. Was: gravity 1, jump 500.
	Move->GravityScale = 1.15f;
	Move->JumpZVelocity = 536.f;
	Move->AirControl = 0.35f;
	Move->MaxWalkSpeed = MovementTuning.JogSpeed;
	Move->MinAnalogWalkSpeed = MovementTuning.MinAnalogSpeed;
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

	// Combat
	Combat = CreateDefaultSubobject<UNagaraCombatComponent>(TEXT("Combat"));

	Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
	// the Eternal Warrior's skeleton has a socket bone at the centre of his right fist, pointing forward along the blade
	// (the Mannequin's plain hand bone left the blade across his body); falls back to nothing if the bone is missing
	// hand_r is a bone on both the Mannequin and the Eternal Warrior; weapon_r is only on the Eternal Warrior
	Sword->SetupAttachment(GetMesh(), TEXT("hand_r"));
	Sword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sword->SetGenerateOverlapEvents(false);
	// the combat component traces this mesh's blade to land sword hits (UNagaraCombatComponent::TickBladeTrace)
	Sword->ComponentTags.Add(TEXT("NagaraBlade"));

	GuardShield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GuardShield"));
	GuardShield->SetupAttachment(RootComponent);
	GuardShield->SetRelativeLocation(FVector(55.f, 0.f, 10.f));
	GuardShield->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	GuardShield->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.02f));
	GuardShield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GuardShield->SetCastShadow(false);
	GuardShield->ComponentTags.Add(TEXT("NagaraGuard"));

	// template enemies only damage actors tagged Player
	Tags.Add(FName("Player"));

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character)
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

// which hero body the player wears (2026-11-30): both share the Eternal Warrior's skeleton, anim blueprint and animations
static TAutoConsoleVariable<int32> CVarNagaraHero(
	TEXT("nagara.Hero"), 1,
	TEXT("Player body: 1 = Emerald Thorn Sovereign (Meshy, PLACEHOLDER name; owner's main character from 2026-11-30), 0 = the Eternal Warrior. ")
	TEXT("Launch switch -NagaraHero=ew|ets overrides it. Read when the hero spawns."));

void ANagaraCharacter::BeginPlay()
{
	Super::BeginPlay();
	// ground marks (blood, the Astras' cracks and seals) must not paint the fighters standing on them
	ForEachComponent<UMeshComponent>(false, [](UMeshComponent* M) { M->SetReceivesDecals(false); });
	// hero body: swap the Eternal Warrior's mesh for the second hero's on the same skeleton (before the sword attaches)
	if (USkeletalMeshComponent* Body = GetMesh())
	{
		int32 Hero = CVarNagaraHero.GetValueOnGameThread();
		FString Arg;
		if (FParse::Value(FCommandLine::Get(), TEXT("NagaraHero="), Arg)) { Hero = Arg.Equals(TEXT("ew"), ESearchCase::IgnoreCase) ? 0 : 1; }
		const USkeletalMesh* Current = Body->GetSkeletalMeshAsset();
		if (Hero == 1 && Current && Current->GetName() == TEXT("EW_Hero_Body"))
		{
			static const FSoftObjectPath SecondHero(TEXT("/Game/Characters/EmeraldThornSovereign/ETS_Hero_Body.ETS_Hero_Body"));
			if (USkeletalMesh* HeroMesh = Cast<USkeletalMesh>(SecondHero.TryLoad()))
			{
				Body->SetSkeletalMeshAsset(HeroMesh);
				UE_LOG(LogTemp, Display, TEXT("NAGARA_HERO body %s"), *HeroMesh->GetName());
				// his body for the arm-clearance guard, measured on the mesh at 1.76 m (2026-11-30): torso half-width 25-29 cm
				// at the hips and tabard, 15-17 cm at the chest, 15 cm deep; plus ~4 cm for the hand
				if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(Body->GetAnimInstance()))
				{
					HAI->Humanize.ArmClearanceHipRadius = 32.f;
					HAI->Humanize.ArmClearanceRadius = 21.f;
					HAI->Humanize.ArmClearanceDepth = 19.f;
					HAI->Humanize.ArmClearanceBelowPelvis = 45.f;
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("NAGARA_HERO second hero mesh missing, keeping the Eternal Warrior"));
			}
		}
	}
	// at rest the sword is on the back; it moves to the hand while the hero is attacking or guarding
	AttachSwordToBack();

	// Blueprint values are applied after the constructor, so resync derived state here
	DesiredCameraDistance = FMath::Clamp(DefaultCameraDistance, MinCameraDistance, MaxCameraDistance);
	CameraBoom->TargetArmLength = DesiredCameraDistance;
	GetCharacterMovement()->MaxWalkSpeed = MovementTuning.JogSpeed;
	GetCharacterMovement()->MinAnalogWalkSpeed = MovementTuning.MinAnalogSpeed;

	// sword grip: centre the grip in the fist (see SwordGripSlide)
	if (Sword && Sword->GetStaticMesh())
	{
		Sword->AddLocalOffset(FVector(SwordGripSlide, 0.f, 0.f));
		if (!FMath::IsNearlyZero(SwordGripRoll)) { Sword->AddLocalRotation(FRotator(0.f, 0.f, SwordGripRoll)); }
	}

	BaseFOV = FollowCamera->FieldOfView;
	BaseCameraLocation = FollowCamera->GetRelativeLocation();
	BaseCameraRotation = FollowCamera->GetRelativeRotation();
	ShakeSeed = FMath::FRandRange(0.f, 100.f);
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

void ANagaraCharacter::AttachSwordToBack()
{
	if (!Sword || !GetMesh())
	{
		return;
	}
	Sword->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("spine_03"));
	// Diagonal sheath over right shoulder across cape folds so blade tip clears heels
	const FVector Fwd = GetActorForwardVector(), Right = GetActorRightVector(), Up = FVector::UpVector;
	const FVector SpineLoc = GetMesh()->GetSocketLocation(TEXT("spine_03"));
	const FVector Grip = SpineLoc + Fwd * (SwordBackLocation.X - 2.f) + Right * (SwordBackLocation.Y + 9.f) + Up * (SwordBackLocation.Z + 5.f);
	const float T = FMath::DegreesToRadians(SwordBackTiltDeg);
	const FVector Blade = (-Up * FMath::Cos(T) - Fwd * FMath::Sin(T) - Right * 0.55f).GetSafeNormal();
	const FQuat WorldRot = FRotationMatrix::MakeFromZX(Blade, Right).ToQuat();
	const FTransform Parent = GetMesh()->GetSocketTransform(TEXT("spine_03"));
	Sword->SetRelativeLocation(Parent.InverseTransformPosition(Grip));
	Sword->SetRelativeRotation(Parent.InverseTransformRotation(WorldRot).Rotator());
	bSwordInHand = false;
}

void ANagaraCharacter::AttachSwordToHand()
{
	if (!Sword || !GetMesh())
	{
		return;
	}
	// Eternal Warrior rig carries a dedicated calibrated weapon_r palm bone/socket
	if (GetMesh()->DoesSocketExist(TEXT("weapon_r")))
	{
		Sword->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("weapon_r"));
		Sword->SetRelativeLocation(FVector(-2.8f, 6.0f + SwordGripSlide, -1.4f) + SwordHandLocation);
		const FQuat LocalRot = FRotationMatrix::MakeFromZX(FVector(0.f, -1.f, 0.f), FVector(0.f, 0.f, 1.f)).ToQuat()
			* FRotator(0.f, 0.f, SwordGripRoll).Quaternion();
		Sword->SetRelativeRotation(LocalRot.Rotator());
		bSwordInHand = true;
		return;
	}
	Sword->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	// blade points up out of the fist (placeholder grip; tune SwordHandLocation)
	const FVector Fwd = GetActorForwardVector(), Right = GetActorRightVector(), Up = FVector::UpVector;
	const FVector HandLoc = GetMesh()->GetSocketLocation(TEXT("hand_r"));
	const FVector Grip = HandLoc + Fwd * SwordHandLocation.X + Right * SwordHandLocation.Y + Up * SwordHandLocation.Z;
	const FQuat WorldRot = FRotationMatrix::MakeFromZX(Up, Right).ToQuat();
	const FTransform Parent = GetMesh()->GetSocketTransform(TEXT("hand_r"));
	Sword->SetRelativeLocation(Parent.InverseTransformPosition(Grip));
	Sword->SetRelativeRotation(Parent.InverseTransformRotation(WorldRot).Rotator());
	bSwordInHand = true;
}

void ANagaraCharacter::UpdateSwordAttach(float DeltaSeconds)
{
	if (!Combat)
	{
		return;
	}
	const bool bBusy = Combat->GetState() != ENagaraCombatState::Idle;
	SwordIdleTime = bBusy ? 0.f : SwordIdleTime + DeltaSeconds;
	const bool bWantHand = bBusy || SwordIdleTime < SwordSheatheDelay;
	if (bWantHand && !bSwordInHand)
	{
		UE_LOG(LogTemp, Display, TEXT("NAGARA_SWORD switch to hand, combat state %d, time %.2f"), int32(Combat->GetState()), GetWorld()->GetTimeSeconds());
		AttachSwordToHand();
	}
	else if (!bWantHand && bSwordInHand)
	{
		UE_LOG(LogTemp, Display, TEXT("NAGARA_SWORD switch to back, combat state %d, time %.2f"), int32(Combat->GetState()), GetWorld()->GetTimeSeconds());
		AttachSwordToBack();
	}
}

void ANagaraCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateSwordAttach(DeltaSeconds);

	// a foot that has just planted (the foot lock found it down) while the hero moves is a footstep
	if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		for (int32 k = 0; k < 2; ++k)
		{
			const int32 Locks = HAI->GetFootLockState(k).Locks;
			const float Speed = GetVelocity().Size2D();
			if (Locks != SeenLocks[k] && Speed > 60.f)
			{
				++FootSteps;
				static const bool bLogSteps = FParse::Param(FCommandLine::Get(), TEXT("NagaraGaitClip"));
				if (bLogSteps) { UE_LOG(LogTemp, Display, TEXT("NAGARA_FOOTFALL %d foot=%s speed=%.0f t=%.2f"), FootSteps, k ? TEXT("R") : TEXT("L"), Speed, GetWorld()->GetTimeSeconds()); }
				if (UNagaraAudioSubsystem* A = UNagaraAudioSubsystem::Get(this))
				{
					A->PlayEvent(ENagaraSound::Footstep, GetActorLocation(), FMath::GetMappedRangeValueClamped(FVector2D(150.f, 700.f), FVector2D(0.45f, 1.f), Speed));
				}
			}
			SeenLocks[k] = Locks;
		}
	}

	// Last frame's consumed movement input works for every source (keys, gamepad, touch UI)
	const float Tilt = FMath::Min(GetLastMovementInputVector().Size2D(), 1.f);

	const bool bWasSprinting = bIsSprinting;
	bIsSprinting = NagaraMovement::StepSprint(bIsSprinting, bSprintHeld, bAutoSprintFromStick, Tilt, DeltaSeconds,
		SprintHoldTimer, MovementTuning);
	// Breath: a sprint costs it while the hero really runs faster than a jog, and stops when it is out
	if (bIsSprinting)
	{
		// starting again takes a dodge's worth, or a held sprint button would stutter on every sliver that refills
		if (!Combat->CanSprintOnBreath() || (!bWasSprinting && !Combat->HasBreathForDodge()))
		{
			bIsSprinting = false;
		}
		else if (GetVelocity().Size2D() > MovementTuning.JogSpeed + 10.f)
		{
			Combat->DrainSprintBreath(DeltaSeconds);
		}
	}
	GetCharacterMovement()->MaxWalkSpeed = NagaraMovement::GetMaxSpeed(bIsSprinting, MovementTuning) * Combat->GetMoveSpeedScale();

	// Cache command-line flags statically on first tick to avoid expensive string scanning every frame
	static const bool bCmdHeroQA = FParse::Param(FCommandLine::Get(), TEXT("NagaraHeroQA"));
	static const bool bCmdHeroQAShots = FParse::Param(FCommandLine::Get(), TEXT("NagaraHeroQAShots"));
	static const bool bCmdSwordClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraSwordClip"));
	static const bool bCmdIdleShot = FParse::Param(FCommandLine::Get(), TEXT("NagaraIdleShot"));
	static const bool bCmdGaitClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraGaitClip"));
	static const bool bCmdIdleClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraIdleClip"));
	static const bool bCmdCombatClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraCombatClip"));
	static const bool bCmdArmedClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraArmedClip"));
	static const bool bCmdCastClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraCastClip"));
	static const bool bCmdHeroDebug = FParse::Param(FCommandLine::Get(), TEXT("NagaraHeroDebug"));
	static const bool bCmdHasCamParam = FCString::Strstr(FCommandLine::Get(), TEXT("-NagaraCam=")) != nullptr;
	static FString CachedCamMode;
	static const bool bHasCamMode = FParse::Value(FCommandLine::Get(), TEXT("NagaraCam="), CachedCamMode);

	// Silence placed arena enemies during automated solo QA / screenshot runs (never during -NagaraCombatCheck or real play)
	static const bool bCmdCombatCheck = FParse::Param(FCommandLine::Get(), TEXT("NagaraCombatCheck"));
	static TWeakObjectPtr<UWorld> QuietedQAWorld;
	if (!bCmdCombatCheck && QuietedQAWorld.Get() != GetWorld()
		&& (bCmdHeroQA || bCmdIdleShot || bCmdIdleClip || bCmdSwordClip || bCmdGaitClip || bCmdCombatClip || bCmdArmedClip || bCmdCastClip))
	{
		QuietedQAWorld = GetWorld();
		for (TActorIterator<ANagaraEnemy> It(GetWorld()); It; ++It)
		{
			It->SetPassive(true);
		}
	}

	// QA script (launch with -NagaraHeroQA): run forward, then light attacks, then a heavy attack, logging the animation every
	// quarter second, then quit. Used by Tools/hero_qa.ps1 to assert on numbers (limb swing, which montage plays).
	static float HeroQATime = 0.f;
	static float HeroQALog = 0.f;
	static int32 HeroQAStep = 0;
	if (bCmdHeroQA && GetMesh())
	{
		HeroQATime += DeltaSeconds;
		HeroQALog += DeltaSeconds;
		if (HeroQATime > 1.5f && HeroQATime < 6.f)
		{
			AddMovementInput(GetActorForwardVector(), 1.f);
		}
		const float AttackTimes[] = { 6.5f, 7.4f, 8.3f };
		if (HeroQAStep < 3 && HeroQATime > AttackTimes[HeroQAStep]) { ++HeroQAStep; DoLightAttack(); }
		if (HeroQAStep == 3 && HeroQATime > 9.6f) { ++HeroQAStep; DoHeavyAttackStart(); }
		if (HeroQAStep == 4 && HeroQATime > 9.9f) { ++HeroQAStep; DoHeavyAttackEnd(); }
		if (HeroQALog >= 0.25f)
		{
			HeroQALog = 0.f;
			USkeletalMeshComponent* M = GetMesh();
			UAnimInstance* AI = M->GetAnimInstance();
			const UAnimMontage* Mon = AI ? AI->GetCurrentActiveMontage() : nullptr;
			const FVector P = M->GetSocketLocation(TEXT("pelvis"));
			UE_LOG(LogTemp, Display, TEXT("NAGARA_HEROQA t=%.2f speed=%.0f montage=%s section=%s footL=%.1f footR=%.1f handL=%.1f handR=%.1f pelvisDrift=%.1f"),
				HeroQATime, GetVelocity().Size2D(), Mon ? *Mon->GetName() : TEXT("none"), (AI && Mon) ? *AI->Montage_GetCurrentSection().ToString() : TEXT("-"),
				GetActorTransform().InverseTransformVectorNoScale(M->GetSocketLocation(TEXT("foot_l")) - P).X, GetActorTransform().InverseTransformVectorNoScale(M->GetSocketLocation(TEXT("foot_r")) - P).X,
				GetActorTransform().InverseTransformVectorNoScale(M->GetSocketLocation(TEXT("hand_l")) - P).X, GetActorTransform().InverseTransformVectorNoScale(M->GetSocketLocation(TEXT("hand_r")) - P).X,
				FVector::Dist2D(P, GetActorLocation()));
		}
		// -NagaraHeroQAShots: screenshots of the moments that matter (running, mid light swings, heavy) to Saved/Screenshots/Hero
		if (bCmdHeroQAShots)
		{
			static const float ShotTimes[] = { 3.0f, 4.5f, 6.9f, 7.8f, 8.7f, 10.2f };
			static int32 ShotIdx = 0;
			if (ShotIdx < UE_ARRAY_COUNT(ShotTimes) && HeroQATime > ShotTimes[ShotIdx])
			{
				const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Hero"));
				IFileManager::Get().MakeDirectory(*Dir, true);
				FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("qa_%d.png"), ShotIdx), false, false);
				++ShotIdx;
			}
		}
		if (HeroQATime > 12.f) { FPlatformMisc::RequestExit(false, TEXT("NagaraHeroQA")); }
	}

	// clip camera for any clip mode (Grok Bot): -NagaraCam=front|side|q3|back [-NagaraCamDist=cm]. The boom swings to a fixed
	// angle around the hero's facing and tracks it; the control yaw follows his facing so blocks/attacks don't turn him.
	{
		static float ClipCamT = 0.f;
		static bool bClipCamSet = false;
		FString CamMode = CachedCamMode;
		if (bHasCamMode || bCmdSwordClip)
		{
			if (CamMode.IsEmpty()) { CamMode = TEXT("front"); }
			ClipCamT += DeltaSeconds;
			if (ClipCamT > 0.5f && !CamMode.Equals(TEXT("back")))
			{
				const float Off = CamMode.Equals(TEXT("side")) ? 90.f : CamMode.Equals(TEXT("q3")) ? 140.f : 155.f;
				const float Yaw = GetActorRotation().Yaw;
				const FRotator Want(CamMode.Equals(TEXT("side")) ? -3.f : -8.f, Yaw + Off, 0.f);
				if (!bClipCamSet)
				{
					bClipCamSet = true;
					CameraBoom->bUsePawnControlRotation = false;
					CameraBoom->SetUsingAbsoluteRotation(true);
					CameraBoom->SetWorldRotation(Want);
					float Dist = 0.f;
					if (FParse::Value(FCommandLine::Get(), TEXT("NagaraCamDist="), Dist) && Dist > 50.f) { DesiredCameraDistance = Dist; }
					else if (bCmdSwordClip) { DesiredCameraDistance = 270.f; }
				}
				else
				{
					CameraBoom->SetWorldRotation(FMath::RInterpTo(CameraBoom->GetComponentRotation(), Want, DeltaSeconds, 4.f));
				}
				if (Controller) { Controller->SetControlRotation(FRotator(0.f, Yaw, 0.f)); }
			}
		}
		// review A/B overrides (clip runs only; the defaults in the anim instance are unchanged)
		static bool bOverridesApplied = false;
		if (!bOverridesApplied && GetMesh())
		{
			if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance()))
			{
				bOverridesApplied = true;
				float V = 0.f;
				if (FParse::Value(FCommandLine::Get(), TEXT("NagaraHandOnSword="), V)) { HAI->Humanize.HandOnSword = V; }
				if (FParse::Value(FCommandLine::Get(), TEXT("NagaraBreathScale="), V)) { HAI->Humanize.BreathChest *= V; HAI->Humanize.BreathShoulder *= V; }
				UE_LOG(LogTemp, Display, TEXT("NAGARA_CLIP overrides HandOnSword=%.2f BreathChest=%.2f cam=%s"), HAI->Humanize.HandOnSword, HAI->Humanize.BreathChest, *CamMode);
			}
		}
	}

	// -NagaraIdleShot (with -NagaraCam=front|side): stand still, log the hands' distance from the torso line and the
	// clearance guard's swing, screenshot Saved/Screenshots/Hero/idle_<cam>.png at 4 s and quit at 5 s (arm-clearance check)
	if (bCmdIdleShot && GetMesh())
	{
		static float IdleShotT = 0.f;
		static bool bIdleShotTaken = false;
		IdleShotT += DeltaSeconds;
		const FString& Cam = CachedCamMode.IsEmpty() ? TEXT("front") : CachedCamMode;
		if (IdleShotT > 3.5f && !bIdleShotTaken)
		{
			bIdleShotTaken = true;
			if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance()))
			{
				const FVector4 C = HAI->GetArmClearanceDebug();
				const FVector2D Inside = HAI->GetArmInsideDebug();
				UE_LOG(LogTemp, Display, TEXT("NAGARA_IDLE cam=%s handDistL=%.1f handDistR=%.1f guardDegL=%.1f guardDegR=%.1f radius=%.1f insideL=%.1f insideR=%.1f"),
					*Cam, C.X, C.Y, C.Z, C.W, HAI->Humanize.ArmClearanceRadius, Inside.X, Inside.Y);
			}
			const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Hero"));
			IFileManager::Get().MakeDirectory(*Dir, true);
			FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("idle_%s.png"), *Cam), false, false);
		}
		if (IdleShotT > 5.f) { FPlatformMisc::RequestExit(false, TEXT("NagaraIdleShot")); }
	}

	// where the animation put a foot this frame (world). 2026-11-30: GetSocketLocation here pairs this frame's movement with
	// last frame's pose (the actor ticks after movement, before the anim update), which reads as a fake slide while the
	// hero speeds up (one frame of motion: 6.7 cm at 202 cm/s). The hero anim layer records the evaluated position instead.
	auto EvalFoot = [this](int32 k) -> FVector
	{
		if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance()))
		{
			const FVector W = HAI->GetFootLockState(k).DebugEvalWorld;
			if (!W.IsZero()) { return W; }
		}
		return GetMesh()->GetSocketLocation(k ? TEXT("foot_r") : TEXT("foot_l"));
	};

	// planted-foot slide (any clip mode): a foot counts as planted while it is within 2.5 cm of its recent lowest height and
	// moving < 60 cm/s; the horizontal drift from plant start to plant end is logged (checklist: <= 2 cm)
	if (GetMesh() && (bCmdGaitClip || bCmdSwordClip))
	{
		struct FPlant { FVector Prev = FVector::ZeroVector; FVector Start = FVector::ZeroVector; float MinZ = BIG_NUMBER; float Dur = 0.f; bool bOn = false; bool bInit = false; };
		static FPlant Plants[2];
		static float MaxDrift = 0.f;
		static int32 PlantCount = 0;
		for (int32 k = 0; k < 2; ++k)
		{
			FPlant& P = Plants[k];
			const FVector X = EvalFoot(k);
			if (!P.bInit) { P.Prev = X; P.bInit = true; }
			P.MinZ = FMath::Min(P.MinZ + 8.f * DeltaSeconds, X.Z);   // slowly forgets, follows terrain
			const float HSpeed = DeltaSeconds > 0.f ? FVector::Dist2D(X, P.Prev) / DeltaSeconds : 0.f;
			const bool bPlanted = (X.Z - P.MinZ) < 2.5f && HSpeed < 60.f && GetCharacterMovement()->IsMovingOnGround();
			if (bPlanted && !P.bOn) { P.bOn = true; P.Start = X; P.Dur = 0.f; }
			else if (bPlanted) { P.Dur += DeltaSeconds; }
			else if (P.bOn)
			{
				P.bOn = false;
				if (P.Dur > 0.1f)
				{
					const float Drift = FVector::Dist2D(P.Prev, P.Start);
					MaxDrift = FMath::Max(MaxDrift, Drift);
					++PlantCount;
					UE_LOG(LogTemp, Display, TEXT("NAGARA_FOOT foot=%s dur=%.2f drift=%.2f speed=%.0f max=%.2f plants=%d"), k ? TEXT("R") : TEXT("L"),
						P.Dur, Drift, GetVelocity().Size2D(), MaxDrift, PlantCount);
				}
			}
			P.Prev = X;
		}
	}

	// gait clip (launch with -NagaraGaitClip): stand, walk, run on a gentle curve, sprint, stop, jump, three light attacks and a
	// heavy attack, logging speed, montage and the humanize layer every quarter second, then quit. For recordings and QA.
	static float GaitT = 0.f;
	static float GaitLog = 0.f;
	static int32 GaitStep = 0;
	if (bCmdGaitClip && GetMesh())
	{
		GaitT += DeltaSeconds;
		GaitLog += DeltaSeconds;
		if (FParse::Param(FCommandLine::Get(), TEXT("NagaraOldMove")))  // before-numbers: the pre-2026-12-10 accel/braking
		{ GetCharacterMovement()->MaxAcceleration = 1800.f; GetCharacterMovement()->BrakingDecelerationWalking = 1600.f; }
		const FVector Fwd = GetActorForwardVector();
		if (GaitT > 2.f && GaitT < 7.f) { AddMovementInput(Fwd, 0.45f); }
		else if (GaitT >= 7.f && GaitT < 9.f) { AddMovementInput((Fwd + GetActorRightVector() * 0.12f).GetSafeNormal(), 1.f); }
		// turns and a stop at jog speed (2026-12-10): 90 deg right, another 90 deg (180 from the start), stop, then on
		else if (GaitT >= 9.f && GaitT < 10.2f) { static FVector F0 = Fwd; AddMovementInput(FVector::CrossProduct(FVector::UpVector, F0), 1.f); }
		else if (GaitT >= 10.2f && GaitT < 11.f) { static FVector F1 = Fwd; AddMovementInput(-FVector::CrossProduct(FVector::UpVector, F1) , 1.f); }
		else if (GaitT >= 11.f && GaitT < 11.8f) { }
		else if (GaitT >= 11.8f && GaitT < 12.4f) { AddMovementInput(Fwd, 1.f); }
		else if (GaitT >= 12.4f && GaitT < 14.5f) { bSprintHeld = true; AddMovementInput(Fwd, 1.f); }
		else if (GaitT >= 14.5f && bSprintHeld) { bSprintHeld = false; }
		// running jump at sprint speed (landing compression from momentum)
		static int32 RunJump = 0;
		if (RunJump == 0 && GaitT > 13.3f) { ++RunJump; Jump(); }
		if (RunJump == 1 && GaitT > 13.6f) { ++RunJump; StopJumping(); }
		if (GaitStep == 0 && GaitT > 16.f) { ++GaitStep; Jump(); }
		if (GaitStep == 1 && GaitT > 16.3f) { ++GaitStep; StopJumping(); }
		const float Attacks[] = { 18.f, 18.9f, 19.8f };
		if (GaitStep >= 2 && GaitStep < 5 && GaitT > Attacks[GaitStep - 2]) { ++GaitStep; DoLightAttack(); }
		if (GaitStep == 5 && GaitT > 21.5f) { ++GaitStep; DoHeavyAttackStart(); }
		if (GaitStep == 6 && GaitT > 21.8f) { ++GaitStep; DoHeavyAttackEnd(); }
		if (GaitLog >= 0.25f)
		{
			GaitLog = 0.f;
			UAnimInstance* AI = GetMesh()->GetAnimInstance();
			const UAnimMontage* Mon = AI ? AI->GetCurrentActiveMontage() : nullptr;
			FVector4 H(0, 0, 0, 0);
			float ClothPush = 0.f;
			if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(AI)) { H = HAI->GetHumanizeDebug(); ClothPush = HAI->GetClothPush(); }
			UE_LOG(LogTemp, Display, TEXT("NAGARA_GAIT t=%.2f speed=%.0f anim=%s montage=%s sway=%.2f counter=%.2f spread=%.2f phase=%.2f lean=%.2f/%.2f landdip=%.2f clothpush=%.1f"),
				GaitT, GetVelocity().Size2D(), AI ? *AI->GetClass()->GetName() : TEXT("none"), Mon ? *Mon->GetName() : TEXT("none"),
				H.X, H.Y, H.Z, H.W, LeanRoll, LeanPitch, CurrentLandDip, ClothPush);
		}
		// stills for the foot-sliding fix (2026-11-30): one mid-walk, mid-jog and mid-sprint, named by the clip camera
		static int32 GaitShot = 0;
		const float GaitShotT[] = { 5.f, 10.f, 13.f };
		const TCHAR* GaitShotName[] = { TEXT("walk"), TEXT("jog"), TEXT("sprint") };
		if (GaitShot < 3 && GaitT > GaitShotT[GaitShot])
		{
			const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Hero"));
			IFileManager::Get().MakeDirectory(*Dir, true);
			FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("gait_%s_%s.png"), bHasCamMode ? *CachedCamMode : TEXT("default"),
				GaitShotName[GaitShot]), false, false);
			UE_LOG(LogTemp, Display, TEXT("NAGARA_GAIT shot=%s speed=%.0f"), GaitShotName[GaitShot], GetVelocity().Size2D());
			++GaitShot;
		}
		// foot slip (2026-11-30): per half second, each foot's slowest ground speed while it is down (within 2.5 cm of
		// its lowest recent height). A planted foot reads ~0; a skating one reads the speed it slides at. Signed along
		// the facing: + the foot slides forward (the body outruns the clip), - backward (the clip outruns the body).
		{
			static float SlipWin = 0.f;
			static float SlipMin[2] = { BIG_NUMBER, BIG_NUMBER };
			static float SlipSigned[2] = { 0.f, 0.f };
			static FVector SlipPrev[2];
			static float SlipLowZ[2] = { BIG_NUMBER, BIG_NUMBER };
			static bool bSlipInit = false;
			for (int32 k = 0; k < 2; ++k)
			{
				const FVector X = EvalFoot(k);
				if (!bSlipInit) { SlipPrev[k] = X; }
				SlipLowZ[k] = FMath::Min(SlipLowZ[k] + 8.f * DeltaSeconds, X.Z);
				if (DeltaSeconds > 0.f && X.Z - SlipLowZ[k] < 2.5f)
				{
					const FVector V = (X - SlipPrev[k]) / DeltaSeconds;
					const float H = FVector(V.X, V.Y, 0.f).Size();
					if (H < SlipMin[k]) { SlipMin[k] = H; SlipSigned[k] = FVector::DotProduct(FVector(V.X, V.Y, 0.f), Fwd); }
				}
				SlipPrev[k] = X;
			}
			bSlipInit = true;
			SlipWin += DeltaSeconds;
			if (SlipWin >= 0.5f)
			{
				// what the anim blueprint feeds its locomotion blend space (Blueprint variables, read by name)
				auto AnimVar = [this](const TCHAR* Name) -> double
				{
					UAnimInstance* AI = GetMesh()->GetAnimInstance();
					const FProperty* P = AI ? AI->GetClass()->FindPropertyByName(Name) : nullptr;
					if (const FDoubleProperty* D = CastField<FDoubleProperty>(P)) { return D->GetPropertyValue_InContainer(AI); }
					if (const FFloatProperty* F = CastField<FFloatProperty>(P)) { return F->GetPropertyValue_InContainer(AI); }
					return -1.0;
				};
				if (UNagaraHeroAnimInstance* ArmAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance()))
				{
					const FVector4 C = ArmAI->GetArmClearanceDebug();
					const FVector2D Inside = ArmAI->GetArmInsideDebug();
					UE_LOG(LogTemp, Display, TEXT("NAGARA_ARM t=%.2f speed=%.0f insideL=%.1f insideR=%.1f guardDegL=%.1f guardDegR=%.1f handDistL=%.0f handDistR=%.0f"),
						GaitT, GetVelocity().Size2D(), Inside.X, Inside.Y, C.Z, C.W, C.X, C.Y);
				}
				FVector4 Lock(0, 0, 0, 0);
				if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance())) { Lock = HAI->GetFootLockDebug(); }
				UE_LOG(LogTemp, Display, TEXT("NAGARA_SLIP t=%.2f speed=%.0f abpSpeed=%.0f abpDir=%.0f L=%.0f(%+.0f) R=%.0f(%+.0f) lockcm=%.1f/%.1f locks=%.0f breaks=%.0f"), GaitT,
					GetVelocity().Size2D(), AnimVar(TEXT("GroundSpeed")), AnimVar(TEXT("Direction")),
					SlipMin[0] < BIG_NUMBER ? SlipMin[0] : -1.f, SlipSigned[0], SlipMin[1] < BIG_NUMBER ? SlipMin[1] : -1.f, SlipSigned[1],
					Lock.X, Lock.Y, Lock.Z, Lock.W);
				SlipWin = 0.f;
				SlipMin[0] = SlipMin[1] = BIG_NUMBER;
			}
		}
		if (GaitT > 11.7f && GaitT < 13.f) { UE_LOG(LogTemp, Display, TEXT("NAGARA_RAMP t=%.3f speed=%.0f"), GaitT, GetVelocity().Size2D()); }
		// speed-change metric (2026-12-10): the largest per-frame acceleration seen in each second, cm/s^2
		{
			static float PrevSpeed = 0.f, MaxAcc = 0.f, AccWin = 0.f;
			const float Sp = GetVelocity().Size2D();
			if (DeltaSeconds > 0.f) { MaxAcc = FMath::Max(MaxAcc, FMath::Abs(Sp - PrevSpeed) / DeltaSeconds); }
			PrevSpeed = Sp;
			static float PrevYaw = 0.f, MaxYawRate = 0.f;
			const float Yaw = GetActorRotation().Yaw;
			if (DeltaSeconds > 0.f) { MaxYawRate = FMath::Max(MaxYawRate, FMath::Abs(FRotator::NormalizeAxis(Yaw - PrevYaw)) / DeltaSeconds); }
			PrevYaw = Yaw;
			AccWin += DeltaSeconds;
			if (AccWin >= 1.f) { UE_LOG(LogTemp, Display, TEXT("NAGARA_ACC t=%.2f speed=%.0f maxAcc=%.0f maxYawRate=%.0f"), GaitT, Sp, MaxAcc, MaxYawRate); AccWin = 0.f; MaxAcc = 0.f; MaxYawRate = 0.f; }
		}
		// first-step trace (2026-11-30): every frame from 1.9 to 2.6 s, the left foot's lock against where the foot really is
		if (GaitT > 1.9f && GaitT < 2.6f)
		{
			if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance()))
			{
				const FNagaraFootLockState L = HAI->GetFootLockState(0);
				const FVector Foot = EvalFoot(0);
				const FVector Thigh = GetMesh()->GetSocketLocation(TEXT("thigh_l"));
				UE_LOG(LogTemp, Display, TEXT("NAGARA_STEP t=%.3f speed=%.0f locked=%d wait=%d offset=%.1f footToLock=%.1f evalToLock=%.1f socketVsEval=%.1f legLen=%.1f footZ=%.1f"),
					GaitT, GetVelocity().Size2D(), L.bLocked ? 1 : 0, L.bWaitLift ? 1 : 0, L.Offset.Size(),
					L.bLocked ? FVector::Dist2D(Foot, L.LockWorld) : -1.f, L.bLocked ? FVector::Dist2D(L.DebugEvalWorld, L.LockWorld) : -1.f,
					FVector::Dist2D(Foot, L.DebugEvalWorld), FVector::Dist(Foot, Thigh), Foot.Z);
			}
		}
		if (GaitT > 24.f) { FPlatformMisc::RequestExit(false, TEXT("NagaraGaitClip")); }
	}

	// recorder (2026-11-30): -NagaraRecord=<name> [-NagaraRecordFrom=s] [-NagaraRecordTo=s] saves every rendered game frame
	// to Saved/Recordings/<name>/ (the game's own image, never the desktop) for Tools/record_clip.ps1 to turn into an MP4.
	// Launch with -UseFixedTimeStep -FPS=30 so game time advances 1/30 s per saved frame (true-speed video).
	{
		static FString RecName;
		static const bool bRec = FParse::Value(FCommandLine::Get(), TEXT("NagaraRecord="), RecName);
		if (bRec)
		{
			static float RecT = 0.f, RecFrom = 0.f, RecTo = 1.0e9f;
			static int32 RecFrame = 0;
			static FString RecDir;
			if (RecDir.IsEmpty())
			{
				FParse::Value(FCommandLine::Get(), TEXT("NagaraRecordFrom="), RecFrom);
				FParse::Value(FCommandLine::Get(), TEXT("NagaraRecordTo="), RecTo);
				RecDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Recordings") / RecName);
				IFileManager::Get().MakeDirectory(*RecDir, true);
			}
			RecT += DeltaSeconds;
			if (RecT >= RecFrom && RecT <= RecTo)
			{
				FScreenshotRequest::RequestScreenshot(RecDir / FString::Printf(TEXT("f_%05d.png"), RecFrame++), false, false);
			}
		}
	}

	// cast clip (launch with -NagaraCastClip [-NagaraCam=q3]): the four Astras one after another, standing, with the hand-keyed
	// cast poses (NagaraCastPose). Every 0.05 s of a cast it logs where the sword hand and blade actually are; per cast it checks
	// the pose that was reached (not the keys asked for) and takes a still at the telling moment, then quits. 2026-11-30.
	if (bCmdCastClip && GetMesh() && Combat)
	{
		static float CastT = 0.f, CastLog = 0.f;
		static int32 CastIdx = -1;
		static float CastStartT = 0.f;
		static float PeakUp = -1000.f, ImpactUp = 0.f, ImpactFwd = 0.f, ImpactBladeUp = 0.f, MaxW = 0.f;
		static bool bImpactTaken = false, bPeakShot = false;
		static int32 Passed = 0, Rows = 0;
		CastT += DeltaSeconds;
		const ENagaraAstraType Order[] = { ENagaraAstraType::VajraBreaker, ENagaraAstraType::SerpentsReach, ENagaraAstraType::DivineBastion, ENagaraAstraType::VajraStorm };
		const TCHAR* Names[] = { TEXT("Breaker"), TEXT("Serpent"), TEXT("Bastion"), TEXT("Storm") };
		// run with -UseFixedTimeStep -FPS=30: a still takes ~0.45 s to save, and with a real-time clock that frame skipped the
		// Breaker's slam (seen 2026-11-30); a fixed step keeps every pose of the cast on screen
		const float Starts[] = { 1.5f, 4.0f, 6.5f, 11.5f };
		static float WorstFrame = 0.f;
		static float RightMost = -1000.f, ImpactRight = 0.f;
		UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance());
		auto Shot = [&](const TCHAR* What)
		{
			const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Hero"));
			IFileManager::Get().MakeDirectory(*Dir, true);
			FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("cast_%s_%s.png"), Names[CastIdx], What), false, false);
		};
		auto Finish = [&]()
		{
			if (CastIdx < 0) { return; }
			// the pose that was reached: the keys' intent, with room for the IK falling short of a key (arm reach)
			bool bOk = MaxW > 0.9f;
			FString Want;
			switch (Order[CastIdx])
			{
			case ENagaraAstraType::VajraBreaker:  bOk &= PeakUp > 25.f && ImpactUp < -10.f && ImpactBladeUp < -0.2f; Want = TEXT("hilt over the head, then low with the blade down"); break;
			case ENagaraAstraType::SerpentsReach: bOk &= RightMost > 20.f && RightMost - ImpactRight > 25.f && FMath::Abs(ImpactBladeUp) < 0.5f;
				Want = FString::Printf(TEXT("coiled right then swept left with the blade flat: right %.0f -> %.0f cm"), RightMost, ImpactRight); break;
			case ENagaraAstraType::DivineBastion: bOk &= ImpactUp < -5.f && ImpactBladeUp < -0.8f;                     Want = TEXT("blade planted point-down"); break;
			default:                              bOk &= PeakUp > 35.f && ImpactUp < -10.f && ImpactBladeUp < -0.8f;   Want = TEXT("sword to the sky, then planted point-down"); break;
			}
			++Rows; Passed += bOk ? 1 : 0;
			UE_LOG(LogTemp, Display, TEXT("NAGARA_CHECK CastPose%-8s %s  weight %.2f, highest hand %.0f cm, at impact hand %.0f up / %.0f forward, blade up %.2f, worst frame %.0f ms (want: %s)"),
				Names[CastIdx], bOk ? TEXT("PASS") : TEXT("FAIL"), MaxW, PeakUp, ImpactUp, ImpactFwd, ImpactBladeUp, WorstFrame * 1000.f, *Want);
		};
		const int32 Next = CastIdx + 1;
		if (Next < 4 && CastT >= Starts[Next])
		{
			Finish();
			CastIdx = Next;
			CastStartT = CastT;
			PeakUp = -1000.f; MaxW = 0.f; bImpactTaken = false; bPeakShot = false; WorstFrame = 0.f; RightMost = -1000.f;
			Combat->AddAstraEnergy(200.f);
			const bool bCast = Combat->CastAstra(Order[CastIdx]);
			UE_LOG(LogTemp, Display, TEXT("NAGARA_CAST start %s cast=%d"), Names[CastIdx], bCast ? 1 : 0);
		}
		// -NagaraCastRun: run a circle inside the Bastion, to see the coat on a moving body
		static const bool bCastRun = FParse::Param(FCommandLine::Get(), TEXT("NagaraCastRun"));
		if (bCastRun && CastIdx == 2 && CastT - CastStartT > 1.f && CastT - CastStartT < 3.8f)
		{
			AddMovementInput(FRotator(0.f, (CastT - CastStartT) * 130.f, 0.f).Vector());
		}
		if (CastIdx >= 0 && HAI)
		{
			const FNagaraAstraSpec* Spec = Combat->FindAstraSpec(Order[CastIdx]);
			// the cast's own clock (world time): the hero's tick slows during hit-stop, so CastT would run behind
			const float CombatE = Combat->GetAstraCastElapsed();
			const float E = CombatE >= 0.f ? CombatE : CastT - CastStartT;
			const FVector4 D = HAI->GetCastPoseDebug();   // weight, hand up, hand forward, blade up
			// the pose read here was evaluated last frame: judge it at the cast time it was evaluated at, not at E
			const float EvalE = HAI->GetCastPoseEvalTime();
			MaxW = FMath::Max(MaxW, float(D.X));
			if (Spec && EvalE >= 0.f && EvalE < Spec->ImpactDelay && D.X > 0.5f && D.Y > PeakUp) { PeakUp = D.Y; }
			if (Spec && EvalE >= 0.f && EvalE < Spec->ImpactDelay && D.X > 0.5f) { RightMost = FMath::Max(RightMost, float(HAI->GetCastHand().Y)); }
			if (Spec && E < Spec->CastTime) { WorstFrame = FMath::Max(WorstFrame, DeltaSeconds); }
			// the telling still: the highest wind-up for the overhead casts, then the blow
			if (Spec && !bPeakShot && (Order[CastIdx] == ENagaraAstraType::VajraBreaker || Order[CastIdx] == ENagaraAstraType::VajraStorm)
				&& E >= Spec->ImpactDelay * (Order[CastIdx] == ENagaraAstraType::VajraStorm ? 0.7f : 0.66f))
			{
				Shot(TEXT("windup")); bPeakShot = true;
			}
			else if (Spec && !bImpactTaken && EvalE >= Spec->ImpactDelay)
			{
				ImpactUp = D.Y; ImpactFwd = D.Z; ImpactBladeUp = D.W; ImpactRight = HAI->GetCastHand().Y; bImpactTaken = true;
				UE_LOG(LogTemp, Display, TEXT("NAGARA_CAST %s impact pose evaluated at %.2f s (impact %.2f)"), Names[CastIdx], EvalE, Spec->ImpactDelay);
				Shot(TEXT("impact"));
			}
			CastLog += DeltaSeconds;
			if (CastLog >= 0.05f && E < (Spec ? Spec->CastTime + 0.2f : 2.f))
			{
				CastLog = 0.f;
				const UAnimMontage* Mon = HAI->GetCurrentActiveMontage();
				UE_LOG(LogTemp, Display, TEXT("NAGARA_CAST %s t=%.2f state=%d w=%.2f handUp=%.0f handFwd=%.0f bladeUp=%.2f slotW=%.2f montage=%s"), Names[CastIdx], E,
					int32(Combat->GetState()), D.X, D.Y, D.Z, D.W, HAI->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")), Mon ? *Mon->GetName() : TEXT("none"));
			}
		}
		if (CastT > 15.f)
		{
			Finish();
			CastIdx = -1;
			UE_LOG(LogTemp, Display, TEXT("NAGARA_CHECK SUMMARY CastPose %d/%d passed"), Passed, Rows);
			FPlatformMisc::RequestExit(false, TEXT("NagaraCastClip"));
		}
	}

	// villager clip (launch with -NagaraVillagerClip on Lvl_CombatArena): the eight World 1 villagers in a row, then each one close while
	// it greets the hero, then quits. On Lvl_Mission1 (story mode) it visits the real Torvan and Maren where they stand instead.
	static const bool bCmdVillagerClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraVillagerClip"));
	static const bool bWorldVillagers = bCmdVillagerClip && GetWorld()->GetMapName().Contains(TEXT("Mission1"));
	if (bWorldVillagers)
	{
		static TArray<TWeakObjectPtr<ANagaraInteractable>> Real;
		static TWeakObjectPtr<ACameraActor> Eye;
		static float RT = 0.f;
		static int32 On = -1;
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (Real.Num() == 0)
		{
			for (TActorIterator<ANagaraInteractable> It(GetWorld()); It; ++It)
			{
				const FString Id = It->InteractId.ToString();
				if (Id == TEXT("M1_TorvanBoon") || Id == TEXT("M1_MarenNPC")) { Real.Add(*It); }
			}
			static float Wait = 0.f;
			if ((Wait += DeltaSeconds) > 60.f) { UE_LOG(LogTemp, Error, TEXT("NAGARA_VILLAGER none found on this map")); FPlatformMisc::RequestExit(false, TEXT("NagaraVillagerClip")); }
		}
		else if (PC)
		{
			RT += DeltaSeconds;
			const int32 At = FMath::FloorToInt((RT - 5.f) / 8.f);   // the map settles for 5 s, then 8 s each: 5 to stream in, 3 to watch
			if (At >= Real.Num()) { FPlatformMisc::RequestExit(false, TEXT("NagaraVillagerClip")); }
			else if (At >= 0 && Real[At].IsValid())
			{
				const AActor* N = Real[At].Get();
				const FVector Out = N->GetActorForwardVector().GetSafeNormal2D(), Side(-Out.Y, Out.X, 0.f);
				if (At != On)
				{
					On = At;
					SetActorLocation(N->GetActorLocation() + Out * 260.f - Side * 150.f + FVector(0.f, 0.f, 130.f), false, nullptr, ETeleportType::TeleportPhysics);
					if (!Eye.IsValid()) { Eye = GetWorld()->SpawnActor<ACameraActor>(); Eye->GetCameraComponent()->SetConstraintAspectRatio(false); PC->SetViewTarget(Eye.Get()); }
					const FVector Look = N->GetActorLocation() + FVector(0.f, 0.f, 100.f), From = Look + Out * 330.f + Side * 90.f + FVector(0.f, 0.f, 45.f);
					Eye->SetActorLocationAndRotation(From, (Look - From).Rotation());
					FHitResult Ground;
					FCollisionQueryParams Q(NAME_None, true, N); Q.AddIgnoredActor(this);
					GetWorld()->LineTraceSingleByChannel(Ground, N->GetActorLocation() + FVector(0.f, 0.f, 150.f), N->GetActorLocation() - FVector(0.f, 0.f, 400.f), ECC_Visibility, Q);
					UE_LOG(LogTemp, Display, TEXT("NAGARA_VILLAGER %s stands at %s, %.1f cm above the ground"), *Real[At]->InteractId.ToString(), *N->GetActorLocation().ToCompactString(), Ground.bBlockingHit ? Ground.Distance - 150.f : -999.f);
				}
				if (RT - 5.f - 8.f * At > 5.f)
				{
					if (USkeletalMeshComponent* Body = Real[At]->FindComponentByClass<USkeletalMeshComponent>())
					{
						if (UNagaraNpcAnimInstance* Npc = Cast<UNagaraNpcAnimInstance>(Body->GetAnimInstance())) { Npc->ReactToHero(); }
					}
				}
			}
		}
	}
	else if (bCmdVillagerClip)
	{
		static const TCHAR* Who[] = { TEXT("Torvan"), TEXT("Maren"), TEXT("Ysa"), TEXT("Kavi"), TEXT("Haddu"), TEXT("Nesh"), TEXT("Oru"), TEXT("Surveyor") };
		static TWeakObjectPtr<ANagaraInteractable> Row[8];
		static TWeakObjectPtr<ACameraActor> Cam;
		static float VT = 0.f;
		static int32 Seen = -1;
		APlayerController* PC = Cast<APlayerController>(GetController());
		const FVector Fwd = GetActorForwardVector().GetSafeNormal2D(), Side(-Fwd.Y, Fwd.X, 0.f);
		const FVector Floor = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		VT += DeltaSeconds;
		if (VT > 1.f && !Cam.IsValid() && PC)
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const FTransform Xf((-Fwd).Rotation(), Floor + Fwd * 520.f + Side * (115.f * (i - 3.5f)));
				if (ANagaraInteractable* N = GetWorld()->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
				{
					N->InteractId = i == 1 ? TEXT("M1_MarenNPC") : TEXT("M1_TorvanBoon");
					N->SurvivorToReunite = i == 1 ? TEXT("Maren") : TEXT("Torvan");
					N->SetVillager(Who[i]);
					N->FinishSpawning(Xf);
					Row[i] = N;
				}
			}
			Cam = GetWorld()->SpawnActor<ACameraActor>();
			Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
			PC->SetViewTarget(Cam.Get());
		}
		const int32 At = FMath::FloorToInt((VT - 4.f) / 2.5f);
		if (Cam.IsValid())
		{
			const FVector Look = At < 0 ? Floor + Fwd * 520.f + FVector(0.f, 0.f, 85.f) : Floor + Fwd * 520.f + Side * (115.f * (FMath::Min(At, 7) - 3.5f)) + FVector(0.f, 0.f, 105.f);
			const FVector From = At < 0 ? Floor + Fwd * 60.f + FVector(0.f, 0.f, 120.f) : Look - Fwd * 235.f - Side * 30.f + FVector(0.f, 0.f, 25.f);
			Cam->SetActorLocationAndRotation(From, (Look - From).Rotation());
		}
		if (At != Seen && At >= 0 && At < 8 && Row[At].IsValid())
		{
			Seen = At;
			if (USkeletalMeshComponent* Body = Row[At]->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UNagaraNpcAnimInstance* Npc = Cast<UNagaraNpcAnimInstance>(Body->GetAnimInstance())) { Npc->ReactToHero(); }
				UE_LOG(LogTemp, Display, TEXT("NAGARA_VILLAGER %s t=%.2f mesh=%s anim=%s foot=%.1f head=%.1f"), Who[At], VT, *GetNameSafe(Body->GetSkeletalMeshAsset()), *GetNameSafe(Body->GetAnimInstance()),
					Body->GetSocketLocation(TEXT("foot_l")).Z - Floor.Z, Body->GetSocketLocation(TEXT("head")).Z - Floor.Z);
			}
		}
		if (VT > 24.5f) { FPlatformMisc::RequestExit(false, TEXT("NagaraVillagerClip")); }
	}

	// idle clip (launch with -NagaraIdleClip): turn toward the camera, stand still ~11 s, three light attacks, logging the idle
	// layer every half second, quit after 21 s. For recordings and QA.
	static float IdleT = 0.f;
	static float IdleLog = 0.f;
	if (bCmdIdleClip && GetMesh())
	{
		IdleT += DeltaSeconds;
		IdleLog += DeltaSeconds;
		// turn to face the camera with a short, slow step toward it, then stand; three light attacks at the end show the
		// arms against the cape from the front
		static FVector IdleFaceDir = FVector::ZeroVector;
		if (IdleFaceDir.IsZero() && IdleT > 0.6f && !bCmdHasCamParam) { IdleFaceDir = -GetActorForwardVector(); }
		if (!IdleFaceDir.IsZero() && IdleT < 1.3f) { AddMovementInput(IdleFaceDir, 0.2f); }
		static int32 IdleStep = 0;
		const float IdleAttacks[] = { 12.f, 12.9f, 13.8f };
		if (IdleStep < 3 && IdleT > IdleAttacks[IdleStep]) { ++IdleStep; DoLightAttack(); }
		if (IdleLog >= 0.5f)
		{
			IdleLog = 0.f;
			FVector4 D(0, 0, 0, 0);
			FVector2D Fin(0, 0);
			if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(GetMesh()->GetAnimInstance())) { D = HAI->GetIdleDebug(); Fin = HAI->GetArmFinalDebug(); }
			// armInL/R: how far each hand or forearm is inside the body in the final arm pose (cm, 0 = clear)
			UE_LOG(LogTemp, Display, TEXT("NAGARA_IDLE t=%.2f speed=%.0f breath=%.2f shift=%.2f idleW=%.2f handW=%.2f swordInHand=%d armInL=%.1f armInR=%.1f"),
				IdleT, GetVelocity().Size2D(), D.X, D.Y, D.Z, D.W, bSwordInHand ? 1 : 0, Fin.X, Fin.Y);
		}
		// 2026-11-30: runs on past the sheathe (4.5 s after the last swing) so the idle with the sword in hand is seen too
		if (IdleT > 21.f) { FPlatformMisc::RequestExit(false, TEXT("NagaraIdleClip")); }
	}

	// sword clip (launch with -NagaraSwordClip): fixed front camera, light x3, tapped heavy, held block, light x3 again
	// (per-swing variation), charged heavy; logs combat state and the melee / block layers every 0.1 s, quits at 24 s.
	static float SwordT = 0.f;
	static float SwordLog = 0.f;
	static int32 SwordStep = 0;
	if (bCmdSwordClip && GetMesh())
	{
		SwordT += DeltaSeconds;
		SwordLog += DeltaSeconds;
		if (SwordStep == 0 && SwordT > 0.5f)
		{
			++SwordStep;
			// clip only: the guard disc would hide the guard pose from the front (camera handled by the clip camera above)
			static const bool bShowGuardDisc = FParse::Param(FCommandLine::Get(), TEXT("NagaraShowGuardDisc"));
			if (GuardShield && !bShowGuardDisc) { GuardShield->SetHiddenInGame(true); }
		}
		struct FCue { float T; int32 Act; };   // 0 light, 1 heavy press, 2 heavy release, 3 block on, 4 block off
		static const FCue Cues[] = { {3.0f, 0}, {3.6f, 0}, {4.2f, 0}, {7.5f, 1}, {7.65f, 2}, {10.5f, 3}, {13.5f, 4},
			{15.0f, 0}, {15.6f, 0}, {16.2f, 0}, {19.0f, 1}, {20.3f, 2} };
		if (SwordStep >= 1 && SwordStep - 1 < int32(UE_ARRAY_COUNT(Cues)) && SwordT > Cues[SwordStep - 1].T)
		{
			switch (Cues[SwordStep - 1].Act)
			{
			case 0: DoLightAttack(); break;
			case 1: DoHeavyAttackStart(); break;
			case 2: DoHeavyAttackEnd(); break;
			case 3: DoBlockStart(); break;
			default: DoBlockEnd(); break;
			}
			++SwordStep;
		}
		if (SwordLog >= 0.1f)
		{
			SwordLog = 0.f;
			UAnimInstance* AI = GetMesh()->GetAnimInstance();
			const UAnimMontage* Mon = AI ? AI->GetCurrentActiveMontage() : nullptr;
			FVector4 M(0, 0, 0, 0);
			float Cloth = 0.f;
			if (UNagaraHeroAnimInstance* HAI = Cast<UNagaraHeroAnimInstance>(AI)) { M = HAI->GetMeleeDebug(); Cloth = HAI->GetClothPush(); }
			// grip check: angle between the blade and the forearm (hand_r - lowerarm_r)
			const FVector Fore = (GetMesh()->GetSocketLocation(TEXT("hand_r")) - GetMesh()->GetSocketLocation(TEXT("lowerarm_r"))).GetSafeNormal();
			const FVector Blade = Sword ? Sword->GetUpVector() : FVector::ZeroVector;
			const float GripAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Fore, Blade), -1.f, 1.f)));
			const float GripGap = Sword ? FVector::Dist(GetMesh()->GetSocketLocation(TEXT("weapon_r")), Sword->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, 4.f))) : -1.f;
			UE_LOG(LogTemp, Display, TEXT("NAGARA_SWORD t=%.2f state=%d step=%s montage=%s section=%s attackW=%.2f follow=%.2f blockW=%.2f sink=%.2f cloth=%.1f grip_angle=%.0f grip_gap=%.1f"),
				SwordT, int32(Combat->GetState()), *Combat->GetCurrentStepName().ToString(), Mon ? *Mon->GetName() : TEXT("none"),
				(AI && Mon) ? *AI->Montage_GetCurrentSection().ToString() : TEXT("-"), M.X, M.Y, M.Z, M.W, Cloth, GripAngle, GripGap);
		}
		if (SwordT > 24.f) { FPlatformMisc::RequestExit(false, TEXT("NagaraSwordClip")); }
	}

	// combat feel clip (2026-12-10, launch with -NagaraCombatClip [-NagaraCam=side] on Lvl_CombatArena): backstep, forward dodge,
	// guarded left and right dodge, light x3, tapped heavy, charged heavy. Every frame of a dodge logs NAGARA_DODGE: seconds
	// since the dodge began, distance from the start (cm), speed (cm/s), each foot's height and its speed along the ground,
	// so travel can be compared with the feet (a foot on the ground that moves slower than the body is a slide).
	{
		static float CcT = 0.f;
		static int32 CcStep = 0;
		static bool bWasDodging = false;
		static FVector DodgeStartLoc = FVector::ZeroVector;
		static float DodgeT0 = 0.f;
		static FVector FootPrev[2];
		if (bCmdCombatClip && GetMesh() && Combat)
		{
			CcT += DeltaSeconds;
			struct FCue { float T; int32 Act; };   // 0 light, 1 heavy press, 2 heavy release, 3 block on, 4 block off, 5 dodge, 6 hold fwd, 7 hold left, 8 hold right
			static const FCue Cues[] = { {1.0f,5}, {2.6f,6}, {4.4f,3}, {5.2f,7}, {6.7f,8}, {8.6f,4},
				{9.5f,0}, {10.1f,0}, {10.7f,0}, {13.0f,1}, {13.15f,2}, {16.0f,1}, {17.9f,2} };
			if (CcStep < int32(UE_ARRAY_COUNT(Cues)))
			{
				const FCue& C = Cues[CcStep];
				// held-input cues push the stick for 0.45 s and dodge 0.3 s in (the dodge reads last frame's acceleration)
				if (C.Act >= 6 && CcT >= C.T - 0.0f && CcT < C.T + 0.45f)
				{
					const FVector Dir = C.Act == 6 ? GetActorForwardVector() : (C.Act == 7 ? -GetActorRightVector() : GetActorRightVector());
					AddMovementInput(Dir, 1.f);
					static int32 DodgedStep = -1;
					if (CcT >= C.T + 0.30f && DodgedStep != CcStep) { DodgedStep = CcStep; DoDodge(); }
				}
				else if (C.Act < 6 && CcT >= C.T)
				{
					switch (C.Act)
					{
					case 0: DoLightAttack(); break;
					case 1: DoHeavyAttackStart(); break;
					case 2: DoHeavyAttackEnd(); break;
					case 3: DoBlockStart(); break;
					case 4: DoBlockEnd(); break;
					default: DoDodge(); break;
					}
					++CcStep;
				}
				else if (C.Act >= 6 && CcT >= C.T + 0.45f) { ++CcStep; }
			}
			if (Combat->GetState() == ENagaraCombatState::Attacking || Combat->GetState() == ENagaraCombatState::Idle)
			{
				// how far the body is drawn from the character that fights: a large gap slides back when the swing ends
				const FVector Gap = GetActorTransform().InverseTransformVectorNoScale(GetMesh()->GetSocketLocation(TEXT("pelvis")) - GetActorLocation());
				UE_LOG(LogTemp, Display, TEXT("NAGARA_BODYGAP t=%.3f step=%s fwd=%.0f right=%.0f x=%.0f y=%.0f"), CcT, *Combat->GetCurrentStepName().ToString(), Gap.X, Gap.Y, GetActorLocation().X, GetActorLocation().Y);
			}
			const bool bDodging = Combat->GetState() == ENagaraCombatState::Dodging;
			if (bDodging && !bWasDodging)
			{
				DodgeStartLoc = GetActorLocation(); DodgeT0 = CcT;
				FootPrev[0] = EvalFoot(0); FootPrev[1] = EvalFoot(1);
			}
			if (bDodging || bWasDodging)
			{
				const FVector FL = EvalFoot(0), FR = EvalFoot(1);
				const float Dt = FMath::Max(DeltaSeconds, 1.e-4f);
				UE_LOG(LogTemp, Display, TEXT("NAGARA_DODGE t=%.3f dist=%.1f speed=%.0f footLz=%.1f footRz=%.1f footLv=%.0f footRv=%.0f done=%d"),
					CcT - DodgeT0, FVector::Dist2D(GetActorLocation(), DodgeStartLoc), GetVelocity().Size2D(),
					FL.Z - GetActorLocation().Z, FR.Z - GetActorLocation().Z,
					FVector::Dist2D(FL, FootPrev[0]) / Dt, FVector::Dist2D(FR, FootPrev[1]) / Dt, bDodging ? 0 : 1);
				FootPrev[0] = FL; FootPrev[1] = FR;
			}
			bWasDodging = bDodging;
			if (CcT > 22.f) { FPlatformMisc::RequestExit(false, TEXT("NagaraCombatClip")); }
		}
	}

	// armed raider clip (2026-12-10, launch with -NagaraArmedClip [-NagaraCam=q3|side] on Lvl_CombatArena): the nearest arena enemy stands
	// 2.4 m in front of the hero and swings its combo three times, then its charged attack; a second one (a warden) stands to the side to show
	// the larger blade. Both stay silenced (passive), only the scripted swings play.
	{
		static float ArT = 0.f;
		static int32 ArStep = 0;
		static TWeakObjectPtr<ANagaraEnemy> ArA, ArB;
		if (bCmdArmedClip && GetMesh())
		{
			ArT += DeltaSeconds;
			if (ArT > 0.5f && !ArA.IsValid())
			{
				TArray<ANagaraEnemy*> All;
				for (TActorIterator<ANagaraEnemy> It(GetWorld()); It; ++It) { All.Add(*It); }
				All.Sort([this](const ANagaraEnemy& L, const ANagaraEnemy& R) { return FVector::DistSquared(L.GetActorLocation(), GetActorLocation()) < FVector::DistSquared(R.GetActorLocation(), GetActorLocation()); });
				if (All.Num() > 0) { ArA = All[0]; }
				if (All.Num() > 1) { ArB = All[1]; All[1]->ApplyEliteTuning(); }
			}
			const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
			if (ArA.IsValid())
			{
				ArA->SetActorLocationAndRotation(GetActorLocation() + Fwd * 240.f, FRotator(0.f, (-Fwd).Rotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (ArB.IsValid())
			{
				ArB->SetActorLocationAndRotation(GetActorLocation() + Fwd * 300.f + GetActorRightVector() * 260.f, FRotator(0.f, (-Fwd).Rotation().Yaw + 25.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			// -NagaraBladeProbe: cycle candidate blade rotations (pitch,yaw,roll) on both enemies, 1.2 s each, before the swings
			static const bool bProbe = FParse::Param(FCommandLine::Get(), TEXT("NagaraBladeProbe"));
			if (bProbe && ArT < 11.f)
			{
				static const FRotator Cand[] = { FRotator(0,0,0), FRotator(0,180,0), FRotator(90,0,0), FRotator(-90,0,0), FRotator(0,0,90), FRotator(0,0,-90), FRotator(0,90,0), FRotator(0,-90,0) };
				const int32 Ci = FMath::Clamp(int32(ArT / 1.3f), 0, 7);
				if (ArA.IsValid() && ArA->GetWeaponMesh()) { ArA->GetWeaponMesh()->SetRelativeRotation(Cand[Ci]); }
				if (ArB.IsValid() && ArB->GetWeaponMesh()) { ArB->GetWeaponMesh()->SetRelativeRotation(Cand[Ci]); }
			}
			// -NagaraBladeMeasure: hero plays Light1 while the raider plays its Melee01 (same retargeted clip). At clip times 0.15 and 0.267 each side logs
			// its hand_r and (hero) blade-frame rotation in the actor's own frame, so the raider blade offset = inverse(raider hand) * hero blade can be
			// computed offline (Tools/Python/blade_offset_from_log.py) and the two frames compared. Blade frame: X along the sword's long mesh axis
			// toward the tip, Z the thinnest mesh axis, Y = Z x X.
			static const bool bMeasure = FParse::Param(FCommandLine::Get(), TEXT("NagaraBladeMeasure"));
			if (bMeasure && ArA.IsValid() && Combat && GetSword())
			{
				static float MeasT0 = -1.f;
				static int32 HeroDone = 0, RaiderDone = 0;
				if (MeasT0 < 0.f && ArT > 2.f) { MeasT0 = ArT; Combat->DebugStartStep(TEXT("Light1")); ArA->PlayScriptedSwing(false); }
				const float Targets[2] = { 0.15f, 0.267f };
				const float RaiderPos[2] = { 0.262f, 0.467f };
				auto Local = [](const AActor* A, const FQuat& W) { return (A->GetActorQuat().Inverse() * W); };
				auto LogQ = [](const TCHAR* Tag, int32 K, const FQuat& Q) { UE_LOG(LogTemp, Display, TEXT("NAGARA_MEASURE %s k=%d q=%.5f %.5f %.5f %.5f"), Tag, K, Q.X, Q.Y, Q.Z, Q.W); };
				if (MeasT0 > 0.f)
				{
					UAnimInstance* HAI = GetMesh()->GetAnimInstance();
					UAnimInstance* RAI = ArA->GetMesh()->GetAnimInstance();
					const UAnimMontage* HM = HAI ? HAI->GetCurrentActiveMontage() : nullptr;
					const UAnimMontage* RM = RAI ? RAI->GetCurrentActiveMontage() : nullptr;
					if (HM && HeroDone < 2 && HAI->Montage_GetPosition(HM) >= Targets[HeroDone])
					{
						UStaticMeshComponent* Sw = GetSword();
						const FBoxSphereBounds B = Sw->GetStaticMesh() ? Sw->GetStaticMesh()->GetBounds() : FBoxSphereBounds();
						int32 Long = 0, Thin = 0;
						const FVector E = B.BoxExtent;
						for (int32 a = 1; a < 3; ++a) { if (E[a] > E[Long]) { Long = a; } if (E[a] < E[Thin]) { Thin = a; } }
						const FQuat SQ = Sw->GetComponentQuat();
						FVector Ax[3] = { SQ.GetAxisX(), SQ.GetAxisY(), SQ.GetAxisZ() };
						FVector X = Ax[Long];
						const FVector ToCentre = Sw->GetComponentTransform().TransformPosition(B.Origin) - GetMesh()->GetSocketLocation(TEXT("hand_r"));
						if (FVector::DotProduct(X, ToCentre) < 0.f) { X = -X; }
						const FVector Z = Ax[Thin];
						const FVector Y = FVector::CrossProduct(Z, X).GetSafeNormal();
						const FQuat Blade(FMatrix(X, Y, FVector::CrossProduct(X, Y), FVector::ZeroVector));
						UE_LOG(LogTemp, Display, TEXT("NAGARA_MEASURE hero montage %s pos %.3f long axis %d thin axis %d"), *HM->GetName(), HAI->Montage_GetPosition(HM), Long, Thin);
						LogQ(TEXT("heroHand"), HeroDone, Local(this, GetMesh()->GetSocketQuaternion(TEXT("hand_r"))));
						LogQ(TEXT("heroBlade"), HeroDone, Local(this, Blade));
						++HeroDone;
					}
					if (RM && RaiderDone < 2 && RAI->Montage_GetPosition(RM) >= RaiderPos[RaiderDone])
					{
						LogQ(TEXT("raiderHand"), RaiderDone, Local(ArA.Get(), ArA->GetMesh()->GetSocketQuaternion(TEXT("hand_r"))));
						++RaiderDone;
					}
					if (HeroDone >= 2 && RaiderDone >= 2) { UE_LOG(LogTemp, Display, TEXT("NAGARA_MEASURE done")); FPlatformMisc::RequestExit(false, TEXT("NagaraBladeMeasure")); }
				}
			}
			static const float Cues[] = { 1.5f, 5.0f, 8.5f, 12.0f };   // combo, combo, combo, charged
			if (!bProbe && !bMeasure && ArStep < 4 && ArT >= Cues[ArStep] && ArA.IsValid())
			{
				const bool bCh = ArStep >= 3;
				ArA->PlayScriptedSwing(bCh); if (ArB.IsValid()) { ArB->PlayScriptedSwing(bCh); }
				UE_LOG(LogTemp, Display, TEXT("NAGARA_ARMED cue %d at %.2f: enemy %s montage %s"), ArStep, ArT, *ArA->GetName(),
					ArA->GetMesh()->GetAnimInstance() && ArA->GetMesh()->GetAnimInstance()->GetCurrentActiveMontage() ? *ArA->GetMesh()->GetAnimInstance()->GetCurrentActiveMontage()->GetName() : TEXT("none"));
				++ArStep;
			}
			if (ArA.IsValid() && ArStep > 0 && FMath::Fmod(ArT, 0.25f) < DeltaSeconds)
			{
				UAnimInstance* EAI = ArA->GetMesh()->GetAnimInstance();
				const UAnimMontage* EM = EAI ? EAI->GetCurrentActiveMontage() : nullptr;
				UE_LOG(LogTemp, Display, TEXT("NAGARA_ARMED t=%.2f montage %s section %s pos %.3f tickopt %d animinst %d"), ArT, EM ? *EM->GetName() : TEXT("none"),
					EAI && EM ? *EAI->Montage_GetCurrentSection().ToString() : TEXT("-"), EAI && EM ? EAI->Montage_GetPosition(EM) : -1.f, int32(ArA->GetMesh()->VisibilityBasedAnimTickOption), EAI != nullptr);
			}
			if (ArT > (bProbe ? 11.f : 16.f)) { FPlatformMisc::RequestExit(false, TEXT("NagaraArmedClip")); }
		}
	}

	// debug (launch with -NagaraHeroDebug): once a second, where the hero's body really is
	static float HeroDebugTimer = 0.f;
	if (bCmdHeroDebug && GetMesh())
	{
		HeroDebugTimer += DeltaSeconds;
		if (HeroDebugTimer >= 1.f)
		{
			HeroDebugTimer = 0.f;
			USkeletalMeshComponent* M = GetMesh();
			const FBoxSphereBounds B = M->Bounds;
			UE_LOG(LogTemp, Display, TEXT("NAGARA_HERO capsule %s speed %.0f | mesh at %s scale %s bounds centre %s extent %s visible %d | pelvis %s head %s weapon_r %s | anim %s"),
				*GetActorLocation().ToCompactString(), GetVelocity().Size2D(), *M->GetComponentLocation().ToCompactString(), *M->GetComponentScale().ToCompactString(),
				*B.Origin.ToCompactString(), *B.BoxExtent.ToCompactString(), M->IsVisible() ? 1 : 0,
				*M->GetSocketLocation(TEXT("pelvis")).ToCompactString(), *M->GetSocketLocation(TEXT("head")).ToCompactString(), *M->GetSocketLocation(TEXT("weapon_r")).ToCompactString(),
				M->GetAnimInstance() ? *M->GetAnimInstance()->GetClass()->GetName() : TEXT("NONE"));
			UE_LOG(LogTemp, Display, TEXT("NAGARA_HEROLIMBS foot_l %s foot_r %s hand_l %s hand_r %s"),
				*(M->GetSocketLocation(TEXT("foot_l")) - M->GetSocketLocation(TEXT("pelvis"))).ToCompactString(),
				*(M->GetSocketLocation(TEXT("foot_r")) - M->GetSocketLocation(TEXT("pelvis"))).ToCompactString(),
				*(M->GetSocketLocation(TEXT("hand_l")) - M->GetSocketLocation(TEXT("pelvis"))).ToCompactString(),
				*(M->GetSocketLocation(TEXT("hand_r")) - M->GetSocketLocation(TEXT("pelvis"))).ToCompactString());
			// what drives the locomotion blend: every simple variable of the anim blueprint
			if (UAnimInstance* AI = M->GetAnimInstance())
			{
				FString Vars;
				for (TFieldIterator<FProperty> It(AI->GetClass()); It; ++It)
				{
					if (It->GetOwnerClass() == UAnimInstance::StaticClass() || It->GetOwnerClass() == UObject::StaticClass()) { continue; }
					const void* P = It->ContainerPtrToValuePtr<void>(AI);
					if (const FFloatProperty* F = CastField<FFloatProperty>(*It)) { Vars += FString::Printf(TEXT("%s=%.1f "), *It->GetName(), F->GetPropertyValue(P)); }
					else if (const FDoubleProperty* D = CastField<FDoubleProperty>(*It)) { Vars += FString::Printf(TEXT("%s=%.1f "), *It->GetName(), D->GetPropertyValue(P)); }
					else if (const FBoolProperty* B2 = CastField<FBoolProperty>(*It)) { Vars += FString::Printf(TEXT("%s=%d "), *It->GetName(), B2->GetPropertyValue(P) ? 1 : 0); }
				}
				UE_LOG(LogTemp, Display, TEXT("NAGARA_HEROANIM %s"), *Vars);
			}
		}
	}

	TickLocomotionFeel(DeltaSeconds);

	// the cut-scene runs on world time, like the cast it films; it cuts in at once and eases out
	if (CineTime >= 0.f)
	{
		CineTime += DeltaSeconds;
		CineWeight = 1.f;
		if (CineTime > CineImpact + 0.45f)
		{
			CineTime = -1.f;
		}
	}
	else if (CineWeight > 0.f)
	{
		CineWeight = FMath::Max(0.f, CineWeight - FMath::Min(float(FApp::GetDeltaTime()), 0.05f) / 0.4f);
	}
	KickTime += FMath::Min(float(FApp::GetDeltaTime()), 0.05f);

	// camera punch / shake / glow run on undilated app time (a hit-stop must not freeze or stretch the camera)
	TickCameraPunch(FMath::Min(float(FApp::GetDeltaTime()), 0.1f));

	// Blend toward the zoom target (plus any Astra arm push). The spring arm still shortens itself on wall hits.
	const float ArmTarget = DesiredCameraDistance + ArmOffset;
	if (!FMath::IsNearlyEqual(CameraBoom->TargetArmLength, ArmTarget, 0.5f))
	{
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, ArmTarget,
			DeltaSeconds, ArmOffset != 0.f ? CameraZoomInterpSpeed * 2.f : CameraZoomInterpSpeed);
	}
}

void ANagaraCharacter::AddCameraPunch(float FOVKick, float InTime, float OutTime, float ArmPush, float ShakeAmplitude, float ShakeDuration, float ShakeFrequency)
{
	// the player's Camera Shake setting scales every punch and shake; Reduce Motion makes it 0 (accessibility)
	if (const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get())
	{
		const float K = Settings->GetEffectiveCameraShake();
		FOVKick *= K; ArmPush *= K; ShakeAmplitude *= K;
	}
	// a stronger punch replaces a weaker one in progress; a weaker one never cuts a stronger one short
	const float Current = PunchFOV * NagaraAstra::PunchEnvelope(PunchTime, PunchIn, PunchOut);
	if (FMath::Abs(FOVKick) >= FMath::Abs(Current) || FMath::Abs(ArmPush) > FMath::Abs(PunchArm))
	{
		PunchFOV = FMath::Clamp(FOVKick, -MaxFOVPunch, MaxFOVPunch);
		PunchArm = ArmPush;
		PunchIn = FMath::Max(InTime, 0.01f);
		PunchOut = FMath::Max(OutTime, 0.01f);
		PunchTime = 0.f;
	}
	const float ShakeNow = ShakeDur > 0.f ? ShakeAmp * FMath::Square(1.f - FMath::Clamp(ShakeTime / ShakeDur, 0.f, 1.f)) : 0.f;
	if (ShakeAmplitude > ShakeNow && ShakeDuration > 0.f)
	{
		ShakeAmp = FMath::Min(ShakeAmplitude, MaxShakeOffset);
		ShakeDur = ShakeDuration;
		ShakeHz = FMath::Max(ShakeFrequency, 1.f);
		ShakeTime = 0.f;
	}
}

void ANagaraCharacter::AddCameraKick(const FRotator& Kick)
{
	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	CameraKick = Kick * (Settings ? Settings->GetEffectiveCameraShake() : 1.f);
	KickTime = 0.f;
}

static TAutoConsoleVariable<int32> CVarAstraCine(TEXT("nagara.AstraCine"), 1, TEXT("1 = the Storm plays its short cut-scene; 0 = the camera stays behind the hero"));

bool ANagaraCharacter::StartAstraCine(const FVector& Aim, float ImpactDelay)
{
	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	if (!IsPlayerControlled() || CVarAstraCine.GetValueOnGameThread() == 0 || (Settings && Settings->bReduceMotion))
	{
		return false;
	}
	CineFeet = GetActorLocation() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
	CineAim = Aim.GetSafeNormal2D();
	CineImpact = ImpactDelay;
	CineTime = 0.f;
	return true;
}

void ANagaraCharacter::StopAstraCine()
{
	CineTime = -1.f;
}

void ANagaraCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);

	// the kick: out fast, back past the middle, settled in about half a second
	if (KickTime < 1.f)
	{
		OutResult.Rotation += CameraKick * (FMath::Sin(KickTime * 15.f) * FMath::Exp(-KickTime * 6.f) * 1.6f);
	}
	if (CineWeight <= 0.f)
	{
		return;
	}

	// three shots, hard cuts between them: from the ground up at the gathering; from above, over the raised sword, the seal turning
	// below; from the side, low and wide, for the slam. Offsets: forward, right, up (cm) from where the cast began.
	struct FShot { FVector From, To, Look; float Roll, FOV; };
	static const FShot Shots[] = {
		{ FVector(250.f, 105.f, 28.f),    FVector(195.f, 80.f, 40.f),    FVector(0.f, 0.f, 175.f),  -7.f, 62.f },
		{ FVector(-270.f, -120.f, 560.f), FVector(-210.f, -95.f, 640.f), FVector(60.f, 0.f, 120.f),  5.f, 78.f },
		// Keep the slam above waist-high foreground props such as the non-blocking start stash.
		{ FVector(250.f, 520.f, 152.f),   FVector(230.f, 470.f, 128.f),  FVector(30.f, 0.f, 120.f),  -4.f, 80.f } };
	const float Cut1 = CineImpact * 0.46f, Cut2 = CineImpact * 0.84f, End = CineImpact + 0.45f;
	const float T = CineTime < 0.f ? End : CineTime;
	const int32 i = T < Cut1 ? 0 : T < Cut2 ? 1 : 2;
	const float U = FMath::Clamp(i == 0 ? T / Cut1 : i == 1 ? (T - Cut1) / (Cut2 - Cut1) : (T - Cut2) / (End - Cut2), 0.f, 1.f);
	const FVector Right(-CineAim.Y, CineAim.X, 0.f);
	auto Place = [&](const FVector& O) { return CineFeet + CineAim * O.X + Right * O.Y + FVector(0.f, 0.f, O.Z); };
	const FVector Look = Place(Shots[i].Look);
	FVector Eye = Place(FMath::Lerp(Shots[i].From, Shots[i].To, FMath::SmoothStep(0.f, 1.f, U)));

	// never behind a wall or under a slope
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, Look, Eye, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(14.f), FCollisionQueryParams(SCENE_QUERY_STAT(NagaraCine), false, this)))
	{
		Eye = Hit.Location;
	}
	FRotator Rot = (Look - Eye).Rotation();
	Rot.Roll = Shots[i].Roll;
	Eye += Rot.RotateVector(FollowCamera->GetRelativeLocation() - BaseCameraLocation); // the shake lives on the player's camera

	const float W = FMath::SmoothStep(0.f, 1.f, CineWeight);
	OutResult.Location = FMath::Lerp(OutResult.Location, Eye, W);
	OutResult.Rotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), Rot.Quaternion(), W).Rotator();
	OutResult.FOV = FMath::Lerp(OutResult.FOV, Shots[i].FOV + (OutResult.FOV - BaseFOV), W);

	// the sky closes over until the blow
	FPostProcessSettings& PP = OutResult.PostProcessSettings;
	const float Dark = W * (T < CineImpact ? FMath::SmoothStep(0.f, 1.f, T / Cut1) : FMath::Clamp(1.f - (T - CineImpact) / 0.2f, 0.f, 1.f));
	PP.bOverride_ColorGain = true;
	PP.ColorGain = FMath::Lerp(FVector4(1, 1, 1, 1), FVector4(0.6, 0.74, 0.7, 1), Dark);
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = FMath::Lerp(0.4f, 1.1f, Dark);
	OutResult.PostProcessBlendWeight = 1.f;
}

void ANagaraCharacter::PlayImpactFrame(float Duration)
{
	if (Duration <= 0.f || !FollowCamera)
	{
		return;
	}
	// a full-screen flash: off with Reduce Motion (accessibility)
	if (const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get(); Settings && Settings->bReduceMotion)
	{
		return;
	}
	ImpactFrameLeft = FMath::Max(ImpactFrameLeft, Duration);
}

void ANagaraCharacter::AddAstraGlow(float Intensity)
{
	AstraGlow = FMath::Max(AstraGlow, Intensity);
}

void ANagaraCharacter::TickCameraPunch(float Dt)
{
	// FOV kick and arm push share one eased envelope
	PunchTime += Dt;
	const float Env = NagaraAstra::PunchEnvelope(PunchTime, PunchIn, PunchOut);
	if (Env > 0.f || bFOVApplied)
	{
		FollowCamera->SetFieldOfView(BaseFOV + PunchFOV * Env);
		bFOVApplied = Env > 0.f;
	}
	ArmOffset = PunchArm * Env;

	// shake: smooth noise, amplitude decays quadratically to exactly zero
	FVector Offset = FVector::ZeroVector;
	float Roll = 0.f;
	if (ShakeDur > 0.f && ShakeTime < ShakeDur)
	{
		ShakeTime += Dt;
		const float Decay = FMath::Square(1.f - FMath::Clamp(ShakeTime / ShakeDur, 0.f, 1.f));
		const float X = ShakeSeed + ShakeTime * ShakeHz;
		Offset = FVector(0.f, FMath::PerlinNoise1D(X), FMath::PerlinNoise1D(X + 37.3f)) * (ShakeAmp * Decay);
		Roll = FMath::PerlinNoise1D(X + 71.9f) * ShakeAmp * Decay * 0.08f;
	}
	const bool bShaking = !Offset.IsZero() || Roll != 0.f;
	if (bShaking || bShakeApplied)
	{
		FollowCamera->SetRelativeLocationAndRotation(BaseCameraLocation + Offset, BaseCameraRotation + FRotator(0.f, 0.f, Roll));
		bShakeApplied = bShaking;
	}

	// impact frame: the camera goes black and white with hard contrast for a beat, then its own colour settings come back
	if (ImpactFrameLeft > 0.f || bImpactFrameApplied)
	{
		ImpactFrameLeft = FMath::Max(0.f, ImpactFrameLeft - Dt);
		const bool bOn = ImpactFrameLeft > 0.f;
		if (bOn != bImpactFrameApplied)
		{
			FPostProcessSettings& PP = FollowCamera->PostProcessSettings;
			if (bOn)
			{
				bSavedSatOverride = PP.bOverride_ColorSaturation;
				bSavedContrastOverride = PP.bOverride_ColorContrast;
				SavedSaturation = PP.ColorSaturation;
				SavedContrast = PP.ColorContrast;
				PP.bOverride_ColorSaturation = true;
				PP.ColorSaturation = FVector4(0.0, 0.0, 0.0, 1.0);
				PP.bOverride_ColorContrast = true;
				PP.ColorContrast = FVector4(1.5, 1.5, 1.5, 1.0);
			}
			else
			{
				PP.bOverride_ColorSaturation = bSavedSatOverride;
				PP.bOverride_ColorContrast = bSavedContrastOverride;
				PP.ColorSaturation = SavedSaturation;
				PP.ColorContrast = SavedContrast;
			}
			bImpactFrameApplied = bOn;
		}
	}

	// eye / forehead glow hook
	if (AstraGlow > 0.f)
	{
		AstraGlow = FMath::Max(0.f, AstraGlow - Dt * AstraGlowFadeRate * FMath::Max(AstraGlow, 0.4f));
	}
	if (!FMath::IsNearlyEqual(AstraGlow, AppliedGlow, 0.01f))
	{
		AppliedGlow = AstraGlow;
		TArray<UMeshComponent*> Prims;
		GetComponents(Prims);
		for (UMeshComponent* Prim : Prims)
		{
			if (Prim->ComponentHasTag(TEXT("NagaraAstraGlow")))
			{
				Prim->SetScalarParameterValueOnMaterials(TEXT("AstraGlow"), AstraGlow);
			}
		}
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

		// Combat
		if (LightAttackAction)
		{
			EnhancedInputComponent->BindAction(LightAttackAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoLightAttack);
		}
		if (HeavyAttackAction)
		{
			EnhancedInputComponent->BindAction(HeavyAttackAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoHeavyAttackStart);
			EnhancedInputComponent->BindAction(HeavyAttackAction, ETriggerEvent::Completed, this, &ANagaraCharacter::DoHeavyAttackEnd);
			EnhancedInputComponent->BindAction(HeavyAttackAction, ETriggerEvent::Canceled, this, &ANagaraCharacter::DoHeavyAttackEnd);
		}
		if (BlockAction)
		{
			EnhancedInputComponent->BindAction(BlockAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoBlockStart);
			EnhancedInputComponent->BindAction(BlockAction, ETriggerEvent::Completed, this, &ANagaraCharacter::DoBlockEnd);
			EnhancedInputComponent->BindAction(BlockAction, ETriggerEvent::Canceled, this, &ANagaraCharacter::DoBlockEnd);
		}
		if (DodgeAction)
		{
			EnhancedInputComponent->BindAction(DodgeAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoDodge);
		}
		if (AstraAction)
		{
			EnhancedInputComponent->BindAction(AstraAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoAstra);
		}
		if (AstraVajraBreakerAction)
		{
			EnhancedInputComponent->BindAction(AstraVajraBreakerAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoAstraVajraBreaker);
		}
		if (AstraSerpentsReachAction)
		{
			EnhancedInputComponent->BindAction(AstraSerpentsReachAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoAstraSerpentsReach);
		}
		if (AstraDivineBastionAction)
		{
			EnhancedInputComponent->BindAction(AstraDivineBastionAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoAstraDivineBastion);
		}
		if (AstraVajraStormAction)
		{
			EnhancedInputComponent->BindAction(AstraVajraStormAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoAstraVajraStorm);
		}
		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoInteract);
		}
		if (PauseAction)
		{
			EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoTogglePause);
		}
		if (LockOnAction)
		{
			EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Started, this, &ANagaraCharacter::DoToggleLock);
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
	if (IsFullMapOpen())
	{
		return; // the right stick moves the full map instead
	}
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	ApplyLook(LookAxisVector.X, LookAxisVector.Y, GamepadLookSensitivity);
}

void ANagaraCharacter::MouseLook(const FInputActionValue& Value)
{
	if (IsFullMapOpen())
	{
		return; // the mouse drags the full map instead
	}
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	ApplyLook(LookAxisVector.X, LookAxisVector.Y, MouseLookSensitivity);
}

void ANagaraCharacter::Zoom(const FInputActionValue& Value)
{
	if (IsFullMapOpen())
	{
		return; // the wheel zooms the full map instead
	}
	DoZoom(Value.Get<float>());
}

bool ANagaraCharacter::IsFullMapOpen() const
{
	const ANagaraPlayerController* PC = Cast<ANagaraPlayerController>(GetController());
	return PC && PC->IsFullMapOpen();
}

void ANagaraCharacter::ApplyLook(float Yaw, float Pitch, float Sensitivity)
{
	// while hard-locked the camera belongs to the lock (no free look)
	if (GetController() != nullptr && !(Combat && Combat->IsHardLocked()))
	{
		AddControllerYawInput(Yaw * Sensitivity);
		AddControllerPitchInput(Pitch * Sensitivity * (bInvertLookY ? -1.f : 1.f));
	}
}

void ANagaraCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr && !Combat->BlocksMovementInput())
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

// ------------------------------------------------------------------ combat routing

// the mouse buttons drag the full map while it is open, so they do not attack or block then
void ANagaraCharacter::DoLightAttack() { if (!IsFullMapOpen()) { Combat->LightAttack(); } }
void ANagaraCharacter::DoHeavyAttackStart() { Combat->HeavyAttackStart(); }
void ANagaraCharacter::DoHeavyAttackEnd() { Combat->HeavyAttackEnd(); }
void ANagaraCharacter::DoBlockStart() { if (!IsFullMapOpen()) { Combat->BlockStart(); } }
void ANagaraCharacter::DoBlockEnd() { Combat->BlockEnd(); }
void ANagaraCharacter::DoDodge() { Combat->Dodge(); }
void ANagaraCharacter::DoAstra() { Combat->Astra(); }
void ANagaraCharacter::DoAstraSlot(int32 Slot)
{
	// the D-pad walks the full map's list while it is open
	if (!IsFullMapOpen() && Slot >= 0 && Slot < int32(ENagaraAstraType::Count))
	{
		Combat->CastAstra(ENagaraAstraType(Slot));
	}
}

void ANagaraCharacter::DoAttackTrace(FName DamageSourceBone) { Combat->HandleAttackTrace(); }
void ANagaraCharacter::CheckCombo() { Combat->HandleCheckCombo(); }
void ANagaraCharacter::CheckChargedAttack() { Combat->HandleCheckChargedAttack(); }

void ANagaraCharacter::ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	FNagaraHit Hit;
	Hit.Damage = Damage;
	Hit.Knockback = DamageImpulse.Size2D();
	Hit.Instigator = DamageCauser;
	Hit.Origin = DamageCauser ? DamageCauser->GetActorLocation() : DamageLocation;
	Hit.ImpactPoint = DamageLocation;
	Combat->ReceiveHit(Hit);
}

ENagaraHitResult ANagaraCharacter::ReceiveCombatHit(const FNagaraHit& Hit)
{
	return Combat->ReceiveHit(Hit);
}

void ANagaraCharacter::ForceStagger(float Duration, AActor* Source)
{
	Combat->ForceStagger(Duration, Source);
}

bool ANagaraCharacter::IsCombatAlive() const
{
	return Combat->IsAlive();
}

bool ANagaraCharacter::CanJumpInternal_Implementation() const
{
	const ENagaraCombatState S = Combat->GetState();
	return Super::CanJumpInternal_Implementation() && (S == ENagaraCombatState::Idle || S == ENagaraCombatState::Blocking);
}

// ---------------------------------------------------------------- humanized locomotion feel

void ANagaraCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	// the movement component has not zeroed the vertical speed yet; FallSpeedZ is the last falling frame as a backup
	const float Impact = FMath::Max(-GetVelocity().Z, -FallSpeedZ);
	if (Impact > LandSpeedSoft)
	{
		const float Alpha = FMath::Clamp((Impact - LandSpeedSoft) / FMath::Max(LandSpeedHard - LandSpeedSoft, 1.f), 0.f, 1.f);
		LandDipTarget = FMath::Lerp(LandDipMin, LandDipMax, Alpha);
		LandTime = 0.f;
	}
	FallSpeedZ = 0.f;
}

void ANagaraCharacter::TickLocomotionFeel(float DeltaSeconds)
{
	USkeletalMeshComponent* M = GetMesh();
	if (!M || DeltaSeconds <= 0.f)
	{
		return;
	}
	if (!bMeshBaseCaptured)
	{
		MeshBaseLocation = M->GetRelativeLocation();
		MeshBaseRotation = M->GetRelativeRotation().Quaternion();
		LastFeelVelocity = GetVelocity();
		LastFeelYaw = GetActorRotation().Yaw;
		bMeshBaseCaptured = true;
	}
	if (M->IsSimulatingPhysics())
	{
		return; // ragdoll owns the mesh
	}
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const FVector Vel = GetVelocity();
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);

	float TargetRoll = 0.f;
	float TargetPitch = 0.f;
	if (bLocomotionFeel && Move && Move->IsMovingOnGround())
	{
		// lean into the turn by the centripetal acceleration (speed x turn rate), and forward/back by the speed change
		const float Yaw = GetActorRotation().Yaw;
		const float YawRate = FMath::FindDeltaAngleDegrees(LastFeelYaw, Yaw) / Dt;
		const float Centripetal = Vel.Size2D() * FMath::DegreesToRadians(YawRate);
		const FVector LocalAccel = GetActorTransform().InverseTransformVectorNoScale((Vel - LastFeelVelocity) / Dt);
		TargetRoll = FMath::Clamp(Centripetal / LeanFullAcceleration, -1.f, 1.f) * MaxLeanRoll;
		TargetPitch = FMath::Clamp(LocalAccel.X / LeanFullAcceleration, -1.f, 1.f) * MaxLeanPitch;
	}
	if (Move && Move->IsFalling())
	{
		FallSpeedZ = FMath::Min(FallSpeedZ, Vel.Z);
	}
	LastFeelVelocity = Vel;
	LastFeelYaw = GetActorRotation().Yaw;
	LeanRoll = FMath::FInterpTo(LeanRoll, TargetRoll, Dt, LeanInterpSpeed);
	LeanPitch = FMath::FInterpTo(LeanPitch, TargetPitch, Dt, LeanInterpSpeed);

	// landing compression: eased-out dip over the first quarter, smoothstep recovery over the rest
	CurrentLandDip = 0.f;
	if (LandTime >= 0.f)
	{
		LandTime += Dt;
		const float T = LandTime / LandDuration;
		if (T >= 1.f || !bLocomotionFeel)
		{
			LandTime = -1.f;
		}
		else
		{
			const float Curve = T < 0.25f ? FMath::Sin(T / 0.25f * HALF_PI) : 1.f - FMath::SmoothStep(0.f, 1.f, (T - 0.25f) / 0.75f);
			CurrentLandDip = LandDipTarget * Curve;
		}
	}

	// tilt the mesh about its feet (the mesh origin): up vector leans toward the turn / the acceleration
	const FVector Up = FVector(FMath::Tan(FMath::DegreesToRadians(LeanPitch + CurrentLandDip * 0.35f)),
		FMath::Tan(FMath::DegreesToRadians(LeanRoll)), 1.f).GetSafeNormal();
	const FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, Up);
	M->SetRelativeLocationAndRotation(MeshBaseLocation - FVector(0.f, 0.f, CurrentLandDip), Tilt * MeshBaseRotation);
}

void ANagaraCharacter::RegisterNearbyInteractable(ANagaraInteractable* Item)
{
	if (Item)
	{
		NearbyInteractables.AddUnique(Item);
	}
}

void ANagaraCharacter::UnregisterNearbyInteractable(ANagaraInteractable* Item)
{
	NearbyInteractables.RemoveAll([Item](const TWeakObjectPtr<ANagaraInteractable>& W)
	{
		return !W.IsValid() || W.Get() == Item;
	});
}

ANagaraInteractable* ANagaraCharacter::GetNearestInteractable() const
{
	ANagaraInteractable* Best = nullptr;
	float BestDistSq = MAX_FLT;
	const FVector Me = GetActorLocation();
	for (const TWeakObjectPtr<ANagaraInteractable>& W : NearbyInteractables)
	{
		ANagaraInteractable* Item = W.Get();
		if (!Item || !Item->CanInteractNow())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Me, Item->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Item;
		}
	}
	return Best;
}

void ANagaraCharacter::DoToggleLock()
{
	if (Combat && !IsFullMapOpen())
	{
		Combat->ToggleHardLock();
	}
}

void ANagaraCharacter::DoInteract()
{
	if (ANagaraInteractable* Item = GetNearestInteractable())
	{
		Item->Interact(this);
	}
}

void ANagaraCharacter::DoTogglePause()
{
	if (ANagaraPlayerController* PC = Cast<ANagaraPlayerController>(GetController()))
	{
		PC->TogglePause();
	}
}
