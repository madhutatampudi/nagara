// NAGARA - pure boss rules (no actor access, unit tested in Tests/NagaraBossTests.cpp).
// Design: Docs/Design/2026-12-08-design-round/05-boss-temple-grave-claw-scuttler.md sections 4, 5, 13. Names are PLACEHOLDER.

#pragma once

#include "CoreMinimal.h"

namespace NagaraBossRules
{
	/** Attack indices (A1 Claw Rake, A2 Mace Drop, A3 Chain Lash, A4 Grave Grab, A5 Scuttle Charge, A6 Spore Burst). -1 = none */
	enum : int32 { NoAttack = -1, A1 = 0, A2 = 1, A3 = 2, A4 = 3, A5 = 4, A6 = 5, AttackCount = 6 };

	/**
	 * Which attack to start, design section 5 distance bands (DistM in metres). Phase 1 (A1-A4):
	 *   under 3 m  : A1 62.5 / A2 37.5      3-7 m : A3 50 / A4 30 / A2 20
	 *   over 7 m   : A4 only, if it is off cooldown and the hero is inside the lunge reach; otherwise none (the boss closes in or holds)
	 * Phase 2 (the rope is gone: A3 is removed, A5 and A6 come in):
	 *   under 3 m  : A1 50 / A2 30 / A6 20 (A6 only after the hero has hugged it HugSeconds > A6HugNeeded and A6 is off its A6Cooldown)
	 *   3-7 m      : A4 30 / A2 20 / A5 50 (A5 only from ScuttleMinM)      over 7 m : A5 70 / A4 30 (A4 only inside the lunge reach)
	 * Weights of attacks that are not allowed drop out and the rest renormalise.
	 * Never the same attack three times in a row (History = attacks chosen so far, newest last). A4 at most once per A4Cooldown s.
	 * Rand01 in [0,1) picks within the allowed weights. Returns NoAttack when nothing is allowed.
	 */
	inline int32 ChooseAttack(float DistM, int32 Phase, const TArray<int32>& History, float SecondsSinceA4, float Rand01,
		float LungeReachM = 5.f, float A4Cooldown = 8.f, float HugSeconds = 0.f, float SecondsSinceA6 = 999.f,
		float ScuttleMinM = 6.f, float A6HugNeeded = 4.f, float A6Cooldown = 12.f)
	{
		const bool bPhase2 = Phase >= 2;
		float W[AttackCount] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
		if (DistM < 3.f)
		{
			if (bPhase2)
			{
				W[A1] = 50.f; W[A2] = 30.f; W[A6] = 20.f;
			}
			else
			{
				W[A1] = 62.5f; W[A2] = 37.5f;
			}
		}
		else if (DistM <= 7.f)
		{
			if (bPhase2)
			{
				W[A4] = 30.f; W[A2] = 20.f; W[A5] = 50.f;
			}
			else
			{
				W[A3] = 50.f; W[A4] = 30.f; W[A2] = 20.f;
			}
		}
		else if (bPhase2)
		{
			W[A5] = 70.f; W[A4] = 30.f;
		}
		else
		{
			W[A4] = 100.f;
		}
		if (SecondsSinceA4 < A4Cooldown || DistM > LungeReachM)
		{
			W[A4] = 0.f;
		}
		if (HugSeconds <= A6HugNeeded || SecondsSinceA6 < A6Cooldown)
		{
			W[A6] = 0.f;
		}
		if (DistM < ScuttleMinM)
		{
			W[A5] = 0.f;
		}
		const int32 N = History.Num();
		if (N >= 2 && History[N - 1] == History[N - 2] && History[N - 1] >= 0 && History[N - 1] < AttackCount)
		{
			W[History[N - 1]] = 0.f;
		}
		float Sum = 0.f;
		for (float V : W) { Sum += V; }
		if (Sum <= 0.f)
		{
			return NoAttack;
		}
		float Pick = FMath::Clamp(Rand01, 0.f, 0.99999f) * Sum;
		for (int32 i = 0; i < AttackCount; ++i)
		{
			if (Pick < W[i]) { return i; }
			Pick -= W[i];
		}
		return NoAttack;
	}

	/** Below this share of max health the mask cracks (desperation); it needs phase 2 and is never clamped */
	inline bool IsDesperate(int32 Phase, float CurHP, float MaxHP, float DesperationAt = 0.25f)
	{
		return Phase >= 2 && MaxHP > 0.f && CurHP > 0.f && CurHP <= MaxHP * DesperationAt;
	}

	/** Desperation string: A1, A1, A2 (4 hits). Step 0..2 gives the attack, anything else ends the string */
	inline int32 DesperationStringAttack(int32 Step)
	{
		switch (Step)
		{
		case 0: return A1;
		case 1: return A1;
		case 2: return A2;
		default: return NoAttack;
		}
	}

	/** Seconds of idle between attacks (design section 4): phase 1 1.4-2.4, phase 2 1.0-1.8, desperation 0.8-1.4 */
	inline void CadenceRange(int32 Phase, bool bDesperate, float& OutMin, float& OutMax)
	{
		if (bDesperate) { OutMin = 0.8f; OutMax = 1.4f; }
		else if (Phase >= 2) { OutMin = 1.0f; OutMax = 1.8f; }
		else { OutMin = 1.4f; OutMax = 2.4f; }
	}

	/** A tell shortened by the desperation speed-up; never under MinTell (0.42 s) */
	inline float ScaledTell(float TellTime, float SpeedScale, float MinTell = 0.42f)
	{
		return FMath::Max(TellTime / FMath::Max(SpeedScale, 0.01f), MinTell);
	}

	/** Add waves: the one due now (0 at 55%, 1 at 30%) given how many were already sent, or -1. At most one per call, never repeated */
	inline int32 NextAddWave(float HPShare, int32 WavesDone, float Wave0At = 0.55f, float Wave1At = 0.30f)
	{
		constexpr float Eps = 0.001f; // a hit stopped by the phase clamp leaves the share a float rounding above 0.55
		if (WavesDone <= 0 && HPShare <= Wave0At + Eps) { return 0; }
		if (WavesDone == 1 && HPShare <= Wave1At + Eps) { return 1; }
		return -1;
	}

	/** Looters in a wave: two at 55%, one at 30% */
	inline int32 AddsInWave(int32 Wave) { return Wave <= 0 ? 2 : 1; }

	/** How many of Wanted can enter with Alive already in the hall (cap 3 alive) */
	inline int32 AddsToSpawn(int32 Wanted, int32 Alive, int32 Cap = 3)
	{
		return FMath::Clamp(Cap - Alive, 0, FMath::Max(Wanted, 0));
	}

	/** True when the boss's charge ended against a wall or pillar (a stun) and not against a pawn or at full distance */
	inline bool ScuttleEndsInStun(bool bHitStaticObstacle, bool bHitPawn)
	{
		return bHitStaticObstacle && !bHitPawn;
	}

	/** Posture after a pillar stun: Add on top, kept just under the maximum so the stun itself never counts as a posture break */
	inline float StunPosture(float Cur, float Add, float Max)
	{
		return FMath::Clamp(Cur + Add, 0.f, FMath::Max(Max - 1.f, 0.f));
	}

	/** The second wind (once per visit): true while the hero has used fewer than Allowed */
	inline bool SecondWindAvailable(int32 Used, int32 Allowed = 1)
	{
		return Used < Allowed;
	}

	/** Pulls a point back inside the circle (ground plane); Z is kept. Used for the tether */
	inline FVector ClampToCircle(const FVector& Pos, const FVector& Centre, float Radius)
	{
		const FVector Off(Pos.X - Centre.X, Pos.Y - Centre.Y, 0.f);
		const float Len = Off.Size();
		if (Len <= Radius || Len <= KINDA_SMALL_NUMBER)
		{
			return Pos;
		}
		const FVector Dir = Off / Len;
		return FVector(Centre.X + Dir.X * Radius, Centre.Y + Dir.Y * Radius, Pos.Z);
	}

	/** True when the point is outside the circle (ground plane) */
	inline bool IsOutsideCircle(const FVector& Pos, const FVector& Centre, float Radius)
	{
		return FVector::DistSquared2D(Pos, Centre) > FMath::Square(Radius);
	}

	/**
	 * The damage that really lands while a phase threshold is armed: it never carries HP below ThresholdShare of max health
	 * (a 2000 hit at 60% stops at 55%). Already at or below the threshold = 0.
	 */
	inline float ClampPhaseDamage(float CurHP, float Damage, float MaxHP, float ThresholdShare)
	{
		const float Floor = MaxHP * FMath::Clamp(ThresholdShare, 0.f, 1.f);
		return FMath::Clamp(CurHP - Floor, 0.f, FMath::Max(Damage, 0.f)) ;
	}
}
