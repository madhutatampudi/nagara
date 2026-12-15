// NAGARA - pure, deterministic combat AI token, telegraph fairness, posture, and off-screen threat rules.
#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class ENagaraEnemyTell : uint8
{
	None,
	NormalGold,
	ChargedRed,
	FlankViolet
};

struct FNagaraTokenConfig
{
	int32 MaxAttackTokens = 2;
	int32 MaxRangedTokens = 1;
	float GlobalStaggerGap = 0.45f;
	float TokenLeaseTimeout = 4.5f;
	float RecencyDecayTime = 3.0f;
	float DistanceCapCm = 650.f;
	float WaitCapSec = 4.0f;
	float WDist = 50.f;
	float WVis = 30.f;
	float WWait = 25.f;
	float WRecent = 40.f;
};

struct FNagaraTokenCandidate
{
	uint32 Id = 0;
	float DistanceCm = 0.f;
	float CameraDot = 0.f; // [-1, 1]: 1 ahead, -1 behind
	float WaitSeconds = 0.f;
	double LastReleaseTime = -100.0;
	int32 TokenCost = 1;
	bool bRanged = false;
	bool bEligible = true;
};

struct FNagaraTokenPoolState
{
	int32 ActiveTokens = 0;
	int32 ActiveRangedTokens = 0;
	double LastGrantTime = -100.0;
};

struct FNagaraDangerArcSample
{
	bool bVisible = false;
	float AngleRad = 0.f; // 0 = ahead, +PI/2 = right, +-PI = behind
	FVector2D ScreenPos1080 = FVector2D::ZeroVector;
	float Alpha = 0.f;
	float Scale = 1.f;
	bool bGuardBreak = false;
};

namespace NagaraEnemyRules
{
	/** Where a melee swing's sweep begins: level with the hand, but never ahead of the attacker's own body. A lunge can carry the
	 *  hand past a target standing close, and a sweep that began at the hand then missed them. */
	inline FVector SwingSweepStart(const FVector& Hand, const FVector& Body, const FVector& Forward)
	{
		return Hand - Forward * FMath::Max(FVector::DotProduct(Hand - Body, Forward), 0.0);
	}

	inline float ScoreTokenCandidate(const FNagaraTokenCandidate& C, double Now, const FNagaraTokenConfig& Cfg)
	{
		if (!C.bEligible)
		{
			return -1.f;
		}
		const float DistTerm = Cfg.WDist * (1.f - FMath::Clamp(C.DistanceCm / FMath::Max(Cfg.DistanceCapCm, 1.f), 0.f, 1.f));
		const float VisTerm = Cfg.WVis * (0.5f * (FMath::Clamp(C.CameraDot, -1.f, 1.f) + 1.f));
		const float WaitTerm = Cfg.WWait * FMath::Clamp(C.WaitSeconds / FMath::Max(Cfg.WaitCapSec, 0.1f), 0.f, 1.f);
		const float Elapsed = FMath::Max(0.f, float(Now - C.LastReleaseTime));
		const float Recency = FMath::Clamp(1.f - Elapsed / FMath::Max(Cfg.RecencyDecayTime, 0.1f), 0.f, 1.f);
		return FMath::Max(0.f, DistTerm + VisTerm + WaitTerm - Cfg.WRecent * Recency);
	}

	inline bool CanAcquireToken(const FNagaraTokenPoolState& Pool, int32 Cost, bool bRanged, double Now, const FNagaraTokenConfig& Cfg)
	{
		const int32 C = FMath::Max(1, Cost);
		if (Pool.ActiveTokens + C > Cfg.MaxAttackTokens)
		{
			return false;
		}
		if (bRanged && Pool.ActiveRangedTokens + 1 > Cfg.MaxRangedTokens)
		{
			return false;
		}
		if ((Now - Pool.LastGrantTime) < double(Cfg.GlobalStaggerGap))
		{
			return false;
		}
		return true;
	}

	inline bool TryAcquireToken(FNagaraTokenPoolState& Pool, int32 Cost, bool bRanged, double Now, const FNagaraTokenConfig& Cfg)
	{
		if (!CanAcquireToken(Pool, Cost, bRanged, Now, Cfg))
		{
			return false;
		}
		Pool.ActiveTokens += FMath::Max(1, Cost);
		if (bRanged)
		{
			++Pool.ActiveRangedTokens;
		}
		Pool.LastGrantTime = Now;
		return true;
	}

	inline void ReleaseToken(FNagaraTokenPoolState& Pool, int32 Cost, bool bRanged)
	{
		Pool.ActiveTokens = FMath::Max(0, Pool.ActiveTokens - FMath::Max(1, Cost));
		if (bRanged)
		{
			Pool.ActiveRangedTokens = FMath::Max(0, Pool.ActiveRangedTokens - 1);
		}
	}

	inline uint32 PickNextTokenHolder(const TArray<FNagaraTokenCandidate>& Cands, const FNagaraTokenPoolState& Pool, double Now, const FNagaraTokenConfig& Cfg)
	{
		uint32 BestId = 0;
		float BestScore = -1.f;
		for (const FNagaraTokenCandidate& C : Cands)
		{
			if (!CanAcquireToken(Pool, C.TokenCost, C.bRanged, Now, Cfg))
			{
				continue;
			}
			const float S = ScoreTokenCandidate(C, Now, Cfg);
			if (S > BestScore)
			{
				BestScore = S;
				BestId = C.Id;
			}
		}
		return BestId;
	}

	/** 30-FPS fairness gate: windup must exceed human choice reaction + one frame/startup budget. */
	inline bool IsTellTimingFair(float WindupSec, float MinChoiceReactSec = 0.32f, float StartupMarginSec = 0.04f)
	{
		return WindupSec >= (MinChoiceReactSec + StartupMarginSec);
	}

	/** Breaks posture and holds InOutPoise at 0 during stagger rather than refilling on the hit frame. */
	inline bool ApplyPoiseDamageHoldBreak(float& InOutPoise, float Amount)
	{
		InOutPoise = FMath::Max(0.f, InOutPoise - FMath::Max(Amount, 0.f));
		return InOutPoise <= 0.f;
	}

	inline float ComputePostureFill(float Poise, float MaxPoise)
	{
		return 1.f - FMath::Clamp(Poise / FMath::Max(MaxPoise, 1.f), 0.f, 1.f);
	}

	/**
	 *  Posture (the finisher meter, Sekiro-style): every hit adds to it, a full meter breaks it. Separate from poise, which only
	 *  decides flinch staggers. Returns true when the meter is full.
	 */
	inline bool AddPosture(float& InOutPosture, float Amount, float MaxPosture)
	{
		InOutPosture = FMath::Clamp(InOutPosture + FMath::Max(Amount, 0.f), 0.f, FMath::Max(MaxPosture, 1.f));
		return InOutPosture >= FMath::Max(MaxPosture, 1.f);
	}

	/** Posture drains at Rate per second once Delay seconds have passed since the last hit */
	inline float DrainPosture(float Posture, float Rate, float TimeSinceHit, float Delay, float DeltaSeconds)
	{
		return TimeSinceHit < Delay ? Posture : FMath::Max(0.f, Posture - FMath::Max(Rate, 0.f) * DeltaSeconds);
	}

	/** A finisher's damage: Share of max health (1 = it always kills), never less than the swing itself would deal */
	inline float FinisherDamage(float MaxHP, float Share, float SwingDamage)
	{
		return FMath::Max(MaxHP * FMath::Max(Share, 0.f), SwingDamage);
	}

	inline float ComputeEffectivePoiseRegen(float BaseRate, float HPRatio, float MinScale = 0.35f)
	{
		const float H = FMath::Clamp(HPRatio, 0.f, 1.f);
		const float M = FMath::Clamp(MinScale, 0.1f, 1.f);
		return FMath::Max(0.f, BaseRate) * (M + (1.f - M) * H);
	}

	/** The hit reaction an enemy plays (2026-11-30, owner: "stronger impact reactions") */
	enum class EHitReact : uint8 { Light, Medium, Heavy, Back };

	/** A blow from behind plays the back reaction (whatever its weight); a heavy blow or a stagger the heavy one; a hit carrying
	 *  at least MediumPoise poise damage the medium one; anything else the light one. Facing and ToAttacker are compared on the
	 *  ground plane; behind = their dot product below BehindDot. */
	inline EHitReact PickHitReact(const FVector& Facing, const FVector& ToAttacker, float PoiseDamage, bool bHeavy,
		float MediumPoise = 12.f, float BehindDot = -0.35f)
	{
		const FVector F = Facing.GetSafeNormal2D();
		const FVector A = ToAttacker.GetSafeNormal2D();
		if (!F.IsNearlyZero() && !A.IsNearlyZero() && FVector::DotProduct(F, A) < BehindDot)
		{
			return EHitReact::Back;
		}
		if (bHeavy)
		{
			return EHitReact::Heavy;
		}
		return PoiseDamage >= MediumPoise ? EHitReact::Medium : EHitReact::Light;
	}
}

namespace NagaraHUDMath
{
	inline FNagaraDangerArcSample ComputeOffscreenIndicator(
		const FVector2D& CamFwd2D,
		const FVector2D& CamRight2D,
		const FVector2D& ToAttacker2D,
		float DistCm,
		float TellProgress01,
		bool bGuardBreak,
		float HalfFovDeg = 48.f,
		FVector2D Center1080 = FVector2D(960.f, 540.f),
		FVector2D Radii1080 = FVector2D(260.f, 180.f),
		float NearCm = 250.f,
		float MaxCm = 1400.f)
	{
		FNagaraDangerArcSample Out;
		if (DistCm > MaxCm || ToAttacker2D.IsNearlyZero() || CamFwd2D.IsNearlyZero())
		{
			return Out;
		}
		const FVector2D F = CamFwd2D.GetSafeNormal();
		const FVector2D R = CamRight2D.IsNearlyZero() ? FVector2D(-F.Y, F.X) : CamRight2D.GetSafeNormal();
		const FVector2D D = ToAttacker2D.GetSafeNormal();
		const float AngleRad = FMath::Atan2(FVector2D::DotProduct(D, R), FVector2D::DotProduct(D, F));
		if (FMath::Abs(FMath::RadiansToDegrees(AngleRad)) <= HalfFovDeg)
		{
			return Out;
		}
		const float U = FMath::Clamp(TellProgress01, 0.f, 1.f);
		const float DistFade = 1.f - 0.5f * FMath::Clamp((DistCm - NearCm) / FMath::Max(MaxCm - NearCm, 1.f), 0.f, 1.f);
		Out.bVisible = true;
		Out.AngleRad = AngleRad;
		Out.ScreenPos1080 = FVector2D(Center1080.X + Radii1080.X * FMath::Sin(AngleRad), Center1080.Y - Radii1080.Y * FMath::Cos(AngleRad));
		Out.Alpha = FMath::Clamp(FMath::Pow(FMath::Max(U, 0.08f), 0.6f) * DistFade, 0.25f, 1.f);
		Out.Scale = bGuardBreak ? 1.35f : 1.0f;
		Out.bGuardBreak = bGuardBreak;
		return Out;
	}
}
