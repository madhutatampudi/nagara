// NAGARA - hero anim instance: a procedural "humanize" layer evaluated in C++ on top of the anim blueprint's graph
// (Grok Bot, 2026-11-17). EW_ABP_Unarmed is reparented to this class; its graph is untouched and runs first, then
// FNagaraHeroAnimProxy adds, eased and driven by speed, gait phase and seeded noise:
//   pelvis weight shift (lateral sway + bob in phase with the footfalls), with two-bone leg IK that keeps the feet
//   exactly where the clip planted them; torso counter-rotation; speed lean; head stabilisation and look-ahead into
//   turns; arm spread (clears the cape/skirt the retargeted Mannequin arms pass through); arm swing with a small
//   left/right asymmetry and per-cycle variation.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BonePose.h"
#include "NagaraFootLock.h"
#include "NagaraAstraTypes.h"
#include "NagaraHeroAnimInstance.generated.h"

/** Game-thread inputs for the humanize layer, copied to the proxy every update */
USTRUCT()
struct FNagaraHumanizeInputs
{
	GENERATED_BODY()
	float Speed = 0.f;          // cm/s, ground plane
	float ForwardAccel = 0.f;   // cm/s^2 along the facing
	float YawRate = 0.f;        // deg/s
	float MontageWeight = 0.f;  // 0..1, DefaultSlot
	bool bGrounded = true;
	bool bWorldOneGait = false;
	FVector ForwardCS = FVector(0, 1, 0);  // actor forward / right expressed in mesh component space
	FVector RightCS = FVector(-1, 0, 0);
	FTransform ComponentToWorld = FTransform::Identity;
	float GravityZ = -980.f;
	// combat (from the owner's UNagaraCombatComponent)
	bool bAttacking = false;
	bool bBlocking = false;
	bool bDodging = false;      // the foot lock lets go during a dodge (the body slides on purpose)
	// Astra cast (hand-keyed poses, NagaraCastPose): which Astra, seconds in, and the spec timing
	bool bCasting = false;
	ENagaraAstraType CastType = ENagaraAstraType::VajraBreaker;
	float CastElapsed = 0.f;
	float CastTime = 1.f;
	float CastBlendIn = 0.2f;
	float CastBlendOut = 0.35f;
	bool bSwordInHand = false;
	int32 AttackIndex = 0;      // increments on every new swing (combo step or fresh attack)
	float AttackTime = 0.f;     // seconds since the current swing started
	float AttackPosePhase = -1.f; // section progress in World 1, -1 for the legacy swing overlay
	FVector BladeLocal = FVector(0, -1, 0);  // blade direction in weapon_r space (from the Sword component's relative rotation)
};

USTRUCT(BlueprintType)
struct FNagaraHumanizeSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") bool bEnabled = true;
	/** speed (cm/s) at which the gait layers reach full strength (the locomotion blend space's walk row sits at 257 cm/s
	 *  and its jog row at 481, the clips' real speeds since hero_gait_fix.py, 2026-11-30) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float FullGaitSpeed = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="cm")) float PelvisSway = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="cm")) float PelvisBob = 1.0f;
	/** upper-body side tilt over the stance leg (deg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float SpineSideTilt = 2.0f;
	/** shoulders turn against the hips (deg, at the top of the spine) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float TorsoCounterYaw = 6.f;
	/** forward lean at 600 cm/s, plus per 1000 cm/s^2 of acceleration (deg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float SpeedLean = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float AccelLean = 2.5f;
	/** share of the added torso motion the head cancels (0..1) and look-ahead into turns (deg per 100 deg/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float HeadStabilize = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float HeadLookAhead = 4.f;
	/** upper arms spread away from the body: standing / at FullGaitSpeed and above (deg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float ArmSpreadIdle = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float ArmSpreadMoving = 9.f;
	/** extra arm swing (deg), left/right asymmetry (fraction) and per-cycle variation (fraction) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float ArmSwingExtra = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float ArmAsymmetry = 0.08f;
	/** torso clearance (2026-11-18): the armour and cloak are much wider than the Mannequin the clips came from, so a hand
	 *  that ends up closer than ArmClearanceRadius to the pelvis->spine_03 line (measured across the torso) is swung out at
	 *  the shoulder just far enough to clear it. Off during montages (attacks) and while blocking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") bool bArmClearance = true;
	/** armour half-width plus the hand (cm), from the torso line to the hand bone, sideways */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="cm")) float ArmClearanceRadius = 22.f;
	/** the side radius at and below the pelvis (cm); it eases to ArmClearanceRadius halfway up the spine (flared hips, tabards) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="cm")) float ArmClearanceHipRadius = 22.f;
	/** the same to the front and back (cm): the body is an ellipse across the torso line */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="cm")) float ArmClearanceDepth = 22.f;
	/** also keep the forearm's middle out of the body, not only the hand */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") bool bArmClearanceForearm = true;
	/** hands lower than this below the pelvis are left alone (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="cm")) float ArmClearanceBelowPelvis = 30.f;
	/** largest extra swing the guard may add per arm (deg), and how fast it eases (1/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize", meta=(Units="deg")) float ArmClearanceMaxDeg = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float ArmClearanceSpeed = 10.f;
	/** sword arm: extra swing scale (0 = none) and how much of the clip's stride-to-stride sword whip is smoothed away */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float SwordArmSwingScale = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float SwordCarryDamp = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float SwordCarrySmooth = 3.f;   // 1/s, lower = steadier
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float CycleVariation = 0.05f;
	/** keep the feet where the clip planted them while the pelvis shifts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") bool bLegIK = true;

	// foot lock (2026-11-30, owner OK): a foot that is down holds its spot in the world (NagaraFootLock.h), so clips whose
	// planted feet move unevenly or at the wrong speed no longer skate. Off in the air and during dodges.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock") bool bFootLock = true;
	/** a foot counts as down within this height of its lowest recent height (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock", meta=(Units="cm")) float FootLockBand = 3.f;
	/** how fast the remembered lowest height rises again when the pose changes (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock") float FootLockForget = 2.f;
	/** a foot counts as down only while the clip moves it slower than this over the ground (cm/s) plus this share of the
	 *  body's speed, so a foot still swinging forward never locks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock", meta=(Units="cm/s")) float FootLockStillSpeed = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock") float FootLockStillSpeedPerBody = 0.3f;
	/** how long a lifted foot takes to return to the clip (s, time constant) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock", meta=(Units="s")) float FootLockRelease = 0.08f;
	/** a foot let go while still on the ground keeps its correction this long at most, waiting to lift (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock", meta=(Units="s")) float FootLockHoldLow = 0.35f;
	/** the lock lets go when the body gets further than this from the locked spot (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FootLock", meta=(Units="cm")) float FootLockMaxOffset = 18.f;
	/** how quickly layer weights ease in/out (1/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") float EaseSpeed = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize") int32 NoiseSeed = 1234;

	// idle life (fades in when standing still and not attacking)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle") bool bIdleLife = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="Hz")) float BreathRate = 0.23f;     // ~14 breaths a minute
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="deg")) float BreathChest = 1.4f;    // chest lifts / opens
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="cm")) float BreathShoulder = 0.5f;  // shoulders rise
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle") float BreathWhileMoving = 0.3f;                  // fraction kept in locomotion
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="cm")) float IdleShift = 1.8f;       // slow weight shift side to side
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="deg")) float IdleHipDrop = 1.5f;    // hip drops on the unweighted side
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="Hz")) float IdleShiftRate = 0.07f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle") float HandOnSword = 0.8f;                        // left hand rests on the sword grip
	/** ready guard at rest (2026-12-10): with the sword in hand and standing still, the blade is turned to this direction (forward, right, up
	 *  of the body) so it points forward and down instead of straight out to the side at shoulder height; 0 = the clip's own pose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle") float IdleBladeGuard = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle") FVector IdleBladeDir = FVector(0.55f, -0.15f, -0.8f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="s")) float HandOnSwordDelay = 1.2f; // standing time before it reaches
	/** How far outside the torso clearance ellipse the resting left hand and its forearm are kept (cm). The hand-on-sword IK
	 *  runs after the clearance guard, and its goal near the right hand sat 17.5 cm inside the second hero's hip (2026-12-01). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Idle", meta=(Units="cm")) float HandOnSwordClearMargin = 5.f;

	// ---- cape / skirt secondary motion: the cape_c/l/r and skirt_f bone chains (already skinned to the fabric) are
	// simulated as verlet chains in world space, pulled toward the animated pose, and pushed out of capsules on the
	// legs, arms, hands and torso, so the fabric swings with momentum and the hands/legs no longer pass through it.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") bool bClothChains = true;
	/** pull toward the animated pose at the chain root / at the hem (0..1 per substep) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float ClothStiffnessRoot = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float ClothStiffnessHem = 0.06f;
	/** velocity kept per substep (1 = no damping) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float ClothDamping = 0.86f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float ClothGravityScale = 1.f;
	/** extra clearance kept between fabric bones and the body capsules (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth", meta=(Units="cm")) float ClothThickness = 2.f;
	/** capsule radii (cm): thigh, calf, upper arm, forearm, hand, pelvis, torso */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusThigh = 11.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusCalf = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusUpperArm = 6.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusForearm = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusHand = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusPelvis = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusTorso = 12.f;
	/** the sword blade also pushes cape/skirt bones away (grip to tip, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth") float RadiusBlade = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cloth", meta=(Units="cm")) float BladeLength = 115.f;

	// melee: weight transfer, anticipation, follow-through and per-swing variation on top of the attack montages
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") bool bMeleeLife = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="cm")) float AttackSink = 2.5f;        // knees give as the swing starts
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="cm")) float AttackDrive = 3.f;        // hips drive forward into the swing
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="deg")) float AnticipationPitch = 2.5f; // brief lean back before the drive
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="s")) float AnticipationTime = 0.14f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="deg")) float DrivePitch = 3.f;        // chest over the front foot
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float FollowThroughGain = 0.55f;   // torso lags the shoulder twist, then overshoots
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float FollowThroughFreq = 22.f;   // spring, rad/s
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float FollowThroughDamping = 0.65f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="deg")) float FollowThroughMax = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float SwingVariation = 0.25f;    // per-swing depth / gain spread (seeded)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee", meta=(Units="deg")) float SwingPitchVariation = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float AttackEaseIn = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float AttackEaseOut = 6.f;      // recovery back to idle / locomotion
	/** reach matching (NagaraReachMatch, 2026-11-30): during attacks the sword hand reaches where the skeleton's reference
	 *  arm (the Eternal Warrior's) puts it, from this body's shoulder, so bodies with other arm lengths swing the tuned arcs */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") bool bAttackReachMatch = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Melee") float AttackReachMatch = 1.f;

	// Astra casts: hand-keyed poses (NagaraCastPose, 2026-11-30; the four Astras had no cast animation)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cast") bool bCastPoses = true;
	/** where the off hand takes the hilt, below the sword hand along the grip (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cast", meta=(Units="cm")) float CastOffHandGrip = 11.f;

	// block: procedural guard fallback when no Block montage is playing (disabled while deflect/block montages own the upper body)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block") bool bGuardPose = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block") float GuardRaiseSpeed = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block") float GuardLowerSpeed = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block") FVector GuardHandOffset = FVector(34.f, 10.f, 6.f);  // sword hand vs chest: forward, right, up (cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block") FVector GuardBladeDir = FVector(0.15f, -0.65f, 0.75f); // blade: forward, right, up
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block") float GuardOffHand = 0.7f;       // off hand on the blade (0 = off)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block", meta=(Units="cm")) float GuardOffHandAlongBlade = 24.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block", meta=(Units="cm")) float GuardSink = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Block", meta=(Units="deg")) float GuardPitch = 4.f;
};

struct FNagaraHeroAnimProxy : public FAnimInstanceProxy
{
	FNagaraHeroAnimProxy() {}
	FNagaraHeroAnimProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

	FNagaraHumanizeInputs In;
	FNagaraHumanizeSettings Settings;
	float Dt = 0.f;

	// eased state (worker-thread owned)
	float GaitW = 0.f, MoveW = 0.f, LeanDeg = 0.f, LookYaw = 0.f;
	float PrevS = 0.f, SAmp = 30.f, Cycles = 0.f, Quad = 0.f;
	bool bPrevSPositive = false;

	// last applied values, for logging
	float DebugSway = 0.f, DebugCounter = 0.f, DebugSpread = 0.f, DebugPhase = 0.f;
	float DebugClothPush = 0.f;   // largest collision correction this frame (cm)
	float IdleW = 0.f, IdleTime = 0.f, StillTime = 0.f, HandW = 0.f, IdleBladeW = 0.f;
	float DebugBreath = 0.f, DebugShift = 0.f;
	// melee / block state
	float AttackW = 0.f, BlockW = 0.f;
	// cast pose: the layer weight, and where the sword hand and blade ended up (relative to the chest: forward, right, up)
	float CastW = 0.f;
	float DebugCastEvalTime = -1.f;   // the cast time this pose was evaluated at (s); the game thread reads a frame later
	FVector DebugCastHand = FVector::ZeroVector, DebugCastBlade = FVector::ZeroVector;
	int32 LastAttackIndex = -1;
	float SpringYaw = 0.f, SpringVel = 0.f;
	bool bSpringInit = false;
	float DebugFollow = 0.f, DebugSink = 0.f;
	float DebugReachGap = 0.f;   // how far the sword hand was from the reference arm's hand before reach matching (cm)
	float ClothAccum = 0.f;
	float CarryW = 0.f;
	// torso clearance: eased extra swing per arm (deg) and the hands' distance from the torso line before it (cm)
	float ClearDegL = 0.f, ClearDegR = 0.f, DebugHandDistL = 0.f, DebugHandDistR = 0.f;
	float DebugArmInsideL = 0.f, DebugArmInsideR = 0.f;   // how far the hand or forearm was inside the body ellipse (cm, before the guard)
	float DebugArmFinalL = 0.f, DebugArmFinalR = 0.f;     // the same after every arm step (guard, carry, hand on sword)
	// sword carry damping while moving (smoothed hand pose relative to the chest)
	FVector CarryPos = FVector::ZeroVector;
	FQuat CarryRot = FQuat::Identity;
	bool bCarryInit = false;

	// foot lock state per foot (0 left, 1 right) and the last corrections applied (cm), for logs and checks
	FNagaraFootLockState FootLock[2];
	float DebugFootLockL = 0.f, DebugFootLockR = 0.f;

	// cloth chain state (world space)
	struct FChain { TArray<FCompactPoseBoneIndex> Bones; TArray<FVector> Pos, Prev; bool bInit = false; };
	TArray<FChain> Chains;
	uint16 ChainSerial = 0;   // the bone container the chains were built for
	// cloth diagnostics (2026-11-23): resets (a chain snapped to its target) and collision pushes, logged once a second
	int32 DbgWinResets = 0;
	float DbgWinMaxPush = 0.f, DbgLogTimer = 0.f;

	// Cached bone indices to avoid 50+ string lookups per frame
	struct FBoneCache
	{
		uint16 SerialNumber = 0;
		bool bValid = false;
		FCompactPoseBoneIndex Pelvis = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex Spine1 = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex Spine2 = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex Spine3 = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex Neck = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex Head = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex UpperL = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex UpperR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex ClavR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex LowerL = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex LowerR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex HandL = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex HandR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex ThighL = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex CalfL = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex FootL = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex ThighR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex CalfR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex FootR = FCompactPoseBoneIndex(INDEX_NONE);
		FCompactPoseBoneIndex Weapon = FCompactPoseBoneIndex(INDEX_NONE);
	};
	FBoneCache BoneCache;
	void EnsureBoneCache(const FBoneContainer& BC);

protected:
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual void PreEvaluateAnimation(UAnimInstance* InAnimInstance) override;
	virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode) override;

private:
	void ApplyHumanize(FPoseContext& Output);
	void SimulateCloth(FCSPose<FCompactPose>& CS, const FBoneContainer& BC);
	void ApplyMeleeAndGuard(FCSPose<FCompactPose>& CS, const FBoneContainer& BC, const FVector& F, const FVector& R, const FVector& U);
};

UCLASS(Transient, Blueprintable)
class UNagaraHeroAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Humanize")
	FNagaraHumanizeSettings Humanize;

	/** filled on the game thread each update */
	FNagaraHumanizeInputs HumanizeInputs;

	/** largest cloth collision correction in the last evaluated frame (cm) */
	UFUNCTION(BlueprintPure, Category="Humanize")
	float GetClothPush();
	/** melee debug: X attack weight, Y follow-through offset (deg), Z block weight, W pelvis sink (cm) */
	UFUNCTION(BlueprintCallable, Category="Humanize") FVector4 GetMeleeDebug();
	/** idle layer debug: X breath (-1..1), Y weight shift (cm), Z idle weight, W hand-on-sword weight */
	UFUNCTION(BlueprintCallable, Category="Humanize") FVector4 GetIdleDebug();
	/** cast pose debug: X the layer weight, Y/Z the sword hand height and reach from the chest (cm), W the blade up component */
	UFUNCTION(BlueprintCallable, Category="Humanize") FVector4 GetCastPoseDebug();
	/** the cast time (s) the last cast pose was evaluated at, -1 when no cast pose showed */
	UFUNCTION(BlueprintCallable, Category="Humanize") float GetCastPoseEvalTime();
	/** the sword hand relative to the chest at the last cast pose: forward, right, up (cm) */
	UFUNCTION(BlueprintCallable, Category="Humanize") FVector GetCastHand();
	/** foot lock debug: X/Y left/right correction (cm), Z locks so far (both feet), W locks let go because the body got too far */
	UFUNCTION(BlueprintCallable, Category="Humanize") FVector4 GetFootLockDebug();
	/** one foot's lock state (0 left, 1 right), for the gait clip's frame trace */
	FNagaraFootLockState GetFootLockState(int32 Foot);
	/** torso clearance debug: X/Y left/right hand distance from the torso line (cm, before the guard), Z/W guard swing (deg) */
	UFUNCTION(BlueprintCallable, Category="Humanize") FVector4 GetArmClearanceDebug();
	/** how far each arm (hand or forearm) was inside the body ellipse before the guard (cm): X left, Y right */
	FVector2D GetArmInsideDebug();
	/** how far each arm's hand or forearm is inside the body in the final arm pose (cm; 0 = clear) */
	FVector2D GetArmFinalDebug();

	/** latest layer values (sway cm, counter-yaw deg, arm spread deg, gait phase 0..1) for logs/tests */
	UFUNCTION(BlueprintPure, Category="Humanize")
	FVector4 GetHumanizeDebug();

protected:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FNagaraHeroAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete InProxy; }

private:
	FVector LastVelocity = FVector::ZeroVector;
	float LastYaw = 0.f;
	bool bHasLast = false;
	FName LastStepName;
	bool bWasAttacking = false;
	int32 AttackCounter = 0;
	float AttackClock = 0.f;
};
