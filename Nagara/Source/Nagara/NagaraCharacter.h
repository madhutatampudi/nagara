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

	/** Astra ability (E / RB) */
	UPROPERTY(EditAnywhere, Category="Input|Combat")
	UInputAction* AstraAction;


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
};
