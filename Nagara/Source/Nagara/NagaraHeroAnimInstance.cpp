// NAGARA - procedural humanize layer for the hero (see header).
#include "NagaraHeroAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "BonePose.h"
#include "TwoBoneIK.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraComboData.h"
#include "Components/StaticMeshComponent.h"
#include "NagaraCastPose.h"
#include "NagaraReachMatch.h"
#include "NagaraRunSubsystem.h"

FVector4 UNagaraHeroAnimInstance::GetHumanizeDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector4(P.DebugSway, P.DebugCounter, P.DebugSpread, P.DebugPhase);
}

FVector4 UNagaraHeroAnimInstance::GetIdleDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector4(P.DebugBreath, P.DebugShift, P.IdleW, P.HandW);
}

FVector4 UNagaraHeroAnimInstance::GetArmClearanceDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector4(P.DebugHandDistL, P.DebugHandDistR, P.ClearDegL, P.ClearDegR);
}

FVector4 UNagaraHeroAnimInstance::GetMeleeDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector4(P.AttackW, P.DebugFollow, P.BlockW, P.DebugSink);
}

FVector4 UNagaraHeroAnimInstance::GetFootLockDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector4(P.DebugFootLockL, P.DebugFootLockR, P.FootLock[0].Locks + P.FootLock[1].Locks, P.FootLock[0].Breaks + P.FootLock[1].Breaks);
}

FVector4 UNagaraHeroAnimInstance::GetCastPoseDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector4(P.CastW, P.DebugCastHand.Z, P.DebugCastHand.X, P.DebugCastBlade.Z);
}

FVector UNagaraHeroAnimInstance::GetCastHand()
{
	return GetProxyOnGameThread<FNagaraHeroAnimProxy>().DebugCastHand;
}

float UNagaraHeroAnimInstance::GetCastPoseEvalTime()
{
	return GetProxyOnGameThread<FNagaraHeroAnimProxy>().DebugCastEvalTime;
}

FNagaraFootLockState UNagaraHeroAnimInstance::GetFootLockState(int32 Foot)
{
	return GetProxyOnGameThread<FNagaraHeroAnimProxy>().FootLock[FMath::Clamp(Foot, 0, 1)];
}

FVector2D UNagaraHeroAnimInstance::GetArmInsideDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector2D(P.DebugArmInsideL, P.DebugArmInsideR);
}

FVector2D UNagaraHeroAnimInstance::GetArmFinalDebug()
{
	const FNagaraHeroAnimProxy& P = GetProxyOnGameThread<FNagaraHeroAnimProxy>();
	return FVector2D(P.DebugArmFinalL, P.DebugArmFinalR);
}

float UNagaraHeroAnimInstance::GetClothPush()
{
	return GetProxyOnGameThread<FNagaraHeroAnimProxy>().DebugClothPush;
}

void UNagaraHeroAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	FNagaraHumanizeInputs& I = HumanizeInputs;
	const ACharacter* Char = Cast<ACharacter>(TryGetPawnOwner());
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!Char || !Mesh || DeltaSeconds <= 0.f)
	{
		I = FNagaraHumanizeInputs();
		return;
	}
	const FVector Vel = Char->GetVelocity();
	const float Yaw = Char->GetActorRotation().Yaw;
	if (!bHasLast) { LastVelocity = Vel; LastYaw = Yaw; bHasLast = true; }
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	I.Speed = Vel.Size2D();
	I.ForwardAccel = FVector::DotProduct((Vel - LastVelocity) / Dt, Char->GetActorForwardVector());
	I.YawRate = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Dt;
	LastVelocity = Vel;
	LastYaw = Yaw;
	I.MontageWeight = FMath::Clamp(GetSlotMontageGlobalWeight(TEXT("DefaultSlot")), 0.f, 1.f);
	I.bGrounded = Char->GetCharacterMovement() ? Char->GetCharacterMovement()->IsMovingOnGround() : true;
	const FTransform& C2W = Mesh->GetComponentTransform();
	I.ForwardCS = C2W.InverseTransformVectorNoScale(Char->GetActorForwardVector()).GetSafeNormal();
	I.RightCS = C2W.InverseTransformVectorNoScale(Char->GetActorRightVector()).GetSafeNormal();
	I.ComponentToWorld = C2W;
	I.GravityZ = Char->GetCharacterMovement() ? Char->GetCharacterMovement()->GetGravityZ() : -980.f;

	// combat state: a new swing starts when attacking begins or the combo step changes
	I.bAttacking = false;
	I.bBlocking = false;
	I.bDodging = false;
	I.bCasting = false;
	I.AttackPosePhase = -1.f;
	static const bool bGaitClip = FParse::Param(FCommandLine::Get(), TEXT("NagaraGaitClip"));
	I.bWorldOneGait = bGaitClip;
	if (const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Char))
	{
		if (const UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			const ENagaraCombatState St = Combat->GetState();
			I.bAttacking = St == ENagaraCombatState::Attacking;
			I.bBlocking = St == ENagaraCombatState::Blocking;
			I.bDodging = St == ENagaraCombatState::Dodging;
			if (St == ENagaraCombatState::CastingAstra)
			{
				I.CastType = Combat->GetCastingAstra();
				I.CastElapsed = Combat->GetAstraCastElapsed();
				if (const FNagaraAstraSpec* Spec = Combat->FindAstraSpec(I.CastType))
				{
					I.bCasting = I.CastElapsed >= 0.f;
					I.CastTime = Spec->CastTime;
					I.CastBlendIn = Spec->BlendIn;
					I.CastBlendOut = Spec->BlendOut;
				}
			}
			const FName Step = I.bAttacking ? Combat->GetCurrentStepName() : NAME_None;
			if (I.bAttacking && (!bWasAttacking || Step != LastStepName))
			{
				++AttackCounter;
				AttackClock = 0.f;
			}
			LastStepName = Step;
			static const FName ForestWorld(TEXT("Lvl_ForestWorldV2"));
			if (const UWorld* World = Hero->GetWorld(); World && World->GetFName() == ForestWorld)
			{
				const UGameInstance* Game = World->GetGameInstance();
				const UNagaraRunSubsystem* Run = Game ? Game->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
				if (Run && Run->GetWorldIndex() == 1)
				{
					I.bWorldOneGait = true;
					I.AttackPosePhase = I.bAttacking ? -1.f : 1.f;
					if (I.bAttacking)
					{
						if (const FAnimMontageInstance* Playing = GetActiveMontageInstance(); Playing && Playing->Montage)
						{
							const float Position = Playing->GetPosition();
							const int32 Section = Playing->Montage->GetSectionIndexFromPosition(Position);
							const UNagaraComboData* Combo = Combat->ComboData;
							const bool bChargeLoop = Section != INDEX_NONE && Combo && Playing->Montage == Combo->ChargeMontage
								&& Playing->Montage->GetSectionName(Section) == Combo->ChargeLoopSection;
							// A held charge loops a short section. Keep the steady pose until the release section.
							if (Section != INDEX_NONE && !bChargeLoop)
							{
								float Begin = 0.f, End = 0.f;
								Playing->Montage->GetSectionStartAndEndTime(Section, Begin, End);
								I.AttackPosePhase = FMath::Clamp((Position - Begin) / FMath::Max(End - Begin, 0.001f), 0.f, 1.f);
							}
						}
					}
				}
			}
		}
		I.bSwordInHand = Hero->IsSwordInHand();
		if (const UStaticMeshComponent* Sw = Hero->GetSword())
		{
			FVector MinB, MaxB;
			Sw->GetLocalBounds(MinB, MaxB);
			const FVector Ext = (MaxB - MinB) * 0.5f;
			const FVector Axis = (Ext.Z > Ext.X && Ext.Z >= Ext.Y) ? FVector::UpVector
				: (Ext.Y > Ext.X ? FVector::RightVector : FVector::ForwardVector);
			I.BladeLocal = Sw->GetRelativeRotation().RotateVector(Axis);
		}
	}
	bWasAttacking = I.bAttacking;
	AttackClock += Dt;
	I.AttackIndex = AttackCounter;
	I.AttackTime = AttackClock;
}

void FNagaraHeroAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	if (const UNagaraHeroAnimInstance* Inst = Cast<UNagaraHeroAnimInstance>(InAnimInstance))
	{
		In = Inst->HumanizeInputs;
		Settings = Inst->Humanize;
		// -NagaraNoFootLock: the foot lock off, to compare against (before/after recordings and checks)
		static const bool bNoFootLock = FParse::Param(FCommandLine::Get(), TEXT("NagaraNoFootLock"));
		if (bNoFootLock) { Settings.bFootLock = false; }
		// -NagaraNoCastPoses: the Astra casts with only their placeholder clips, to compare against
		static const bool bNoCastPoses = FParse::Param(FCommandLine::Get(), TEXT("NagaraNoCastPoses"));
		if (bNoCastPoses) { Settings.bCastPoses = false; }
	}
	Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
}

void FNagaraHeroAnimProxy::PreEvaluateAnimation(UAnimInstance* InAnimInstance)
{
	FAnimInstanceProxy::PreEvaluateAnimation(InAnimInstance);
	// PreUpdate precedes NativeUpdateAnimation. Refresh just the gait inputs here so the
	// current foot pose and body motion agree, keeping the montage and cast clocks intact.
	const FNagaraHumanizeInputs& Gait = CastChecked<UNagaraHeroAnimInstance>(InAnimInstance)->HumanizeInputs;
	In.bWorldOneGait = Gait.bWorldOneGait;
	if (In.bWorldOneGait)
	{
		In.Speed = Gait.Speed;
		In.ForwardAccel = Gait.ForwardAccel;
		In.YawRate = Gait.YawRate;
		In.bGrounded = Gait.bGrounded;
		In.bDodging = Gait.bDodging;
		In.ForwardCS = Gait.ForwardCS;
		In.RightCS = Gait.RightCS;
	}
}

bool FNagaraHeroAnimProxy::Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode)
{
	EvaluateAnimationNode_WithRoot(Output, InRootNode);   // the anim blueprint's own graph, unchanged
	if (InRootNode == GetRootNode() && Settings.bEnabled)
	{
		ApplyHumanize(Output);
	}
	return true;
}

namespace
{
	void SetCS(FCSPose<FCompactPose>& CS, std::initializer_list<FBoneTransform> List)
	{
		TArray<FBoneTransform, TInlineAllocator<3>> Arr(List);
		CS.SafeSetCSBoneTransforms(Arr);
	}
	FQuat AxisAngle(const FVector& Axis, float Deg) { return FQuat(Axis, FMath::DegreesToRadians(Deg)); }
	float Ease(float Current, float Target, float Dt, float Speed) { return FMath::FInterpTo(Current, Target, Dt, Speed); }
}

void FNagaraHeroAnimProxy::EnsureBoneCache(const FBoneContainer& BC)
{
	const uint16 CurrentSerial = BC.GetSerialNumber();
	if (BoneCache.bValid && BoneCache.SerialNumber == CurrentSerial)
	{
		return;
	}
	const FReferenceSkeleton& Ref = BC.GetReferenceSkeleton();
	auto Resolve = [&](const TCHAR* Name) -> FCompactPoseBoneIndex
	{
		const int32 I = Ref.FindBoneIndex(FName(Name));
		return I == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(I));
	};
	BoneCache.Pelvis = Resolve(TEXT("pelvis"));
	BoneCache.Spine1 = Resolve(TEXT("spine_01"));
	BoneCache.Spine2 = Resolve(TEXT("spine_02"));
	BoneCache.Spine3 = Resolve(TEXT("spine_03"));
	BoneCache.Neck = Resolve(TEXT("neck_01"));
	BoneCache.Head = Resolve(TEXT("head"));
	BoneCache.UpperL = Resolve(TEXT("upperarm_l"));
	BoneCache.UpperR = Resolve(TEXT("upperarm_r"));
	BoneCache.LowerL = Resolve(TEXT("lowerarm_l"));
	BoneCache.LowerR = Resolve(TEXT("lowerarm_r"));
	BoneCache.HandL = Resolve(TEXT("hand_l"));
	BoneCache.HandR = Resolve(TEXT("hand_r"));
	BoneCache.ThighL = Resolve(TEXT("thigh_l"));
	BoneCache.CalfL = Resolve(TEXT("calf_l"));
	BoneCache.ClavR = Resolve(TEXT("clavicle_r"));
	BoneCache.FootL = Resolve(TEXT("foot_l"));
	BoneCache.ThighR = Resolve(TEXT("thigh_r"));
	BoneCache.CalfR = Resolve(TEXT("calf_r"));
	BoneCache.FootR = Resolve(TEXT("foot_r"));
	BoneCache.Weapon = Resolve(TEXT("weapon_r"));
	BoneCache.SerialNumber = CurrentSerial;
	BoneCache.bValid = true;
}

void FNagaraHeroAnimProxy::ApplyHumanize(FPoseContext& Output)
{
	const FBoneContainer& BC = Output.Pose.GetBoneContainer();
	EnsureBoneCache(BC);
	const FCompactPoseBoneIndex Pelvis = BoneCache.Pelvis, Spine1 = BoneCache.Spine1, Spine2 = BoneCache.Spine2,
		Spine3 = BoneCache.Spine3, Neck = BoneCache.Neck, Head = BoneCache.Head,
		UpperL = BoneCache.UpperL, UpperR = BoneCache.UpperR,
		LowerL = BoneCache.LowerL, HandL = BoneCache.HandL, HandR = BoneCache.HandR, LowerR = BoneCache.LowerR,
		ThighL = BoneCache.ThighL, CalfL = BoneCache.CalfL, FootL = BoneCache.FootL,
		ThighR = BoneCache.ThighR, CalfR = BoneCache.CalfR, FootR = BoneCache.FootR;
	const FCompactPoseBoneIndex Needed[] = { Pelvis, Spine1, Spine3, Head, UpperL, UpperR, ThighL, CalfL, FootL, ThighR, CalfR, FootR };
	for (const FCompactPoseBoneIndex& B : Needed) { if (B.GetInt() == INDEX_NONE) { return; } }

	const FVector F = In.ForwardCS, R = In.RightCS, U = FVector::CrossProduct(F, R).GetSafeNormal();
	const float S = Settings.FullGaitSpeed > 1.f ? In.Speed / Settings.FullGaitSpeed : 1.f;
	const float NotMontage = 1.f - In.MontageWeight;
	auto EaseGait = [this](float Value, float Target, float Rate)
	{
		return In.bWorldOneGait ? NagaraFootLock::EaseGait(Value, Target, Dt, Rate) : Ease(Value, Target, Dt, Rate);
	};
	GaitW = EaseGait(GaitW, In.bGrounded ? FMath::SmoothStep(0.05f, 1.f, S) * NotMontage : 0.f, Settings.EaseSpeed);
	MoveW = EaseGait(MoveW, FMath::SmoothStep(0.f, 1.f, S), Settings.EaseSpeed);

	FCSPose<FCompactPose> CS;
	CS.InitPose(Output.Pose);
	const FVector FootLPos = CS.GetComponentSpaceTransform(FootL).GetLocation();
	const FVector FootRPos = CS.GetComponentSpaceTransform(FootR).GetLocation();
	const FQuat FootLRot = CS.GetComponentSpaceTransform(FootL).GetRotation();
	const FQuat FootRRot = CS.GetComponentSpaceTransform(FootR).GetRotation();
	const FVector KneeL = CS.GetComponentSpaceTransform(CalfL).GetLocation();
	const FVector KneeR = CS.GetComponentSpaceTransform(CalfR).GetLocation();

	// gait phase from the pose itself: s = how far the left foot is ahead of the right, normalised (-1..1).
	// Feet pass each other (s = 0) at mid-stance, so the stance side comes from which way s is moving.
	const float RawS = FVector::DotProduct(FootLPos - FootRPos, F);
	SAmp = FMath::Max3(FMath::Lerp(SAmp, FMath::Abs(RawS), Dt * 0.5f), FMath::Abs(RawS), 10.f);
	const float Sn = FMath::Clamp(RawS / SAmp, -1.f, 1.f);
	const float dS = Dt > 0.f ? (Sn - PrevS) / Dt : 0.f;
	PrevS = Sn;
	const float Omega = FMath::Lerp(8.4f, 10.9f, FMath::Clamp((In.Speed - 300.f) / 300.f, 0.f, 1.f));   // walk / jog cycle, rad/s
	Quad = EaseGait(Quad, FMath::Clamp(dS / Omega, -1.f, 1.f), 18.f);     // + while the left foot swings forward
	const bool bPos = Sn > 0.f;
	if (bPos && !bPrevSPositive) { Cycles += 1.f; }
	bPrevSPositive = bPos;
	DebugPhase = FMath::Frac(Cycles + (FMath::Atan2(Quad, Sn) / (2.f * PI)));

	// seeded per-cycle variation (smooth across the cycle, never frame jitter)
	const float Seed = float(Settings.NoiseSeed % 1000) * 0.137f;
	const float Var = 1.f + Settings.CycleVariation * FMath::PerlinNoise1D(Cycles * 0.73f + Seed);
	const float VarL = 1.f + Settings.CycleVariation * FMath::PerlinNoise1D(Cycles * 0.61f + Seed + 17.f);
	const float VarR = 1.f + Settings.CycleVariation * FMath::PerlinNoise1D(Cycles * 0.59f + Seed + 41.f);

	// 0) idle life: slow, seeded weight shift between the legs and breathing (feet stay planted via the leg IK below)
	const bool bStill = In.Speed < 10.f && In.MontageWeight < 0.05f && In.bGrounded && !In.bBlocking && !In.bAttacking && !In.bCasting;
	StillTime = bStill ? StillTime + Dt : 0.f;
	IdleW = Ease(IdleW, (Settings.bIdleLife && In.bGrounded && !In.bBlocking && !In.bAttacking && !In.bCasting) ? (1.f - MoveW) * NotMontage : 0.f, Dt, 2.5f);
	IdleTime += Dt;
	const float Breath = FMath::Sin(2.f * PI * Settings.BreathRate * IdleTime);
	const float BreathW = Settings.bIdleLife ? FMath::Lerp(Settings.BreathWhileMoving, 1.f, IdleW) * NotMontage : 0.f;
	const float ShiftN = FMath::Clamp(FMath::Sin(2.f * PI * Settings.IdleShiftRate * IdleTime) * 0.8f
		+ 0.6f * FMath::PerlinNoise1D(IdleTime * Settings.IdleShiftRate * 1.7f + Seed + 5.f), -1.f, 1.f);
	const float Shift = Settings.IdleShift * ShiftN * IdleW;
	DebugBreath = Breath * BreathW;
	DebugShift = Shift;
	if (IdleW > 0.001f)
	{
		FTransform T = CS.GetComponentSpaceTransform(Pelvis);
		// weight onto the right leg (Shift > 0) drops the left hip: roll the pelvis about F
		T.SetRotation(AxisAngle(F, -Settings.IdleHipDrop * ShiftN * IdleW) * T.GetRotation());
		T.AddToTranslation(R * Shift - U * FMath::Abs(Shift) * 0.25f);
		SetCS(CS, { FBoneTransform(Pelvis, T) });
		FTransform T1 = CS.GetComponentSpaceTransform(Spine1);   // spine re-centres the shoulders over the feet
		T1.SetRotation(AxisAngle(F, Settings.IdleHipDrop * 1.2f * ShiftN * IdleW) * T1.GetRotation());
		SetCS(CS, { FBoneTransform(Spine1, T1) });
	}

	// 1) pelvis weight shift: toward the stance leg (left foot swinging -> right leg stance -> shift right), lowest at contact
	const float StanceRight = In.bWorldOneGait ? Quad : -Quad;
	const float Sway = Settings.PelvisSway * StanceRight * GaitW * Var;
	const float Bob = -Settings.PelvisBob * (Sn * Sn - 0.5f) * 2.f * GaitW * Var;
	{
		FTransform T = CS.GetComponentSpaceTransform(Pelvis);
		T.AddToTranslation(R * Sway + U * Bob);
		SetCS(CS, { FBoneTransform(Pelvis, T) });
	}
	DebugSway = Sway;

	// 2) torso: side tilt over the stance leg, lean, counter-rotation against the hips
	const float TargetLean = (Settings.SpeedLean * FMath::Clamp(In.Speed / 600.f, 0.f, 1.2f) +
		Settings.AccelLean * FMath::Clamp(In.ForwardAccel / 1000.f, -1.f, 1.f)) * (In.bGrounded ? NotMontage : 0.f);
	LeanDeg = EaseGait(LeanDeg, TargetLean, Settings.EaseSpeed);
	const float SideTilt = -Settings.SpineSideTilt * StanceRight * GaitW;
	const float Counter = -Settings.TorsoCounterYaw * Sn * GaitW * Var;     // left foot ahead -> shoulders turn left
	DebugCounter = Counter;
	{
		// R x U = F, F x U = -R. A negative rotation about F leans the torso to the right.
		FTransform T = CS.GetComponentSpaceTransform(Spine1);
		T.SetRotation(AxisAngle(R, LeanDeg * 0.6f) * AxisAngle(F, SideTilt) * AxisAngle(U, Counter * 0.4f) * T.GetRotation());
		SetCS(CS, { FBoneTransform(Spine1, T) });
		FTransform T3 = CS.GetComponentSpaceTransform(Spine3);
		T3.SetRotation(AxisAngle(R, LeanDeg * 0.4f) * AxisAngle(U, Counter * 0.6f) * T3.GetRotation());
		SetCS(CS, { FBoneTransform(Spine3, T3) });
	}

	// 2b) breathing: chest opens on the in-breath, shoulders rise a little
	if (BreathW > 0.001f)
	{
		FTransform T3 = CS.GetComponentSpaceTransform(Spine3);
		T3.SetRotation(AxisAngle(R, -Settings.BreathChest * Breath * BreathW) * T3.GetRotation());
		SetCS(CS, { FBoneTransform(Spine3, T3) });
		const FVector Lift = U * (Settings.BreathShoulder * FMath::Max(Breath, 0.f) * BreathW);
		FTransform TL = CS.GetComponentSpaceTransform(UpperL); TL.AddToTranslation(Lift); SetCS(CS, { FBoneTransform(UpperL, TL) });
		FTransform TR = CS.GetComponentSpaceTransform(UpperR); TR.AddToTranslation(Lift); SetCS(CS, { FBoneTransform(UpperR, TR) });
	}

	// 3) head: cancel most of the added torso motion, then look into the turn
	LookYaw = Ease(LookYaw, FMath::Clamp(In.YawRate / 100.f, -2.f, 2.f) * Settings.HeadLookAhead * MoveW * NotMontage, Dt, 4.f);
	{
		const FCompactPoseBoneIndex HeadBone = Neck.GetInt() != INDEX_NONE ? Neck : Head;
		FTransform T = CS.GetComponentSpaceTransform(HeadBone);
		T.SetRotation(AxisAngle(U, -Counter * Settings.HeadStabilize + LookYaw) * AxisAngle(R, -LeanDeg * Settings.HeadStabilize)
			* AxisAngle(F, -SideTilt * Settings.HeadStabilize) * T.GetRotation());
		SetCS(CS, { FBoneTransform(HeadBone, T) });
	}

	// 4) arms: spread away from the body (clears the cape/skirt), plus a little asymmetric, varying swing
	const float Spread = FMath::Lerp(Settings.ArmSpreadIdle, Settings.ArmSpreadMoving, MoveW) * (1.f - 0.5f * In.MontageWeight);
	DebugSpread = Spread;
	const float SwingL = Settings.ArmSwingExtra * Sn * GaitW * (1.f + Settings.ArmAsymmetry) * VarL;    // right foot ahead -> left arm forward
	const float SwingR = -Settings.ArmSwingExtra * Settings.SwordArmSwingScale * Sn * GaitW * (1.f - Settings.ArmAsymmetry) * VarR;
	{
		// about F: + moves a hanging arm toward R (so the left arm spreads with -); about R: + swings it back
		FTransform TL = CS.GetComponentSpaceTransform(UpperL);
		TL.SetRotation(AxisAngle(F, -Spread) * AxisAngle(R, SwingL) * TL.GetRotation());
		SetCS(CS, { FBoneTransform(UpperL, TL) });
		FTransform TR = CS.GetComponentSpaceTransform(UpperR);
		TR.SetRotation(AxisAngle(F, Spread) * AxisAngle(R, SwingR) * TR.GetRotation());
		SetCS(CS, { FBoneTransform(UpperR, TR) });
	}

	// 4c) torso clearance: a hand closer than ArmClearanceRadius to the pelvis->spine_03 line (measured across the torso)
	// is inside the armour/cloak, so the upper arm swings away from the body at the shoulder until it clears. Runs before
	// the sword carry and hand-on-sword IK, so their goals start from a hand that is already outside the body.
	const FVector TorsoA = CS.GetComponentSpaceTransform(Pelvis).GetLocation();
	const FVector TorsoB = CS.GetComponentSpaceTransform(Spine3).GetLocation();
	const FVector Axis = (TorsoB - TorsoA).GetSafeNormal();
	auto Across = [&](const FVector& P) { const FVector D = P - TorsoA; return D - Axis * FVector::DotProduct(D, Axis); };
	// 2026-11-30: the body is an ellipse across the torso line (side radius ArmClearanceRadius, front/back radius
	// ArmClearanceDepth, per body), and the forearm's middle is checked as well as the hand: the second hero's hands sank
	// into his flared hip plates when walking and his forearms crossed into his chest when jogging
	auto Deficit = [&](const FVector& P)
	{
		const FVector D = Across(P);
		const float X = FVector::DotProduct(D, R), Y = FVector::DotProduct(D, F);
		// side radius by height: ArmClearanceHipRadius at and below the pelvis, easing to ArmClearanceRadius halfway up the spine
		const float Up = FVector::DotProduct(P - TorsoA, Axis);
		const float Half = FMath::Max(0.5f * float(FVector::Dist(TorsoA, TorsoB)), 1.f);
		const float W = FMath::Max(FMath::Lerp(Settings.ArmClearanceHipRadius, Settings.ArmClearanceRadius, FMath::SmoothStep(0.f, 1.f, Up / Half)), 1.f);
		const float Dp = FMath::Max(Settings.ArmClearanceDepth, 1.f);
		const float N = FMath::Sqrt(FMath::Square(X / W) + FMath::Square(Y / Dp));
		const float Len = D.Size();
		return N < 1.f ? (Len / FMath::Max(N, 0.01f)) - Len : 0.f;   // how far inside the ellipse, along this direction (cm)
	};
	// how far an arm's hand or forearm is inside the body in the pose as it stands now (cm; the hand only above BelowPelvis)
	auto ArmInside = [&](FCompactPoseBoneIndex Lower, FCompactPoseBoneIndex Hand) -> float
	{
		if (Lower.GetInt() == INDEX_NONE || Hand.GetInt() == INDEX_NONE) { return 0.f; }
		const FVector Hp = CS.GetComponentSpaceTransform(Hand).GetLocation();
		const FVector Fm = (CS.GetComponentSpaceTransform(Lower).GetLocation() + Hp) * 0.5f;
		const bool bLowEnough = FVector::DotProduct(Hp - TorsoA, Axis) < -Settings.ArmClearanceBelowPelvis;
		return FMath::Max(bLowEnough ? 0.f : Deficit(Hp), Settings.bArmClearanceForearm ? Deficit(Fm) : 0.f);
	};
	{
		const float Wclr = (Settings.bArmClearance && !In.bBlocking) ? NotMontage : 0.f;
		auto Clear = [&](FCompactPoseBoneIndex Upper, FCompactPoseBoneIndex Lower, FCompactPoseBoneIndex Hand, float& EasedDeg, float& DebugDist, float& DebugInside)
		{
			if (Hand.GetInt() == INDEX_NONE) { EasedDeg = 0.f; return; }
			const FVector Sh = CS.GetComponentSpaceTransform(Upper).GetLocation();
			const FVector Hp = CS.GetComponentSpaceTransform(Hand).GetLocation();
			const FVector El = Lower.GetInt() != INDEX_NONE ? CS.GetComponentSpaceTransform(Lower).GetLocation() : (Sh + Hp) * 0.5f;
			const FVector Fm = (El + Hp) * 0.5f;   // the forearm's middle
			DebugDist = Across(Hp).Size();
			float TargetDeg = 0.f;
			FVector RotAxis = FVector::ZeroVector;
			const FVector Out = Across(Sh).GetSafeNormal();          // from the torso line out to this shoulder
			const FVector Arm = Hp - Sh;
			const bool bLowEnough = FVector::DotProduct(Hp - TorsoA, Axis) < -Settings.ArmClearanceBelowPelvis;
			const float DefHand = bLowEnough ? 0.f : Deficit(Hp);
			const float DefFore = Settings.bArmClearanceForearm ? Deficit(Fm) : 0.f;
			DebugInside = FMath::Max(DefHand, DefFore);
			if (Wclr > 0.f && !Out.IsNearlyZero() && Arm.SizeSquared() > 1.f)
			{
				// the swing that clears the deeper point: a point at distance L from the shoulder moves ~L*angle
				const float Need = FMath::Max(DefHand / FMath::Max(Arm.Size(), 1.f), DefFore / FMath::Max(float(FVector::Dist(Sh, Fm)), 1.f));
				if (Need > 0.f)
				{
					TargetDeg = FMath::Min(FMath::RadiansToDegrees(Need), Settings.ArmClearanceMaxDeg) * Wclr;
				}
			}
			EasedDeg = Ease(EasedDeg, TargetDeg, Dt, Settings.ArmClearanceSpeed);
			RotAxis = FVector::CrossProduct(Arm, Out).GetSafeNormal();  // turning Arm about Arm x Out moves the hand toward Out
			if (EasedDeg > 0.01f && !RotAxis.IsNearlyZero())
			{
				FTransform T = CS.GetComponentSpaceTransform(Upper);
				T.SetRotation(AxisAngle(RotAxis, EasedDeg) * T.GetRotation());
				SetCS(CS, { FBoneTransform(Upper, T) });
			}
		};
		Clear(UpperL, LowerL, HandL, ClearDegL, DebugHandDistL, DebugArmInsideL);
		Clear(UpperR, LowerR, HandR, ClearDegR, DebugHandDistR, DebugArmInsideR);
	}

	// 4a) sword carry: while moving, the sword hand follows a smoothed version of its clip pose (relative to the chest),
	// so the greatsword is carried steadily instead of whipping through big arcs every stride
	if (LowerR.GetInt() != INDEX_NONE && HandR.GetInt() != INDEX_NONE)
	{
		const FTransform Chest = CS.GetComponentSpaceTransform(Spine3);
		const FTransform HandCS = CS.GetComponentSpaceTransform(HandR);
		const FTransform Rel = HandCS.GetRelativeTransform(Chest);
		const float A = 1.f - FMath::Exp(-Settings.SwordCarrySmooth * Dt);
		if (!bCarryInit) { CarryPos = Rel.GetLocation(); CarryRot = Rel.GetRotation(); bCarryInit = true; }
		CarryPos = FMath::Lerp(CarryPos, Rel.GetLocation(), A);
		CarryRot = FQuat::Slerp(CarryRot, Rel.GetRotation(), A).GetNormalized();
		const float Wc = Settings.SwordCarryDamp * MoveW * NotMontage * (In.bAttacking || In.bBlocking || In.bCasting ? 0.f : 1.f);
		CarryW = Ease(CarryW, Wc, Dt, 6.f);
		if (CarryW > 0.001f)
		{
			const FVector Goal = Chest.TransformPosition(FMath::Lerp(Rel.GetLocation(), CarryPos, CarryW));
			const FQuat GoalRot = Chest.GetRotation() * FQuat::Slerp(Rel.GetRotation(), CarryRot, CarryW);
			FTransform A2 = CS.GetComponentSpaceTransform(UpperR), B2 = CS.GetComponentSpaceTransform(LowerR), C2 = HandCS;
			const FVector Pole = B2.GetLocation() + R * 20.f - U * 10.f;
			AnimationCore::SolveTwoBoneIK(A2, B2, C2, Pole, Goal, false, 1.f, 1.f);
			C2.SetRotation(GoalRot);
			SetCS(CS, { FBoneTransform(UpperR, A2), FBoneTransform(LowerR, B2), FBoneTransform(HandR, C2) });
		}
	}

	// 4a2) ready guard at rest (2026-12-10): the clip idles with the blade held straight out to the side at shoulder height.
	// Turn the sword hand (position kept near the hip) so the blade points forward and down; fades in with the idle weight.
	IdleBladeW = Ease(IdleBladeW, (In.bSwordInHand && !In.bAttacking && !In.bBlocking && !In.bCasting) ? Settings.IdleBladeGuard * IdleW : 0.f, Dt, 3.f);
	if (IdleBladeW > 0.001f && HandR.GetInt() != INDEX_NONE)
	{
		const FCompactPoseBoneIndex BladeBone = BoneCache.Weapon.GetInt() != INDEX_NONE ? BoneCache.Weapon : HandR;
		const FVector BladeDir = (F * Settings.IdleBladeDir.X + R * Settings.IdleBladeDir.Y + U * Settings.IdleBladeDir.Z).GetSafeNormal();
		const FVector CurBlade = CS.GetComponentSpaceTransform(BladeBone).GetRotation().RotateVector(In.BladeLocal).GetSafeNormal();
		if (!CurBlade.IsNearlyZero())
		{
			FTransform HC = CS.GetComponentSpaceTransform(HandR);
			HC.SetRotation(FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(CurBlade, BladeDir), IdleBladeW) * HC.GetRotation());
			SetCS(CS, { FBoneTransform(HandR, HC) });
		}
	}

	// 4b) hand on sword: after standing a moment, the left hand comes to rest on the grip just below the sword hand
	// only with the sword in the hand: at rest it hangs on the back, and the left hand reached across the body to an empty
	// right hand (2026-11-30, through the second hero's tabard)
	HandW = Ease(HandW, (StillTime > Settings.HandOnSwordDelay && In.bSwordInHand) ? Settings.HandOnSword * IdleW : 0.f, Dt, 3.f);
	if (HandW > 0.001f && LowerL.GetInt() != INDEX_NONE && HandL.GetInt() != INDEX_NONE && HandR.GetInt() != INDEX_NONE)
	{
		FTransform A = CS.GetComponentSpaceTransform(UpperL), B = CS.GetComponentSpaceTransform(LowerL), C = CS.GetComponentSpaceTransform(HandL);
		const FVector Grip = CS.GetComponentSpaceTransform(HandR).GetLocation() - U * 7.f - R * 2.5f + F * 2.f;
		FVector Goal = FMath::Lerp(C.GetLocation(), Grip, HandW);
		// 2026-12-01: this IK runs after the clearance guard (4c), and its goal pulled the left hand and forearm 17.5 cm into
		// the second hero's hip. Keep both outside the clearance ellipse: push the goal out, and the elbow bows forward
		// (it bowed back, into the body), then re-solve while the forearm's middle is still inside.
		const float Margin = Settings.bArmClearance ? Settings.HandOnSwordClearMargin : -1.f;
		auto PushOut = [&](const FVector& P, bool bHand) -> FVector
		{
			if (Margin < 0.f) { return FVector::ZeroVector; }
			if (bHand && FVector::DotProduct(P - TorsoA, Axis) < -Settings.ArmClearanceBelowPelvis) { return FVector::ZeroVector; }
			const float D = Deficit(P);
			if (D <= 0.f) { return FVector::ZeroVector; }
			FVector Dir = Across(P).GetSafeNormal();
			if (Dir.IsNearlyZero()) { Dir = F; }
			return Dir * (D + Margin);
		};
		Goal += PushOut(Goal, true);
		const FVector Pole = B.GetLocation() - R * 25.f + F * 15.f;
		const FQuat HandRot = C.GetRotation();
		const FTransform A0 = A, B0 = B, C0 = C;
		AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			// the deeper of the solved hand (it can fall short of the goal) and the forearm's middle
			const FVector PushF = PushOut((B.GetLocation() + C.GetLocation()) * 0.5f, false);
			const FVector PushH = PushOut(C.GetLocation(), true);
			const FVector Push = PushF.SizeSquared() >= PushH.SizeSquared() ? PushF : PushH;
			if (Push.IsNearlyZero()) { break; }
			Goal += Push;
			A = A0; B = B0; C = C0;
			AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
		}
		C.SetRotation(HandRot);
		SetCS(CS, { FBoneTransform(UpperL, A), FBoneTransform(LowerL, B), FBoneTransform(HandL, C) });
	}
	// the arms as they finally stand (after the guard, the carry and the hand on the sword), for checks
	DebugArmFinalL = ArmInside(LowerL, HandL);
	DebugArmFinalR = ArmInside(LowerR, HandR);

	// 6) melee and block layers (before the leg IK, so the feet stay planted through sink and drive)
	ApplyMeleeAndGuard(CS, BC, F, R, U);

	// 5a) foot lock: a foot that is down holds where it landed in the world (NagaraFootLock), so the leg IK below targets
	// that spot instead of the clip's sliding foot. Off in the air and during dodges.
	// The engine refreshes this proxy transform after root motion, before evaluation.
	const FTransform& FootToWorld = In.bWorldOneGait ? GetComponentTransform() : In.ComponentToWorld;
	FVector TargetL = FootLPos, TargetR = FootRPos;
	if (Settings.bFootLock)
	{
		FNagaraFootLockParams LP;
		LP.Band = Settings.FootLockBand;
		LP.Forget = Settings.FootLockForget;
		LP.StillSpeed = Settings.FootLockStillSpeed;
		LP.StillSpeedPerBody = Settings.FootLockStillSpeedPerBody;
		LP.Release = Settings.FootLockRelease;
		LP.HoldLow = Settings.FootLockHoldLow;
		LP.MaxOffset = Settings.FootLockMaxOffset;
		LP.bGroundedContacts = In.bWorldOneGait;
		const bool bLockActive = In.bGrounded && !In.bDodging;
		TargetL = NagaraFootLock::Update(FootLock[0], FootLPos, FootToWorld, Dt, bLockActive, LP);
		TargetR = NagaraFootLock::Update(FootLock[1], FootRPos, FootToWorld, Dt, bLockActive, LP);
		DebugFootLockL = FootLock[0].Offset.Size();
		DebugFootLockR = FootLock[1].Offset.Size();
	}

	// 5) legs: two-bone IK back to the clip's foot positions (or the locked spots), so the pelvis shift never slides the feet
	if (Settings.bLegIK || Settings.bFootLock)
	{
		auto Leg = [&](FCompactPoseBoneIndex Thigh, FCompactPoseBoneIndex Calf, FCompactPoseBoneIndex Foot, const FVector& Target, const FQuat& FootRot, const FVector& Knee)
		{
			FTransform A = CS.GetComponentSpaceTransform(Thigh), B = CS.GetComponentSpaceTransform(Calf), C = CS.GetComponentSpaceTransform(Foot);
			const FVector Pole = Knee + F * 30.f;
			AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Target, false, 1.f, 1.f);
			C.SetRotation(FootRot);
			SetCS(CS, { FBoneTransform(Thigh, A), FBoneTransform(Calf, B), FBoneTransform(Foot, C) });
		};
		Leg(ThighL, CalfL, FootL, TargetL, FootLRot, KneeL);
		Leg(ThighR, CalfR, FootR, TargetR, FootRRot, KneeR);
		FootLock[0].DebugEvalWorld = FootToWorld.TransformPosition(CS.GetComponentSpaceTransform(FootL).GetLocation());
		FootLock[1].DebugEvalWorld = FootToWorld.TransformPosition(CS.GetComponentSpaceTransform(FootR).GetLocation());
	}

	if (Settings.bClothChains)
	{
		SimulateCloth(CS, BC);
	}

	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Output.Pose);
}

void FNagaraHeroAnimProxy::ApplyMeleeAndGuard(FCSPose<FCompactPose>& CS, const FBoneContainer& BC, const FVector& F, const FVector& R, const FVector& U)
{
	EnsureBoneCache(BC);
	const FCompactPoseBoneIndex Pelvis = BoneCache.Pelvis, Spine1 = BoneCache.Spine1, Spine2 = BoneCache.Spine2, Spine3 = BoneCache.Spine3,
		Neck = BoneCache.Neck, UpperL = BoneCache.UpperL, UpperR = BoneCache.UpperR,
		LowerL = BoneCache.LowerL, LowerR = BoneCache.LowerR, HandL = BoneCache.HandL, HandR = BoneCache.HandR,
		Weapon = BoneCache.Weapon;
	const FCompactPoseBoneIndex Need[] = { Pelvis, Spine1, Spine3, UpperL, UpperR, LowerL, LowerR, HandL, HandR };
	for (const FCompactPoseBoneIndex& B : Need) { if (B.GetInt() == INDEX_NONE) { return; } }

	auto Rot = [&](FCompactPoseBoneIndex B, const FQuat& Q)
	{
		FTransform T = CS.GetComponentSpaceTransform(B);
		T.SetRotation(Q * T.GetRotation());
		SetCS(CS, { FBoneTransform(B, T) });
	};

	// ---- melee ----
	const bool bSwing = Settings.bMeleeLife && In.bAttacking && In.MontageWeight > 0.1f;
	AttackW = Ease(AttackW, bSwing ? 1.f : 0.f, Dt, bSwing ? Settings.AttackEaseIn : Settings.AttackEaseOut);
	const float Seed = float(Settings.NoiseSeed % 1000) * 0.291f;
	const float Ai = float(In.AttackIndex);
	const float VarDepth = 1.f + Settings.SwingVariation * FMath::PerlinNoise1D(Ai * 0.71f + Seed + 3.f) * 2.f;
	const float VarGain = 1.f + Settings.SwingVariation * 0.6f * FMath::PerlinNoise1D(Ai * 1.13f + Seed + 11.f) * 2.f;
	const float VarPitch = Settings.SwingPitchVariation * FMath::PerlinNoise1D(Ai * 1.37f + Seed + 29.f) * 2.f;

	// shoulder-line yaw of the clip (axis-convention free): the spring follows it, so the torso drags then overshoots
	const FVector Shoulders = CS.GetComponentSpaceTransform(UpperR).GetLocation() - CS.GetComponentSpaceTransform(UpperL).GetLocation();
	const float ClipYaw = FMath::RadiansToDegrees(FMath::Atan2(-FVector::DotProduct(Shoulders, F), FVector::DotProduct(Shoulders, R)));
	if (!bSpringInit || (In.AttackIndex != LastAttackIndex && AttackW < 0.05f)) { SpringYaw = ClipYaw; SpringVel = 0.f; bSpringInit = true; }
	LastAttackIndex = In.AttackIndex;
	{
		const int32 Sub = 4;
		const float H = Dt / Sub, W = Settings.FollowThroughFreq, Z = Settings.FollowThroughDamping;
		for (int32 i = 0; i < Sub; ++i)
		{
			const float Err = FMath::FindDeltaAngleDegrees(SpringYaw, ClipYaw);
			SpringVel += (W * W * Err - 2.f * Z * W * SpringVel) * H;
			SpringYaw += SpringVel * H;
		}
	}
	const float Follow = FMath::Clamp(FMath::FindDeltaAngleDegrees(ClipYaw, SpringYaw) * Settings.FollowThroughGain * VarGain,
		-Settings.FollowThroughMax, Settings.FollowThroughMax) * AttackW;
	DebugFollow = Follow;

	const float T = In.AttackTime;
	float Anticip = (T < Settings.AnticipationTime) ? FMath::Sin(PI * T / FMath::Max(Settings.AnticipationTime, 0.01f)) : 0.f;
	float Drive = FMath::SmoothStep(Settings.AnticipationTime * 0.6f, Settings.AnticipationTime + 0.15f, T);
	float Load = FMath::SmoothStep(0.f, 0.12f, T);
	if (const float Phase = In.AttackPosePhase; Phase >= 0.f)
	{
		// Key the weight shift over each section so a fast light and longer heavy both settle before the next swing.
		const float Recover = 1.f - FMath::SmoothStep(0.60f, 0.96f, Phase);
		Anticip = 1.25f * FMath::SmoothStep(0.f, 0.14f, Phase)
			* (1.f - FMath::SmoothStep(0.14f, 0.34f, Phase));
		Drive = 1.30f * FMath::SmoothStep(0.20f, 0.47f, Phase) * Recover;
		Load = FMath::SmoothStep(0.f, 0.20f, Phase) * Recover;
	}
	const float Sink = Settings.AttackSink * VarDepth * Load * AttackW;
	DebugSink = Sink;
	if (AttackW > 0.001f)
	{
		FTransform P = CS.GetComponentSpaceTransform(Pelvis);
		P.AddToTranslation(-U * Sink + F * (Settings.AttackDrive * VarDepth * Drive * AttackW));
		SetCS(CS, { FBoneTransform(Pelvis, P) });
		const float Pitch = (-Settings.AnticipationPitch * Anticip + (Settings.DrivePitch + VarPitch) * Drive) * AttackW;
		Rot(Spine1, AxisAngle(U, Follow * 0.4f) * AxisAngle(R, Pitch * 0.5f));
		Rot(Spine3, AxisAngle(U, Follow * 0.6f) * AxisAngle(R, Pitch * 0.5f));
		if (Neck.GetInt() != INDEX_NONE) { Rot(Neck, AxisAngle(U, -Follow * 0.5f) * AxisAngle(R, -Pitch * 0.6f)); }
	}

	// ---- reach matching: the sword hand follows the reference arm's hand (relative to this body's shoulder) during swings ----
	DebugReachGap = 0.f;
	if (Settings.bAttackReachMatch && AttackW > 0.001f)
	{
		const USkeleton* Skel = BC.GetSkeletonAsset();
		const int32 SkUpper = BC.GetSkeletonIndex(UpperR);
		const int32 SkLower = BC.GetSkeletonIndex(LowerR);
		const int32 SkHand = BC.GetSkeletonIndex(HandR);
		const FCompactPoseBoneIndex ClavR = BoneCache.ClavR;
		if (Skel && SkUpper != INDEX_NONE && SkLower != INDEX_NONE && SkHand != INDEX_NONE)
		{
			const TArray<FTransform>& SkelRef = Skel->GetReferenceSkeleton().GetRefBonePose();
			FTransform A = CS.GetComponentSpaceTransform(UpperR), B = CS.GetComponentSpaceTransform(LowerR), C = CS.GetComponentSpaceTransform(HandR);
			// the reference shoulder: forward kinematics from this body's pelvis up the spine and clavicle with the reference
			// lengths (2026-11-30: from this body's own shoulder, then clavicle, the grip still ran ~5 cm high and back: his torso
			// is a few cm longer, and the rising slash grazed over the target)
			FVector RefShoulder = A.GetLocation();
			const FCompactPoseBoneIndex Chain[] = { Pelvis, Spine1, Spine2, Spine3, ClavR, UpperR };
			bool bChain = true;
			for (const FCompactPoseBoneIndex& Bn : Chain) { bChain &= Bn.GetInt() != INDEX_NONE && BC.GetSkeletonIndex(Bn) != INDEX_NONE; }
			if (bChain)
			{
				FVector P = CS.GetComponentSpaceTransform(Pelvis).GetLocation();
				for (int32 i = 1; i < int32(UE_ARRAY_COUNT(Chain)); ++i)
				{
					P += CS.GetComponentSpaceTransform(Chain[i - 1]).GetRotation().RotateVector(SkelRef[BC.GetSkeletonIndex(Chain[i])].GetTranslation());
				}
				RefShoulder = P;
			}
			const FVector RefHand = RefShoulder + NagaraReachMatch::ReferenceHandFromShoulder(A.GetRotation(), B.GetRotation(),
				SkelRef[SkLower].GetTranslation(), SkelRef[SkHand].GetTranslation());
			DebugReachGap = float(FVector::Dist(RefHand, C.GetLocation()));
			if (DebugReachGap > 0.5f)
			{
				const FQuat HandRot = C.GetRotation();
				const FVector Goal = FMath::Lerp(C.GetLocation(), RefHand, AttackW * Settings.AttackReachMatch);
				// keep the elbow bending the way the clip bends it
				const FVector Mid = (A.GetLocation() + C.GetLocation()) * 0.5f;
				const FVector Bend = (B.GetLocation() - Mid).GetSafeNormal();
				const FVector Pole = B.GetLocation() + (Bend.IsNearlyZero() ? R : Bend) * 30.f;
				AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
				C.SetRotation(HandRot);
				SetCS(CS, { FBoneTransform(UpperR, A), FBoneTransform(LowerR, B), FBoneTransform(HandR, C) });
			}
		}
	}

	// ---- block guard ----
	const bool bGuard = Settings.bGuardPose && In.bBlocking && In.MontageWeight < 0.25f;
	BlockW = Ease(BlockW, bGuard ? 1.f : 0.f, Dt, bGuard ? Settings.GuardRaiseSpeed : Settings.GuardLowerSpeed);
	if (BlockW > 0.001f)
	{
		const float Bw = FMath::SmoothStep(0.f, 1.f, BlockW);
		FTransform P = CS.GetComponentSpaceTransform(Pelvis);
		P.AddToTranslation(-U * Settings.GuardSink * Bw);
		SetCS(CS, { FBoneTransform(Pelvis, P) });
		Rot(Spine1, AxisAngle(R, Settings.GuardPitch * 0.5f * Bw));
		Rot(Spine3, AxisAngle(R, Settings.GuardPitch * 0.5f * Bw));
		if (Neck.GetInt() != INDEX_NONE) { Rot(Neck, AxisAngle(R, -Settings.GuardPitch * 0.8f * Bw)); }

		const FVector Chest = CS.GetComponentSpaceTransform(Spine3).GetLocation();
		const FVector GuardPos = Chest + F * Settings.GuardHandOffset.X + R * Settings.GuardHandOffset.Y + U * Settings.GuardHandOffset.Z;
		const FVector BladeDir = (F * Settings.GuardBladeDir.X + R * Settings.GuardBladeDir.Y + U * Settings.GuardBladeDir.Z).GetSafeNormal();

		// sword arm: hand to the guard point, then turn the hand so the blade lies along BladeDir
		{
			FTransform A = CS.GetComponentSpaceTransform(UpperR), B = CS.GetComponentSpaceTransform(LowerR), C = CS.GetComponentSpaceTransform(HandR);
			const FQuat HandRot = C.GetRotation();
			const FVector Goal = FMath::Lerp(C.GetLocation(), GuardPos, Bw);
			const FVector Pole = B.GetLocation() + R * 25.f - U * 20.f;
			AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
			C.SetRotation(HandRot);
			SetCS(CS, { FBoneTransform(UpperR, A), FBoneTransform(LowerR, B), FBoneTransform(HandR, C) });
			const FCompactPoseBoneIndex BladeBone = Weapon.GetInt() != INDEX_NONE ? Weapon : HandR;
			const FVector CurBlade = CS.GetComponentSpaceTransform(BladeBone).GetRotation().RotateVector(In.BladeLocal).GetSafeNormal();
			if (!CurBlade.IsNearlyZero())
			{
				const FQuat Turn = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(CurBlade, BladeDir), Bw);
				FTransform HC = CS.GetComponentSpaceTransform(HandR);
				HC.SetRotation(Turn * HC.GetRotation());
				SetCS(CS, { FBoneTransform(HandR, HC) });
			}
		}
		// off hand braces the flat of the blade
		if (Settings.GuardOffHand > 0.f)
		{
			const FCompactPoseBoneIndex BladeBone = Weapon.GetInt() != INDEX_NONE ? Weapon : HandR;
			const FTransform WB = CS.GetComponentSpaceTransform(BladeBone);
			const FVector Brace = WB.GetLocation() + WB.GetRotation().RotateVector(In.BladeLocal).GetSafeNormal() * Settings.GuardOffHandAlongBlade - F * 3.f;
			FTransform A = CS.GetComponentSpaceTransform(UpperL), B = CS.GetComponentSpaceTransform(LowerL), C = CS.GetComponentSpaceTransform(HandL);
			const FQuat HandRot = C.GetRotation();
			const FVector Goal = FMath::Lerp(C.GetLocation(), Brace, Bw * Settings.GuardOffHand);
			const FVector Pole = B.GetLocation() - R * 25.f - U * 20.f;
			AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
			C.SetRotation(HandRot);
			SetCS(CS, { FBoneTransform(UpperL, A), FBoneTransform(LowerL, B), FBoneTransform(HandL, C) });
		}
	}

	// ---- Astra cast poses: hand-keyed (NagaraCastPose), reached with the same arm IK as the guard. The hero's data gives
	// the four Astras reused placeholder clips (two light attacks, a heavy, a landing); the keyed pose plays on top of them:
	// the clip keeps the legs and weight shift, the keys take the arms, the blade and the torso. ----
	CastW = (Settings.bCastPoses && In.bCasting)
		? NagaraCastPose::Weight(In.CastElapsed, In.CastTime, In.CastBlendIn, In.CastBlendOut) : 0.f;
	DebugCastEvalTime = CastW > 0.001f ? In.CastElapsed : -1.f;
	if (CastW > 0.001f)
	{
		const FNagaraCastPoseSample Pose = NagaraCastPose::Sample(NagaraCastPose::KeysFor(In.CastType), In.CastElapsed);
		FTransform P = CS.GetComponentSpaceTransform(Pelvis);
		P.AddToTranslation(-U * Pose.Sink * CastW);
		SetCS(CS, { FBoneTransform(Pelvis, P) });
		Rot(Spine1, AxisAngle(U, Pose.Twist * 0.4f * CastW) * AxisAngle(R, Pose.Pitch * 0.5f * CastW));
		Rot(Spine3, AxisAngle(U, Pose.Twist * 0.6f * CastW) * AxisAngle(R, Pose.Pitch * 0.5f * CastW));
		if (Neck.GetInt() != INDEX_NONE) { Rot(Neck, AxisAngle(U, -Pose.Twist * 0.5f * CastW) * AxisAngle(R, -Pose.Pitch * 0.6f * CastW)); }

		const FVector Chest = CS.GetComponentSpaceTransform(Spine3).GetLocation();
		const FVector HandGoal = Chest + F * Pose.Hand.X + R * Pose.Hand.Y + U * Pose.Hand.Z;
		const FVector BladeDir = (F * Pose.Blade.X + R * Pose.Blade.Y + U * Pose.Blade.Z).GetSafeNormal();
		const FCompactPoseBoneIndex BladeBone = Weapon.GetInt() != INDEX_NONE ? Weapon : HandR;
		{
			FTransform A = CS.GetComponentSpaceTransform(UpperR), B = CS.GetComponentSpaceTransform(LowerR), C = CS.GetComponentSpaceTransform(HandR);
			const FQuat HandRot = C.GetRotation();
			const FVector Goal = FMath::Lerp(C.GetLocation(), HandGoal, CastW);
			const FVector Pole = B.GetLocation() + R * 25.f - U * 15.f;
			AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
			C.SetRotation(HandRot);
			SetCS(CS, { FBoneTransform(UpperR, A), FBoneTransform(LowerR, B), FBoneTransform(HandR, C) });
			const FVector CurBlade = CS.GetComponentSpaceTransform(BladeBone).GetRotation().RotateVector(In.BladeLocal).GetSafeNormal();
			if (!CurBlade.IsNearlyZero() && !BladeDir.IsNearlyZero())
			{
				const FQuat Turn = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(CurBlade, BladeDir), CastW);
				FTransform HC = CS.GetComponentSpaceTransform(HandR);
				HC.SetRotation(Turn * HC.GetRotation());
				SetCS(CS, { FBoneTransform(HandR, HC) });
			}
		}
		// two-handed keys: the off hand takes the hilt just below the sword hand
		if (Pose.OffHand > 0.01f)
		{
			const FTransform WB = CS.GetComponentSpaceTransform(BladeBone);
			const FVector Blade = WB.GetRotation().RotateVector(In.BladeLocal).GetSafeNormal();
			const FVector Grip = CS.GetComponentSpaceTransform(HandR).GetLocation() - Blade * Settings.CastOffHandGrip;
			FTransform A = CS.GetComponentSpaceTransform(UpperL), B = CS.GetComponentSpaceTransform(LowerL), C = CS.GetComponentSpaceTransform(HandL);
			const FQuat HandRot = C.GetRotation();
			const FVector Goal = FMath::Lerp(C.GetLocation(), Grip, CastW * Pose.OffHand);
			const FVector Pole = B.GetLocation() - R * 25.f - U * 15.f;
			AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1.f, 1.f);
			C.SetRotation(HandRot);
			SetCS(CS, { FBoneTransform(UpperL, A), FBoneTransform(LowerL, B), FBoneTransform(HandL, C) });
		}
		// what was reached, relative to the chest (for the cast clip checks)
		const FVector HandNow = CS.GetComponentSpaceTransform(HandR).GetLocation() - CS.GetComponentSpaceTransform(Spine3).GetLocation();
		DebugCastHand = FVector(FVector::DotProduct(HandNow, F), FVector::DotProduct(HandNow, R), FVector::DotProduct(HandNow, U));
		const FVector BladeNow = CS.GetComponentSpaceTransform(BladeBone).GetRotation().RotateVector(In.BladeLocal).GetSafeNormal();
		DebugCastBlade = FVector(FVector::DotProduct(BladeNow, F), FVector::DotProduct(BladeNow, R), FVector::DotProduct(BladeNow, U));
	}
}

void FNagaraHeroAnimProxy::SimulateCloth(FCSPose<FCompactPose>& CS, const FBoneContainer& BC)
{
	const FReferenceSkeleton& Ref = BC.GetReferenceSkeleton();
	auto Idx = [&](const FString& Name) -> FCompactPoseBoneIndex
	{
		const int32 I = Ref.FindBoneIndex(FName(*Name));
		return I == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(I));
	};
	// the chains hold compact bone indices: rebuild them when the bone layout changes (a body swap, LOD change), as the bone
	// cache does; 2026-11-30 the second hero's body crashed on the Eternal Warrior's stale indices
	if (Chains.Num() > 0 && ChainSerial != BC.GetSerialNumber())
	{
		Chains.Reset();
	}
	if (Chains.Num() == 0)
	{
		ChainSerial = BC.GetSerialNumber();
		const TCHAR* Prefix[] = { TEXT("cape_c_"), TEXT("cape_l_"), TEXT("cape_r_"), TEXT("skirt_f_") };
		for (const TCHAR* P : Prefix)
		{
			FChain Ch;
			for (int32 N = 1; N <= 5; ++N)
			{
				const FCompactPoseBoneIndex B = Idx(FString::Printf(TEXT("%s%02d"), P, N));
				if (B.GetInt() == INDEX_NONE) { break; }
				Ch.Bones.Add(B);
			}
			if (Ch.Bones.Num() >= 2) { Chains.Add(MoveTemp(Ch)); }
		}
		if (Chains.Num() == 0) { Settings.bClothChains = false; return; }
	}
	EnsureBoneCache(BC);
	const FTransform& C2W = In.ComponentToWorld;
	auto W = [&](FCompactPoseBoneIndex B) { return C2W.TransformPosition(CS.GetComponentSpaceTransform(B).GetLocation()); };

	// body capsules in world space from the final (humanized) pose
	struct FCap { FVector A, B; float R; };
	TArray<FCap, TInlineAllocator<16>> Caps;
	auto AddCap = [&](FCompactPoseBoneIndex IA, FCompactPoseBoneIndex IB, float R)
	{
		if (IA.GetInt() != INDEX_NONE && IB.GetInt() != INDEX_NONE) { Caps.Add({ W(IA), W(IB), R + Settings.ClothThickness }); }
	};
	AddCap(BoneCache.ThighL, BoneCache.CalfL, Settings.RadiusThigh);   AddCap(BoneCache.ThighR, BoneCache.CalfR, Settings.RadiusThigh);
	AddCap(BoneCache.CalfL, BoneCache.FootL, Settings.RadiusCalf);     AddCap(BoneCache.CalfR, BoneCache.FootR, Settings.RadiusCalf);
	AddCap(BoneCache.UpperL, BoneCache.LowerL, Settings.RadiusUpperArm); AddCap(BoneCache.UpperR, BoneCache.LowerR, Settings.RadiusUpperArm);
	AddCap(BoneCache.LowerL, BoneCache.HandL, Settings.RadiusForearm);      AddCap(BoneCache.LowerR, BoneCache.HandR, Settings.RadiusForearm);
	AddCap(BoneCache.HandL, BoneCache.HandL, Settings.RadiusHand);     AddCap(BoneCache.HandR, BoneCache.HandR, Settings.RadiusHand);
	AddCap(BoneCache.Pelvis, BoneCache.Pelvis, Settings.RadiusPelvis);   AddCap(BoneCache.Spine1, BoneCache.Spine3, Settings.RadiusTorso);
	{
		const FCompactPoseBoneIndex WB = BoneCache.Weapon;
		if (In.bSwordInHand && WB.GetInt() != INDEX_NONE && Settings.RadiusBlade > 0.f)
		{
			const FTransform WT = CS.GetComponentSpaceTransform(WB);
			const FVector Dir = WT.GetRotation().RotateVector(In.BladeLocal).GetSafeNormal();
			Caps.Add({ C2W.TransformPosition(WT.GetLocation() + Dir * 10.f), C2W.TransformPosition(WT.GetLocation() + Dir * Settings.BladeLength),
				Settings.RadiusBlade + Settings.ClothThickness });
		}
	}

	// fixed-rate simulation (60 Hz) with an accumulator, so damping / stiffness feel the same at any frame rate
	const float H = 1.f / 60.f;
	ClothAccum = FMath::Min(ClothAccum + Dt, 4.f * H);
	const int32 Substeps = FMath::FloorToInt(ClothAccum / H);
	ClothAccum -= Substeps * H;
	const FVector Gravity(0.f, 0.f, In.GravityZ * Settings.ClothGravityScale);
	float MaxPush = 0.f;
	// floor: the hem never goes below the lower foot
	float FloorZ = -BIG_NUMBER;
	{
		const FCompactPoseBoneIndex FL = BoneCache.FootL, FR = BoneCache.FootR;
		if (FL.GetInt() != INDEX_NONE && FR.GetInt() != INDEX_NONE) { FloorZ = FMath::Min(W(FL).Z, W(FR).Z) - 6.f; }
	}

	for (FChain& Ch : Chains)
	{
		const int32 N = Ch.Bones.Num();
		// animated targets: every chain bone plus an extrapolated tip
		TArray<FVector, TInlineAllocator<6>> Target;
		for (FCompactPoseBoneIndex B : Ch.Bones) { Target.Add(W(B)); }
		Target.Add(Target[N - 1] + (Target[N - 1] - Target[N - 2]));
		TArray<float, TInlineAllocator<6>> Rest;
		for (int32 i = 1; i <= N; ++i) { Rest.Add(FVector::Dist(Target[i], Target[i - 1])); }

		bool bReset = !Ch.bInit || Ch.Pos.Num() != N + 1;
		if (!bReset) { for (int32 i = 0; i <= N; ++i) { if (FVector::DistSquared(Ch.Pos[i], Target[i]) > FMath::Square(150.f)) { bReset = true; break; } } }
		if (bReset)
		{
			if (Ch.bInit) { ++DbgWinResets; }   // a snap of a live chain: a visible pop
			Ch.Pos = TArray<FVector>(Target.GetData(), Target.Num()); Ch.Prev = Ch.Pos; Ch.bInit = true;
		}
		if (Substeps <= 0) { /* no step this frame: keep last simulated positions */ }

		for (int32 Step = 0; Step < Substeps; ++Step)
		{
			Ch.Pos[0] = Target[0]; Ch.Prev[0] = Target[0];   // pinned at the attachment
			for (int32 i = 1; i <= N; ++i)
			{
				const FVector Vel = (Ch.Pos[i] - Ch.Prev[i]) * Settings.ClothDamping;
				Ch.Prev[i] = Ch.Pos[i];
				Ch.Pos[i] += Vel + Gravity * H * H;
				const float K = FMath::Lerp(Settings.ClothStiffnessRoot, Settings.ClothStiffnessHem, float(i) / N);
				Ch.Pos[i] = FMath::Lerp(Ch.Pos[i], Target[i], K);
			}
			for (int32 Iter = 0; Iter < 2; ++Iter)
			{
				for (int32 i = 1; i <= N; ++i)
				{
					const FVector D = Ch.Pos[i] - Ch.Pos[i - 1];
					const float Len = D.Size();
					if (Len > KINDA_SMALL_NUMBER) { Ch.Pos[i] = Ch.Pos[i - 1] + D * (Rest[i - 1] / Len); }
					for (const FCap& C : Caps)
					{
						// If the pinned root sits inside this capsule (e.g., waist belt vs torso), do not lever Ch.Pos[1] outward to fight an immovable anchor
						const bool bAnchorInside = (i == 1) && (FMath::PointDistToSegmentSquared(Target[0], C.A, C.B) < FMath::Square(C.R + 0.5f));
						// node vs capsule
						if (!bAnchorInside)
						{
							const FVector Closest = FMath::ClosestPointOnSegment(Ch.Pos[i], C.A, C.B);
							const FVector Off = Ch.Pos[i] - Closest;
							const float Dist = Off.Size();
							if (Dist < C.R)
							{
								const FVector Dir = Dist > KINDA_SMALL_NUMBER ? Off / Dist : (Target[i] - Closest).GetSafeNormal();
								Ch.Pos[i] = Closest + Dir * C.R;
								MaxPush = FMath::Max(MaxPush, C.R - Dist);
							}
						}
						// segment vs capsule: a thin limb or the blade can't slip between two nodes
						if (!bAnchorInside)
						{
							FVector PSeg, PCap;
							FMath::SegmentDistToSegmentSafe(Ch.Pos[i - 1], Ch.Pos[i], C.A, C.B, PSeg, PCap);
							const FVector Off = PSeg - PCap;
							const float Dist = Off.Size();
							if (Dist < C.R)
							{
								const FVector Dir = Dist > KINDA_SMALL_NUMBER ? Off / Dist : (Target[i] - PCap).GetSafeNormal();
								const float SegLen = FVector::Dist(Ch.Pos[i - 1], Ch.Pos[i]);
								const float Alpha = SegLen > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector::Dist(Ch.Pos[i - 1], PSeg) / SegLen, 0.5f, 1.f) : 1.f;
								Ch.Pos[i] += Dir * FMath::Min((C.R - Dist) / Alpha, 6.f);
								MaxPush = FMath::Max(MaxPush, C.R - Dist);
							}
						}
					}
					// Re-project segment length after collision so cloth never stretches past Rest[i-1]
					{
						const FVector D2 = Ch.Pos[i] - Ch.Pos[i - 1];
						const float Len2 = D2.Size();
						if (Len2 > KINDA_SMALL_NUMBER) { Ch.Pos[i] = Ch.Pos[i - 1] + D2 * (Rest[i - 1] / Len2); }
					}
					if (Ch.Pos[i].Z < FloorZ) { Ch.Pos[i].Z = FloorZ; }
				}
			}
		}

		// write back: each bone keeps its animated twist and is swung from its animated direction to the simulated one
		for (int32 i = 0; i < N; ++i)
		{
			FTransform T = CS.GetComponentSpaceTransform(Ch.Bones[i]);
			const FVector AnimDir = C2W.InverseTransformVectorNoScale(Target[i + 1] - Target[i]).GetSafeNormal();
			const FVector SimDir = C2W.InverseTransformVectorNoScale(Ch.Pos[i + 1] - Ch.Pos[i]).GetSafeNormal();
			if (!AnimDir.IsNearlyZero() && !SimDir.IsNearlyZero())
			{
				T.SetRotation(FQuat::FindBetweenNormals(AnimDir, SimDir) * T.GetRotation());
			}
			T.SetLocation(C2W.InverseTransformPosition(Ch.Pos[i]));
			TArray<FBoneTransform, TInlineAllocator<1>> One;
			One.Add(FBoneTransform(Ch.Bones[i], T));
			CS.SafeSetCSBoneTransforms(One);
			// later bones were moved with their parent; re-read their animated targets is not needed: targets are cached
		}
	}
	DebugClothPush = MaxPush;

	// once a second: resets, the largest collision push, and the hero's speed (to line the numbers up with the walk)
	DbgWinMaxPush = FMath::Max(DbgWinMaxPush, MaxPush);
	DbgLogTimer += Dt;
	if (DbgLogTimer >= 1.f)
	{
		UE_LOG(LogTemp, Display, TEXT("NAGARA_CLOTH resets %d  max push %.1f cm  chains %d  hero speed %.0f cm/s"),
			DbgWinResets, DbgWinMaxPush, Chains.Num(), In.Speed);
		DbgWinResets = 0;
		DbgWinMaxPush = 0.f;
		DbgLogTimer = 0.f;
	}
}
