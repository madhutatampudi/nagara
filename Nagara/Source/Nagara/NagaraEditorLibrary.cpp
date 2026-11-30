// NAGARA - small editor helpers for the editor Python scripts (see NagaraEditorLibrary.h).

#include "NagaraEditorLibrary.h"
#include "Animation/BlendSpace.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "NiagaraSystem.h"

int32 UNagaraEditorLibrary::RebuildBlendSpace(UBlendSpace* BlendSpace)
{
#if WITH_EDITOR
	if (!BlendSpace)
	{
		return -1;
	}
	BlendSpace->ValidateSampleData();
	BlendSpace->ResampleData();
	BlendSpace->MarkPackageDirty();
	int32 Valid = 0;
	BlendSpace->ForEachImmutableSample([&Valid](const FBlendSample& Sample) { Valid += Sample.bIsValid ? 1 : 0; });
	return Valid;
#else
	return -1;
#endif
}

FString UNagaraEditorLibrary::SharedSkeletonRetargeting(USkeleton* Skeleton, bool bApply)
{
#if WITH_EDITOR
	if (!Skeleton)
	{
		return TEXT("no skeleton");
	}
	const FReferenceSkeleton& Ref = Skeleton->GetReferenceSkeleton();
	if (bApply)
	{
		for (int32 i = 0; i < Ref.GetRawBoneNum(); ++i)
		{
			const FName Name = Ref.GetBoneName(i);
			const EBoneTranslationRetargetingMode::Type Mode = (i == 0 || Name == FName(TEXT("root"))) ? EBoneTranslationRetargetingMode::Animation
				: Name == FName(TEXT("pelvis")) ? EBoneTranslationRetargetingMode::AnimationScaled : EBoneTranslationRetargetingMode::Skeleton;
			Skeleton->SetBoneTranslationRetargetingMode(i, Mode, false);
		}
		Skeleton->MarkPackageDirty();
	}
	FString Out;
	for (int32 i = 0; i < Ref.GetRawBoneNum(); ++i)
	{
		Out += FString::Printf(TEXT("%s=%d;"), *Ref.GetBoneName(i).ToString(), int32(Skeleton->GetBoneTranslationRetargetingMode(i)));
	}
	return Out;
#else
	return FString();
#endif
}

FString UNagaraEditorLibrary::DumpRefPose(USkeletalMesh* Mesh, int32 MaxBones)
{
	if (!Mesh) { return TEXT("no mesh"); }
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	FString Out;
	for (int32 i = 0; i < FMath::Min(Ref.GetRawBoneNum(), MaxBones); ++i)
	{
		const FTransform& T = Ref.GetRefBonePose()[i];
		Out += FString::Printf(TEXT("%s t=(%.2f,%.2f,%.2f) s=(%.3f,%.3f,%.3f); "), *Ref.GetBoneName(i).ToString(),
			T.GetTranslation().X, T.GetTranslation().Y, T.GetTranslation().Z, T.GetScale3D().X, T.GetScale3D().Y, T.GetScale3D().Z);
	}
	return Out;
}

FString UNagaraEditorLibrary::DumpNiagaraUserParams(UNiagaraSystem* System)
{
	if (!System) { return TEXT("no system"); }
	TArray<FNiagaraVariable> Vars;
	System->GetExposedParameters().GetUserParameters(Vars);
	FString Out;
	for (const FNiagaraVariable& V : Vars) { Out += FString::Printf(TEXT("%s %s; "), *V.GetType().GetName(), *V.GetName().ToString()); }
	return Out.IsEmpty() ? TEXT("(no user parameters)") : Out;
}
