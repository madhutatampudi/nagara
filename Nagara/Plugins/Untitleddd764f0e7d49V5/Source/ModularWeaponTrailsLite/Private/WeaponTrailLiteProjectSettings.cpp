// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "WeaponTrailLiteProjectSettings.h"

#include "WeaponTrailLitePreset.h"
#include "WeaponTrailLiteTypes.h"

UWeaponTrailLiteProjectSettings::UWeaponTrailLiteProjectSettings()
{
    DefaultPreset = TSoftObjectPtr<UWeaponTrailLitePreset>(
        FSoftObjectPath(TEXT("/ModularWeaponTrailsLite/Presets/DA_WeaponTrail_SteelMotion.DA_WeaponTrail_SteelMotion")));
}

void FWeaponTrailLiteSettings::Sanitize()
{
    WidthMultiplier = FMath::Clamp(WidthMultiplier, 0.05f, 2.0f);
    Opacity = FMath::Clamp(Opacity, 0.0f, 1.0f);
    Lifetime = FMath::Clamp(Lifetime, 0.05f, 5.0f);
    FadeDuration = FMath::Clamp(FadeDuration, 0.0f, Lifetime);
    MaxSamplesPerSecond = FMath::Clamp(MaxSamplesPerSecond, 10, 240);
    MaxTrailSegments = FMath::Clamp(MaxTrailSegments, 8, 512);
    Color.A = 1.0f;
}

