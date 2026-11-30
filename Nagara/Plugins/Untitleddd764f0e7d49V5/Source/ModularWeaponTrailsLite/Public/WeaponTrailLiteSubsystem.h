// Copyright 2026 Xae Game Systems. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "WeaponTrailLiteTypes.h"
#include "WeaponTrailLiteSubsystem.generated.h"

class AActor;
class UAnimNotifyState;
class UMaterialInterface;
class UMeshComponent;
class USkeletalMeshComponent;
class UWeaponTrailLiteComponent;
class UWeaponTrailLitePreset;
enum class EWeaponTrailLiteStopReason : uint8;

/**
 * Owns every weapon trail of one world. Each trail is an independent session with its own component, so two
 * characters playing the same montage, or the same attack repeated quickly, never share or cancel each other's
 * trails. The subsystem has no tick of its own; trail components tick only while they are visible.
 */
UCLASS()
class MODULARWEAPONTRAILSLITE_API UWeaponTrailLiteSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    //~ USubsystem / UWorldSubsystem
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Starts a trail on an explicit weapon mesh. Returns an unset handle (and the reason) when it cannot start. */
    FWeaponTrailLiteHandle StartTrail(UMeshComponent* Weapon, const FWeaponTrailLiteSettings& Settings,
                                      FString* OutError = nullptr, bool bNotifyDriven = false);

    /** Stops emitting. Existing sections fade out unless bRemoveImmediately. Unknown or old handles are ignored. */
    void StopTrail(const FWeaponTrailLiteHandle& Handle, bool bRemoveImmediately = false);

    /** True while the trail is emitting or still fading. */
    bool IsTrailActive(const FWeaponTrailLiteHandle& Handle) const;

    /** True while the trail is still adding new sections. */
    bool IsTrailEmitting(const FWeaponTrailLiteHandle& Handle) const;

    /** Stops every trail of this world (used on teardown; also available to C++ callers). */
    void StopAllTrails(bool bRemoveImmediately);

    /** Explicit weapon for an actor: Attached Weapon Component notifies on that actor use it before searching. */
    void SetExplicitSource(AActor* Actor, UMeshComponent* Weapon);
    void ClearExplicitSource(AActor* Actor);
    UMeshComponent* GetExplicitSource(const AActor* Actor) const;

    /**
     * Finds the weapon mesh for a notify (see EWeaponTrailLiteSource). Deterministic: returns null with a reason
     * when nothing, or more than one candidate, matches.
     */
    UMeshComponent* ResolveWeapon(USkeletalMeshComponent* NotifiedMesh, EWeaponTrailLiteSource Mode, FName ComponentTag,
                                  const FWeaponTrailLiteSettings& Settings, FString& OutError) const;

    /**
     * Blade endpoints found from the mesh alone (Fit Blade Automatically): along the longest side of the mesh bounds,
     * the grip being the end nearest to the attach point. Returns false for meshes without usable bounds.
     */
    static bool FitBlade(const UMeshComponent* Weapon, FVector& OutStartLocal, FVector& OutEndLocal);

    /** Checks that both endpoints can be read from the mesh (sockets or bones exist). */
    static bool ValidateEndpoints(const UMeshComponent* Weapon, const FWeaponTrailLiteSettings& Settings, FString& OutError);

    //~ Notify sessions, called by UAnimNotifyState_WeaponTrailLite. One session per animated mesh and notify object:
    //  the engine itself merges overlapping plays of the same notify on one mesh into a single Begin / End pair.
    void NotifyBegin(USkeletalMeshComponent* Mesh, const UAnimNotifyState* Notify, EWeaponTrailLiteSource Mode,
                     FName ComponentTag, const FWeaponTrailLiteSettings& Settings);
    void NotifyTick(USkeletalMeshComponent* Mesh, const UAnimNotifyState* Notify, bool bOwnerBlendingOut,
                    EWeaponTrailLiteSource Mode, FName ComponentTag, const FWeaponTrailLiteSettings& Settings);
    void NotifyEnd(USkeletalMeshComponent* Mesh, const UAnimNotifyState* Notify);

    /** Called by a trail component when it has fully faded. */
    void OnTrailFinished(UWeaponTrailLiteComponent* Trail);

    /** Writes a setup problem to the log (and screen, see project settings) once per context and message. */
    void ReportSetupProblem(const UObject* Context, const FString& Message);

    //~ Introspection (diagnostics and checks)
    int32 GetNumActiveTrails() const { return Trails.Num(); }
    int32 GetNumNotifySessions() const { return NotifySessions.Num(); }
    UWeaponTrailLiteComponent* FindTrailComponent(const FWeaponTrailLiteHandle& Handle) const;
    void GetActiveTrailComponents(TArray<UWeaponTrailLiteComponent*>& Out) const;
    UWeaponTrailLitePreset* GetDefaultPreset() const { return DefaultPreset; }

    /** Material a trail with these settings is drawn with (override, then preset, then the default preset). */
    UMaterialInterface* ResolveMaterial(const FWeaponTrailLiteSettings& Settings) const;

private:
    struct FNotifyKey
    {
        FObjectKey Mesh;
        FObjectKey Notify;

        bool operator==(const FNotifyKey& Other) const { return Mesh == Other.Mesh && Notify == Other.Notify; }
        friend uint32 GetTypeHash(const FNotifyKey& Key) { return HashCombine(GetTypeHash(Key.Mesh), GetTypeHash(Key.Notify)); }
    };

    struct FNotifySession
    {
        int32 TrailId = 0;
        /** Setup failed or the montage blended out: do not restart until the notify ends. */
        bool bSuppressed = false;
    };

    int32 StartNotifyTrail(USkeletalMeshComponent* Mesh, EWeaponTrailLiteSource Mode, FName ComponentTag,
                           const FWeaponTrailLiteSettings& Settings);
    void EnforceBudget();
    /** Notify sessions whose trail is removed on purpose (budget, immediate stop) must not start it again. */
    void SuppressSessionsUsing(int32 TrailId);
    void RemoveTrail(int32 TrailId);
    AActor* GetOrCreateHost();
    void PruneNotifySessions();

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<UWeaponTrailLiteComponent>> Trails;

    /** Holds the trail components; spawned on first use, never saved, hidden from the outliner. */
    UPROPERTY(Transient)
    TObjectPtr<AActor> Host;

    UPROPERTY(Transient)
    TObjectPtr<UWeaponTrailLitePreset> DefaultPreset;

    TMap<FNotifyKey, FNotifySession> NotifySessions;
    TMap<FObjectKey, TWeakObjectPtr<UMeshComponent>> ExplicitSources;
    TSet<uint32> ReportedProblems;
    int32 NextTrailId = 1;
    int32 MaxActiveTrails = 64;
    bool bShowErrorsOnScreen = true;
};
