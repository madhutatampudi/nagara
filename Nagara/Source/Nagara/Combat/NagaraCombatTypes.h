// NAGARA - combat data types and pure combat rules (no world access, unit tested in NagaraCombatTests.cpp).

#pragma once

#include "CoreMinimal.h"
#include "NagaraCombatTypes.generated.h"

class UAnimMontage;

/** Which attack button started or continues a combo */
UENUM(BlueprintType)
enum class ENagaraAttackInput : uint8
{
	None,
	Light,
	Heavy
};

/** What happened to an incoming hit */
UENUM(BlueprintType)
enum class ENagaraHitResult : uint8
{
	Ignored,        // target dead or not hittable
	Hit,            // full damage
	Blocked,        // reduced damage
	PerfectBlocked, // no damage, attacker staggered
	GuardBroken,    // guard-break attack through a block: reduced damage, defender staggered
	Dodged          // dodge invulnerability window
};

/** High-level state of a fighter */
UENUM(BlueprintType)
enum class ENagaraCombatState : uint8
{
	Idle,
	Attacking,
	Blocking,
	Dodging,
	Staggered,
	CastingAstra,
	Dead
};

/** One attack in a combo string. Steps link to each other by index, so the whole string is data. */
USTRUCT(BlueprintType)
struct FNagaraAttackStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack")
	FName Name;

	/** Montage that holds this attack. Placeholder template montages for now; swap for sword animations later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Animation")
	TObjectPtr<UAnimMontage> Montage;

	/** Section of the montage to play */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Animation")
	FName Section;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Animation", meta=(ClampMin=0.1))
	float PlayRate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Damage", meta=(ClampMin=0))
	float Damage = 10.f;

	/** Stagger build-up dealt to the target. Target staggers when its poise runs out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Damage", meta=(ClampMin=0))
	float PoiseDamage = 8.f;

	/** Horizontal knockback speed given to the target (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Damage", meta=(ClampMin=0, Units="cm/s"))
	float Knockback = 150.f;

	/** Upward speed given to the target (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Damage", meta=(ClampMin=0, Units="cm/s"))
	float Launch = 0.f;

	/** Physics impulse sent to breakables and ragdoll dummies (kg*cm/s). 0 = none. Breakable wall threshold is 30000. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Damage", meta=(ClampMin=0))
	float ImpactImpulse = 0.f;

	/** Goes through a block and staggers the blocker */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Damage")
	bool bGuardBreak = false;

	/** How far in front of the character the hit reaches (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Trace", meta=(ClampMin=0, Units="cm"))
	float Reach = 190.f;

	/** Sweep sphere radius (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Trace", meta=(ClampMin=0, Units="cm"))
	float Radius = 70.f;

	/** If > 0, the hit is a circle of this radius around the character instead of a forward sweep (ground slams) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Trace", meta=(ClampMin=0, Units="cm"))
	float AreaRadius = 0.f;

	/** Blade hits: seconds of montage time before the authored hit frame that the blade can already hit (< 0 = the combat component's default) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Trace", meta=(Units="s"))
	float HitWindowLead = -1.f;

	/** Blade hits: seconds after the authored hit frame that the blade can still hit (< 0 = the combat component's default) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Trace", meta=(Units="s"))
	float HitWindowTrail = -1.f;

	/** Forward speed driven at the start of the attack (dash strikes). 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Movement", meta=(ClampMin=0, Units="cm/s"))
	float Lunge = 0.f;

	/** How long the lunge drives the character */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Movement", meta=(ClampMin=0, Units="s"))
	float LungeTime = 0.2f;

	/** Step index to continue with on a light input, -1 = string ends */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Combo")
	int32 NextOnLight = INDEX_NONE;

	/** Step index to continue with on a heavy input, -1 = string ends */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack|Combo")
	int32 NextOnHeavy = INDEX_NONE;
};

/** Defensive tuning shared by the player (and used by the pure rules) */
USTRUCT(BlueprintType)
struct FNagaraDefenseTuning
{
	GENERATED_BODY()

	/** Damage taken while blocking, as a fraction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=0, ClampMax=1))
	float BlockDamageMultiplier = 0.25f;

	/** Damage taken when a guard-break attack goes through a block */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=0, ClampMax=1))
	float GuardBreakDamageMultiplier = 0.6f;

	/** Full cone angle in front of the blocker that the block covers (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=0, ClampMax=360))
	float BlockConeDegrees = 160.f;

	/** Perfect block: a block raised just before the hit negates it and staggers the attacker */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block")
	bool bPerfectBlockEnabled = true;

	/** Seconds after raising the block that count as a perfect block */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Block", meta=(ClampMin=0, Units="s"))
	float PerfectBlockWindow = 0.22f;

	/** Dodge invulnerability starts this long after the dodge begins */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeIFrameStart = 0.02f;

	/** ...and ends this long after the dodge begins */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeIFrameEnd = 0.30f; // the airborne part of the dodge clip (feet land ~0.30 s)

	/** Grace invulnerability after an unblocked hit so packs never frame-trap/stunlock in 1 frame */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dodge", meta=(ClampMin=0, Units="s"))
	float PostHitIFrameDuration = 0.35f;
};

/** Captured from the fatal blow so the death screen explains what happened without tilt */
USTRUCT(BlueprintType)
struct FNagaraDeathTelemetry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Telemetry") FText KillerName;
	UPROPERTY(BlueprintReadOnly, Category="Telemetry") FText AttackLabel;
	UPROPERTY(BlueprintReadOnly, Category="Telemetry") ENagaraHitResult FatalHitResult = ENagaraHitResult::Hit;
	UPROPERTY(BlueprintReadOnly, Category="Telemetry") bool bWasGuardBreak = false;
	UPROPERTY(BlueprintReadOnly, Category="Telemetry") bool bWasSideHit = false;
	UPROPERTY(BlueprintReadOnly, Category="Telemetry") bool bWasTrap = false;
};

/** A hit being delivered to a fighter */
USTRUCT(BlueprintType)
struct FNagaraHit
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Hit") float Damage = 0.f;
	UPROPERTY(BlueprintReadWrite, Category="Hit") float PoiseDamage = 0.f;
	UPROPERTY(BlueprintReadWrite, Category="Hit") float Knockback = 0.f;
	UPROPERTY(BlueprintReadWrite, Category="Hit") float Launch = 0.f;
	UPROPERTY(BlueprintReadWrite, Category="Hit") bool bGuardBreak = false;
	/** A finisher's killing blow on a target that was open to it: the target applies its own finisher damage */
	UPROPERTY(BlueprintReadWrite, Category="Hit") bool bFinisher = false;
		/** Delivered by an Astra (bosses scale Astra damage, boss doc section 4) */
		UPROPERTY(BlueprintReadWrite, Category="Hit") bool bFromAstra = false;
		/** A guard break that a perfect block still beats (boss A2 only; every other guard break stays unparryable) */
		UPROPERTY(BlueprintReadWrite, Category="Hit") bool bPerfectBlockable = false;
		/** Ignores block AND perfect block (boss grab); dodge i-frames still avoid it */
		UPROPERTY(BlueprintReadWrite, Category="Hit") bool bUnblockable = false;
	/** A short status the blow leaves on the target. None, Shaken (slower), Marked (+15% damage taken). */
	UPROPERTY(BlueprintReadWrite, Category="Hit") uint8 AppliedStatus = 0;
	UPROPERTY(BlueprintReadWrite, Category="Hit") float StatusSeconds = 0.f;
	/** Who delivered it (for facing checks, perfect-block stagger and kill credit) */
	UPROPERTY(BlueprintReadWrite, Category="Hit") TObjectPtr<AActor> Instigator = nullptr;
	/** World location the hit came from (usually the attacker's position) */
	UPROPERTY(BlueprintReadWrite, Category="Hit") FVector Origin = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Hit") FVector ImpactPoint = FVector::ZeroVector;
};

/** Defender state the hit rules need */
struct FNagaraDefenseState
{
	bool bDead = false;
	bool bBlocking = false;
	/** Seconds the block has been held */
	float BlockHeldTime = 0.f;
	bool bDodging = false;
	/** Seconds since the dodge began */
	float DodgeElapsed = 0.f;
	/** Dot product of the defender's forward vector and the direction to the attacker (1 = straight ahead) */
	float FacingDot = 1.f;
};

/** Result of resolving a hit against a defender */
struct FNagaraHitOutcome
{
	ENagaraHitResult Result = ENagaraHitResult::Ignored;
	float Damage = 0.f;
	bool bStaggerAttacker = false;
	bool bStaggerDefender = false;
};

namespace NagaraCombat
{
	/**
	 * Hard target lock (boss doc section 8): the lock holds while the target lives, stays within MaxRange (cm) and has not been out of
	 * line of sight for more than LosGrace seconds. NoLosTime is how long line of sight has been lost (0 while it is clear).
	 */
	inline bool HardLockHolds(bool bTargetAlive, float DistanceCm, float MaxRangeCm, float NoLosTime, float LosGrace)
	{
		return bTargetAlive && DistanceCm <= MaxRangeCm && NoLosTime <= LosGrace;
	}

	/**
	 * The camera pitch (degrees) that puts the target's chest ChestScreenFrac of the way down the screen (0 = top, 0.5 = centre):
	 * the pitch straight at the chest, lowered by the offset from centre, as a share of the vertical field of view.
	 * Positive pitch looks up; a chest above centre (frac < 0.5) needs the camera aimed lower than the chest.
	 */
	inline float LockCameraPitch(float PitchToChestDeg, float VerticalFovDeg, float ChestScreenFrac)
	{
		return PitchToChestDeg - (0.5f - ChestScreenFrac) * VerticalFovDeg;
	}

	/** Next step for an input: from no step it is the input's opener, otherwise the current step's link. INDEX_NONE if none. */
	inline int32 ResolveNextStep(const TArray<FNagaraAttackStep>& Steps, int32 Current, ENagaraAttackInput Input, int32 LightStart, int32 HeavyStart)
	{
		int32 Next = INDEX_NONE;
		if (Input == ENagaraAttackInput::None)
		{
			return INDEX_NONE;
		}
		if (!Steps.IsValidIndex(Current))
		{
			Next = (Input == ENagaraAttackInput::Light) ? LightStart : HeavyStart;
		}
		else
		{
			Next = (Input == ENagaraAttackInput::Light) ? Steps[Current].NextOnLight : Steps[Current].NextOnHeavy;
		}
		return Steps.IsValidIndex(Next) ? Next : INDEX_NONE;
	}

	/** Situations that change which attack a button press starts from neutral */
	struct FOpenerContext
	{
		bool bRiposteWindow = false;      // just perfect-blocked
		bool bDodgeCounterWindow = false; // just finished a dodge
		bool bSprinting = false;
	};

	/** Special opener step indices (INDEX_NONE = not used) */
	struct FOpenerSteps
	{
		int32 LightStart = 0;
		int32 HeavyStart = INDEX_NONE;
		int32 Riposte = INDEX_NONE;
		int32 DodgeCounter = INDEX_NONE;
		int32 Sprint = INDEX_NONE;
	};

	/** First step for a press from neutral. Light: riposte > dodge counter > sprint strike > light opener. Heavy: heavy opener. */
	inline int32 ResolveOpener(const TArray<FNagaraAttackStep>& Steps, ENagaraAttackInput Input, const FOpenerContext& Ctx, const FOpenerSteps& Openers)
	{
		int32 Pick = INDEX_NONE;
		if (Input == ENagaraAttackInput::Light)
		{
			if (Ctx.bRiposteWindow && Steps.IsValidIndex(Openers.Riposte)) { Pick = Openers.Riposte; }
			else if (Ctx.bDodgeCounterWindow && Steps.IsValidIndex(Openers.DodgeCounter)) { Pick = Openers.DodgeCounter; }
			else if (Ctx.bSprinting && Steps.IsValidIndex(Openers.Sprint)) { Pick = Openers.Sprint; }
			else { Pick = Openers.LightStart; }
		}
		else if (Input == ENagaraAttackInput::Heavy)
		{
			Pick = Openers.HeavyStart;
		}
		return Steps.IsValidIndex(Pick) ? Pick : INDEX_NONE;
	}

	/** True if an input pressed at InputTime is still usable at Now (InputTime <= 0 means "no input") */
	inline bool IsInputFresh(double Now, double InputTime, float Window)
	{
		return InputTime > 0.0 && Now >= InputTime && (Now - InputTime) <= Window;
	}

	inline bool IsDodgeInvulnerable(float DodgeElapsed, const FNagaraDefenseTuning& Tuning)
	{
		return DodgeElapsed >= Tuning.DodgeIFrameStart && DodgeElapsed <= Tuning.DodgeIFrameEnd;
	}

	/**
	 * Dodge burst speed (cm/s) T seconds after the dodge began: a short smooth ramp up to Peak (no one-frame pop), then an
	 * ease-out to 0 at DriveTime. Distance covered ~ Peak * DriveTime / (EaseOutPower + 1), less the ramp. 2026-12-10 combat feel.
	 */
	inline float DodgeSpeedAt(float T, float Peak, float BlendIn, float DriveTime, float EaseOutPower)
	{
		if (T < 0.f || T >= DriveTime || DriveTime <= 0.f)
		{
			return 0.f;
		}
		const float Up = FMath::Clamp(T / FMath::Max(BlendIn, 0.0001f), 0.f, 1.f);
		const float Ramp = Up * Up * (3.f - 2.f * Up);
		return Peak * Ramp * FMath::Pow(1.f - T / DriveTime, FMath::Max(EaseOutPower, 0.01f));
	}

	/** True if an attack from FacingDot is inside the block cone */
	inline bool IsInsideBlockCone(float FacingDot, const FNagaraDefenseTuning& Tuning)
	{
		return FacingDot >= FMath::Cos(FMath::DegreesToRadians(Tuning.BlockConeDegrees * 0.5f));
	}

	/**
	 *  Resolves a hit. Order: dead > dodge i-frames > block (guard break beats any block, then perfect block, then normal block) > hit.
	 *  Guard-break attacks cannot be parried: dodge them.
	 */
	inline FNagaraHitOutcome ResolveIncomingHit(const FNagaraDefenseState& Defender, float Damage, bool bGuardBreak, const FNagaraDefenseTuning& Tuning, bool bUnblockable = false, bool bPerfectBlockable = false)
	{
		FNagaraHitOutcome Out;
		if (Defender.bDead)
		{
			return Out;
		}
		if (Defender.bDodging && IsDodgeInvulnerable(Defender.DodgeElapsed, Tuning))
		{
			Out.Result = ENagaraHitResult::Dodged;
			return Out;
		}
		if (!bUnblockable && Defender.bBlocking && IsInsideBlockCone(Defender.FacingDot, Tuning))
		{
			if (bGuardBreak && !(bPerfectBlockable && Tuning.bPerfectBlockEnabled && Defender.BlockHeldTime <= Tuning.PerfectBlockWindow))
			{
				Out.Result = ENagaraHitResult::GuardBroken;
				Out.Damage = Damage * Tuning.GuardBreakDamageMultiplier;
				Out.bStaggerDefender = true;
			}
			else if (Tuning.bPerfectBlockEnabled && Defender.BlockHeldTime <= Tuning.PerfectBlockWindow)
			{
				Out.Result = ENagaraHitResult::PerfectBlocked;
				Out.bStaggerAttacker = true;
			}
			else
			{
				Out.Result = ENagaraHitResult::Blocked;
				Out.Damage = Damage * Tuning.BlockDamageMultiplier;
			}
			return Out;
		}
		Out.Result = ENagaraHitResult::Hit;
		Out.Damage = Damage;
		return Out;
	}

	/** Applies stagger build-up. Returns true if poise broke (the target staggers); poise then refills to Max. */
	inline bool ApplyPoiseDamage(float& InOutPoise, float Amount, float MaxPoise)
	{
		InOutPoise -= FMath::Max(Amount, 0.f);
		if (InOutPoise <= 0.f)
		{
			InOutPoise = MaxPoise;
			return true;
		}
		return false;
	}

	/** Poise refills at Rate per second once Delay seconds have passed since the last hit */
	inline float RegenPoise(float Current, float MaxPoise, float Rate, float TimeSinceHit, float Delay, float DeltaSeconds)
	{
		if (TimeSinceHit < Delay)
		{
			return Current;
		}
		return FMath::Min(MaxPoise, Current + Rate * DeltaSeconds);
	}

	// ---------------- blade hit timing (the sword itself decides when and where a swing lands) ----------------

	/**
	 *  The stretch of montage time in which the blade can hit: Lead seconds before the authored hit frame to Trail seconds after,
	 *  kept inside the step's section. Returns false (no window) when the hit time is unknown (< 0) or the section is empty.
	 */
	inline bool ComputeHitWindow(float HitTime, float Lead, float Trail, float SectionStart, float SectionEnd, float& OutStart, float& OutEnd)
	{
		if (HitTime < 0.f || SectionEnd <= SectionStart)
		{
			return false;
		}
		OutStart = FMath::Clamp(HitTime - FMath::Max(Lead, 0.f), SectionStart, SectionEnd);
		OutEnd = FMath::Clamp(HitTime + FMath::Max(Trail, 0.f), SectionStart, SectionEnd);
		return OutEnd > OutStart;
	}

	/**
	 *  How strong a swing's blade trail is (0 light, 1 heavy, 2 special): finishers are special; otherwise by the poise the blow
	 *  deals (at least HeavyPoise = heavy, at least SpecialPoise = special); a guard break is at least heavy.
	 */
	inline int32 SwingTrailTier(float PoiseDamage, bool bGuardBreak, bool bFinisher, float HeavyPoise, float SpecialPoise)
	{
		if (bFinisher || PoiseDamage >= SpecialPoise)
		{
			return 2;
		}
		return (bGuardBreak || PoiseDamage >= HeavyPoise) ? 1 : 0;
	}

	/**
	 *  Whether a finisher can start on a target: it must be open to one (an earned stagger) and alive, within Range cm, and
	 *  inside the cone (full angle, degrees) around the attacker's aim. DirDot = dot of the aim and the direction to the target.
	 */
	inline bool CanStartFinisher(bool bOpen, bool bAlive, float Distance, float DirDot, float Range, float ConeDegrees)
	{
		if (!bOpen || !bAlive || Distance > Range)
		{
			return false;
		}
		return ConeDegrees >= 360.f || DirDot >= FMath::Cos(FMath::DegreesToRadians(ConeDegrees * 0.5f));
	}

	/**
	 *  How far an attack steps in toward its soft-lock target: the gap beyond StrikeDistance (centre to centre), capped at MaxStepIn.
	 *  0 when the target is already in striking distance. Keeps a combo's next swing from whiffing at an enemy the last hit knocked back.
	 */
	inline float AttackStepInDistance(float TargetDistance, float StrikeDistance, float MaxStepIn)
	{
		return FMath::Clamp(TargetDistance - StrikeDistance, 0.f, FMath::Max(MaxStepIn, 0.f));
	}

	/** How many pieces a blade movement of MoveDistance cm is swept in, so no piece is longer than MaxStep cm (1..MaxSubsteps) */
	inline int32 BladeSubsteps(float MoveDistance, float MaxStep, int32 MaxSubsteps)
	{
		if (MaxStep <= KINDA_SMALL_NUMBER || MoveDistance <= MaxStep)
		{
			return 1;
		}
		return FMath::Clamp(FMath::CeilToInt(MoveDistance / MaxStep), 1, FMath::Max(MaxSubsteps, 1));
	}

	/**
	 *  A point on the blade between two frames. Alpha 0..1 runs from the previous frame's blade to this frame's; Along 0..1 runs
	 *  from the grip to the tip. The blade turns (slerp) rather than sliding in a straight line, so a fast arc keeps its reach
	 *  between frames instead of cutting the corner.
	 */
	inline FVector BladePointAt(const FVector& PrevGrip, const FVector& PrevTip, const FVector& Grip, const FVector& Tip, float Alpha, float Along)
	{
		const FVector PrevSpan = PrevTip - PrevGrip;
		const FVector Span = Tip - Grip;
		const float PrevLen = PrevSpan.Size();
		const float Len = Span.Size();
		const FVector G = FMath::Lerp(PrevGrip, Grip, Alpha);
		if (PrevLen <= KINDA_SMALL_NUMBER || Len <= KINDA_SMALL_NUMBER)
		{
			return G + FMath::Lerp(PrevSpan, Span, Alpha) * Along;
		}
		const FVector PrevDir = PrevSpan / PrevLen;
		const FVector Dir = Span / Len;
		const FQuat Turn = FQuat::FindBetweenNormals(PrevDir, Dir);
		const FVector D = FQuat::Slerp(FQuat::Identity, Turn, Alpha).RotateVector(PrevDir);
		return G + D * (FMath::Lerp(PrevLen, Len, Alpha) * Along);
	}

	/** Step indices of the default sword combo */
	namespace SwordStep
	{
		enum : int32
		{
			Light1, Light2, Light3, Heavy, Finisher, ChargedHeavy,
			RisingSlash, Cleave, Skyfall, Earthshaker, DashStrike, EvasiveSlash, Riposte,
			Count
		};
	}

	/**
	 *  The default sword moveset. Montages are left empty; content (Python setup) assigns them.
	 *    L L L                  Light1 Light2 Light3
	 *    L L H L                ... Heavy Finisher           (brief §6.2)
	 *    L H L                  Light1 RisingSlash Skyfall
	 *    H H H                  Heavy Cleave Earthshaker (area slam, guard break)
	 *    H L                    Heavy Finisher
	 *    hold H                 ChargedHeavy (guard break)
	 *    sprint + L             DashStrike (lunge), continues into Light2
	 *    dodge, then L          EvasiveSlash
	 *    perfect block, then L  Riposte
	 */
	NAGARA_API void MakeDefaultSwordCombo(TArray<FNagaraAttackStep>& OutSteps, int32& OutLightStart, int32& OutHeavyStart, int32& OutChargedStep);
}
