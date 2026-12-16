// Copyright Epic Games, Inc. All Rights Reserved.
// NAGARA: extended with GTA-style camera tuning, sprint, zoom and per-device look sensitivity.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "NagaraMovementTuning.h"
#include "CombatAttacker.h"
#include "CombatDamageable.h"
#include "NagaraCombatTarget.h"
#include "NagaraCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UNagaraCombatComponent;
class ANagaraInteractable;
class UStaticMeshComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  The NAGARA player character.
 *  GTA-style follow camera (spring arm with position lag and wall collision),
 *  analog walk/jog, sprint (held input on PC/gamepad, stick-hold on touch) and camera zoom.
 */
UCLASS(abstract)
class ANagaraCharacter : public ACharacter, public ICombatAttacker, public ICombatDamageable, public INagaraCombatTarget
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Sword combat, defence, health and Astra */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNagaraCombatComponent> Combat;

	/** Placeholder sword held in the right hand (mesh and offset set in the Blueprint) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Sword;

	/** Gold guard disc shown while blocking */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> GuardShield;

protected:

	/** Light attack (LMB / X) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* LightAttackAction;

	/** Heavy attack, hold to charge (F / Y) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* HeavyAttackAction;

	/** Block, hold (RMB / LT) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* BlockAction;

	/** Dodge (Left Ctrl / B) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* DodgeAction;

	/** Astra ability: casts the selected Astra (E / RB) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* AstraAction;

	/** Vajra Breaker (1 / D-pad up) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* AstraVajraBreakerAction;

	/** Serpent's Reach (2 / D-pad right) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* AstraSerpentsReachAction;

	/** Divine Bastion (3 / D-pad down) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* AstraDivineBastionAction;

	/** Vajra Storm, the ultimate (4 / D-pad left) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* AstraVajraStormAction;


	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action (gamepad) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	/** Sprint Input Action (hold) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* SprintAction;

	/** Camera Zoom Input Action (axis, e.g. mouse wheel) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ZoomAction;

	/** Interact Input Action (R / gamepad Y) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* InteractAction = nullptr;

	/** Pause Input Action (Esc / gamepad Menu) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* PauseAction = nullptr;

	/** Hard target lock toggle (middle mouse / right stick click) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LockOnAction = nullptr;

	// ---------------- Movement ----------------

	/** Speeds and sprint behaviour */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement")
	FNagaraMovementTuning MovementTuning;

	/** If true, holding the stick at full tilt starts a sprint. Set automatically when touch controls are active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Sprint")
	bool bAutoSprintFromStick = false;

	// ---------------- Camera ----------------

	/** Default distance from the character to the camera (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera", meta=(ClampMin=50, Units="cm"))
	float DefaultCameraDistance = 350.f;

	/** Closest allowed zoom (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera", meta=(ClampMin=50, Units="cm"))
	float MinCameraDistance = 200.f;

	/** Farthest allowed zoom (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera", meta=(ClampMin=50, Units="cm"))
	float MaxCameraDistance = 550.f;

	/** Distance change per zoom input step (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera", meta=(ClampMin=0, Units="cm"))
	float CameraZoomStep = 40.f;

	/** How quickly the camera distance blends to a new zoom target */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera", meta=(ClampMin=0))
	float CameraZoomInterpSpeed = 8.f;

	// ---------------- Look sensitivity ----------------

	/** Multiplier for touch-drag look (UI calls DoLook) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Sensitivity", meta=(ClampMin=0))
	float TouchLookSensitivity = 1.f;

	/** Multiplier for mouse look */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Sensitivity", meta=(ClampMin=0))
	float MouseLookSensitivity = 1.f;

	/** Multiplier for gamepad stick look */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Sensitivity", meta=(ClampMin=0))
	float GamepadLookSensitivity = 1.f;

	/** Inverts vertical look on all devices */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Sensitivity")
	bool bInvertLookY = false;

	// ---------------- Astra feel ----------------

	/** Largest FOV change a punch may add (deg), and the camera offset cap for shakes (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Punch", meta=(ClampMin=0))
	float MaxFOVPunch = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Punch", meta=(ClampMin=0, Units="cm"))
	float MaxShakeOffset = 30.f;

	/** How fast the eye / forehead glow fades (1/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Punch", meta=(ClampMin=0.1))
	float AstraGlowFadeRate = 2.5f;

public:

	/** Constructor */
	ANagaraCharacter();

	virtual void Tick(float DeltaSeconds) override;

	/** True while sprinting */
	UFUNCTION(BlueprintPure, Category="Movement")
	bool IsSprinting() const { return bIsSprinting; }

	/** Current target camera distance (cm) */
	UFUNCTION(BlueprintPure, Category="Camera")
	float GetDesiredCameraDistance() const { return DesiredCameraDistance; }

protected:

	virtual void BeginPlay() override;

	virtual void NotifyControllerChanged() override;

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for gamepad looking input */
	void Look(const FInputActionValue& Value);

	/** Called for mouse looking input */
	void MouseLook(const FInputActionValue& Value);

	/** Called for zoom input */
	void Zoom(const FInputActionValue& Value);

	/** True while the player has the full map open (Tab): the mouse and wheel then work the map, not the camera */
	bool IsFullMapOpen() const;

	/** Applies look input after sensitivity has been chosen */
	void ApplyLook(float Yaw, float Pitch, float Sensitivity);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from UI interfaces (touch). Uses TouchLookSensitivity. */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	/** Starts a held sprint (input or UI button) */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoSprintStart();

	/** Ends a held sprint (input or UI button) */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoSprintEnd();

	/** Zooms the camera; positive = closer */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoZoom(float Amount);

	// Combat entry points (keyboard, gamepad and future touch UI all route through these)
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoLightAttack();
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoHeavyAttackStart();
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoHeavyAttackEnd();
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoBlockStart();
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoBlockEnd();
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoDodge();
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoAstra();
	/** Casts Astra slot 0..3 (keys 1-4, D-pad, touch buttons) */
	UFUNCTION(BlueprintCallable, Category="Input|Combat") virtual void DoAstraSlot(int32 Slot);
	void DoAstraVajraBreaker() { DoAstraSlot(0); }
	void DoAstraSerpentsReach() { DoAstraSlot(1); }
	void DoAstraDivineBastion() { DoAstraSlot(2); }
	void DoAstraVajraStorm() { DoAstraSlot(3); }

	/**
	 *  Eased camera punch: FOV kick (rises over InTime, eases back over OutTime), spring-arm push, and a decaying
	 *  noise shake. Overlapping punches combine by taking the stronger one. Time-based, so frame-rate independent.
	 */
	void AddCameraPunch(float FOVKick, float InTime, float OutTime, float ArmPush, float ShakeAmplitude, float ShakeDuration, float ShakeFrequency);

	/** A push on the camera's angle that swings back and settles (degrees). Scaled by the Camera Shake setting. */
	void AddCameraKick(const FRotator& Kick);

	/** The Storm's three-shot cut-scene, timed to a cast that lands at ImpactDelay. False = off (Reduce Motion, not the player). */
	bool StartAstraCine(const FVector& Aim, float ImpactDelay);
	void StopAstraCine();

	/** 0 = the player's camera, 1 = the cut-scene's (the HUD steps aside for it) */
	/** Feet that have touched down while moving (the footstep sound counts them) */
	int32 FootSteps = 0;
	int32 SeenLocks[2] = {};

	float GetAstraCineWeight() const { return CineWeight; }

	virtual void CalcCamera(float DeltaTime, struct FMinimalViewInfo& OutResult) override;

	/** Black-and-white impact frame (a finisher's blow) for Duration seconds of real time; nothing with Reduce Motion on */
	void PlayImpactFrame(float Duration);

	/** True while the impact frame is on screen (runtime checks) */
	bool IsImpactFrameOn() const { return bImpactFrameApplied; }

	/** Eye / forehead glow: sets the "AstraGlow" scalar on components tagged NagaraAstraGlow, then fades */
	void AddAstraGlow(float Intensity);

	UFUNCTION(BlueprintPure, Category="Combat") float GetAstraGlow() const { return AstraGlow; }

	// ICombatAttacker (template montage notifies)
	virtual void DoAttackTrace(FName DamageSourceBone) override;
	virtual void CheckCombo() override;
	virtual void CheckChargedAttack() override;

	// ICombatDamageable (template enemies and hazards)
	virtual void ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse) override;
	virtual void HandleDeath() override {}
	virtual void ApplyHealing(float Healing, AActor* Healer) override {}
	virtual void NotifyDanger(const FVector& DangerLocation, AActor* DangerSource) override {}

	// INagaraCombatTarget
	virtual ENagaraHitResult ReceiveCombatHit(const FNagaraHit& Hit) override;
	virtual void ForceStagger(float Duration, AActor* Source) override;
	virtual bool IsCombatAlive() const override;

	/** Combat component (never null) */
	UNagaraCombatComponent* GetCombat() const { return Combat; }

	UFUNCTION(BlueprintCallable, Category="Input|Interact")
	virtual void DoInteract();

	/** Toggles the hard target lock */
	UFUNCTION(BlueprintCallable, Category="Input|Combat")
	void DoToggleLock();

	UFUNCTION(BlueprintCallable, Category="Input|UI")
	virtual void DoTogglePause();

	void RegisterNearbyInteractable(ANagaraInteractable* Item);
	void UnregisterNearbyInteractable(ANagaraInteractable* Item);
	ANagaraInteractable* GetNearestInteractable() const;

	/** Sword mesh component (may have no mesh) */
	UStaticMeshComponent* GetSword() const { return Sword; }

	/** True while the sword mesh is held in weapon_r (false while sheathed on the back) */
	bool IsSwordInHand() const { return bSwordInHand; }

	/** Slides EW_Sword along its blade axis so the middle of the grip (mesh x = -8 cm) sits in the fist instead of the
	 *  crossguard's lower edge (mesh origin). Applied in BeginPlay on top of the Blueprint's attach rotation. (Grok Bot) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Sword", meta=(Units="cm"))
	float SwordGripSlide = 0.f;   // 0 for the placeholder sword (its origin is the grip centre); was 8 for EW_Sword

	/** Sword on the back at rest: the grip's position relative to the spine_03 bone, in body axes (forward, right, up), cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Sword", meta=(Units="cm"))
	FVector SwordBackLocation = FVector(-12.f, 0.f, 30.f);
	/** How far the blade leans back from straight down, deg (the Meshy reference: grip high on the back, blade down and back) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Sword", meta=(Units="deg", ClampMin=0, ClampMax=60))
	float SwordBackTiltDeg = 20.f;

	/** Grip position in the drawn hand, relative to hand_r, in body axes (forward, right, up), cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Sword", meta=(Units="cm"))
	FVector SwordHandLocation = FVector(0.f, 0.f, 0.f);

	/** The sword stays in hand this long after the last attack or guard, then goes back on the back, s */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Sword", meta=(Units="s", ClampMin=0))
	float SwordSheatheDelay = 4.5f;

	void UpdateSwordAttach(float DeltaSeconds);
	void AttachSwordToBack();
	void AttachSwordToHand();
	bool bSwordInHand = false;
	float SwordIdleTime = 0.f;

	/** Roll of the sword about its blade axis after the Blueprint rotation (edge alignment with the knuckles) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Sword", meta=(Units="deg"))
	float SwordGripRoll = 0.f;

public:

	// ---- humanized locomotion feel (Grok Bot, 2026-11-17). Procedural, layered on top of the anim blueprint: the mesh
	// leans into turns and accelerations around its feet, and dips on landing in proportion to the fall speed.

	/** Master switch for lean and landing compression */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel")
	bool bLocomotionFeel = true;

	/** Largest sideways lean into a turn (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0, ClampMax=20, Units="deg"))
	float MaxLeanRoll = 6.f;

	/** Largest forward/back lean when speeding up or braking (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0, ClampMax=20, Units="deg"))
	float MaxLeanPitch = 4.f;

	/** Acceleration (turn or speed change) that gives the full lean (cm/s^2) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=1))
	float LeanFullAcceleration = 1800.f;

	/** How fast the lean eases toward its target (higher = quicker) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0.1))
	float LeanInterpSpeed = 6.f;

	/** Landing dip for a soft landing / a hard landing (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0, Units="cm"))
	float LandDipMin = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0, Units="cm"))
	float LandDipMax = 12.f;

	/** Fall speeds mapped to LandDipMin..LandDipMax (cm/s); below the first there is no dip */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0, Units="cm/s"))
	float LandSpeedSoft = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0, Units="cm/s"))
	float LandSpeedHard = 1100.f;

	/** Whole landing compression: quick eased dip, then a smooth recovery (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Feel", meta=(ClampMin=0.05, Units="s"))
	float LandDuration = 0.34f;

	virtual void Landed(const FHitResult& Hit) override;

	/** Current procedural landing dip (cm, >= 0) and lean (deg), for tests and debugging */
	float GetLandDip() const { return CurrentLandDip; }
	float GetLeanRoll() const { return LeanRoll; }
	float GetLeanPitch() const { return LeanPitch; }

protected:

	virtual bool CanJumpInternal_Implementation() const override;

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

private:

	bool bSprintHeld = false;
	bool bIsSprinting = false;
	float SprintHoldTimer = 0.f;
	float DesiredCameraDistance = 350.f;

	void TickCameraPunch(float DeltaSeconds);

	FRotator CameraKick = FRotator::ZeroRotator;
	float KickTime = 10.f;
	FVector CineFeet = FVector::ZeroVector, CineAim = FVector::ForwardVector;
	float CineTime = -1.f;     // world seconds since the cast; < 0 = not running
	float CineImpact = 0.68f;
	float CineWeight = 0.f;

	// impact frame: seconds left, and the camera's own colour settings to put back
	float ImpactFrameLeft = 0.f;
	bool bImpactFrameApplied = false;
	bool bSavedSatOverride = false;
	bool bSavedContrastOverride = false;
	FVector4 SavedSaturation = FVector4(1, 1, 1, 1);
	FVector4 SavedContrast = FVector4(1, 1, 1, 1);

	// camera punch state
	float BaseFOV = 90.f;
	FVector BaseCameraLocation = FVector::ZeroVector;
	FRotator BaseCameraRotation = FRotator::ZeroRotator;
	bool bShakeApplied = false;
	bool bFOVApplied = false;
	float PunchTime = 0.f;
	float PunchFOV = 0.f;
	float PunchArm = 0.f;
	float PunchIn = 0.06f;
	float PunchOut = 0.4f;
	float ShakeTime = 0.f;
	float ShakeAmp = 0.f;
	float ShakeDur = 0.f;
	float ShakeHz = 18.f;
	float ShakeSeed = 0.f;
	float ArmOffset = 0.f;

	float AstraGlow = 0.f;
	float AppliedGlow = -1.f;

	// locomotion feel state
	void TickLocomotionFeel(float DeltaSeconds);
	bool bMeshBaseCaptured = false;
	FVector MeshBaseLocation = FVector::ZeroVector;
	FQuat MeshBaseRotation = FQuat::Identity;
	FVector LastFeelVelocity = FVector::ZeroVector;
	float LastFeelYaw = 0.f;
	float LeanRoll = 0.f;
	float LeanPitch = 0.f;
	float FallSpeedZ = 0.f;
	float LandTime = -1.f;
	TArray<TWeakObjectPtr<ANagaraInteractable>> NearbyInteractables;

	float LandDipTarget = 0.f;
	float CurrentLandDip = 0.f;
};
