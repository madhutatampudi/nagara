// NAGARA - small editor helpers for the editor Python scripts in Tools/Python (2026-11-30).
// The engine rebuilds a blend space's runtime triangulation only from its own editor window, so a script that moves
// samples (hero_gait_fix.py) calls RebuildBlendSpace afterwards. Does nothing in a packaged game.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NagaraEditorLibrary.generated.h"

class UBlendSpace;
class USkeleton;
class USkeletalMesh;
class UNiagaraSystem;

UCLASS()
class UNagaraEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/** Re-validates a blend space's samples and rebuilds the data the game blends with (as the blend space editor does
	 *  after a sample is moved), then marks the asset dirty. Returns how many samples are valid after the rebuild
	 *  (a sample outside the axes or doubled up is dropped by the engine), or -1 (no blend space, or a packaged game). */
	UFUNCTION(BlueprintCallable, Category="Nagara|Editor")
	static int32 RebuildBlendSpace(UBlendSpace* BlendSpace);

	/** Per-bone translation retargeting of a skeleton shared by meshes of different proportions (2026-11-30, the second
	 *  hero on the Eternal Warrior's skeleton). Returns each bone's mode ("name=mode;", 0 Animation, 1 Skeleton,
	 *  2 AnimationScaled, 3 AnimationRelative, 4 OrientAndScale). With bApply: the top bone and root Animation, pelvis AnimationScaled, every
	 *  other bone Skeleton, so each mesh keeps its own bone lengths; the skeleton is marked dirty (the caller saves it). */
	UFUNCTION(BlueprintCallable, Category="Nagara|Editor")
	static FString SharedSkeletonRetargeting(USkeleton* Skeleton, bool bApply);

	/** A skeletal mesh's reference pose, bone by bone ("name t=(x,y,z) s=(x,y,z);"), first MaxBones bones (read only) */
	UFUNCTION(BlueprintCallable, Category="Nagara|Editor")
	static FString DumpRefPose(USkeletalMesh* Mesh, int32 MaxBones);

	/** A Niagara system's user parameters ("type name;"), so a script can see what an effect lets us tint or size */
	UFUNCTION(BlueprintCallable, Category="Nagara|Editor")
	static FString DumpNiagaraUserParams(UNiagaraSystem* System);
};
