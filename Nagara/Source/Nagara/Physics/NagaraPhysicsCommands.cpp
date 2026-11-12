// NAGARA - console commands for the physics test arena (type them in the ~ console during play).
//   nagara.Physics.Stress [N]   spawn N boulders from every spawner (default 30)
//   nagara.Physics.BreakAll     break every breakable
//   nagara.Physics.RagdollAll   knock down every ragdoll dummy
//   nagara.Physics.ResetArena   restore breakables, stand dummies up, clear boulders

#include "NagaraPhysicsCommands.h"
#include "NagaraBoulderSpawner.h"
#include "NagaraBreakableActor.h"
#include "NagaraRagdollDummy.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

namespace NagaraPhysicsCommands
{
	void Stress(UWorld* World, int32 Count)
	{
		for (TActorIterator<ANagaraBoulderSpawner> It(World); It; ++It) { It->SpawnBurst(Count); }
	}

	void BreakAll(UWorld* World)
	{
		for (TActorIterator<ANagaraBreakableActor> It(World); It; ++It)
		{
			It->Break(It->GetActorLocation() - It->GetActorForwardVector() * 100.f, It->GetActorForwardVector() * 80000.f);
		}
	}

	void RagdollAll(UWorld* World)
	{
		for (TActorIterator<ANagaraRagdollDummy> It(World); It; ++It)
		{
			It->StartRagdoll(-It->GetActorForwardVector() * 40000.f, It->GetActorLocation());
		}
	}

	void ResetArena(UWorld* World)
	{
		for (TActorIterator<ANagaraBreakableActor> It(World); It; ++It) { It->Restore(); }
		for (TActorIterator<ANagaraRagdollDummy> It(World); It; ++It) { It->ResetFromRagdoll(); }
		for (TActorIterator<ANagaraBoulderSpawner> It(World); It; ++It) { It->ClearBoulders(); }
	}
}

static FAutoConsoleCommandWithWorldAndArgs GNagaraStressCmd(
	TEXT("nagara.Physics.Stress"), TEXT("Spawn N boulders from every spawner (default 30)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		NagaraPhysicsCommands::Stress(World, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 30);
	}));

static FAutoConsoleCommandWithWorldAndArgs GNagaraBreakAllCmd(
	TEXT("nagara.Physics.BreakAll"), TEXT("Break every breakable actor."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World) { NagaraPhysicsCommands::BreakAll(World); }));

static FAutoConsoleCommandWithWorldAndArgs GNagaraRagdollAllCmd(
	TEXT("nagara.Physics.RagdollAll"), TEXT("Knock down every ragdoll dummy."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World) { NagaraPhysicsCommands::RagdollAll(World); }));

static FAutoConsoleCommandWithWorldAndArgs GNagaraResetArenaCmd(
	TEXT("nagara.Physics.ResetArena"), TEXT("Restore breakables, stand dummies up and clear boulders."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World) { NagaraPhysicsCommands::ResetArena(World); }));
