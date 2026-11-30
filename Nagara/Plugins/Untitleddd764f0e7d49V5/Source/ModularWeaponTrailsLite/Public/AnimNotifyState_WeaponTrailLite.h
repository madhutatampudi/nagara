// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "WeaponTrailLiteTypes.h"
#include "AnimNotifyState_WeaponTrailLite.generated.h"

class UMaterialInterface;
class UWeaponTrailLitePreset;

/**
 * Draws a weapon trail while the notify is active. Add it to an attack montage or sequence over the frames where the
 * blade swings and press Play: the weapon and its blade are found automatically. No code, component or character
 * changes needed. Shown as "Weapon Trail" on the animation timeline.
 *
 * The notify object is shared by every character playing the animation, so it keeps no runtime state; each playing
 * instance gets its own trail session in the world's UWeaponTrailLiteSubsystem.
 */
UCLASS(meta = (DisplayName = "ANS_WeaponTrailLite"))
class MODULARWEAPONTRAILSLITE_API UAnimNotifyState_WeaponTrailLite : public UAnimNotifyState
{
    GENERATED_BODY()

public:
    UAnimNotifyState_WeaponTrailLite();

    // ---- Source ----

    /** Which mesh carries the two trail points. Attached Weapon Component finds a weapon attached to the character;
        Notified Mesh uses the animated character mesh itself. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    EWeaponTrailLiteSource WeaponSource = EWeaponTrailLiteSource::AttachedWeapon;

    /** Component tag that marks the weapon mesh when the character has several attached meshes. Not needed when the
        character carries a single weapon. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source", meta = (EditCondition = "WeaponSource == EWeaponTrailLiteSource::AttachedWeapon", EditConditionHides))
    FName WeaponComponentTag = TEXT("WeaponTrailSource");

    /** No setup needed for most weapons: when the weapon has no TrailStart / TrailEnd sockets and no offsets are typed,
        the trail runs along the mesh's longest side, from a quarter of the way up from the grip (the end nearest to the
        hand) to the tip. Turn off to require sockets or offsets. Attached Weapon Component only. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source", meta = (DisplayName = "Fit Blade Automatically", EditCondition = "WeaponSource == EWeaponTrailLiteSource::AttachedWeapon", EditConditionHides))
    bool bFitBladeAutomatically;

    /** Optional. Socket or bone at the inner edge of the trail (blade base). Leave it as it is if your weapon has no
        such socket: the blade is then fitted automatically, or Start Local Offset is used when you type one. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    FName StartSocketName;

    /** Optional. Socket or bone at the outer edge of the trail (blade tip). Leave it as it is if your weapon has no
        such socket: the blade is then fitted automatically, or End Local Offset is used when you type one. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    FName EndSocketName;

    /** Exact blade base, in cm: from the start socket when it exists, otherwise from the weapon mesh's origin (its own
        space). Typing an offset replaces automatic fitting. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    FVector StartLocalOffset;

    /** Exact blade tip, in cm: from the end socket when it exists, otherwise from the weapon mesh's origin (its own
        space). Typing an offset replaces automatic fitting. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    FVector EndLocalOffset;

    // ---- Appearance ----

    /** Trail look. Empty uses the default preset of Project Settings > Plugins > Weapon Trails Lite (Steel Motion). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
    TObjectPtr<UWeaponTrailLitePreset> TrailPreset = nullptr;

    /** Tint of the trail and of its edge highlight. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (HideAlphaChannel))
    FLinearColor TrailColor;

    /** Width as a fraction of the Start-End distance, measured from the End point (1 = full span, 0.5 = outer half). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (ClampMin = "0.05", ClampMax = "2.0", UIMin = "0.1", UIMax = "1.5"))
    float TrailWidthMultiplier;

    /** Overall opacity. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TrailOpacity;

    /** Uses this material instead of the preset's. Must follow the material contract in Docs/3_Appearance.txt (section 8). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
    TObjectPtr<UMaterialInterface> CustomMaterialOverride = nullptr;

    // ---- Timing ----

    /** Seconds each part of the trail stays visible after the blade passed it, fade included. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.05", ClampMax = "5.0", UIMax = "2.0", Units = "s"))
    float TrailLifetime;

    /** Last part of the lifetime during which each part fades out (at most the lifetime). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.0", ClampMax = "5.0", UIMax = "2.0", Units = "s"))
    float FadeDuration;

    /** Upper limit of stored samples per second. The trail head follows the blade every frame regardless. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "10", ClampMax = "240"))
    int32 MaxSamplesPerSecond;

    // ---- Advanced ----

    /** Hard limit of trail sections drawn at once (two triangles each). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Advanced", meta = (ClampMin = "8", ClampMax = "512"))
    int32 MaxTrailSegments;

    /** Curved in-between sections for fast swings and low frame rates (within Max Trail Segments). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Advanced")
    bool bSmoothCurves;

    /** Stops adding sections as soon as the montage playing this notify is interrupted or starts blending out. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Advanced")
    bool bStopWhenMontageBlendsOut = true;

    /** Draws the two endpoints and the blade line while emitting (editor and development builds only). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Advanced")
    bool bDebugEndpoints;

    /** The settings this notify passes to its trails. */
    FWeaponTrailLiteSettings MakeSettings() const;

    //~ UAnimNotifyState
    virtual FString GetNotifyName_Implementation() const override;
    virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
                             const FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
                            const FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                           const FAnimNotifyEventReference& EventReference) override;
};
