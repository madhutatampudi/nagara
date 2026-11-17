// NAGARA - the four Astras (story bible §16.1, §7.3): data, feel tuning and pure rules.
//   1 Vajra Breaker   - energy-charged ground strike that cracks the ground in a cone ahead
//   2 Serpent's Reach - emerald serpentine crescent that travels, pierces and knocks enemies aside
//   3 Divine Bastion  - temporary barrier dome: absorbs damage, repels projectiles and pushes things out, then shatters
//   4 Vajra Storm     - the ultimate: massive shockwave, divine strikes raining around the warrior, timed empowered state
// The pure rules at the bottom have no world access and are unit tested in Tests/NagaraAstraTests.cpp.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraTypes.generated.h"

class UAnimSequenceBase;
class USoundBase;
class UForceFeedbackEffect;
class UCameraShakeBase;
class ANagaraAstraEffect;

UENUM(BlueprintType)
enum class ENagaraAstraType : uint8
{
	VajraBreaker,
	SerpentsReach,
	DivineBastion,
	VajraStorm,
	Count UMETA(Hidden)
};

/** Everything that makes one moment of an Astra feel strong: hit-stop, camera, light, rumble, sound. */
USTRUCT(BlueprintType)
struct FNagaraAstraFeel
{
	GENERATED_BODY()

	/** Freeze length in REAL seconds (unaffected by the freeze itself). 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|HitStop", meta=(ClampMin=0, ClampMax=0.25, Units="s"))
	float HitStopDuration = 0.06f;

	/** Time dilation during the freeze (0.05 = nearly frozen) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|HitStop", meta=(ClampMin=0.01, ClampMax=1))
	float HitStopDilation = 0.08f;

	/** true = slow the whole world (ultimate only); false = only the caster and the actors it hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|HitStop")
	bool bGlobalHitStop = false;

	/** Procedural camera shake amplitude (cm of camera offset at the peak) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(ClampMin=0, Units="cm"))
	float ShakeAmplitude = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(ClampMin=0, Units="s"))
	float ShakeDuration = 0.35f;

	/** Noise frequency of the shake (Hz). Lower = heavier, rolling shake. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(ClampMin=1))
	float ShakeFrequency = 18.f;

	/** Degrees added to the field of view at the punch peak (negative = zoom in). Eases back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(ClampMin=-30, ClampMax=30))
	float FOVKick = 6.f;

	/** Seconds to reach the FOV peak (eased out) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(ClampMin=0.01, Units="s"))
	float FOVKickIn = 0.06f;

	/** Seconds to ease the FOV back to normal */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(ClampMin=0.01, Units="s"))
	float FOVKickOut = 0.45f;

	/** Spring-arm push (cm, + = camera pulls back) that eases in and out with the FOV punch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera", meta=(Units="cm"))
	float CameraArmPush = 30.f;

	/** Optional authored camera shake, played on top of the procedural one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Camera")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	/** Optional controller rumble asset (hook; none is authored yet) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Rumble")
	TObjectPtr<UForceFeedbackEffect> ForceFeedback;

	/** Rumble strength passed to OnAstraRumble for Blueprint / platform haptics (0..1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Rumble", meta=(ClampMin=0, ClampMax=1))
	float RumbleIntensity = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Rumble", meta=(ClampMin=0, Units="s"))
	float RumbleDuration = 0.25f;

	/** Sound hook (empty until audio exists) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Sound")
	TObjectPtr<USoundBase> Sound;

	/** Peak of the effect's light pulse */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Light", meta=(ClampMin=0))
	float LightIntensity = 60000.f;

	/** Eye / forehead glow strength sent to OnAstraGlow (0..1+) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feel|Light", meta=(ClampMin=0))
	float Glow = 1.f;
};

/** One Astra: numbers, animation, procedural motion, effect class and feel. Edited on the hero's combat component. */
USTRUCT(BlueprintType)
struct FNagaraAstraSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra")
	ENagaraAstraType Type = ENagaraAstraType::VajraBreaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra")
	FName Name;

	/** Upgrade level 1..3 (bible: three upgrade levels per Astra) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Astra", meta=(ClampMin=1, ClampMax=3))
	int32 Level = 1;

	// ---- cost
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Cost", meta=(ClampMin=0))
	float EnergyCost = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Cost", meta=(ClampMin=0, Units="s"))
	float Cooldown = 6.f;

	// ---- damage
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Damage", meta=(ClampMin=0))
	float Damage = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Damage", meta=(ClampMin=0))
	float PoiseDamage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Damage")
	bool bGuardBreak = true;

	/** Secondary hits: Vajra Storm's divine strikes, Divine Bastion's shatter */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Damage", meta=(ClampMin=0))
	float SecondaryDamage = 0.f;

	// ---- physics
	/** Horizontal knockback speed given to fighters (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, Units="cm/s"))
	float Knockback = 700.f;

	/** Upward speed given to fighters whose poise breaks (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, Units="cm/s"))
	float Launch = 400.f;

	/** Impulse sent to breakables / ragdoll dummies (kg*cm/s). Breakable wall threshold is 30000. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0))
	float ImpactImpulse = 45000.f;

	/** Speed change given to loose physics props (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, Units="cm/s"))
	float PropSpeed = 900.f;

	/** Fraction of PropSpeed sent upward (props arc instead of sliding) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, ClampMax=2))
	float PropLift = 0.5f;

	/** Random spin given to props (deg/s) so they tumble */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0))
	float PropSpin = 540.f;

	// ---- shape
	/** Reach of the strike / travel distance of the slash (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=0, Units="cm"))
	float Range = 900.f;

	/** Hit radius: cone near radius, slash half-width, barrier radius, shockwave radius (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=0, Units="cm"))
	float Radius = 150.f;

	/** Full cone angle (Vajra Breaker) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=0, ClampMax=360))
	float ConeDegrees = 50.f;

	/** Travel speed of the wave front / slash (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=1, Units="cm/s"))
	float Speed = 2400.f;

	/** Barrier life / strike window (s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=0, Units="s"))
	float Duration = 0.f;

	/** Number of divine strikes (Vajra Storm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=0))
	int32 Count = 0;

	/** Radius of each secondary hit (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Shape", meta=(ClampMin=0, Units="cm"))
	float SecondaryRadius = 0.f;

	// ---- barrier (Divine Bastion)
	/** Damage the barrier soaks before it shatters early */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Barrier", meta=(ClampMin=0))
	float BarrierHP = 0.f;

	/** Fraction of each absorbed hit that still reaches the player */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Barrier", meta=(ClampMin=0, ClampMax=1))
	float BarrierLeak = 0.1f;

	// ---- empowered state (Vajra Storm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Empower", meta=(ClampMin=0, Units="s"))
	float EmpowerTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Empower", meta=(ClampMin=1))
	float EmpowerDamageMultiplier = 1.f;

	// ---- timing: anticipation -> impact -> follow-through
	/** Total time the hero is committed to the cast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Timing", meta=(ClampMin=0.05, Units="s"))
	float CastTime = 0.8f;

	/** Press to impact (the anticipation) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Timing", meta=(ClampMin=0, Units="s"))
	float ImpactDelay = 0.3f;

	// ---- animation (mannequin sequence played as a dynamic montage)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Animation")
	TObjectPtr<UAnimSequenceBase> Anim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Animation")
	FName SlotName = TEXT("DefaultSlot");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Animation", meta=(ClampMin=0.1))
	float PlayRate = 1.f;

	/** Seconds into the animation to start (skip a slow wind-up) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Animation", meta=(ClampMin=0, Units="s"))
	float AnimStartTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Animation", meta=(ClampMin=0, ClampMax=0.5, Units="s"))
	float BlendIn = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Animation", meta=(ClampMin=0, ClampMax=0.5, Units="s"))
	float BlendOut = 0.22f;

	// ---- procedural motion (eased; velocity driven so the capsule never teleports)
	/** Forward travel during the cast (cm). Negative = recoil backwards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Motion", meta=(Units="cm"))
	float LungeDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Motion", meta=(ClampMin=0, Units="s"))
	float LungeStart = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Motion", meta=(ClampMin=0.01, Units="s"))
	float LungeTime = 0.2f;

	/** Rise before the slam (cm, 0 = stay grounded) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Motion", meta=(ClampMin=0, Units="cm"))
	float HoverHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Motion", meta=(ClampMin=0.01, Units="s"))
	float HoverTime = 0.4f;

	/** Downward speed of the slam after the hover (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Motion", meta=(ClampMin=0, Units="cm/s"))
	float SlamSpeed = 1600.f;

	// ---- presentation
	/** Effect actor (C++ default works without content; phase6_astras.py assigns Blueprint children with materials) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Effect")
	TSubclassOf<ANagaraAstraEffect> EffectClass;

	/** Played at the press: small FOV pull, glow, cast sound (anticipation) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Feel")
	FNagaraAstraFeel CastFeel;

	/** Played at the impact */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Feel")
	FNagaraAstraFeel ImpactFeel;

	/** Played per secondary hit (each strike, slash connect, barrier absorb) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Feel")
	FNagaraAstraFeel HitFeel;
};

namespace NagaraAstra
{
	/** Default tuning for all four Astras, in slot order 1..4 (defined in NagaraAstraTypes.cpp) */
	NAGARA_API void MakeDefaultSpecs(TArray<FNagaraAstraSpec>& OutSpecs);

	/** Damage multiplier for an upgrade level (1 -> 1.0, 2 -> 1.25, 3 -> 1.5) */
	inline float LevelDamageScale(int32 Level)
	{
		return 1.f + 0.25f * float(FMath::Clamp(Level, 1, 3) - 1);
	}

	/** Size multiplier for an upgrade level (1 -> 1.0, 2 -> 1.1, 3 -> 1.2) */
	inline float LevelSizeScale(int32 Level)
	{
		return 1.f + 0.1f * float(FMath::Clamp(Level, 1, 3) - 1);
	}

	/** An Astra can be cast when its cooldown is over and the energy covers its cost */
	inline bool CanCast(float Energy, float Cost, double Now, double ReadyTime)
	{
		return Now >= ReadyTime && Energy + KINDA_SMALL_NUMBER >= Cost;
	}

	inline float AddEnergy(float Energy, float Amount, float MaxEnergy)
	{
		return FMath::Clamp(Energy + Amount, 0.f, FMath::Max(MaxEnergy, 0.f));
	}

	/** Remaining fraction of a cooldown, 1 = just cast, 0 = ready */
	inline float CooldownFraction(double Now, double ReadyTime, float Cooldown)
	{
		return Cooldown > 0.f ? FMath::Clamp(float(ReadyTime - Now) / Cooldown, 0.f, 1.f) : 0.f;
	}

	/** True if Point lies in the forward cone (Vajra Breaker). Points within NearRadius always count (the slam itself). */
	inline bool IsInsideCone(const FVector& Origin, const FVector& Forward, const FVector& Point, float Range, float ConeDegrees, float NearRadius)
	{
		const FVector To = FVector(Point.X - Origin.X, Point.Y - Origin.Y, 0.0);
		const float Dist = To.Size();
		if (Dist <= NearRadius)
		{
			return true;
		}
		if (Dist > Range)
		{
			return false;
		}
		const float Dot = FVector::DotProduct(To / FMath::Max(Dist, 0.001f), Forward.GetSafeNormal2D());
		return Dot >= FMath::Cos(FMath::DegreesToRadians(ConeDegrees * 0.5f));
	}

	/**
	 *  Divine Bastion: the barrier soaks a hit. BarrierHP drops by the soaked part; returns the damage that still
	 *  reaches the player (the leak, plus any overflow once the barrier is spent).
	 */
	inline float AbsorbBarrierDamage(float& InOutBarrierHP, float Incoming, float Leak)
	{
		Incoming = FMath::Max(Incoming, 0.f);
		if (InOutBarrierHP <= 0.f)
		{
			return Incoming;
		}
		const float Leaked = Incoming * FMath::Clamp(Leak, 0.f, 1.f);
		const float ToSoak = Incoming - Leaked;
		const float Soaked = FMath::Min(ToSoak, InOutBarrierHP);
		InOutBarrierHP -= Soaked;
		return Leaked + (ToSoak - Soaked);
	}

	/** Serpent's Reach: horizontal unit vector pushing a target sideways, away from the slash's path */
	inline FVector SideKnockDir(const FVector& PathDir, const FVector& FromPathToTarget)
	{
		const FVector Fwd = PathDir.GetSafeNormal2D();
		FVector Side(-Fwd.Y, Fwd.X, 0.0);
		if (FVector::DotProduct(Side, FromPathToTarget) < 0.0)
		{
			Side = -Side;
		}
		return Side;
	}

	/**
	 *  Smooth travel profile: speed at time T of a move covering Distance in Duration with zero speed at both ends
	 *  (the derivative of smoothstep). Integrating it over [0, Duration] gives exactly Distance at any frame rate.
	 */
	inline float SmoothTravelSpeed(float Distance, float Duration, float T)
	{
		if (Duration <= 0.f || T < 0.f || T > Duration)
		{
			return 0.f;
		}
		const float U = T / Duration;
		return Distance * 6.f * U * (1.f - U) / Duration;
	}

	/** Exact distance travelled by SmoothTravelSpeed between T0 and T1 (frame-rate independent integration) */
	inline float SmoothTravelDelta(float Distance, float Duration, float T0, float T1)
	{
		auto S = [Duration](float T) { const float U = FMath::Clamp(T / FMath::Max(Duration, 0.0001f), 0.f, 1.f); return U * U * (3.f - 2.f * U); };
		return Distance * (S(T1) - S(T0));
	}

	/** Ease-out with a small overshoot (barrier pop): 0 -> 1, peaks ~1.1 */
	inline float EaseOutBack(float U, float Overshoot = 1.70158f)
	{
		U = FMath::Clamp(U, 0.f, 1.f) - 1.f;
		return 1.f + (Overshoot + 1.f) * U * U * U + Overshoot * U * U;
	}

	/** Frame-rate independent exponential approach factor (use as Lerp alpha) */
	inline float ExpAlpha(float Rate, float DeltaSeconds)
	{
		return 1.f - FMath::Exp(-FMath::Max(Rate, 0.f) * FMath::Max(DeltaSeconds, 0.f));
	}

	/** Particle size envelope: eased grow over the first GrowIn of life, eased shrink over the last ShrinkOut (never pops) */
	inline float SizeEnvelope(float U, float GrowIn = 0.1f, float ShrinkOut = 0.4f)
	{
		U = FMath::Clamp(U, 0.f, 1.f);
		float E = 1.f;
		if (GrowIn > 0.f && U < GrowIn)
		{
			E = FMath::InterpEaseOut(0.f, 1.f, U / GrowIn, 2.f);
		}
		if (ShrinkOut > 0.f && U > 1.f - ShrinkOut)
		{
			E *= FMath::InterpEaseIn(1.f, 0.f, (U - (1.f - ShrinkOut)) / ShrinkOut, 2.f);
		}
		return E;
	}

	/** Camera punch envelope: eased rise to 1 over InTime, eased fall to 0 over OutTime */
	inline float PunchEnvelope(float T, float InTime, float OutTime)
	{
		if (T <= 0.f)
		{
			return 0.f;
		}
		if (T < InTime)
		{
			return FMath::InterpEaseOut(0.f, 1.f, T / FMath::Max(InTime, 0.001f), 2.f);
		}
		const float U = (T - InTime) / FMath::Max(OutTime, 0.001f);
		return U >= 1.f ? 0.f : FMath::InterpEaseInOut(1.f, 0.f, U, 2.f);
	}

	/** Vajra Storm strike times: Count strikes spread over Window after Start, with deterministic jitter */
	inline void MakeStrikeTimes(int32 Count, float Start, float Window, int32 Seed, TArray<float>& OutTimes)
	{
		OutTimes.Reset();
		if (Count <= 0)
		{
			return;
		}
		FRandomStream Rng(Seed);
		const float Gap = Window / float(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			OutTimes.Add(Start + Gap * (float(i) + 0.5f + Rng.FRandRange(-0.3f, 0.3f)));
		}
	}
}
