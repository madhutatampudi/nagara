// NAGARA - pure Breath rules (no actor access, unit tested in Tests/NagaraBreathTests.cpp).
// Design: Docs/Design/2026-12-08-design-round/03-gameplay-systems.md section 2.1 (Breath, decided 2026-11-30; numbers are starting values).
// Only the dodge and the sprint use Breath. Attacks, blocking and Astras are free. Enemies and bosses do not use it.

#pragma once

#include "CoreMinimal.h"

/** The Breath numbers (design 03 section 2.1). Edit here or on the combat component, never in the HUD. */
struct FNagaraBreathTuning
{
	float Max = 100.f;
	/** Breath one dodge takes */
	float DodgeCost = 25.f;
	/** Breath per second a sprint takes while the hero is running */
	float SprintDrainPerSecond = 12.f;
	float RegenPerSecond = 35.f;
	/** Seconds without spending before the Breath starts to refill */
	float RegenDelay = 0.6f;
	/** Seconds with no dodge and no sprint after the Breath runs out; the refill also waits this long */
	float EmptyLockTime = 1.0f;
};

struct FNagaraBreathState
{
	float Value = 100.f;
	/** Seconds still to wait before the refill starts (RegenDelay after a spend, EmptyLockTime after running out) */
	float RegenWait = 0.f;
	/** Seconds left of the out-of-Breath lock */
	float LockLeft = 0.f;
};

namespace NagaraBreath
{
	inline bool IsEmpty(const FNagaraBreathState& S) { return S.LockLeft > 0.f || S.Value <= KINDA_SMALL_NUMBER; }

	inline bool CanDodge(const FNagaraBreathState& S, const FNagaraBreathTuning& T)
	{
		return S.LockLeft <= 0.f && S.Value + KINDA_SMALL_NUMBER >= T.DodgeCost;
	}

	inline bool CanSprint(const FNagaraBreathState& S)
	{
		return S.LockLeft <= 0.f && S.Value > KINDA_SMALL_NUMBER;
	}

	/** Takes Amount (clamped at 0). Starts the refill delay; running out starts the lock and the longer wait. */
	inline void Spend(FNagaraBreathState& S, const FNagaraBreathTuning& T, float Amount)
	{
		S.Value = FMath::Max(S.Value - FMath::Max(Amount, 0.f), 0.f);
		S.RegenWait = T.RegenDelay;
		if (S.Value <= KINDA_SMALL_NUMBER)
		{
			S.Value = 0.f;
			S.LockLeft = T.EmptyLockTime;
			S.RegenWait = T.EmptyLockTime;
		}
	}

	/** One dodge: false (nothing spent) when the dodge is not allowed */
	inline bool TrySpendDodge(FNagaraBreathState& S, const FNagaraBreathTuning& T)
	{
		if (!CanDodge(S, T))
		{
			return false;
		}
		Spend(S, T, T.DodgeCost);
		return true;
	}

	/** One frame of sprinting. False when the sprint cannot go on (empty or locked): nothing is spent then. */
	inline bool DrainSprint(FNagaraBreathState& S, const FNagaraBreathTuning& T, float Dt)
	{
		if (!CanSprint(S))
		{
			return false;
		}
		Spend(S, T, T.SprintDrainPerSecond * Dt);
		return true;
	}

	/** Time passing: the lock and the refill wait run down, then the Breath refills (the part of Dt after the wait ended) */
	inline void Tick(FNagaraBreathState& S, const FNagaraBreathTuning& T, float Dt)
	{
		S.LockLeft = FMath::Max(S.LockLeft - Dt, 0.f);
		const float Waited = FMath::Min(Dt, S.RegenWait);
		S.RegenWait -= Waited;
		S.Value = FMath::Min(S.Value + T.RegenPerSecond * (Dt - Waited), T.Max);
	}
}
