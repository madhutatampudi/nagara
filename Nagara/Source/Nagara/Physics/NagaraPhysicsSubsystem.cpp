// NAGARA - physics budget manager: activation by distance, active-body cap, ragdoll cap, debris lifetime, stats.

#include "NagaraPhysicsSubsystem.h"
#include "NagaraPhysicsBudget.h"
#include "NagaraPhysicsObjectComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "ProfilingDebugging/CsvProfiler.h"

CSV_DEFINE_CATEGORY(NagaraPhysics, true);

// PC defaults. Mobile device profiles will override these at port time.
static TAutoConsoleVariable<int32> CVarMaxActiveBodies(TEXT("nagara.Physics.MaxActiveBodies"), 64,
	TEXT("Maximum managed rigid bodies allowed to simulate at once."));
static TAutoConsoleVariable<float> CVarHardCapMargin(TEXT("nagara.Physics.HardCapMargin"), 0.25f,
	TEXT("Moving bodies may exceed MaxActiveBodies by this fraction before being frozen mid-motion."));
static TAutoConsoleVariable<int32> CVarMaxRagdolls(TEXT("nagara.Physics.MaxRagdolls"), 4,
	TEXT("Maximum simultaneously simulating ragdolls; the oldest is frozen when exceeded."));
static TAutoConsoleVariable<int32> CVarMaxDebris(TEXT("nagara.Physics.MaxDebris"), 60,
	TEXT("Maximum live debris pieces; the oldest are removed when exceeded."));
static TAutoConsoleVariable<float> CVarDebrisLifetime(TEXT("nagara.Physics.DebrisLifetime"), 6.f,
	TEXT("Seconds before a debris piece is removed."));
static TAutoConsoleVariable<float> CVarActivationRadius(TEXT("nagara.Physics.ActivationRadius"), 3000.f,
	TEXT("Bodies within this distance of the player (cm) may simulate. Deactivation uses +20% hysteresis."));
static TAutoConsoleVariable<float> CVarRagdollSettleTime(TEXT("nagara.Physics.RagdollSettleTime"), 4.f,
	TEXT("Seconds after which a ragdoll is put to sleep and stops counting toward the cap."));
static TAutoConsoleVariable<int32> CVarPhysicsDebug(TEXT("nagara.Physics.Debug"), 0,
	TEXT("1 = show physics budget stats on screen."));

namespace
{
	constexpr float ActivationUpdateInterval = 0.2f;
}

TStatId UNagaraPhysicsSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNagaraPhysicsSubsystem, STATGROUP_Tickables);
}

bool UNagaraPhysicsSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UNagaraPhysicsSubsystem::RegisterObject(UNagaraPhysicsObjectComponent* Object)
{
	if (Object)
	{
		Objects.AddUnique(Object);
	}
}

void UNagaraPhysicsSubsystem::UnregisterObject(UNagaraPhysicsObjectComponent* Object)
{
	Objects.Remove(Object);
}

void UNagaraPhysicsSubsystem::RegisterDebris(AActor* DebrisActor)
{
	if (DebrisActor)
	{
		DebrisList.Add({ DebrisActor, GetWorld()->GetTimeSeconds() });
		UpdateDebris(); // enforce the cap immediately
	}
}

void UNagaraPhysicsSubsystem::RegisterRagdoll(USkeletalMeshComponent* RagdollMesh)
{
	if (!RagdollMesh)
	{
		return;
	}

	UpdateRagdolls(); // drop stale entries before counting
	const int32 ToFreeze = NagaraPhysics::NumRagdollsToFreeze(ActiveRagdolls.Num(), CVarMaxRagdolls.GetValueOnGameThread());
	for (int32 i = 0; i < ToFreeze && ActiveRagdolls.Num() > 0; ++i)
	{
		if (USkeletalMeshComponent* Oldest = ActiveRagdolls[0].Mesh.Get())
		{
			Oldest->PutAllRigidBodiesToSleep();
		}
		ActiveRagdolls.RemoveAt(0);
	}

	ActiveRagdolls.Add({ RagdollMesh, GetWorld()->GetTimeSeconds() });
}

void UNagaraPhysicsSubsystem::UnregisterRagdoll(USkeletalMeshComponent* RagdollMesh)
{
	ActiveRagdolls.RemoveAll([RagdollMesh](const FRagdollEntry& E) { return E.Mesh.Get() == RagdollMesh; });
}

void UNagaraPhysicsSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ActivationAccumulator += DeltaTime;
	if (ActivationAccumulator >= ActivationUpdateInterval)
	{
		ActivationAccumulator = 0.f;
		UpdateActivation();
	}

	UpdateDebris();
	UpdateRagdolls();
	UpdateStats();

	if (CVarPhysicsDebug.GetValueOnGameThread() > 0)
	{
		DrawDebug();
	}
}

bool UNagaraPhysicsSubsystem::GetViewerLocation(FVector& OutLocation) const
{
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (const APawn* Pawn = PC->GetPawn())
		{
			OutLocation = Pawn->GetActorLocation();
			return true;
		}
		if (PC->PlayerCameraManager)
		{
			OutLocation = PC->PlayerCameraManager->GetCameraLocation();
			return true;
		}
	}
	return false;
}

void UNagaraPhysicsSubsystem::UpdateActivation()
{
	Objects.RemoveAll([](const TWeakObjectPtr<UNagaraPhysicsObjectComponent>& O) { return !O.IsValid() || !O->GetManagedBody(); });

	FVector Viewer;
	if (!GetViewerLocation(Viewer))
	{
		return;
	}

	TArray<FNagaraBodyCandidate> Candidates;
	Candidates.Reserve(Objects.Num());
	for (const TWeakObjectPtr<UNagaraPhysicsObjectComponent>& O : Objects)
	{
		FNagaraBodyCandidate& C = Candidates.AddDefaulted_GetRef();
		C.DistanceSq = FVector::DistSquared(O->GetBodyLocation(), Viewer);
		C.Priority = O->Priority;
		C.bAlwaysActive = O->bAlwaysActive;
		C.bCurrentlyActive = O->IsBudgetActive();
	}

	const float Radius = CVarActivationRadius.GetValueOnGameThread();
	TArray<bool> ShouldBeActive;
	NagaraPhysics::SelectActiveBodies(Candidates, CVarMaxActiveBodies.GetValueOnGameThread(), Radius, Radius * 1.2f, ShouldBeActive);

	// deactivate first so slots free up before activations
	for (int32 i = 0; i < Objects.Num(); ++i)
	{
		if (!ShouldBeActive[i]) { Objects[i]->ApplyBudgetState(false); }
	}
	for (int32 i = 0; i < Objects.Num(); ++i)
	{
		if (ShouldBeActive[i]) { Objects[i]->ApplyBudgetState(true); }
	}

	// Moving bodies are normally allowed to finish their motion over budget (soft cap).
	// Above the hard cap, freeze the worst-ranked ones even mid-motion.
	TArray<int32> StillSimulating;
	for (int32 i = 0; i < Objects.Num(); ++i)
	{
		if (!ShouldBeActive[i] && Objects[i]->IsBudgetActive()) { StillSimulating.Add(i); }
	}
	const int32 MaxActive = CVarMaxActiveBodies.GetValueOnGameThread();
	const int32 HardCap = NagaraPhysics::GetHardCap(MaxActive, CVarHardCapMargin.GetValueOnGameThread());
	int32 Simulating = StillSimulating.Num();
	for (int32 i = 0; i < Objects.Num(); ++i) { if (ShouldBeActive[i]) { ++Simulating; } }

	if (Simulating > HardCap)
	{
		// lowest priority first, then farthest
		StillSimulating.Sort([&Candidates](int32 A, int32 B)
		{
			if (Candidates[A].Priority != Candidates[B].Priority) { return Candidates[A].Priority < Candidates[B].Priority; }
			return Candidates[A].DistanceSq > Candidates[B].DistanceSq;
		});
		for (int32 Index : StillSimulating)
		{
			if (Simulating <= HardCap) { break; }
			if (Objects[Index]->ApplyBudgetState(false, true)) { --Simulating; }
		}
	}
}

void UNagaraPhysicsSubsystem::UpdateDebris()
{
	DebrisList.RemoveAll([](const FDebrisEntry& E) { return !E.Actor.IsValid(); });
	if (DebrisList.Num() == 0)
	{
		return;
	}

	TArray<double> SpawnTimes;
	SpawnTimes.Reserve(DebrisList.Num());
	for (const FDebrisEntry& E : DebrisList) { SpawnTimes.Add(E.SpawnTime); }

	TArray<int32> ToRemove;
	NagaraPhysics::SelectDebrisToRemove(SpawnTimes, GetWorld()->GetTimeSeconds(), CVarDebrisLifetime.GetValueOnGameThread(),
		CVarMaxDebris.GetValueOnGameThread(), ToRemove);

	for (int32 i = ToRemove.Num() - 1; i >= 0; --i)
	{
		if (AActor* Actor = DebrisList[ToRemove[i]].Actor.Get())
		{
			Actor->Destroy();
		}
		DebrisList.RemoveAt(ToRemove[i]);
	}
}

void UNagaraPhysicsSubsystem::UpdateRagdolls()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const float Settle = CVarRagdollSettleTime.GetValueOnGameThread();

	ActiveRagdolls.RemoveAll([Now, Settle](const FRagdollEntry& E)
	{
		USkeletalMeshComponent* Mesh = E.Mesh.Get();
		if (!Mesh || !Mesh->IsSimulatingPhysics())
		{
			return true;
		}
		if (Now - E.StartTime >= Settle)
		{
			Mesh->PutAllRigidBodiesToSleep();
			return true;
		}
		return false;
	});
}

void UNagaraPhysicsSubsystem::UpdateStats()
{
	Stats = FNagaraPhysicsStats();
	Stats.RegisteredBodies = Objects.Num();
	Stats.MaxActiveBodies = CVarMaxActiveBodies.GetValueOnGameThread();
	for (const TWeakObjectPtr<UNagaraPhysicsObjectComponent>& O : Objects)
	{
		const UPrimitiveComponent* Body = O.IsValid() ? O->GetManagedBody() : nullptr;
		if (Body && Body->IsSimulatingPhysics())
		{
			++Stats.SimulatingBodies;
			if (Body->RigidBodyIsAwake()) { ++Stats.AwakeBodies; }
		}
	}
	Stats.ActiveRagdolls = ActiveRagdolls.Num();
	Stats.Debris = DebrisList.Num();

	CSV_CUSTOM_STAT(NagaraPhysics, RegisteredBodies, Stats.RegisteredBodies, ECsvCustomStatOp::Set);
	CSV_CUSTOM_STAT(NagaraPhysics, SimulatingBodies, Stats.SimulatingBodies, ECsvCustomStatOp::Set);
	CSV_CUSTOM_STAT(NagaraPhysics, AwakeBodies, Stats.AwakeBodies, ECsvCustomStatOp::Set);
	CSV_CUSTOM_STAT(NagaraPhysics, ActiveRagdolls, Stats.ActiveRagdolls, ECsvCustomStatOp::Set);
	CSV_CUSTOM_STAT(NagaraPhysics, Debris, Stats.Debris, ECsvCustomStatOp::Set);
}

void UNagaraPhysicsSubsystem::DrawDebug() const
{
	if (!GEngine)
	{
		return;
	}
	const FString Text = FString::Printf(
		TEXT("NAGARA Physics | bodies %d  simulating %d/%d  awake %d | ragdolls %d/%d | debris %d/%d"),
		Stats.RegisteredBodies, Stats.SimulatingBodies, Stats.MaxActiveBodies, Stats.AwakeBodies,
		Stats.ActiveRagdolls, CVarMaxRagdolls.GetValueOnGameThread(),
		Stats.Debris, CVarMaxDebris.GetValueOnGameThread());
	GEngine->AddOnScreenDebugMessage(0x4E414741, 0.f, FColor::Emerald, Text);
}
