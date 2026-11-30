// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"

/**
 * Pure geometry of a two-edge weapon trail. No UObjects, no rendering: the component feeds it samples and uploads
 * the result. Kept public so it can be reasoned about (and checked) on its own.
 */
namespace WeaponTrailLite
{
    /** Both endpoints of the weapon at one moment, in world space. */
    struct FSample
    {
        FVector Start = FVector::ZeroVector;
        FVector End = FVector::ZeroVector;
        double Time = 0.0;
    };

    /** One drawn vertex. Positions are relative to the trail origin (keeps float precision in large worlds). */
    struct FVertex
    {
        FVector3f Position = FVector3f::ZeroVector;
        FVector3f TangentX = FVector3f(1.f, 0.f, 0.f);
        FVector3f TangentZ = FVector3f(0.f, 0.f, 1.f);
        FVector2f UV0 = FVector2f::ZeroVector; // X: age / lifetime (0 newest, 1 expiring), Y: 0 Start edge, 1 End edge
        FVector2f UV1 = FVector2f::ZeroVector; // X: age in seconds, Y: 0 Start edge, 1 End edge
        uint8 Alpha = 255;                     // Temporal fade, written to vertex color alpha (RGB stay white)
    };

    struct FBuildParams
    {
        double Now = 0.0;
        float Lifetime = 0.3f;
        float FadeDuration = 0.2f;
        int32 MaxSegments = 128;
        bool bSmooth = true;
        FVector Origin = FVector::ZeroVector;
    };

    /** Upper bound of in-between sections inserted into one sampled segment. */
    constexpr int32 MaxSubdivisionsPerSegment = 16;

    /** Fade alpha (0..1) of a trail section of the given age. */
    MODULARWEAPONTRAILSLITE_API float FadeAlpha(float Age, float Lifetime, float FadeDuration);

    /**
     * Builds the cross-sections of the trail, newest first, from samples ordered oldest to newest.
     * Sections older than the lifetime are cut off exactly at the lifetime, so the tail never pops.
     * Returns the number of cross-sections written (vertices = 2 x sections); 0 or 1 means nothing to draw.
     * The result never exceeds MaxSegments + 1 cross-sections.
     */
    MODULARWEAPONTRAILSLITE_API int32 BuildStrip(TConstArrayView<FSample> OldestToNewest, const FBuildParams& Params,
                                                 TArray<FVertex>& OutVertices, FBox& OutLocalBounds);

    /** Number of extra in-between sections the smoothing would use between two samples (1 = no extra). */
    MODULARWEAPONTRAILSLITE_API int32 SubdivisionsBetween(const FSample& A, const FSample& B);
}
