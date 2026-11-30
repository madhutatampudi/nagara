// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponTrailLitePreset.generated.h"

class UMaterialInterface;

/**
 * A trail look: the material the trail is drawn with. Weapon Trails Lite ships one preset, Steel Motion
 * (Content/Presets/DA_WeaponTrail_SteelMotion). Duplicate it and assign your own material to make another look.
 * Color, width, opacity and timing are set per notify (or per Start Weapon Trail call), not here.
 */
UCLASS(BlueprintType)
class MODULARWEAPONTRAILSLITE_API UWeaponTrailLitePreset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    /** Material the trail is drawn with. Must follow the material contract in Docs/3_Appearance.txt (section 8). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    TObjectPtr<UMaterialInterface> Material = nullptr;

    /** Shown in the notify name on the animation timeline. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    FText DisplayName;
};
