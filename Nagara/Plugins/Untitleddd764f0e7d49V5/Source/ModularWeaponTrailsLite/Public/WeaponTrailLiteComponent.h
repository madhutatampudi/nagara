// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/MeshComponent.h"
#include "WeaponTrailLiteGeometry.h"
#include "WeaponTrailLiteTypes.h"
#include "WeaponTrailLiteComponent.generated.h"

class UMaterialInstanceDynamic;
class UWeaponTrailLiteSubsystem;

/** Why a trail stopped adding new sections. */
enum class EWeaponTrailLiteStopReason : uint8
{
    None,
    Requested,      // notify end or Stop Weapon Trail
    SourceLost,     // the weapon mesh was destroyed or unregistered
    NotifyStalled,  // the notify stopped ticking without ending (paused or reinitialized animation)
    MontageBlendOut // the montage that owns the notify was interrupted or is blending out
};

/**
 * Draws one weapon trail. Created and owned by UWeaponTrailLiteSubsystem (one per trail, destroyed when the trail
 * has faded); not meant to be added to actors by hand. Ticks only while the trail is visible.
 */
UCLASS(ClassGroup = Rendering, NotBlueprintable, NotPlaceable, Transient, HideCategories = (Object, Collision, Physics, Lighting, LOD, Cooking, Activation, Mobile, HLOD, Navigation, VirtualTexture))
class MODULARWEAPONTRAILSLITE_API UWeaponTrailLiteComponent : public UMeshComponent
{
    GENERATED_BODY()

public:
    UWeaponTrailLiteComponent();

    /** Starts sampling the weapon. Called once by the subsystem right after creation. */
    void BeginTrail(int32 InTrailId, UMeshComponent* InSource, const FWeaponTrailLiteSettings& InSettings,
                    UMaterialInterface* InMaterial, bool bInNotifyDriven);

    /** Stops adding sections; existing sections keep fading. */
    void StopEmitting(EWeaponTrailLiteStopReason Reason);

    /** Marks a notify-driven trail as still alive (see NotifyStalled). */
    void KeepAlive();

    bool IsEmitting() const { return bEmitting; }
    bool IsFinished() const { return bFinished; }
    int32 GetTrailId() const { return TrailId; }
    EWeaponTrailLiteStopReason GetStopReason() const { return StopReason; }
    UMeshComponent* GetSource() const { return Source.Get(); }

    /** Cross-sections currently drawn (vertices / 2). For diagnostics and checks. */
    int32 GetNumSections() const { return NumSections; }
    int32 GetNumStoredSamples() const { return Samples.Num(); }
    const TArray<WeaponTrailLite::FVertex>& GetVertices() const { return Vertices; }
    FVector GetTrailOrigin() const { return Origin; }
    int32 GetMaxSections() const { return Settings.MaxTrailSegments + 1; }

    /** A notify-driven trail stops emitting after this long without a NotifyTick (and at least NotifyStallFrames frames,
        so animation update-rate optimization and low frame rates never count as stalled). */
    static constexpr double NotifyStallSeconds = 0.5;
    static constexpr uint64 NotifyStallFrames = 10;

    //~ UActorComponent
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void SendRenderDynamicData_Concurrent() override;
    virtual void CreateRenderState_Concurrent(FRegisterComponentContext* Context) override;
    //~ UPrimitiveComponent
    virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
    virtual int32 GetNumMaterials() const override { return 1; }
    virtual UMaterialInterface* GetMaterial(int32 ElementIndex) const override;
    virtual void GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials, bool bGetDebugMaterials = false) const override;
    //~ USceneComponent
    virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
    virtual void ApplyWorldOffset(const FVector& InOffset, bool bWorldShift) override;

private:
    /** Reads both endpoints of the weapon now. False when the weapon is gone or an endpoint cannot be resolved. */
    bool SampleEndpoints(WeaponTrailLite::FSample& OutSample) const;
    void Rebuild(double Now);
    void DrawDebugEndpoints(const WeaponTrailLite::FSample& Sample) const;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MaterialInstance;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> BaseMaterial;

    TWeakObjectPtr<UMeshComponent> Source;
    FWeaponTrailLiteSettings Settings;

    /** Stored samples, oldest first; never more than Settings.MaxTrailSegments + 1. */
    TArray<WeaponTrailLite::FSample> Samples;
    /** Live position of the weapon this frame (drawn but not stored until the sample interval has passed). */
    WeaponTrailLite::FSample Head;
    bool bHasHead = false;

    /** Samples plus the live head, rebuilt into this buffer each frame (kept to avoid reallocating). */
    TArray<WeaponTrailLite::FSample> BuildInput;
    TArray<WeaponTrailLite::FVertex> Vertices;
    FBox LocalBounds = FBox(ForceInit);
    FVector Origin = FVector::ZeroVector;
    int32 NumSections = 0;

    double SampleInterval = 1.0 / 60.0;
    double LastKeepAlive = 0.0;
    uint64 LastKeepAliveFrame = 0;
    int32 TrailId = 0;
    bool bEmitting = false;
    bool bFinished = false;
    bool bNotifyDriven = false;
    EWeaponTrailLiteStopReason StopReason = EWeaponTrailLiteStopReason::None;
};
