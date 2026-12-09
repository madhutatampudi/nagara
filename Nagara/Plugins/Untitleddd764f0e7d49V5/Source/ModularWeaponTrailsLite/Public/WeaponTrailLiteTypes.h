// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "WeaponTrailLiteTypes.generated.h"

class UMaterialInterface;
class UWeaponTrailLitePreset;
class UWeaponTrailLiteSubsystem;

/** Where ANS_WeaponTrailLite looks for the weapon mesh whose two points draw the trail. */
UENUM(BlueprintType)
enum class EWeaponTrailLiteSource : uint8
{
    /**
     * A Static or Skeletal Mesh Component attached to the animated character (directly or through a weapon actor).
     * Order: a source set with Set Weapon Trail Source, then the one component carrying the Weapon Component Tag,
     * then the one mesh attached to a socket or bone that has both endpoint sockets (or, with local offsets, the one
     * mesh attached to a socket or bone). More than one match is reported as an error; nothing is guessed.
     */
    AttachedWeapon UMETA(DisplayName = "Attached Weapon Component"),

    /** The Skeletal Mesh Component that plays the animation. Use when the endpoints are sockets or bones on the
        character's own skeleton (for example a weapon bone, or hand_r with offsets). */
    NotifiedMesh UMETA(DisplayName = "Notified Mesh"),
};

/**
 * Opaque reference to one trail started with Start Weapon Trail (or by the notify).
 * Safe to copy and keep: it never keeps the trail or its world alive, and a stale handle is simply inactive.
 */
USTRUCT(BlueprintType)
struct MODULARWEAPONTRAILSLITE_API FWeaponTrailLiteHandle
{
    GENERATED_BODY()

    /** True when this handle was returned by a successful start (the trail may have finished since). */
    bool IsSet() const { return Id != 0; }

    int32 GetId() const { return Id; }

    /** World subsystem that owns the trail; null once that world has ended. */
    UWeaponTrailLiteSubsystem* GetSubsystem() const { return Owner.Get(); }

    bool operator==(const FWeaponTrailLiteHandle& Other) const { return Id == Other.Id; }

private:
    friend class UWeaponTrailLiteSubsystem;

    UPROPERTY()
    int32 Id = 0;

    UPROPERTY()
    TWeakObjectPtr<UWeaponTrailLiteSubsystem> Owner;
};

/**
 * Everything one trail needs once the weapon mesh is known. ANS_WeaponTrailLite fills this from its Details panel;
 * Start Weapon Trail takes it directly. Default values are the Steel Motion look.
 */
USTRUCT(BlueprintType)
struct MODULARWEAPONTRAILSLITE_API FWeaponTrailLiteSettings
{
    GENERATED_BODY()

    /** Optional socket or bone at the inner edge of the trail (blade base). When the weapon has neither socket, typed
        offsets are measured from the mesh origin, and with no offsets the blade is fitted automatically. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endpoints")
    FName StartSocketName = TEXT("TrailStart");

    /** Optional socket or bone at the outer edge of the trail (blade tip). See Start Socket Name. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endpoints")
    FName EndSocketName = TEXT("TrailEnd");

    /** Offset in the start socket's space, or in the mesh's local space when Start Socket Name is empty (cm,
        scaled with the mesh). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endpoints")
    FVector StartLocalOffset = FVector::ZeroVector;

    /** Offset in the end socket's space, or in the mesh's local space when End Socket Name is empty (cm, scaled
        with the mesh). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endpoints")
    FVector EndLocalOffset = FVector::ZeroVector;

    /** When the weapon has neither socket and no offsets are typed, find the blade by itself: the trail runs along the
        mesh's longest side, from a quarter of the way up from the grip (the end nearest to where the weapon is
        attached) to the tip. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Endpoints")
    bool bFitBladeAutomatically = true;

    /** Look of the trail: material and its tuned parameters. Empty uses Steel Motion. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    TObjectPtr<UWeaponTrailLitePreset> Preset = nullptr;

    /** Tint of the trail. The preset's own edge highlight is tinted by this color too. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (HideAlphaChannel))
    FLinearColor Color = FLinearColor(0.80f, 0.86f, 1.0f, 1.0f);

    /** Width of the trail as a fraction of the Start-End distance, measured from the End point. 1 covers the whole
        span, 0.5 only its outer half. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (ClampMin = "0.05", ClampMax = "2.0", UIMin = "0.1", UIMax = "1.5"))
    float WidthMultiplier = 1.0f;

    /** Overall opacity of the trail. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Opacity = 0.8f;

    /** Replaces the preset's material. Must follow the material contract in Docs/3_Appearance.txt (section 8). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    TObjectPtr<UMaterialInterface> MaterialOverride = nullptr;

    /** How long each part of the trail stays visible after the blade passed it (seconds, including the fade). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.05", ClampMax = "5.0", UIMax = "2.0", Units = "s"))
    float Lifetime = 0.3f;

    /** Last part of the lifetime during which a section fades out (seconds, at most the lifetime). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0", ClampMax = "5.0", UIMax = "2.0", Units = "s"))
    float FadeDuration = 0.2f;

    /** Upper limit of stored samples per second. Between samples the trail head still follows the blade every
        frame, and curves are smoothed, so 60 looks continuous at any frame rate. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "10", ClampMax = "240"))
    int32 MaxSamplesPerSecond = 60;

    /** Hard limit of trail sections drawn at once (each section is two triangles). The oldest sections are dropped
        first when a long lifetime would exceed it. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Advanced", meta = (ClampMin = "8", ClampMax = "512"))
    int32 MaxTrailSegments = 128;

    /** Adds curved in-between sections where the blade moved far between two frames (fast swings, low frame
        rates). Stays within Max Trail Segments. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Advanced")
    bool bSmoothCurves = true;

    /** Draws the two endpoints and the blade line while emitting (development builds only). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Advanced")
    bool bDebugEndpoints = false;

    /** True when a start or end offset was typed (offsets always win over automatic fitting). */
    bool HasOffsets() const { return !StartLocalOffset.IsNearlyZero() || !EndLocalOffset.IsNearlyZero(); }

    /** Clamps every value into its documented range. */
    void Sanitize();
};
