// NAGARA - spawns boulders at a point (top of a ramp) on an interval or in bursts for stress tests.

#include "NagaraBoulderSpawner.h"
#include "NagaraPhysicsProp.h"
#include "Components/SceneComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

ANagaraBoulderSpawner::ANagaraBoulderSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void ANagaraBoulderSpawner::BeginPlay()
{
	Super::BeginPlay();
	if (SpawnInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(SpawnTimer, this, &ANagaraBoulderSpawner::SpawnOne, SpawnInterval, true, 1.f);
	}
}

void ANagaraBoulderSpawner::SpawnOne()
{
	// periodic spawn: a finished stress burst's raised limit shrinks back as burst boulders expire
	Alive.RemoveAll([](const TWeakObjectPtr<AActor>& A) { return !A.IsValid(); });
	if (PendingBurst == 0)
	{
		CurrentLimit = FMath::Max(MaxAlive, FMath::Min(CurrentLimit, Alive.Num() + 1));
	}
	SpawnOneAtLimit();
}

void ANagaraBoulderSpawner::SpawnOneAtLimit()
{
	UClass* Class = BoulderClass ? BoulderClass.Get() : ANagaraBoulder::StaticClass();
	const FVector2D Scatter = FMath::RandPointInCircle(ScatterRadius);
	const FVector Location = GetActorLocation() + FVector(Scatter.X, Scatter.Y, FMath::FRandRange(0.f, 100.f));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (AActor* Boulder = GetWorld()->SpawnActor<AActor>(Class, Location, FRotator::ZeroRotator, Params))
	{
		Boulder->SetLifeSpan(Lifetime);
		Alive.Add(Boulder);
	}
	Trim(CurrentLimit);
}

void ANagaraBoulderSpawner::SpawnBurst(int32 Count)
{
	// Spawning many overlapping boulders in one frame makes the solver push them apart violently,
	// so bursts are released one at a time on a short interval.
	Alive.RemoveAll([](const TWeakObjectPtr<AActor>& A) { return !A.IsValid(); });
	PendingBurst += FMath::Max(Count, 0);
	CurrentLimit = FMath::Max(MaxAlive, Alive.Num() + PendingBurst);
	if (!GetWorldTimerManager().IsTimerActive(BurstTimer))
	{
		GetWorldTimerManager().SetTimer(BurstTimer, this, &ANagaraBoulderSpawner::SpawnBurstStep, BurstInterval, true, 0.f);
	}
}

void ANagaraBoulderSpawner::SpawnBurstStep()
{
	if (PendingBurst <= 0)
	{
		GetWorldTimerManager().ClearTimer(BurstTimer);
		CurrentLimit = FMath::Max(MaxAlive, Alive.Num());
		return;
	}
	--PendingBurst;
	CurrentLimit = FMath::Max(CurrentLimit, Alive.Num() + 1);
	SpawnOneAtLimit();
}

void ANagaraBoulderSpawner::Trim(int32 Limit)
{
	Alive.RemoveAll([](const TWeakObjectPtr<AActor>& A) { return !A.IsValid(); });
	while (Alive.Num() > Limit)
	{
		if (AActor* Oldest = Alive[0].Get())
		{
			Oldest->Destroy();
		}
		Alive.RemoveAt(0);
	}
}

void ANagaraBoulderSpawner::ClearBoulders()
{
	Trim(0);
}
