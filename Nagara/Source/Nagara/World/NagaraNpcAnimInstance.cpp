#include "NagaraNpcAnimInstance.h"
#include "NagaraInteractable.h"
#include "Animation/AnimSingleNodeInstanceProxy.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

struct FNagaraNpcAnimProxy final : public FAnimSingleNodeInstanceProxy
{
	explicit FNagaraNpcAnimProxy(UAnimInstance* Instance) : FAnimSingleNodeInstanceProxy(Instance) {}

	// Only PreUpdate reads UObjects. Evaluate can run on an animation worker.
	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	float Weight = 0.f;
	float Gaze = 0.f;
	float ChestYaw = 0.f;
	float Incline = 0.f;
	float Nod = 0.f;
	float Gesture = 0.f;
	bool bLeftHand = false;
};

FAnimInstanceProxy* UNagaraNpcAnimInstance::CreateAnimInstanceProxy()
{
	return new FNagaraNpcAnimProxy(this);
}

void UNagaraNpcAnimInstance::ReactToHero()
{
	if (const UWorld* World = GetWorld())
	{
		// Repeated presses can repeat a line, but mustn't restart an arm mid-gesture.
		const double Now = World->GetTimeSeconds();
		if (Now - ReactionStart >= 3.5) { ReactionStart = Now; }
	}
}

void FNagaraNpcAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimSingleNodeInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	Weight = 0.f;
	const ANagaraInteractable* Npc = Cast<ANagaraInteractable>(Instance->GetOwningActor());
	const UWorld* World = Npc ? Npc->GetWorld() : nullptr;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Hero = PC ? PC->GetPawn() : nullptr;
	if (!Hero) { return; }

	const USkeletalMeshComponent* Body = Instance->GetSkelMeshComponent();
	const FVector ToHero = Body->GetComponentTransform().InverseTransformPosition(Hero->GetActorLocation());
	const float Range = float(ToHero.Size());
	Weight = 1.f - FMath::SmoothStep(1400.f, 2100.f, Range);
	if (Weight <= 0.f) { return; }

	static const FName Maren(TEXT("Maren"));
	bLeftHand = Npc->SurvivorToReunite == Maren;
	const bool bCaptive = Npc->SurvivorToReunite.IsNone() && !Npc->bReusable;
	const double Now = World->GetTimeSeconds();
	const float T = float(Now - static_cast<UNagaraNpcAnimInstance*>(Instance)->ReactionStart);
	const float Phase = float(Now) + Body->AnimationData.SavedPosition;
	const float Tempo = bCaptive ? 2.25f : (bLeftHand ? 1.62f : 1.33f);
	const float Breath = FMath::Sin(Tempo * Phase) + 0.24f * FMath::Sin(2.33f * Phase);

	// Manny and Quinn face +Y in mesh space. Fade attention behind them instead of
	// snapping between opposite yaw limits when the player crosses their back.
	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(float(-ToHero.X), float(ToHero.Y)));
	const float Attention = (1.f - FMath::SmoothStep(350.f, 735.f, Range))
		* (1.f - FMath::SmoothStep(90.f, 143.f, FMath::Abs(Angle)))
		* FMath::SmoothStep(15.f, 60.f, float(ToHero.Size2D()));
	const float Scan = FMath::Sin(Phase * 0.71f) * FMath::Sin(Phase * 1.07f) * (bCaptive ? 17.f : 8.f);
	const float Aim = FMath::Lerp(Scan, FMath::Clamp(Angle, -67.f, 67.f), Attention);
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
	Gaze = FMath::Lerp(Gaze, Aim, 1.f - FMath::Exp(-9.f * Dt));
	ChestYaw = FMath::Lerp(ChestYaw, Gaze * 0.32f, 1.f - FMath::Exp(-4.f * Dt));

	auto Beat = [T](float Start, float Peak, float End)
	{
		return FMath::SmoothStep(Start, Peak, T) * (1.f - FMath::SmoothStep(Peak, End, T));
	};
	// A guarded prisoner straightens on release. Torvan punctuates once with his
	// right hand, Maren answers with a softer two-beat left-hand explanation.
	const float Guard = bCaptive ? (Npc->CanInteractNow() ? 1.f : 1.f - FMath::SmoothStep(0.08f, 0.95f, T)) : 0.f;
	Incline = Guard * 8.f + Breath * 0.85f + 2.8f * Beat(0.f, 0.38f, 1.17f);
	Nod = Guard * 9.f + (bLeftHand ? 6.f : 10.f) * Beat(0.10f, 0.35f, 0.71f)
		+ (bLeftHand ? 4.f * Beat(0.74f, 0.94f, 1.24f) : 0.f);
	Gesture = bCaptive ? 0.48f * Beat(0.65f, 1.18f, 2.28f)
		: bLeftHand ? Beat(0.44f, 1.06f, 1.97f) + 0.6f * Beat(1.63f, 2.15f, 3.25f)
		: Beat(0.35f, 0.82f, 1.82f);
}

bool FNagaraNpcAnimProxy::Evaluate(FPoseContext& Output)
{
	const bool bEvaluated = FAnimSingleNodeInstanceProxy::Evaluate(Output);
	if (!bEvaluated || Weight <= 0.f) { return bEvaluated; }

	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	FCSPose<FCompactPose> Pose;
	Pose.InitPose(Output.Pose);
	// Resolve against this LOD. The compact indices can change when the mesh
	// switches LODs. Missing bones retain their authored parent motion.
	auto Rotate = [&](FName Bone, float Yaw, float Forward, float Outward = 0.f)
	{
		const int32 Index = Bones.GetReferenceSkeleton().FindBoneIndex(Bone);
		if (Index == INDEX_NONE) { return; }
		const FCompactPoseBoneIndex Joint = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
		if (Joint.GetInt() == INDEX_NONE) { return; }
		FTransform Transform = Pose.GetComponentSpaceTransform(Joint);
		const FQuat Offset = FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw * Weight))
			* FQuat(-FVector::ForwardVector, FMath::DegreesToRadians(Forward * Weight))
			* FQuat(FVector::RightVector, FMath::DegreesToRadians(Outward * Weight));
		Transform.SetRotation((Offset * Transform.GetRotation()).GetNormalized());
		TArray<FBoneTransform, TInlineAllocator<1>> Change;
		Change.Emplace(Joint, Transform);
		Pose.SafeSetCSBoneTransforms(Change);
	};
	Rotate(TEXT("spine_01"), ChestYaw * 0.4f, Incline * 0.4f);
	Rotate(TEXT("spine_03"), ChestYaw * 0.6f, Incline * 0.6f);
	const float Look = FMath::Clamp(Gaze - ChestYaw, -50.f, 50.f);
	Rotate(TEXT("neck_01"), Look * 0.55f, Nod * 0.4f);
	Rotate(TEXT("head"), Look * 0.45f, Nod * 0.6f);
	if (Gesture > 0.f)
	{
		Rotate(bLeftHand ? TEXT("upperarm_l") : TEXT("upperarm_r"), 0.f, -15.f * Gesture, (bLeftHand ? -8.f : 8.f) * Gesture);
		Rotate(bLeftHand ? TEXT("lowerarm_l") : TEXT("lowerarm_r"), 0.f, -37.f * Gesture);
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
	return true;
}
