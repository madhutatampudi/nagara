// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "WeaponTrailLiteSubsystem.h"

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformAtomics.h"
#include "Materials/MaterialInterface.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "WeaponTrailLiteComponent.h"
#include "WeaponTrailLiteLog.h"
#include "WeaponTrailLitePreset.h"
#include "WeaponTrailLiteProjectSettings.h"

namespace
{
    // Ids are unique for the whole process, so a handle from one world never matches a trail in another.
    int32 NextGlobalTrailId()
    {
        static volatile int32 Counter = 0;
        int32 Id = FPlatformAtomics::InterlockedIncrement(&Counter);
        if (Id <= 0) // wrapped after two billion trails; skip 0 (the unset handle) and negatives
        {
            FPlatformAtomics::InterlockedExchange(&Counter, 1);
            Id = 1;
        }
        return Id;
    }

    bool IsUsableMesh(const UMeshComponent* Mesh)
    {
        return IsValid(Mesh) && Mesh->IsRegistered() && (Mesh->IsA<UStaticMeshComponent>() || Mesh->IsA<USkeletalMeshComponent>());
    }

    bool HasPoint(const UMeshComponent* Mesh, FName Socket)
    {
        return Socket.IsNone() || Mesh->DoesSocketExist(Socket);
    }

    FString DescribeComponent(const UActorComponent* Component)
    {
        if (!Component)
        {
            return TEXT("None");
        }
        const AActor* Owner = Component->GetOwner();
        return Owner ? FString::Printf(TEXT("%s.%s"), *Owner->GetName(), *Component->GetName()) : Component->GetName();
    }
}

bool UWeaponTrailLiteSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    // Trails are visual only: dedicated servers (also the server world of a Play In Editor session) never draw them.
    if (IsRunningDedicatedServer())
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    if (World && World->GetNetMode() == NM_DedicatedServer)
    {
        return false;
    }
    return Super::ShouldCreateSubsystem(Outer);
}

bool UWeaponTrailLiteSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    // Game, Play In Editor and the animation editor preview scenes (so trails show while editing a montage). The level
    // editor world is left out on purpose: no transient actor is ever added to a level the user is editing.
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::EditorPreview ||
           WorldType == EWorldType::GamePreview;
}

void UWeaponTrailLiteSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    const UWeaponTrailLiteProjectSettings* ProjectSettings = GetDefault<UWeaponTrailLiteProjectSettings>();
    MaxActiveTrails = FMath::Clamp(ProjectSettings->MaxActiveTrails, 1, 512);
    bShowErrorsOnScreen = ProjectSettings->bShowSetupErrorsOnScreen;
    // Loaded once here (world start), so starting a trail never waits for a load during an attack.
    DefaultPreset = ProjectSettings->DefaultPreset.LoadSynchronous();
    if (!DefaultPreset)
    {
        UE_LOG(LogWeaponTrailLite, Warning,
               TEXT("Default trail preset '%s' could not be loaded. Trails without a preset or material override will not be drawn."),
               *ProjectSettings->DefaultPreset.ToString());
    }
}

void UWeaponTrailLiteSubsystem::Deinitialize()
{
    StopAllTrails(true);
    NotifySessions.Reset();
    ExplicitSources.Reset();
    ReportedProblems.Reset();
    if (IsValid(Host))
    {
        Host->Destroy();
    }
    Host = nullptr;
    Super::Deinitialize();
}

AActor* UWeaponTrailLiteSubsystem::GetOrCreateHost()
{
    if (IsValid(Host))
    {
        return Host;
    }
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }
    FActorSpawnParameters Params;
    Params.Name = MakeUniqueObjectName(World->PersistentLevel, AActor::StaticClass(), TEXT("WeaponTrailsLite"));
    Params.ObjectFlags = RF_Transient;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
#if WITH_EDITOR
    Params.bHideFromSceneOutliner = true;
#endif
    Host = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
    if (Host)
    {
        Host->SetCanBeDamaged(false);
        Host->SetActorEnableCollision(false);
        Host->SetActorTickEnabled(false);
#if WITH_EDITOR
        Host->SetActorLabel(TEXT("WeaponTrailsLite"));
#endif
    }
    return Host;
}

UMaterialInterface* UWeaponTrailLiteSubsystem::ResolveMaterial(const FWeaponTrailLiteSettings& Settings) const
{
    if (Settings.MaterialOverride)
    {
        return Settings.MaterialOverride;
    }
    if (Settings.Preset && Settings.Preset->Material)
    {
        return Settings.Preset->Material;
    }
    return DefaultPreset ? DefaultPreset->Material.Get() : nullptr;
}

bool UWeaponTrailLiteSubsystem::FitBlade(const UMeshComponent* Weapon, FVector& OutStartLocal, FVector& OutEndLocal)
{
    FBox Box(ForceInit);
    if (const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Weapon))
    {
        Box = Static->GetStaticMesh() ? Static->GetStaticMesh()->GetBoundingBox() : FBox(ForceInit);
    }
    else if (const USkeletalMeshComponent* Skeletal = Cast<USkeletalMeshComponent>(Weapon))
    {
        Box = Skeletal->GetSkeletalMeshAsset() ? Skeletal->GetSkeletalMeshAsset()->GetBounds().GetBox() : FBox(ForceInit);
    }
    // Longest side as seen in the world: a scaled-down primitive used as a stick is long only after its scale.
    const FVector Size = Box.GetSize() * Weapon->GetComponentTransform().GetScale3D().GetAbs();
    if (!Box.IsValid || Size.GetMax() < 1.0)
    {
        return false;
    }
    const int32 Axis = Size.X >= Size.Y && Size.X >= Size.Z ? 0 : (Size.Y >= Size.Z ? 1 : 2);
    FVector Low = Box.GetCenter();
    FVector High = Box.GetCenter();
    Low[Axis] = Box.Min[Axis];
    High[Axis] = Box.Max[Axis];

    // The grip is the end nearest to where the weapon is held: the parent socket, or else the mesh origin.
    FVector Hold = FVector::ZeroVector;
    if (const USceneComponent* Parent = Weapon->GetAttachParent())
    {
        const FVector HoldWorld = Weapon->GetAttachSocketName().IsNone() ? Parent->GetComponentLocation()
                                                                         : Parent->GetSocketLocation(Weapon->GetAttachSocketName());
        Hold = Weapon->GetComponentTransform().InverseTransformPosition(HoldWorld);
    }
    const bool bHighIsTip = FMath::Abs(High[Axis] - Hold[Axis]) >= FMath::Abs(Low[Axis] - Hold[Axis]);
    const FVector Grip = bHighIsTip ? Low : High;
    OutEndLocal = bHighIsTip ? High : Low;
    OutStartLocal = FMath::Lerp(Grip, OutEndLocal, 0.25);
    return true;
}

bool UWeaponTrailLiteSubsystem::ValidateEndpoints(const UMeshComponent* Weapon, const FWeaponTrailLiteSettings& Settings, FString& OutError)
{
    if (!IsUsableMesh(Weapon))
    {
        OutError = TEXT("the weapon must be a registered Static Mesh or Skeletal Mesh Component");
        return false;
    }
    TArray<FString> Missing;
    if (!HasPoint(Weapon, Settings.StartSocketName))
    {
        Missing.Add(FString::Printf(TEXT("Start Socket '%s'"), *Settings.StartSocketName.ToString()));
    }
    if (!HasPoint(Weapon, Settings.EndSocketName))
    {
        Missing.Add(FString::Printf(TEXT("End Socket '%s'"), *Settings.EndSocketName.ToString()));
    }
    if (Missing.Num() > 0)
    {
        OutError = FString::Printf(
            TEXT("%s not found on %s. Add the socket to the mesh, pick an existing socket or bone, or clear the socket name and use a Local Offset from the mesh origin."),
            *FString::Join(Missing, TEXT(" and ")), *DescribeComponent(Weapon));
        return false;
    }
    if (Settings.StartSocketName == Settings.EndSocketName && Settings.StartLocalOffset.Equals(Settings.EndLocalOffset))
    {
        OutError = FString::Printf(TEXT("Start and End resolve to the same point on %s; the trail would have no width."),
                                   *DescribeComponent(Weapon));
        return false;
    }
    return true;
}

FWeaponTrailLiteHandle UWeaponTrailLiteSubsystem::StartTrail(UMeshComponent* Weapon, const FWeaponTrailLiteSettings& InSettings,
                                                            FString* OutError, bool bNotifyDriven)
{
    FWeaponTrailLiteHandle Handle;
    FString Error;
    FWeaponTrailLiteSettings Settings = InSettings;
    Settings.Sanitize();

    // Neither socket exists on this weapon (or the names are empty): typed offsets are used from the mesh origin; with
    // no offsets either, the blade is found from the mesh itself.
    if (IsUsableMesh(Weapon))
    {
        const bool bStartMissing = Settings.StartSocketName.IsNone() || !Weapon->DoesSocketExist(Settings.StartSocketName);
        const bool bEndMissing = Settings.EndSocketName.IsNone() || !Weapon->DoesSocketExist(Settings.EndSocketName);
        if (bStartMissing && bEndMissing)
        {
            if (Settings.HasOffsets())
            {
                Settings.StartSocketName = NAME_None;
                Settings.EndSocketName = NAME_None;
            }
            else if (Settings.bFitBladeAutomatically && FitBlade(Weapon, Settings.StartLocalOffset, Settings.EndLocalOffset))
            {
                Settings.StartSocketName = NAME_None;
                Settings.EndSocketName = NAME_None;
            }
        }
    }

    if (!ValidateEndpoints(Weapon, Settings, Error))
    {
        if (OutError)
        {
            *OutError = Error;
        }
        return Handle;
    }
    UMaterialInterface* Material = ResolveMaterial(Settings);
    if (!Material)
    {
        if (OutError)
        {
            *OutError = TEXT("no material: set a Trail Preset or Custom Material Override, or restore the default preset in Project Settings > Plugins > Weapon Trails Lite");
        }
        return Handle;
    }
    AActor* HostActor = GetOrCreateHost();
    if (!HostActor)
    {
        if (OutError)
        {
            *OutError = TEXT("the world cannot spawn actors right now");
        }
        return Handle;
    }

    // Make room first, so the new trail is never the one removed.
    while (Trails.Num() >= MaxActiveTrails)
    {
        const int32 Before = Trails.Num();
        EnforceBudget();
        if (Trails.Num() >= Before)
        {
            break;
        }
    }

    const int32 Id = NextGlobalTrailId();
    UWeaponTrailLiteComponent* Trail = NewObject<UWeaponTrailLiteComponent>(HostActor, NAME_None, RF_Transient);
    Trail->BeginTrail(Id, Weapon, Settings, Material, bNotifyDriven);
    Trail->RegisterComponent();
    Trails.Add(Id, Trail);

    Handle.Id = Id;
    Handle.Owner = this;
    return Handle;
}

void UWeaponTrailLiteSubsystem::EnforceBudget()
{
    // Overflow policy: remove the oldest fading trail; if all are still emitting, the oldest emitting one.
    // Ids grow with start time, so the smallest id is the oldest.
    int32 OldestFading = 0;
    int32 OldestEmitting = 0;
    for (const TPair<int32, TObjectPtr<UWeaponTrailLiteComponent>>& Pair : Trails)
    {
        const bool bEmitting = Pair.Value && Pair.Value->IsEmitting();
        int32& Slot = bEmitting ? OldestEmitting : OldestFading;
        if (Slot == 0 || Pair.Key < Slot)
        {
            Slot = Pair.Key;
        }
    }
    const int32 Victim = OldestFading != 0 ? OldestFading : OldestEmitting;
    if (Victim != 0)
    {
        SuppressSessionsUsing(Victim);
        RemoveTrail(Victim);
    }
}

void UWeaponTrailLiteSubsystem::SuppressSessionsUsing(int32 TrailId)
{
    for (TPair<FNotifyKey, FNotifySession>& Pair : NotifySessions)
    {
        if (Pair.Value.TrailId == TrailId)
        {
            Pair.Value.bSuppressed = true;
        }
    }
}

void UWeaponTrailLiteSubsystem::RemoveTrail(int32 TrailId)
{
    TObjectPtr<UWeaponTrailLiteComponent> Trail;
    if (Trails.RemoveAndCopyValue(TrailId, Trail) && IsValid(Trail))
    {
        Trail->DestroyComponent();
    }
}

void UWeaponTrailLiteSubsystem::StopTrail(const FWeaponTrailLiteHandle& Handle, bool bRemoveImmediately)
{
    if (Handle.Owner.Get() != this)
    {
        return;
    }
    if (bRemoveImmediately)
    {
        SuppressSessionsUsing(Handle.Id);
        RemoveTrail(Handle.Id);
    }
    else if (UWeaponTrailLiteComponent* Trail = FindTrailComponent(Handle))
    {
        Trail->StopEmitting(EWeaponTrailLiteStopReason::Requested);
    }
}

bool UWeaponTrailLiteSubsystem::IsTrailActive(const FWeaponTrailLiteHandle& Handle) const
{
    const UWeaponTrailLiteComponent* Trail = FindTrailComponent(Handle);
    return Trail && !Trail->IsFinished();
}

bool UWeaponTrailLiteSubsystem::IsTrailEmitting(const FWeaponTrailLiteHandle& Handle) const
{
    const UWeaponTrailLiteComponent* Trail = FindTrailComponent(Handle);
    return Trail && Trail->IsEmitting();
}

UWeaponTrailLiteComponent* UWeaponTrailLiteSubsystem::FindTrailComponent(const FWeaponTrailLiteHandle& Handle) const
{
    if (Handle.Owner.Get() != this)
    {
        return nullptr;
    }
    const TObjectPtr<UWeaponTrailLiteComponent>* Found = Trails.Find(Handle.Id);
    return Found && IsValid(*Found) ? Found->Get() : nullptr;
}

void UWeaponTrailLiteSubsystem::GetActiveTrailComponents(TArray<UWeaponTrailLiteComponent*>& Out) const
{
    Out.Reset();
    for (const TPair<int32, TObjectPtr<UWeaponTrailLiteComponent>>& Pair : Trails)
    {
        if (IsValid(Pair.Value))
        {
            Out.Add(Pair.Value);
        }
    }
}

void UWeaponTrailLiteSubsystem::StopAllTrails(bool bRemoveImmediately)
{
    if (bRemoveImmediately)
    {
        TArray<int32> Ids;
        Trails.GetKeys(Ids);
        for (int32 Id : Ids)
        {
            SuppressSessionsUsing(Id);
            RemoveTrail(Id);
        }
        Trails.Reset();
        return;
    }
    for (const TPair<int32, TObjectPtr<UWeaponTrailLiteComponent>>& Pair : Trails)
    {
        if (IsValid(Pair.Value))
        {
            Pair.Value->StopEmitting(EWeaponTrailLiteStopReason::Requested);
        }
    }
}

void UWeaponTrailLiteSubsystem::OnTrailFinished(UWeaponTrailLiteComponent* Trail)
{
    if (!Trail)
    {
        return;
    }
    const int32 Id = Trail->GetTrailId();
    const TObjectPtr<UWeaponTrailLiteComponent>* Found = Trails.Find(Id);
    if (Found && *Found == Trail)
    {
        RemoveTrail(Id);
    }
    else if (IsValid(Trail))
    {
        Trail->DestroyComponent();
    }
    PruneNotifySessions();
}

// ---- Explicit sources -------------------------------------------------------------------------------------------

void UWeaponTrailLiteSubsystem::SetExplicitSource(AActor* Actor, UMeshComponent* Weapon)
{
    if (!Actor)
    {
        return;
    }
    if (!Weapon)
    {
        ClearExplicitSource(Actor);
        return;
    }
    PruneNotifySessions(); // also drops explicit sources of destroyed actors
    ExplicitSources.Add(Actor, Weapon);
}

void UWeaponTrailLiteSubsystem::ClearExplicitSource(AActor* Actor)
{
    ExplicitSources.Remove(Actor);
}

UMeshComponent* UWeaponTrailLiteSubsystem::GetExplicitSource(const AActor* Actor) const
{
    const TWeakObjectPtr<UMeshComponent>* Found = Actor ? ExplicitSources.Find(Actor) : nullptr;
    UMeshComponent* Mesh = Found ? Found->Get() : nullptr;
    return IsUsableMesh(Mesh) ? Mesh : nullptr;
}

// ---- Weapon resolution ------------------------------------------------------------------------------------------

UMeshComponent* UWeaponTrailLiteSubsystem::ResolveWeapon(USkeletalMeshComponent* NotifiedMesh, EWeaponTrailLiteSource Mode,
                                                        FName ComponentTag, const FWeaponTrailLiteSettings& Settings,
                                                        FString& OutError) const
{
    if (!IsValid(NotifiedMesh))
    {
        OutError = TEXT("the animated mesh is no longer valid");
        return nullptr;
    }
    if (Mode == EWeaponTrailLiteSource::NotifiedMesh)
    {
        return NotifiedMesh;
    }

    // 1. Explicit source set from Blueprint / C++ for this actor.
    if (UMeshComponent* Explicit = GetExplicitSource(NotifiedMesh->GetOwner()))
    {
        return Explicit;
    }

    // Candidates: every Static / Skeletal Mesh Component attached below the animated mesh (including meshes of attached
    // weapon actors), plus tagged meshes elsewhere on the same actor. Sorted by name for a deterministic result.
    TArray<USceneComponent*> Below;
    NotifiedMesh->GetChildrenComponents(true, Below);
    TArray<UMeshComponent*> Attached;
    for (USceneComponent* Child : Below)
    {
        UMeshComponent* Mesh = Cast<UMeshComponent>(Child);
        if (IsUsableMesh(Mesh) && Mesh != NotifiedMesh)
        {
            Attached.Add(Mesh);
        }
    }

    // 2. Component tag.
    if (!ComponentTag.IsNone())
    {
        TArray<UMeshComponent*> Tagged;
        for (UMeshComponent* Mesh : Attached)
        {
            if (Mesh->ComponentHasTag(ComponentTag))
            {
                Tagged.AddUnique(Mesh);
            }
        }
        if (const AActor* Owner = NotifiedMesh->GetOwner())
        {
            TInlineComponentArray<UMeshComponent*> OwnMeshes(Owner);
            for (UMeshComponent* Mesh : OwnMeshes)
            {
                if (IsUsableMesh(Mesh) && Mesh != NotifiedMesh && Mesh->ComponentHasTag(ComponentTag))
                {
                    Tagged.AddUnique(Mesh);
                }
            }
        }
        if (Tagged.Num() == 1)
        {
            return Tagged[0];
        }
        if (Tagged.Num() > 1)
        {
            Tagged.Sort([](const UMeshComponent& A, const UMeshComponent& B) { return A.GetPathName() < B.GetPathName(); });
            TArray<FString> Names;
            for (const UMeshComponent* Mesh : Tagged)
            {
                Names.Add(DescribeComponent(Mesh));
            }
            OutError = FString::Printf(TEXT("%d meshes carry the tag '%s' (%s). Keep the tag on one weapon only, or use Set Weapon Trail Source."),
                                       Tagged.Num(), *ComponentTag.ToString(), *FString::Join(Names, TEXT(", ")));
            return nullptr;
        }
    }

    // 3. A mesh attached to a socket or bone of the character. With endpoint sockets, only meshes that have them count,
    //    which tells a weapon apart from other attachments without any tag.
    const bool bUsesSockets = !Settings.StartSocketName.IsNone() || !Settings.EndSocketName.IsNone();
    TArray<UMeshComponent*> Matches;
    TArray<UMeshComponent*> HeldMeshes; // attached to a socket or bone, with or without the endpoint sockets
    for (UMeshComponent* Mesh : Attached)
    {
        // Held = attached to a socket or bone somewhere between the weapon and the animated mesh (directly, through a
        // weapon actor, or on a follower body part of a modular / MetaHuman character).
        bool bHeld = false;
        for (const USceneComponent* Link = Mesh; Link && Link != NotifiedMesh; Link = Link->GetAttachParent())
        {
            bHeld |= !Link->GetAttachSocketName().IsNone();
        }
        if (!bHeld)
        {
            continue;
        }
        HeldMeshes.Add(Mesh);
        if (bUsesSockets && !(HasPoint(Mesh, Settings.StartSocketName) && HasPoint(Mesh, Settings.EndSocketName)))
        {
            continue;
        }
        Matches.Add(Mesh);
    }
    // No mesh has the sockets: with automatic blade fitting or typed offsets, the one held mesh is the weapon.
    if (Matches.Num() == 0 && bUsesSockets && (Settings.bFitBladeAutomatically || Settings.HasOffsets()))
    {
        Matches = HeldMeshes;
    }
    if (Matches.Num() == 1)
    {
        return Matches[0];
    }

    const FString Who = DescribeComponent(NotifiedMesh);
    if (Matches.Num() > 1)
    {
        Matches.Sort([](const UMeshComponent& A, const UMeshComponent& B) { return A.GetPathName() < B.GetPathName(); });
        TArray<FString> Names;
        for (const UMeshComponent* Mesh : Matches)
        {
            Names.Add(DescribeComponent(Mesh));
        }
        OutError = FString::Printf(TEXT("several weapon meshes are attached to %s (%s). Add the component tag '%s' to the one that should draw the trail, or use Set Weapon Trail Source."),
                                   *Who, *FString::Join(Names, TEXT(", ")), *ComponentTag.ToString());
    }
    else if (bUsesSockets && HeldMeshes.Num() > 0)
    {
        OutError = FString::Printf(TEXT("no mesh attached to %s has the sockets '%s' and '%s'. Add the sockets to the weapon mesh, tag the weapon component with '%s', or clear the socket names and use Local Offsets."),
                                   *Who, *Settings.StartSocketName.ToString(), *Settings.EndSocketName.ToString(), *ComponentTag.ToString());
    }
    else
    {
        OutError = FString::Printf(TEXT("no Static or Skeletal Mesh is attached to a socket or bone of %s. Attach the weapon to a hand socket, tag its component with '%s', or switch Weapon Source to Notified Mesh."),
                                   *Who, *ComponentTag.ToString());
    }
    return nullptr;
}

// ---- Notify sessions --------------------------------------------------------------------------------------------

int32 UWeaponTrailLiteSubsystem::StartNotifyTrail(USkeletalMeshComponent* Mesh, EWeaponTrailLiteSource Mode, FName ComponentTag,
                                                  const FWeaponTrailLiteSettings& Settings)
{
    FString Error;
    UMeshComponent* Weapon = ResolveWeapon(Mesh, Mode, ComponentTag, Settings, Error);
    if (!Weapon)
    {
        ReportSetupProblem(Mesh, FString::Printf(TEXT("ANS_WeaponTrailLite: %s"), *Error));
        return 0;
    }
    const FWeaponTrailLiteHandle Handle = StartTrail(Weapon, Settings, &Error, true);
    if (!Handle.IsSet())
    {
        ReportSetupProblem(Mesh, FString::Printf(TEXT("ANS_WeaponTrailLite: %s"), *Error));
        return 0;
    }
    return Handle.Id;
}

void UWeaponTrailLiteSubsystem::NotifyBegin(USkeletalMeshComponent* Mesh, const UAnimNotifyState* Notify, EWeaponTrailLiteSource Mode,
                                            FName ComponentTag, const FWeaponTrailLiteSettings& Settings)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(WeaponTrailLite_NotifyBegin);
    const FNotifyKey Key{Mesh, Notify};
    // A begin without an end for the same key (for example a section that loops back into the window): let the old
    // trail fade and start a new one.
    if (const FNotifySession* Existing = NotifySessions.Find(Key))
    {
        if (TObjectPtr<UWeaponTrailLiteComponent>* Old = Trails.Find(Existing->TrailId))
        {
            if (IsValid(*Old))
            {
                (*Old)->StopEmitting(EWeaponTrailLiteStopReason::Requested);
            }
        }
    }
    FNotifySession Session;
    Session.TrailId = StartNotifyTrail(Mesh, Mode, ComponentTag, Settings);
    Session.bSuppressed = Session.TrailId == 0;
    NotifySessions.Add(Key, Session);
    PruneNotifySessions();
}

void UWeaponTrailLiteSubsystem::NotifyTick(USkeletalMeshComponent* Mesh, const UAnimNotifyState* Notify, bool bOwnerBlendingOut,
                                           EWeaponTrailLiteSource Mode, FName ComponentTag, const FWeaponTrailLiteSettings& Settings)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(WeaponTrailLite_NotifyTick);
    const FNotifyKey Key{Mesh, Notify};
    FNotifySession* Session = NotifySessions.Find(Key);
    if (!Session)
    {
        // Ticks without a begin happen when the subsystem was created mid-notify (for example after a level change).
        if (bOwnerBlendingOut)
        {
            return;
        }
        FNotifySession NewSession;
        NewSession.TrailId = StartNotifyTrail(Mesh, Mode, ComponentTag, Settings);
        NewSession.bSuppressed = NewSession.TrailId == 0;
        NotifySessions.Add(Key, NewSession);
        return;
    }
    if (Session->bSuppressed)
    {
        return;
    }

    TObjectPtr<UWeaponTrailLiteComponent>* Found = Trails.Find(Session->TrailId);
    UWeaponTrailLiteComponent* Trail = Found && IsValid(*Found) ? Found->Get() : nullptr;
    if (bOwnerBlendingOut)
    {
        if (Trail)
        {
            Trail->StopEmitting(EWeaponTrailLiteStopReason::MontageBlendOut);
        }
        Session->bSuppressed = true;
        return;
    }
    if (Trail && Trail->IsEmitting())
    {
        Trail->KeepAlive();
        return;
    }
    // The trail stopped on its own while the notify is still running: the animation was paused long enough to count as
    // stalled, the weapon was replaced, or the stalled trail has already faded. Resume with a fresh trail, unless the
    // weapon is simply gone and nothing can replace it (then stay quiet until the notify ends). Trails removed on purpose
    // (budget, immediate stop) have suppressed their session and never get here.
    const bool bResumable = !Trail || Trail->GetStopReason() == EWeaponTrailLiteStopReason::NotifyStalled ||
                            Trail->GetStopReason() == EWeaponTrailLiteStopReason::SourceLost;
    if (!bResumable)
    {
        Session->bSuppressed = true;
        return;
    }
    FString Ignored;
    if (!ResolveWeapon(Mesh, Mode, ComponentTag, Settings, Ignored))
    {
        Session->bSuppressed = true; // report nothing new every frame; NotifyBegin reported the setup already
        return;
    }
    Session->TrailId = StartNotifyTrail(Mesh, Mode, ComponentTag, Settings);
    Session->bSuppressed = Session->TrailId == 0;
}

void UWeaponTrailLiteSubsystem::NotifyEnd(USkeletalMeshComponent* Mesh, const UAnimNotifyState* Notify)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(WeaponTrailLite_NotifyEnd);
    const FNotifyKey Key{Mesh, Notify};
    FNotifySession Session;
    if (NotifySessions.RemoveAndCopyValue(Key, Session))
    {
        if (TObjectPtr<UWeaponTrailLiteComponent>* Found = Trails.Find(Session.TrailId))
        {
            if (IsValid(*Found))
            {
                (*Found)->StopEmitting(EWeaponTrailLiteStopReason::Requested);
            }
        }
    }
}

void UWeaponTrailLiteSubsystem::PruneNotifySessions()
{
    // Sessions whose mesh is gone and whose trail has finished are dead (their NotifyEnd never came).
    for (auto It = NotifySessions.CreateIterator(); It; ++It)
    {
        const bool bMeshGone = It.Key().Mesh.ResolveObjectPtr() == nullptr;
        const bool bTrailGone = !Trails.Contains(It.Value().TrailId);
        if (bMeshGone && bTrailGone)
        {
            It.RemoveCurrent();
        }
    }
    for (auto It = ExplicitSources.CreateIterator(); It; ++It)
    {
        if (It.Key().ResolveObjectPtr() == nullptr || !It.Value().IsValid())
        {
            It.RemoveCurrent();
        }
    }
}

// ---- Diagnostics ------------------------------------------------------------------------------------------------

void UWeaponTrailLiteSubsystem::ReportSetupProblem(const UObject* Context, const FString& Message)
{
    const UActorComponent* Component = Cast<UActorComponent>(Context);
    const AActor* Owner = Component ? Component->GetOwner() : Cast<AActor>(Context);
#if ENABLE_DRAW_DEBUG
    // The animation editor preview has no on-screen messages: write the problem above the previewed character.
    const USceneComponent* SceneContext = Cast<USceneComponent>(Context);
    if (SceneContext && GetWorld() && GetWorld()->WorldType == EWorldType::EditorPreview)
    {
        const bool bNoWeapon = Message.Contains(TEXT("no Static or Skeletal Mesh is attached")) || Message.Contains(TEXT("no mesh attached"));
        DrawDebugString(GetWorld(), SceneContext->Bounds.Origin + FVector(0, 0, SceneContext->Bounds.BoxExtent.Z + 25.0),
                        Message + (bNoWeapon ? TEXT(" The animation editor shows no weapon unless you add one: Skeleton tree > right-click the hand socket > Add Preview Asset. In Play the character's own weapon is used.") : TEXT("")),
                        nullptr, FColor(255, 170, 60), 3.f, false, 1.1f);
    }
#endif
    const FString Where = Owner ? Owner->GetName() : (Context ? Context->GetName() : FString(TEXT("?")));
    const uint32 Key = HashCombine(GetTypeHash(Where), GetTypeHash(Message));
    if (ReportedProblems.Contains(Key))
    {
        return;
    }
    if (ReportedProblems.Num() > 256)
    {
        ReportedProblems.Reset(); // bounded memory; a problem may then be reported once more
    }
    ReportedProblems.Add(Key);

    UE_LOG(LogWeaponTrailLite, Warning, TEXT("[%s] %s"), *Where, *Message);
#if !UE_BUILD_SHIPPING
    const UWorld* World = GetWorld();
    if (bShowErrorsOnScreen && GEngine && World && World->IsGameWorld())
    {
        GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.f, FColor(255, 170, 60),
                                         FString::Printf(TEXT("Weapon Trails Lite [%s]: %s"), *Where, *Message));
    }
#endif
}
