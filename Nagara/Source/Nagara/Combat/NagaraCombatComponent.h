// NAGARA - player combat: data-driven sword combos, charged heavy, block / perfect block, dodge, stagger, health and the Astra.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NagaraCombatTypes.h"
#include "NagaraAstraTypes.h"
#include "NagaraBreathRules.h"
#include "NagaraItems.h"
#include "NagaraLoot.h"
#include "WeaponTrailLiteTypes.h"
#include "NagaraCombatComponent.generated.h"

class ACharacter;
class UAnimInstance;
class UAnimMontage;
class UAnimSequenceBase;
class UNagaraComboData;
class UPrimitiveComponent;
class ANagaraAstraBurst;
class ANagaraAstraEffect;
class ANagaraHitSparks;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraCombatStepEvent, FName, StepName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraCombatHitEvent, ENagaraHitResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNagaraCombatHealthEvent, float, CurrentHP, float, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraAstraEvent, ENagaraAstraType, Astra);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraAstraGlowEvent, float, Intensity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNagaraAstraRumbleEvent, float, Intensity, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraVajraStormEvent, bool, bEmpowered);

class UStaticMeshComponent;
class UNagaraCombatComponent;

namespace NagaraCombat
{
	/** Preserve the authored 60 Hz turn response across frame rates. */
	inline float AttackTurnAlpha(float Seconds, float Speed)
	{
		if (Seconds <= 0.f) { return 0.f; }
		if (Speed <= 0.f || Speed >= 60.f) { return 1.f; }
		return 1.f - FMath::Pow(1.f - Speed / 60.f, Seconds * 60.f);
	}

	/** Portion of a forward montage tick inside the damage window, in frame fractions. */
	inline bool ClipBladeInterval(float Previous, float Current, float Start, float End, float& From, float& To)
	{
		if (Current <= Previous || FMath::Min(Current, End) <= FMath::Max(Previous, Start))
		{
			return false;
		}
		From = (FMath::Max(Previous, Start) - Previous) / (Current - Previous);
		To = (FMath::Min(Current, End) - Previous) / (Current - Previous);
		return true;
	}
}

/** Runs the blade trace after animation has posed the sword for this frame (TG_PostUpdateWork) */
struct FNagaraBladeTraceTickFunction : public FTickFunction
{
	UNagaraCombatComponent* Target = nullptr;
	virtual void ExecuteTick(float DeltaTime, ELevelTick TickType, ENamedThreads::Type CurrentThread, const FGraphEventRef& MyCompletionGraphEvent) override;
	virtual FString DiagnosticMessage() override { return TEXT("NagaraBladeTrace"); }
};

/** What the blade did during the last attack step (runtime checks and tuning: the hit-timing calibration) */
struct FNagaraBladeStats
{
	FName Step;
	/** False = this step used the old sphere in front of the body (blade trace off, no blade, no hit frame, or a ground slam) */
	bool bBladeWindow = false;
	/** Authored hit frame and the blade window around it, in montage seconds */
	float HitNotifyTime = -1.f;
	float WindowStart = -1.f;
	float WindowEnd = -1.f;
	/** Montage seconds of the blade's first contact with a fighter (-1 = it never touched one) */
	float FirstContactTime = -1.f;
	/** Furthest the blade tip got from the character's centre, flat (cm) */
	float MaxTipReach = 0.f;
	/** Grip-to-tip length the trace used (cm, includes BladeReachBonus) */
	float BladeLength = 0.f;
	/** Frames traced and sphere sweeps made */
	int32 Samples = 0;
	int32 Sweeps = 0;
};

/** Fab effects for one Astra (owner's packs, 2026-11-30; Docs/Plans/2026-11-30-fab-assets-plan.md rows 5-9): a Niagara
 *  system under the feet while it is cast, and one where it lands. Colour goes to the systems' Color* user parameters. */
/** How one weight of blow feels when it lands (2026-12-10 combat feel). Units in each comment. */
USTRUCT(BlueprintType)
struct FNagaraHitFeel
{
	GENERATED_BODY()

	/** Freeze of attacker and target, seconds (world time at the 0.05 dilation) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel", meta=(ClampMin=0, Units="s"))
	float HitStop = 0.05f;

	/** Camera shake size, cm of camera offset (scaled by the player's Camera Shake setting, 0 with Reduce Motion) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel", meta=(ClampMin=0, Units="cm"))
	float ShakeAmplitude = 0.f;

	/** Camera shake length, seconds */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel", meta=(ClampMin=0, Units="s"))
	float ShakeDuration = 0.1f;

	/** Field-of-view kick on impact, degrees (negative = push in; scaled like the shake) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel", meta=(Units="deg"))
	float FOVKick = 0.f;

	/** Camera arm push on impact, cm (negative = toward the hero; scaled like the shake) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel", meta=(Units="cm"))
	float ArmPush = 0.f;

	/** Full-screen impact frame length, seconds; 0 = none (also off with Reduce Motion) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel", meta=(ClampMin=0, Units="s"))
	float ImpactFrame = 0.f;
};

USTRUCT(BlueprintType)
struct FNagaraAstraFabFX
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX")
	TSoftObjectPtr<class UNiagaraSystem> Cast;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX")
	TSoftObjectPtr<class UNiagaraSystem> Impact;

	/** tint for the systems' Color* parameters (emerald for the hero's Astras, gold for the Storm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX")
	FLinearColor Color = FLinearColor(0.04f, 1.f, 0.38f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX", meta=(ClampMin=0.05))
	float CastScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX", meta=(ClampMin=0.05))
	float ImpactScale = 1.f;

	/** where the impact effect sits: this far ahead of the feet (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX", meta=(Units="cm"))
	float ImpactForward = 0.f;

	/** keep the impact effect's own colours (systems whose colour is a curve, not a Color parameter) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX")
	bool bImpactOwnColors = false;

	/** float user parameters set on the impact effect (e.g. Scale_Mesh1 0 drops a pack's ice crystals) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Fab FX")
	TMap<FName, float> ImpactFloats;
};

UCLASS(ClassGroup=(Nagara), meta=(BlueprintSpawnableComponent))
class UNagaraCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UNagaraCombatComponent();

	// ---------------- Tuning ----------------

	/** The weapon's combo string */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<UNagaraComboData> ComboData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	FNagaraDefenseTuning Defense;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Health", meta=(ClampMin=1))
	float MaxHP = 100.f;

	/** Global attack animation speed (1 = authored speed). Above 1 feels snappier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Combo", meta=(ClampMin=0.5, ClampMax=2))
	float AttackSpeedScale = 1.2f;

	/** How fast the character turns toward its attack / block target (higher = snappier) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin=1))
	float FacingInterpSpeed = 20.f;

	/** While blocking, the guard turns to face the nearest enemy inside this radius (else the camera direction) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block", meta=(ClampMin=0, Units="cm"))
	float BlockTrackRadius = 700.f;

	/** Movement speed multiplier while attacking */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(ClampMin=0, ClampMax=1))
	float AttackMoveScale = 0.15f;

	/** Movement speed multiplier while blocking */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(ClampMin=0, ClampMax=1))
	float BlockMoveScale = 0.45f;

	/** Attacks turn toward the nearest enemy inside this radius... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin=0, Units="cm"))
	float SoftLockRadius = 450.f;

	/** ...and inside this cone (full angle) around the stick / facing direction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin=0, ClampMax=360))
	float SoftLockAngle = 120.f;

	// ---- Hard target lock (boss doc section 8). Toggle: middle mouse / right stick click. Soft lock is unchanged when not locked.

	/** Toggling the lock picks the nearest enemy inside this radius... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=0, Units="cm"))
	float HardLockAcquireRadius = 2000.f;

	/** ...and inside this cone (full angle) around where the camera looks */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=0, ClampMax=360))
	float HardLockAcquireAngle = 100.f;

	/** The lock breaks when the target is farther than this (a boss charge covers 18 m, so 25 m) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=0, Units="cm"))
	float HardLockMaxRange = 2500.f;

	/** The lock breaks after the target has been out of line of sight this long */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=0, Units="s"))
	float HardLockLosGrace = 1.5f;

	/** Where the target's chest sits on screen while locked: 0 = top edge, 1 = bottom (0.35-0.45 per the boss doc) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=0.2, ClampMax=0.8))
	float HardLockChestScreenFrac = 0.4f;

	/** How fast the camera turns onto the target (higher = snappier) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=1))
	float HardLockCameraSpeed = 12.f;

	/** Chest height above the target's origin as a share of its capsule half height */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|HardLock", meta=(ClampMin=0, ClampMax=1))
	float HardLockChestHeightShare = 0.35f;

	/** Toggles the hard lock: on picks the nearest valid enemy in the forward cone (false if none), off clears it */
	UFUNCTION(BlueprintCallable, Category="Combat|HardLock")
	bool ToggleHardLock();

	UFUNCTION(BlueprintPure, Category="Combat|HardLock")
	AActor* GetHardLockTarget() const { return HardLockTarget.Get(); }

	UFUNCTION(BlueprintPure, Category="Combat|HardLock")
	bool IsHardLocked() const { return HardLockTarget.IsValid(); }

	/** World position of the locked target's chest (the camera's aim point) */
	FVector GetHardLockChest() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="cm/s"))
	float DodgeSpeed = 2950.f; // PEAK burst speed (2026-12-10: was a flat 1100); ~3.2 m travelled with the curve below (measured 2.5 m at 2300)

	/** Seconds the dodge speed ramps up from 0 to DodgeSpeed (no one-frame pop) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0.001, Units="s"))
	float DodgeBlendInTime = 0.04f;

	/** Ease-out exponent of the burst: 1 = linear fade to a stop, higher = fast start, soft landing */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0.1))
	float DodgeEaseOutPower = 1.2f;

	/** From this many seconds into the dodge a buffered attack cancels the recovery and comes out (the dodge is still 0.45 s otherwise) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeCancelTime = 0.34f;

	/** Seconds the dodge drives the character (the speed curve runs over this time) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeDriveTime = 0.34f;

	/** Total dodge time before control returns */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeCooldown = 0.3f;

	/** A dodge pressed while one is impossible (mid-dodge, staggered, casting) comes out if it becomes possible within this */
	UPROPERTY(EditAnywhere, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeBufferTime = 0.35f;

	/** Moving breaks out of a swing's recovery this long after its combo point */
	UPROPERTY(EditAnywhere, Category="Combat|Combo", meta=(ClampMin=0, Units="s"))
	float MoveCancelDelay = 0.06f;

	/** After a swing ends (walked out of, or played to its end), a light attack within this still carries the string on */
	UPROPERTY(EditAnywhere, Category="Combat|Combo", meta=(ClampMin=0, Units="s"))
	float ComboMemoryTime = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeBackAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeLeftAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeRightAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0.1))
	float DodgeAnimRate = 1.4f;

	/** Sekiro sword-guard & deflect animations */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockRaiseAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockDeflectAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockHitAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockGuardBreakAnim;

	/** Hit-stun after an unblocked hit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float HitStunTime = 0.35f;

	/** Stagger after the guard is broken */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float GuardBreakStunTime = 1.0f;

	/** Stagger given to an attacker whose hit was perfect-blocked */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float PerfectBlockStaggerTime = 1.5f;

	/** Per-weight impact feel: light blows are tiny, heavy medium, charged / Earthshaker / Skyfall strong with an impact frame */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	FNagaraHitFeel LightFeel = FNagaraHitFeel{0.055f, 1.5f, 0.10f, 0.f, 0.f, 0.f};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	FNagaraHitFeel HeavyFeel = FNagaraHitFeel{0.10f, 4.f, 0.18f, -1.5f, -10.f, 0.f};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	FNagaraHitFeel ChargedFeel = FNagaraHitFeel{0.14f, 8.f, 0.28f, -3.5f, -30.f, 0.07f};

	/** Impact frame (seconds) when a guard is broken or a perfect parry lands */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel", meta=(ClampMin=0, Units="s"))
	float ParryImpactFrame = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions")
	TArray<TObjectPtr<UAnimSequenceBase>> LightHitReacts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions")
	TObjectPtr<UAnimSequenceBase> HeavyHitReact;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions")
	TObjectPtr<UAnimSequenceBase> DeathAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float RespawnDelay = 3.f;

	/** Brief freeze of attacker and target when a hit lands (0 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel", meta=(ClampMin=0, Units="s"))
	float HitStopDuration = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel", meta=(ClampMin=0.01, ClampMax=1))
	float HitStopDilation = 0.05f;

	/** Small flash spawned on a perfect block */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	TSubclassOf<ANagaraAstraBurst> PerfectBlockFXClass;

	/** Melee blows throw sparks (gold) or an emerald ring (guarded) from one pooled effect actor. Off = no melee sparks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	bool bMeleeHitSparks = true;

	/** Blows that land on an enemy draw blood (droplets and a splat from one pooled ANagaraBloodBurst; owner priority
	 *  2026-11-29). nagara.Blood 0 also turns it off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	bool bBloodOnHit = true;

	// ---------------- Hit timing: the blade decides when and where a swing lands ----------------

	/**
	 *  On: the sword's blade (the owner's static mesh tagged NagaraBlade) is swept every frame through a short window around each
	 *  attack's authored hit frame, so a swing lands when and where the blade really touches. Off: the old single sphere in front
	 *  of the body at the hit frame. Ground slams (AreaRadius) always use their circle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Hit Timing")
	bool bBladeHitTrace = true;

	/** Seconds of montage time before the authored hit frame that the blade can already hit (a step's HitWindowLead overrides) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=0, Units="s"))
	float BladeWindowLead = 0.12f;

	/** Seconds after the authored hit frame that the blade can still hit (a step's HitWindowTrail overrides) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=0, Units="s"))
	float BladeWindowTrail = 0.12f;

	/** Radius of the spheres swept along the blade: forgiveness on top of the blade itself */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=1, Units="cm"))
	float BladeTraceRadius = 20.f;

	/** Extra reach traced past the blade tip */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=0, Units="cm"))
	float BladeReachBonus = 20.f;

	/** Points traced along the blade, grip to tip */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=2, ClampMax=12))
	int32 BladeTracePoints = 5;

	/** The blade's movement between two frames is swept in pieces no longer than this, so a fast swing at 30 FPS cannot skip a target */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=5, Units="cm"))
	float BladeMaxSubstep = 25.f;

	/** An attack whose soft-lock target stands farther than this (centre to centre) steps in toward it, so the blade can reach */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=0, Units="cm"))
	float AttackStrikeDistance = 165.f;

	/** Most an attack steps in toward its target (0 = never: pure spacing) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=0, Units="cm"))
	float AttackMaxStepIn = 90.f;

	// ---------------- Finishers: Light on an enemy open to one (perfect-block stagger, guard break, posture break) ----------------

	/** A finisher starts on an open enemy within this distance (centre to centre)... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=0, Units="cm"))
	float FinisherRange = 280.f;

	/** ...and inside this cone (full angle) around the stick / facing direction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=0, ClampMax=360))
	float FinisherConeDegrees = 140.f;

	/** The hero closes to this distance from the enemy (centre to centre) at the start of the finisher */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=50, Units="cm"))
	float FinisherStandDistance = 120.f;

	/** Finisher swing speed relative to the step's own (below 1 = weightier) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=0.3, ClampMax=2))
	float FinisherPlayRate = 0.8f;

	/** Hit-stop when the finisher's blow lands (longer than a normal hit's) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=0, Units="s"))
	float FinisherHitStop = 0.14f;

	/** Black-and-white impact frame when the blow lands (off with Reduce Motion in the settings, or here) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Finisher")
	bool bFinisherImpactFrame = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=0, Units="s"))
	float FinisherImpactFrameTime = 0.12f;

	/** Seconds the enemy holds still for the finisher (until the blow lands) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Finisher", meta=(ClampMin=0.2, Units="s"))
	float FinisherHoldTime = 1.5f;

	/** Seconds the step-in takes, eased, from the start of the swing */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=0.02, Units="s"))
	float AttackStepInTime = 0.15f;

	/** A blade jump longer than this between frames is the sword changing hands or a teleport, not a swing: the sweep restarts there */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Hit Timing", meta=(ClampMin=50, Units="cm"))
	float BladeTeleportDistance = 150.f;

	// ---------------- blade trail (plan row 2: the owner's Modular Weapon Trails Lite; nagara.SwingTrail 0 turns it off) ----------------

	/** Seconds of montage time before the authored hit frame that the blade trail starts drawing (the swing's wind-through) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Blade Trail", meta=(ClampMin=0, Units="s"))
	float SwingTrailLead = 0.2f;

	/** Seconds after the authored hit frame that the blade trail keeps drawing (the follow-through) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Blade Trail", meta=(ClampMin=0, Units="s"))
	float SwingTrailTail = 0.12f;

	/** Poise damage from which a swing gets the heavy trail */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Blade Trail", meta=(ClampMin=0))
	float SwingTrailHeavyPoise = 15.f;

	/** Poise damage from which a swing gets the special trail (finishers always do) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Blade Trail", meta=(ClampMin=0))
	float SwingTrailSpecialPoise = 35.f;

	/** Trail tint for light, heavy and special swings (steel, warm steel, gold: the game's palette) */
	UPROPERTY(EditAnywhere, Category="Combat|Blade Trail")
	FLinearColor SwingTrailColors[3] = { FLinearColor(0.80f, 0.86f, 1.f), FLinearColor(1.f, 0.9f, 0.72f), FLinearColor(1.f, 0.72f, 0.25f) };

	/** Trail opacity for light, heavy and special swings */
	UPROPERTY(EditAnywhere, Category="Combat|Blade Trail", meta=(ClampMin=0, ClampMax=1))
	float SwingTrailOpacity[3] = { 0.22f, 0.35f, 0.5f };

	/** Seconds each part of the trail stays visible, for light, heavy and special swings */
	UPROPERTY(EditAnywhere, Category="Combat|Blade Trail", meta=(ClampMin=0.05, Units="s"))
	float SwingTrailLifetime[3] = { 0.16f, 0.22f, 0.3f };

	/** Slash arc effect (Knife_light NE_attack*) on heavy and special blows only (never lights): index 0 heavy, 1 special. Off with nagara.SwingArcs 0 or Reduce Motion */
	UPROPERTY(EditAnywhere, Category="Combat|Slash Arc")
	TSoftObjectPtr<class UNiagaraSystem> SwingArcSystems[2];

	/** Keeps them in memory: unheld, the engine drops them and the first heavy blow froze ~0.8 s loading them again (2026-12-16) */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UNiagaraSystem>> LoadedArcs;

	/** Arc scale for heavy and special blows, how far in front of the hero it starts, and its height above the feet (cm) */
	UPROPERTY(EditAnywhere, Category="Combat|Slash Arc")
	float SwingArcScale[2] = { 0.9f, 1.25f };

	UPROPERTY(EditAnywhere, Category="Combat|Slash Arc")
	float SwingArcForward = 40.f;

	UPROPERTY(EditAnywhere, Category="Combat|Slash Arc")
	float SwingArcHeight = 95.f;

	/** Share of the blade the trail covers, measured from the tip (1 = grip to tip) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Blade Trail", meta=(ClampMin=0.1, ClampMax=1))
	float SwingTrailWidth = 0.45f;

	/** Trail tint while the hero is empowered by an Astra (emerald) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Blade Trail")
	FLinearColor SwingTrailEmpoweredColor = FLinearColor(0.04f, 1.f, 0.38f);

	/** Blade trails started so far, for checks */
	int32 GetSwingTrailsStarted() const { return SwingTrailsStarted; }
	/** draws, starts and stops the blade trail; run by the blade tick after animation */
	void TickSwingTrail();

	// ---------------- Legacy Agni burst (orange prototype; kept working, used only if bUseLegacyAgniAstra) ----------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="s"))
	float AstraCooldown = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm"))
	float AstraRadius = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0))
	float AstraDamage = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0))
	float AstraPoiseDamage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm/s"))
	float AstraKnockback = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm/s"))
	float AstraLaunch = 450.f;

	/** Impulse sent to breakables / ragdoll dummies in the blast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0))
	float AstraImpactImpulse = 45000.f;

	/** Speed given to loose physics props in the blast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm/s"))
	float AstraPropSpeed = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="s"))
	float AstraCastTime = 0.6f;

	/** Delay from pressing the Astra to the blast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="s"))
	float AstraBurstDelay = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra")
	TObjectPtr<UAnimSequenceBase> AstraAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra")
	TSubclassOf<ANagaraAstraBurst> AstraFXClass;

	// ---------------- The four Astras (story bible §16.1; emerald with gold accents) ----------------

	/** true = E fires the old orange Agni burst above instead of the four Astras (bible §2A.2: prototype, not canon) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Astras")
	bool bUseLegacyAgniAstra = false;

	/** Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm (slots 1..4) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras", meta=(TitleProperty="Name"))
	TArray<FNagaraAstraSpec> AstraSpecs;

	/** Astra energy: charged by landing attacks and blocking, slow regeneration (bible §16) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=1))
	float MaxAstraEnergy = 100.f;

	/** Energy at the start of a run / after a respawn */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float StartAstraEnergy = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyPerHit = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyPerBlock = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyPerPerfectBlock = 15.f;

	/** Energy per second, always on (slow) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyRegen = 1.5f;

	/** Scales every Astra camera shake and FOV punch (accessibility / reduced motion; 0 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Astras|Feel", meta=(ClampMin=0, ClampMax=2))
	float AstraCameraShakeScale = 1.f;

	/** Fired when an Astra is cast (press) and when it lands (impact) */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraEvent OnAstraCast;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraEvent OnAstraImpact;

	/** Eye / forehead / armour-gem glow hook (bible §7.3): Intensity eases back to 0 by itself */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraGlowEvent OnAstraGlow;

	/** Controller / phone haptics hook, fired with every Astra feel moment */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraRumbleEvent OnAstraRumble;

	/** Vajra Storm empowered state began / ended: hook for the divine-warrior armour and helmet (needs art) */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraVajraStormEvent OnVajraStormChanged;

	// ---------------- Events ----------------

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraCombatStepEvent OnStepStarted;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraCombatHitEvent OnHitReceived;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraCombatHealthEvent OnHealthChanged;

	// ---------------- Inputs (routed from the character's Do* functions) ----------------

	void LightAttack();
	void HeavyAttackStart();
	void HeavyAttackEnd();
	void BlockStart();
	void BlockEnd();
	void Dodge();
	/** E / RB: casts the selected Astra (or the legacy Agni burst) */
	void Astra();

	/** Casts one Astra (keys 1-4, D-pad, touch buttons) and selects it. Returns false if not ready / not enough energy. */
	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	bool CastAstra(ENagaraAstraType Type);

	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void SelectAstra(ENagaraAstraType Type);

	/** Steps the selection by +1 / -1 */
	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void CycleAstra(int32 Direction);

	// ---------------- Montage notify hooks (ICombatAttacker on the owner) ----------------

	void HandleAttackTrace();
	void HandleCheckCombo();
	void HandleCheckChargedAttack();

	/** Blade trace for this frame (called by BladeTick after animation) */
	void TickBladeTrace();

	/** What the blade did during the current / last attack step */
	const FNagaraBladeStats& GetBladeStats() const { return BladeStats; }
	/** World grip and tip of the blade this frame (tip includes BladeReachBonus). False if the owner has no blade. */
	bool GetBladeSegment(FVector& OutGrip, FVector& OutTip) const;

	/** Runtime checks: starts the named attack step from neutral (no input rules). False if unknown or it could not play. */
	bool DebugStartStep(FName StepName);

	/** True from the start of a finisher until its swing ends (the hero cannot be hurt meanwhile) */
	/** The swing is past its combo point: a press chains at once, moving breaks out */
	bool IsComboOpen() const { return ComboOpenTime > 0.0 && State == ENagaraCombatState::Attacking; }
	bool IsFinishing() const { return bFinisherActive && State == ENagaraCombatState::Attacking; }

	/** The enemy a Light press would finish right now, or null (HUD prompt) */
	AActor* FindFinisherTarget() const;

	// ---------------- Being hit ----------------

	ENagaraHitResult ReceiveHit(const FNagaraHit& Hit);
	void ForceStagger(float Duration, AActor* Source);

	// ---------------- Queries ----------------

	UFUNCTION(BlueprintPure, Category="Combat") ENagaraCombatState GetState() const { return State; }
	UFUNCTION(BlueprintPure, Category="Combat") float GetHP() const { return HP; }
	UFUNCTION(BlueprintPure, Category="Combat") float GetMaxHP() const { return MaxHP; }
	UFUNCTION(BlueprintPure, Category="Combat") bool IsAlive() const { return State != ENagaraCombatState::Dead; }
	UFUNCTION(BlueprintPure, Category="Combat") float GetAstraCooldownRemaining() const;
	UFUNCTION(BlueprintPure, Category="Combat") FName GetCurrentStepName() const;

	// ---------------- Breath (dodge and sprint only; attacks, blocking and Astras are free) ----------------

	UFUNCTION(BlueprintPure, Category="Combat|Breath") float GetBreath() const { return BreathState.Value; }
	UFUNCTION(BlueprintPure, Category="Combat|Breath") float GetMaxBreath() const { return BreathTuning.Max; }
	UFUNCTION(BlueprintPure, Category="Combat|Breath") float GetBreathDodgeCost() const { return BreathTuning.DodgeCost; }
	/** True while the Breath is at 0 or the out-of-Breath lock runs */
	UFUNCTION(BlueprintPure, Category="Combat|Breath") bool IsBreathEmpty() const { return NagaraBreath::IsEmpty(BreathState); }
	/** True when a dodge started now would be allowed by Breath alone */
	UFUNCTION(BlueprintPure, Category="Combat|Breath") bool HasBreathForDodge() const { return NagaraBreath::CanDodge(BreathState, BreathTuning); }
	/** Seconds since a dodge was refused for lack of Breath (large when none yet); the HUD flashes on it */
	float GetSecondsSinceBreathRefusal() const;
	/** How many dodges have been refused for lack of Breath since the component began */
	int32 GetBreathRefusals() const { return BreathRefusals; }
	/** The character's sprint asks this each frame: false while the Breath is out */
	bool CanSprintOnBreath() const { return NagaraBreath::CanSprint(BreathState); }
	/** The character's sprint calls this each frame it really runs faster than a jog */
	void DrainSprintBreath(float Dt);
	/** Checks only: sets the Breath (0 to max) without starting the refill wait */
	void SetBreathForTest(float Value);

	// ---------------- Astra queries ----------------

	UFUNCTION(BlueprintPure, Category="Combat|Astras") ENagaraAstraType GetSelectedAstra() const { return SelectedAstra; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraEnergy() const { return AstraEnergy; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetMaxAstraEnergy() const { return MaxAstraEnergy; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraSlotCooldown(ENagaraAstraType Type) const;
	/** 1 = just cast, 0 = ready */
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraSlotCooldownFraction(ENagaraAstraType Type) const;
	UFUNCTION(BlueprintPure, Category="Combat|Astras") bool CanCastAstra(ENagaraAstraType Type) const;
	UFUNCTION(BlueprintPure, Category="Combat|Astras") bool IsBarrierActive() const;
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetBarrierHP() const { return IsBarrierActive() ? BarrierHP : 0.f; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetEmpoweredRemaining() const;
	/** Type of the Astra being cast right now (valid while GetState() == CastingAstra) */
	UFUNCTION(BlueprintPure, Category="Combat|Astras") ENagaraAstraType GetCastingAstra() const { return CastingType; }

	/** Fab effects per Astra (cast and impact); nagara.FabVFX 0 turns them off */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras")
	TMap<ENagaraAstraType, FNagaraAstraFabFX> AstraFabFX;

	/** Fab effect systems spawned so far (casts and impacts), for checks */
	int32 GetFabFXSpawned() const { return FabFXSpawned; }
	/** Seconds since the current Astra cast started, or -1 when not casting (drives the hand-keyed cast poses) */
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraCastElapsed() const;

	/** Spec for a type, or null */
	const FNagaraAstraSpec* FindAstraSpec(ENagaraAstraType Type) const;

	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void AddAstraEnergy(float Amount);

	/** Upgrade level 1..3 */
	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void SetAstraLevel(ENagaraAstraType Type, int32 Level);

	// ---------------- called by the Astra effect actors ----------------

	/**
	 *  Applies one Astra hit: damage (level, run and empower multipliers applied here), poise, knockback along PushDir,
	 *  impact impulse for breakables / ragdolls, and a tumbling impulse for loose props. Returns true if a fighter was hit.
	 */
	bool ApplyAstraHit(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAstraSpec& Spec, float BaseDamage, float ForceScale,
		const FVector& PushDir, const FVector& ImpactPoint);

	/** Hit-stop, camera punch and shake, rumble hook, sound, glow. Scale multiplies the camera parts. */
	void PlayAstraFeel(const FNagaraAstraFeel& Feel, const FVector& Location, float Scale, AActor* HitActor);

	/** The Divine Bastion dome went away (shattered or destroyed) */
	void NotifyBarrierEnded(ANagaraAstraEffect* Barrier);

	/** Movement speed multiplier for the current state (the character applies it) */
	float GetMoveSpeedScale() const;

	/** True if movement input should be ignored entirely */
	bool BlocksMovementInput() const;

	/** Names of every attack step started, oldest first (runtime checks and debugging) */
	const TArray<FName>& GetStepHistory() const { return StepHistory; }

	/** Melee hit sparks actor (null until the first blow that needs one) */
	class ANagaraHitSparks* GetHitSparks() const { return HitSparks.Get(); }
	/** Blood effect actor (null until the first blow that draws blood) */
	class ANagaraBloodBurst* GetBloodBurst() const { return BloodBurst.Get(); }
	ENagaraHitResult GetLastHitResult() const { return LastHitResult; }

	/** Short combat message for the HUD ("BLOCKED", "GUARD BROKEN"...) and when it was raised */
	const FString& GetFeedbackText() const { return FeedbackText; }
	FLinearColor GetFeedbackColor() const { return FeedbackColor; }
	float GetFeedbackAge() const { return float(Now() - FeedbackTime); }

	/** Full heal and back to idle (respawn and tests) */
	void ResetCombat();

	/** Teleports owner back to RespawnTransform (restoring walking) and resets combat cleanly */
	void Respawn();

	/** Clears held block / heavy / buffered inputs cleanly when opening Pause or modal UI */
	void ResetHeldInputs();

	/** Raises a timed HUD combat feedback callout (e.g. Parry, Rested, Boon) */
	void SetFeedback(const FString& Text, const FLinearColor& Color);

	/** Restores health (not while dead) */
	UFUNCTION(BlueprintCallable, Category="Combat")
	void Heal(float Amount);

	/** Adds permanent/run Max HP bonus (and heals the delta if alive) */
	void AddMaxHP(float Delta, bool bHealDelta = true);

	// ---------------- quick-slot items (the run subsystem holds the counts; this applies the effect) ----------------

	/** The items' numbers (PROPOSED; Docs/Design/2026-11-28-hud-and-items-design.md) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Items")
	FNagaraItemTuning ItemTuning;

	/** Uses Item when allowed (Held is how many the run carries) and returns why not otherwise (None: used) */
	NagaraItems::EBlock UseItem(ENagaraItem Item, int32 Held);
	/** Seconds left of the Herb Pouch's speed and of the Ration's healing (0 when not active) */
	float GetHerbRemaining() const;
	float GetRationRemaining() const;

	/** Reads worn gear and reunited camp traits into the fight. Scripted checks skip this so a save cannot change their numbers. */
	void RefreshWornGear();

	/** Applies a picked Specialist Boon by Id (scales stacks up to MaxRank) */
	void ApplyBoon(FName BoonId);
	int32 GetBoonRank(FName BoonId) const;
	const TMap<FName, int32>& GetActiveBoons() const { return ActiveBoonRanks; }
	void ClearBoons();

	const FNagaraDeathTelemetry& GetDeathTelemetry() const { return DeathTelemetry; }
	void SetTrapDamageContext(const FText& TrapName);

	// ---------------- run modifiers (pickups and relics set these; reset each run) ----------------

	/** Scales all damage the owner deals */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float DamageMultiplier = 1.f;

	/** Scales all damage the owner takes (below 1 = tougher) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float DamageTakenMultiplier = 1.f;

	/** Scales movement speed outside attacks and blocks */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float SpeedMultiplier = 1.f;

	/** Worn gear and camp traits, multiplied on top of SpeedMultiplier. 1 until RefreshWornGear. */
	float GearMoveScale = 1.f;

	/** Scales incoming Astra energy gain */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float AstraEnergyGainMultiplier = 1.f;

	/** Scales Astra cooldowns (0.75 = 25% faster recharge) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float AstraCooldownMultiplier = 1.f;

	/** Terrain effect on movement (wading through a ford); set every frame by the level, 1 = none */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float EnvironmentSpeedScale = 1.f;

	/** Sets health directly, clamped to 1..MaxHP (carrying health from one level to the next) */
	void SetHealth(float NewHP);

	/** False = stay down after death; a run manager decides what happens (the loop) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") bool bRespawnOnDeath = true;

	/** Fired once when the owner dies */
	FSimpleMulticastDelegate OnDied;

	/** Brings the Astra closer to ready */
	UFUNCTION(BlueprintCallable, Category="Combat")
	void ReduceAstraCooldown(float Seconds);

	/** Overrides where the player respawns */
	void SetRespawnTransform(const FTransform& T) { RespawnTransform = T; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	ACharacter* GetCharacter() const;
	UAnimInstance* GetAnim() const;
	double Now() const;

	void SetState(ENagaraCombatState NewState);
	void PressAttack(ENagaraAttackInput Input);
	bool StartStep(int32 StepIndex, bool bForceRestart);
	void StartCharge();
	void ResolveCharge();
	bool TryChain(bool bForceRestart);
	int32 ResolveOpenerStep(ENagaraAttackInput Input) const;
	void ReturnToNeutral();
	void EnterBlock();
	void StopAttackAnims(float BlendOut = 0.1f);
	void FaceBestTarget();
	AActor* FindTarget(const FVector& Desired, float Radius, float ConeDegrees) const;
	void SetDesiredYawToward(const AActor* Target, bool bSnap);
	void NotifyDangerAhead();
	void ApplyStepToActor(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAttackStep& Step, const FVector& ImpactPoint);
	/** Applies one swept hit result unless its actor was already hit this step. True if it was a new actor. */
	bool ApplySweepHit(const FHitResult& H, const FNagaraAttackStep& Step);
	/** Opens the blade window for a step from its montage's DoAttackTrace notify (no window = the old sweep) */
	void SetupBladeWindow(const FNagaraAttackStep& Step, const UAnimMontage* Montage, FName Section);
	/** Sweeps the blade from last frame's pose to this frame's */
	void SweepBlade(const FVector& PrevGrip, const FVector& PrevTip, const FVector& Grip, const FVector& Tip, const FNagaraAttackStep& Step, float StartTime, float EndTime);
	void ApplyDamageAmount(float Amount);
	void Stagger(float Duration, bool bHeavy);
	void Die();
	void DoAstraBurst();
	void LegacyAgniAstra();
	int32 AstraIndex(ENagaraAstraType Type) const;
	void DoAstraImpact();
	void TickAstraMotion(float ElapsedBefore, float DeltaTime);
	void EndAstraMotion();
	void StartAstraHitStop(const FNagaraAstraFeel& Feel, AActor* HitActor);
	void TickAstraHitStop();
	void EndAstraHitStop();
	float GetEmpowerScale() const;
	/** Freezes the owner and Other briefly (Duration < 0 = HitStopDuration) */
	void HitStop(AActor* Other, float Duration = -1.f);
	/** Starts a finisher on the best open enemy, if any. True if one started. */
	bool TryStartFinisher();
	/** The finisher's blow lands on its target (at the swing's hit frame) */
	void LandFinisherBlow();
	void PlayReact(UAnimSequenceBase* Anim, float Rate = 1.f);
	void SpawnFX(TSubclassOf<ANagaraAstraBurst> FXClass, const FVector& Location, float Radius);
	void PlayMeleeHitFX(const FVector& Location, bool bBlocked);
	/** Blood where a blow lands on an enemy (Strength: 1 for a light blow, more for heavier ones) */
	void PlayBloodFX(const FVector& Location, const FVector& Dir, float Strength);

	void OnAttackBlendingOut(UAnimMontage* Montage, bool bInterrupted, int32 Id);

	ENagaraCombatState State = ENagaraCombatState::Idle;
	float HP = 100.f;

	int32 CurrentStep = INDEX_NONE;
	int32 PlayId = 0;
	double StepStartTime = 0.0;
	float DesiredYaw = 0.f;
	bool bHasDesiredYaw = false;
	FString FeedbackText;
	FLinearColor FeedbackColor = FLinearColor::White;
	double FeedbackTime = -100.0;
	TArray<FName> StepHistory;
	TSet<TWeakObjectPtr<AActor>> HitThisStep;

	double LastAttackInputTime = 0.0;
	double LastDodgeInputTime = 0.0;
	double ComboOpenTime = 0.0;        // when this swing passed its combo point without a press (0 = not yet)
	double MoveCancelTime = -100.0;
	int32 MoveCancelStep = INDEX_NONE; // the swing the hero walked out of, or that ended by itself
	bool bSwingRanOut = false;         // it ended by itself: only a light press carries on, a heavy can still be charged
	ENagaraAttackInput BufferedInput = ENagaraAttackInput::None;

	bool bHeavyHeld = false;
	bool bChargeActive = false;
	bool bCharged = false;
	bool bPressDuringCharge = false;
	int32 ChargeLoops = 0;

	bool bBlockHeld = false;
	double BlockStartTime = 0.0;

	FNagaraBreathTuning BreathTuning;
	FNagaraBreathState BreathState;
	double LastBreathRefusalTime = -100.0;
	int32 BreathRefusals = 0;

	double DodgeStartTime = 0.0;
	double LastDodgeEndTime = -100.0;
	double LastDodgeCounterTime = -100.0;
	double LastPerfectBlockTime = -100.0;
	double LastWeaveFreeTime = -100.0;
	float GearDamageScale = 1.f;
	float GearAstraDamageScale = 1.f;
	float GearAstraGain = 1.f;
	float TraitHeavyPoise = 1.f;
	float TraitPotionScale = 1.f;
	float AppliedGearHP = 0.f;
	NagaraLoot::FNagaraWornPowers WornPowers;
	double LastHurtTime = -100.0;
	/** Quick-slot items: when the Herb Pouch's speed and the Ration's healing end, and the last use */
	double HerbEndTime = -1.0;
	double RationEndTime = -1.0;
	double LastItemUseTime = -100.0;
	FVector DodgeDir = FVector::ForwardVector;

	double StateEndTime = 0.0;
	double AstraReadyTime = 0.0;
	bool bAstraBurstPending = false;
	double AstraBurstTime = 0.0;

	// four Astras
	TArray<double> AstraSlotReadyTime;
	float AstraEnergy = 50.f;
	ENagaraAstraType SelectedAstra = ENagaraAstraType::VajraBreaker;
	ENagaraAstraType CastingType = ENagaraAstraType::VajraBreaker;
	bool bAstraImpactPending = false;
	double AstraImpactTime = 0.0;
	double AstraCastStart = 0.0;
	FVector AstraAimDir = FVector::ForwardVector;
	bool bAstraHovering = false;
	bool bAstraSlamming = false;
	TWeakObjectPtr<UAnimMontage> AstraMontage;

	// the Storm's cut-scene: time slowed and the hero untouchable from the cast to the slam
	bool bAstraCine = false;
	void EndAstraCine();
	/** Ends it early and gives the camera back (skipped with Dodge, death, reset) */
	void CutAstraCine();

	/** spawn the Fab effect for the current Astra's cast (bImpact false) or impact */
	void PlayAstraFabFX(bool bImpact);
	int32 FabFXSpawned = 0;

	double EmpoweredEndTime = -1.0;
	float EmpowerMultiplier = 1.f;

	TWeakObjectPtr<ANagaraAstraEffect> ActiveBarrier;
	float BarrierHP = 0.f;
	float BarrierLeak = 0.f;

	// Astra hit-stop runs on real time so the freeze itself cannot stretch it
	double HitStopEndReal = 0.0;
	bool bAstraHitStopActive = false;
	bool bGlobalHitStopActive = false;
	float SavedGlobalDilation = 1.f;
	TArray<TWeakObjectPtr<AActor>> HitStopActors;

	/** Melee hit sparks actor, made on the first blow that needs one */
	TWeakObjectPtr<ANagaraHitSparks> HitSparks;

	/** Blood effect actor, made on the first blow that draws blood */
	TWeakObjectPtr<class ANagaraBloodBurst> BloodBurst;

	ENagaraHitResult LastHitResult = ENagaraHitResult::Ignored;
	FTransform RespawnTransform;

	/** Owner component tagged "NagaraGuard", shown while blocking */
	TWeakObjectPtr<UPrimitiveComponent> GuardVisual;

	/** The sword: owner static mesh tagged "NagaraBlade"; its grip and tip in the mesh's own space (from its bounds) */
	TWeakObjectPtr<UStaticMeshComponent> BladeComp;
	FVector BladeLocalGrip = FVector::ZeroVector;
	FVector BladeLocalTip = FVector::ZeroVector;
	TWeakObjectPtr<const UAnimMontage> BladeWindowMontage;
	float BladeWindowStartT = 0.f;
	float BladeWindowEndT = 0.f;
	bool bHasBladeSample = false;
	float PrevBladeTime = 0.f;
	FVector PrevBladeGrip = FVector::ZeroVector;
	FVector PrevBladeTip = FVector::ZeroVector;
	FNagaraBladeStats BladeStats;
	FNagaraBladeTraceTickFunction BladeTick;

	/** The blade trail: its window in the current step's montage time (independent of the hit window, so slams and finishers
	 *  draw one too), the step it belongs to, and the live trail */
	TWeakObjectPtr<const UAnimMontage> SwingTrailMontage;
	float SwingTrailStartT = 0.f;
	float SwingTrailEndT = 0.f;
	int32 SwingTrailStepSerial = 0;
	int32 SwingTrailStartedSerial = -1;
	FWeaponTrailLiteHandle SwingTrail;
	FVector SwingTrailPrevGrip = FVector::ZeroVector;
	FVector EdgePrevTip = FVector::ZeroVector;
	FVector EdgeTravel = FVector::ZeroVector;
	float EdgeCarry = 0.f;
	int32 EdgeStep = -1;
	bool bWorldOneEdge = false;
	int32 SwingTrailsStarted = 0;
	void StopSwingTrail(bool bRemoveNow);
	/** a new swing's trail window around its hit frame (no window when HitTime < 0 or M is null) */
	void SetupSwingTrail(const UAnimMontage* M, float HitTime, float SectionStart, float SectionEnd);
	/** the earliest DoAttackTrace notify in a montage section (-1 if none), and the section's start and end */
	static float FindSectionHitTime(const UAnimMontage* M, FName SectionName, float& OutStart, float& OutEnd);

	/** The finisher in progress: its target, and whether the current swing is one */
	TWeakObjectPtr<AActor> FinisherTarget;

	TWeakObjectPtr<AActor> HardLockTarget;
	float HardLockNoLosTime = 0.f;
	float HardLockLosTimer = 0.f;
	bool bHardLockLosClear = true;
	void TickHardLock(float DeltaTime);
	void ClearHardLock(const TCHAR* Why);
	bool bFinisherActive = false;

	/** Step-in toward the soft-lock target at the start of the current swing (cm still to cover at the start, direction, time done) */
	float StepInDistance = 0.f;
	FVector StepInDir = FVector::ForwardVector;
	float StepInElapsed = 0.f;

	void ApplyBoonRadialStrike(float Radius, float Damage, float PoiseDamage, bool bGuardBreak, AActor* ExcludeActor = nullptr);

	FNagaraDeathTelemetry DeathTelemetry;
	TMap<FName, int32> ActiveBoonRanks;
	float BaseMaxHP = 100.f;

	bool bDefaultOrientToMovement = true;
	bool bDefaultUseControllerDesiredRotation = false;
};
