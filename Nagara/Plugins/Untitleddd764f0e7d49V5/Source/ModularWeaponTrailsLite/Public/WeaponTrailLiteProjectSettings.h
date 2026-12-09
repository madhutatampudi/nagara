// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "WeaponTrailLiteProjectSettings.generated.h"

class UWeaponTrailLitePreset;

/** Project Settings > Plugins > Weapon Trails Lite. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Weapon Trails Lite"))
class MODULARWEAPONTRAILSLITE_API UWeaponTrailLiteProjectSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    UWeaponTrailLiteProjectSettings();

    virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

    /** Look used when a notify or Start Weapon Trail call has no preset and no material override. Loaded once when
        a world starts, never during an attack. */
    UPROPERTY(Config, EditAnywhere, Category = "Trails", meta = (AllowedClasses = "/Script/ModularWeaponTrailsLite.WeaponTrailLitePreset"))
    TSoftObjectPtr<UWeaponTrailLitePreset> DefaultPreset;

    /**
     * Most trails (emitting or fading) alive at once in one world. When a new trail would exceed it, the oldest
     * fading trail is removed first; if every trail is still emitting, the oldest of those is removed.
     */
    UPROPERTY(Config, EditAnywhere, Category = "Trails", meta = (ClampMin = "1", ClampMax = "512"))
    int32 MaxActiveTrails = 64;

    /** Writes setup problems (missing sockets, no or several weapon meshes) to the screen in development builds,
        in addition to the Output Log. */
    UPROPERTY(Config, EditAnywhere, Category = "Trails")
    bool bShowSetupErrorsOnScreen = true;
};
