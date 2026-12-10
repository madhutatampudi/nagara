// NAGARA - pure boss rules (no actor access, unit tested in Tests/NagaraBossTests.cpp).
// Design: Docs/Design/2026-12-08-design-round/05-boss-temple-grave-claw-scuttler.md sections 4, 5, 13. Names are PLACEHOLDER.

#pragma once

#include "CoreMinimal.h"

namespace NagaraBossRules
{
	/** Phase 1 attack indices (A1 Claw Rake, A2 Mace Drop, A3 Chain Lash, A4 Grave Grab). -1 = none */
	enum : int32 { NoAttack = -1, A1 = 0, A2 = 1, A3 = 2, A4 = 3, AttackCount = 4 };

	/**
	 * Which attack to start, section 5 distance bands with A5/A6 (phase 2 only in the design) left out and the weights renormalised:
	 *   under 3 m  : A1 62.5 / A2 37.5      3-7 m : A3 50 / A4 30 / A2 20
	 *   over 7 m   : A4 only, if it is off cooldown and the hero is inside the lunge reach; otherwise none (the boss closes in or holds)
	 * Never the same attack three times in a row (History = attacks chosen so far, newest last). A4 at most once per A4Cooldown s.
	 * Rand01 in [0,1) picks within the allowed weights. Returns NoAttack when nothing is allowed.
	 */
	inline int32 ChooseAttack(float DistM, int32 Phase, const TArray<int32>& History, float SecondsSinceA4, float Rand01,
		float LungeReachM = 5.f, float A4Cooldown = 8.f)
	{
		(void)Phase; // phases 1 and 2 share the move set until step 3 builds the real phase 2
		float W[AttackCount] = { 0.f, 0.f, 0.f, 0.f };
		if (DistM < 3.f)
		{
			W[A1] = 62.5f; W[A2] = 37.5f;
		}
		else if (DistM <= 7.f)
		{
			W[A3] = 50.f; W[A4] = 30.f; W[A2] = 20.f;
		}
		else
		{
			W[A4] = 100.f;
		}
		if (SecondsSinceA4 < A4Cooldown || DistM > LungeReachM)
		{
			W[A4] = 0.f;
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
