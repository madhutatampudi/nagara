// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "WeaponTrailLiteLibrary.h"

#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "WeaponTrailLiteLog.h"
#include "WeaponTrailLiteSubsystem.h"

namespace
{
    UWeaponTrailLiteSubsystem* SubsystemFor(const UObject* Context)
    {
        const UWorld* World = Context ? Context->GetWorld() : nullptr;
        return World ? World->GetSubsystem<UWeaponTrailLiteSubsystem>() : nullptr;
    }
}

FWeaponTrailLiteHandle UWeaponTrailLiteLibrary::StartWeaponTrail(UMeshComponent* Weapon, const FWeaponTrailLiteSettings& Settings)
{
    if (!Weapon)
    {
        UE_LOG(LogWeaponTrailLite, Warning, TEXT("Start Weapon Trail: no weapon mesh was given."));
        return FWeaponTrailLiteHandle();
    }
    UWeaponTrailLiteSubsystem* Subsystem = SubsystemFor(Weapon);
    if (!Subsystem)
    {
        // Dedicated servers draw no trails; that is not an error. Other worlds (for example the level editor) are
        // reported once so a missing trail is never silent.
        const UWorld* World = Weapon->GetWorld();
        static bool bReported = false;
        if (!bReported && World && World->GetNetMode() != NM_DedicatedServer && !IsRunningDedicatedServer())
        {
            bReported = true;
            UE_LOG(LogWeaponTrailLite, Warning, TEXT("Start Weapon Trail: trails are not drawn in this world (%s). They draw in Play In Editor, Simulate, packaged games and animation editor previews."),
                   *World->GetName());
        }
        return FWeaponTrailLiteHandle();
    }
    FString Error;
    const FWeaponTrailLiteHandle Handle = Subsystem->StartTrail(Weapon, Settings, &Error);
    if (!Handle.IsSet())
    {
        Subsystem->ReportSetupProblem(Weapon, FString::Printf(TEXT("Start Weapon Trail: %s"), *Error));
    }
    return Handle;
}

void UWeaponTrailLiteLibrary::StopWeaponTrail(const FWeaponTrailLiteHandle& Handle, bool bRemoveImmediately)
{
    // The handle knows its subsystem; a handle from an ended world simply does nothing.
    if (UWeaponTrailLiteSubsystem* Subsystem = Handle.GetSubsystem())
    {
        Subsystem->StopTrail(Handle, bRemoveImmediately);
    }
}

bool UWeaponTrailLiteLibrary::IsWeaponTrailActive(const FWeaponTrailLiteHandle& Handle)
{
    const UWeaponTrailLiteSubsystem* Subsystem = Handle.GetSubsystem();
    return Subsystem && Subsystem->IsTrailActive(Handle);
}

void UWeaponTrailLiteLibrary::SetWeaponTrailSource(AActor* Actor, UMeshComponent* Weapon)
{
    if (UWeaponTrailLiteSubsystem* Subsystem = SubsystemFor(Actor))
    {
        Subsystem->SetExplicitSource(Actor, Weapon);
    }
}

void UWeaponTrailLiteLibrary::ClearWeaponTrailSource(AActor* Actor)
{
    if (UWeaponTrailLiteSubsystem* Subsystem = SubsystemFor(Actor))
    {
        Subsystem->ClearExplicitSource(Actor);
    }
}
