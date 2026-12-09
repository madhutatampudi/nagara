// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "AnimNotifyState_WeaponTrailLite.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "WeaponTrailLitePreset.h"
#include "WeaponTrailLiteSubsystem.h"

namespace
{
    UWeaponTrailLiteSubsystem* SubsystemFor(const USkeletalMeshComponent* MeshComp)
    {
        const UWorld* World = MeshComp ? MeshComp->GetWorld() : nullptr;
        return World ? World->GetSubsystem<UWeaponTrailLiteSubsystem>() : nullptr;
    }

    /** True when the montage that triggered this notify was interrupted, stopped or is blending out. */
    bool IsOwningMontageBlendingOut(USkeletalMeshComponent* MeshComp, const FAnimNotifyEventReference& EventReference)
    {
        const UE::Anim::FAnimNotifyMontageInstanceContext* Context =
            EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
        if (!Context)
        {
            return false; // not played by a montage (sequence in an Anim Blueprint, preview, ...)
        }
        // The montage may play on the main instance, a linked layer or the post-process instance.
        const FAnimMontageInstance* Owner = nullptr;
        MeshComp->ForEachAnimInstance([&Owner, Context](UAnimInstance* AnimInstance) {
            if (!Owner && AnimInstance)
            {
                Owner = AnimInstance->GetMontageInstanceForID(Context->MontageInstanceID);
            }
        });
        if (!Owner || !Owner->IsStopped())
        {
            return false; // unknown instance: never block a trail on missing information
        }
        // Overlapping plays of the same montage share one notify entry, which can keep the context of the older play.
        // If another play of the same montage is still active, the notify belongs to that one.
        bool bOtherPlayActive = false;
        MeshComp->ForEachAnimInstance([&bOtherPlayActive, Owner](UAnimInstance* AnimInstance) {
            for (const FAnimMontageInstance* Instance : AnimInstance ? AnimInstance->MontageInstances : TArray<FAnimMontageInstance*>())
            {
                bOtherPlayActive |= Instance && Instance != Owner && Instance->Montage == Owner->Montage && Instance->IsActive();
            }
        });
        return !bOtherPlayActive;
    }
}

UAnimNotifyState_WeaponTrailLite::UAnimNotifyState_WeaponTrailLite()
{
    // Defaults come from the settings struct, so the notify and Start Weapon Trail always agree.
    const FWeaponTrailLiteSettings Defaults;
    StartSocketName = Defaults.StartSocketName;
    EndSocketName = Defaults.EndSocketName;
    StartLocalOffset = Defaults.StartLocalOffset;
    EndLocalOffset = Defaults.EndLocalOffset;
    bFitBladeAutomatically = Defaults.bFitBladeAutomatically;
    TrailColor = Defaults.Color;
    TrailWidthMultiplier = Defaults.WidthMultiplier;
    TrailOpacity = Defaults.Opacity;
    TrailLifetime = Defaults.Lifetime;
    FadeDuration = Defaults.FadeDuration;
    MaxSamplesPerSecond = Defaults.MaxSamplesPerSecond;
    MaxTrailSegments = Defaults.MaxTrailSegments;
    bSmoothCurves = Defaults.bSmoothCurves;
    bDebugEndpoints = Defaults.bDebugEndpoints;
#if WITH_EDITORONLY_DATA
    NotifyColor = FColor(190, 210, 235);
#endif
}

FWeaponTrailLiteSettings UAnimNotifyState_WeaponTrailLite::MakeSettings() const
{
    FWeaponTrailLiteSettings Settings;
    Settings.StartSocketName = StartSocketName;
    Settings.EndSocketName = EndSocketName;
    Settings.StartLocalOffset = StartLocalOffset;
    Settings.EndLocalOffset = EndLocalOffset;
    // The character's own mesh is never a blade: automatic fitting only applies to attached weapons.
    Settings.bFitBladeAutomatically = bFitBladeAutomatically && WeaponSource == EWeaponTrailLiteSource::AttachedWeapon;
    Settings.Preset = TrailPreset;
    Settings.Color = TrailColor;
    Settings.WidthMultiplier = TrailWidthMultiplier;
    Settings.Opacity = TrailOpacity;
    Settings.MaterialOverride = CustomMaterialOverride;
    Settings.Lifetime = TrailLifetime;
    Settings.FadeDuration = FadeDuration;
    Settings.MaxSamplesPerSecond = MaxSamplesPerSecond;
    Settings.MaxTrailSegments = MaxTrailSegments;
    Settings.bSmoothCurves = bSmoothCurves;
    Settings.bDebugEndpoints = bDebugEndpoints;
    Settings.Sanitize();
    return Settings;
}

FString UAnimNotifyState_WeaponTrailLite::GetNotifyName_Implementation() const
{
    if (CustomMaterialOverride)
    {
        return FString::Printf(TEXT("Weapon Trail (%s)"), *CustomMaterialOverride->GetName());
    }
    if (TrailPreset && !TrailPreset->DisplayName.IsEmpty())
    {
        return FString::Printf(TEXT("Weapon Trail (%s)"), *TrailPreset->DisplayName.ToString());
    }
    return TrailPreset ? FString::Printf(TEXT("Weapon Trail (%s)"), *TrailPreset->GetName()) : FString(TEXT("Weapon Trail"));
}

void UAnimNotifyState_WeaponTrailLite::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
                                                  const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
    if (UWeaponTrailLiteSubsystem* Subsystem = SubsystemFor(MeshComp))
    {
        if (bStopWhenMontageBlendsOut && IsOwningMontageBlendingOut(MeshComp, EventReference))
        {
            return; // the attack was already cancelled when its trail window began
        }
        Subsystem->NotifyBegin(MeshComp, this, WeaponSource, WeaponComponentTag, MakeSettings());
    }
}

void UAnimNotifyState_WeaponTrailLite::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
                                                 const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
    if (UWeaponTrailLiteSubsystem* Subsystem = SubsystemFor(MeshComp))
    {
        const bool bBlendingOut = bStopWhenMontageBlendsOut && IsOwningMontageBlendingOut(MeshComp, EventReference);
        Subsystem->NotifyTick(MeshComp, this, bBlendingOut, WeaponSource, WeaponComponentTag, MakeSettings());
    }
}

void UAnimNotifyState_WeaponTrailLite::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);
    if (UWeaponTrailLiteSubsystem* Subsystem = SubsystemFor(MeshComp))
    {
        Subsystem->NotifyEnd(MeshComp, this);
    }
}
