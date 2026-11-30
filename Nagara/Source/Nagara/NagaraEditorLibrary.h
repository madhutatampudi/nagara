// NAGARA - small editor helpers for the editor Python scripts in Tools/Python (2026-11-30).
// The engine rebuilds a blend space's runtime triangulation only from its own editor window, so a script that moves
// samples (hero_gait_fix.py) calls RebuildBlendSpace afterwards. Does nothing in a packaged game.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NagaraEditorLibrary.generated.h"

class UBlendSpace;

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
};
