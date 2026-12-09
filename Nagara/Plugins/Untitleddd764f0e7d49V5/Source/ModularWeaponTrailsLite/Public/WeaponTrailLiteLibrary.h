// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WeaponTrailLiteTypes.h"
#include "WeaponTrailLiteLibrary.generated.h"

class AActor;
class UMeshComponent;

/**
 * Optional Blueprint / C++ control of weapon trails for cases without an animation notify (abilities driven by
 * code, cutscenes, tools). ANS_WeaponTrailLite does not need any of these.
 */
UCLASS()
class MODULARWEAPONTRAILSLITE_API UWeaponTrailLiteLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * Starts drawing a trail between two points of a weapon mesh until Stop Weapon Trail is called.
     * @param Weapon    Static or Skeletal Mesh Component that carries the endpoints.
     * @param Settings  Endpoints, look and timing (defaults: Steel Motion, sockets TrailStart / TrailEnd).
     * @return Handle for Stop Weapon Trail. Unset (Is Weapon Trail Active = false) when the trail could not start;
     *         the reason is written to the Output Log.
     */
    UFUNCTION(BlueprintCallable, Category = "Weapon Trails Lite", meta = (AutoCreateRefTerm = "Settings"))
    static FWeaponTrailLiteHandle StartWeaponTrail(UMeshComponent* Weapon, const FWeaponTrailLiteSettings& Settings);

    /**
     * Stops a trail. Already drawn sections fade out over their lifetime unless Remove Immediately is set.
     * Safe to call with an unset or finished handle.
     */
    UFUNCTION(BlueprintCallable, Category = "Weapon Trails Lite")
    static void StopWeaponTrail(const FWeaponTrailLiteHandle& Handle, bool bRemoveImmediately = false);

    /** True while the trail is still emitting or fading. */
    UFUNCTION(BlueprintPure, Category = "Weapon Trails Lite")
    static bool IsWeaponTrailActive(const FWeaponTrailLiteHandle& Handle);

    /**
     * Tells ANS_WeaponTrailLite notifies (Attached Weapon Component mode) on this actor to use this weapon mesh,
     * skipping the tag and attachment search. Useful when a character carries several weapons. Stays until cleared
     * or until the weapon is destroyed. Applies to trails started after the call.
     */
    UFUNCTION(BlueprintCallable, Category = "Weapon Trails Lite")
    static void SetWeaponTrailSource(AActor* Actor, UMeshComponent* Weapon);

    /** Removes a weapon set with Set Weapon Trail Source; notifies go back to the tag and attachment search. */
    UFUNCTION(BlueprintCallable, Category = "Weapon Trails Lite")
    static void ClearWeaponTrailSource(AActor* Actor);
};
