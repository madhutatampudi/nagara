// NAGARA - movement tuning data and pure sprint logic (kept free of actors so it can be unit tested).

#pragma once

#include "CoreMinimal.h"
#include "NagaraMovementTuning.generated.h"

/**
 *  Tunable movement values for the player character.
 *  Walk vs jog comes from analog stick tilt: Character Movement scales speed by input magnitude,
 *  so a light tilt walks and a full tilt jogs at JogSpeed. Sprint raises the cap to SprintSpeed.
 */
USTRUCT(BlueprintType)
struct FNagaraMovementTuning
{
	GENERATED_BODY()

	/** Top speed at full stick tilt when not sprinting (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement", meta=(ClampMin=0, Units="cm/s"))
	float JogSpeed = 450.f;

	/** Top speed while sprinting (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement", meta=(ClampMin=0, Units="cm/s"))
	float SprintSpeed = 700.f;

	/** Minimum speed for very light stick tilt (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement", meta=(ClampMin=0, Units="cm/s"))
	float MinAnalogSpeed = 60.f;

	/** Below this tilt the player is considered not moving; held sprint does nothing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Sprint", meta=(ClampMin=0, ClampMax=1))
	float MovingTiltThreshold = 0.1f;

	/** Touch auto-sprint: stick tilt needed to start the auto-sprint timer */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Sprint", meta=(ClampMin=0, ClampMax=1))
	float AutoSprintTiltThreshold = 0.95f;

	/** Touch auto-sprint: how long the stick must stay at full tilt before sprinting (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Sprint", meta=(ClampMin=0, Units="s"))
	float AutoSprintHoldTime = 0.4f;

	/** Touch auto-sprint: once sprinting, keep sprinting until tilt drops below this (hysteresis) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement|Sprint", meta=(ClampMin=0, ClampMax=1))
	float AutoSprintStopTiltThreshold = 0.6f;
};

namespace NagaraMovement
{
	/**
	 *  Advances the sprint state by one frame.
	 *  @param bWasSprinting   sprint state from the previous frame
	 *  @param bSprintHeld     explicit sprint input held (Shift / gamepad L3 / UI button)
	 *  @param bAutoSprint     true when touch controls are active (stick-hold sprint enabled)
	 *  @param Tilt            movement input magnitude, 0..1
	 *  @param DeltaSeconds    frame time
	 *  @param InOutHoldTimer  accumulated time at full tilt (persist between frames)
	 *  @return                whether the character should sprint this frame
	 */
	inline bool StepSprint(bool bWasSprinting, bool bSprintHeld, bool bAutoSprint, float Tilt, float DeltaSeconds,
		float& InOutHoldTimer, const FNagaraMovementTuning& Tuning)
	{
		Tilt = FMath::Clamp(Tilt, 0.f, 1.f);

		if (Tilt < Tuning.MovingTiltThreshold)
		{
			InOutHoldTimer = 0.f;
			return false;
		}

		if (bSprintHeld)
		{
			return true;
		}

		if (!bAutoSprint)
		{
			InOutHoldTimer = 0.f;
			return false;
		}

		if (bWasSprinting && Tilt >= Tuning.AutoSprintStopTiltThreshold)
		{
			return true;
		}

		if (Tilt >= Tuning.AutoSprintTiltThreshold)
		{
			InOutHoldTimer += DeltaSeconds;
			return InOutHoldTimer >= Tuning.AutoSprintHoldTime;
		}

		InOutHoldTimer = 0.f;
		return false;
	}

	/** Movement speed cap for the current sprint state */
	inline float GetMaxSpeed(bool bSprinting, const FNagaraMovementTuning& Tuning)
	{
		return bSprinting ? Tuning.SprintSpeed : Tuning.JogSpeed;
	}

	/** Moves the camera distance by a zoom step and clamps it to the allowed range */
	inline float StepCameraDistance(float Current, float ZoomInput, float ZoomStep, float MinDistance, float MaxDistance)
	{
		return FMath::Clamp(Current - ZoomInput * ZoomStep, MinDistance, MaxDistance);
	}
}
