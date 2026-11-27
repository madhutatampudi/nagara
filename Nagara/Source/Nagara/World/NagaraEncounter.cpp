// NAGARA - combat encounter.

#include "NagaraEncounter.h"
#include "NagaraEnemy.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraRouteSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraEncounter, Log, All);

ANagaraEncounter::ANagaraEncounter()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(500.f, 800.f, 300.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);
	Trigger->ShapeColor = FColor(220, 60, 40);
	RootComponent = Trigger;

	StartTitle = NSLOCTEXT("Nagara", "Ambush", "AMBUSH");
	StartObjective = NSLOCTEXT("Nagara", "DefeatAll", "Defeat the raiders");
	ClearedObjective = NSLOCTEXT("Nagara", "PathOpen", "The way forward is open");
}

void ANagaraEncounter::BeginPlay()
{
	Super::BeginPlay();
	InitialEnemyTransforms.Reserve(Enemies.Num());
	for (const ANagaraEnemy* Enemy : Enemies)
	{
		InitialEnemyTransforms.Add(Enemy ? Enemy->GetActorTransform() : FTransform::Identity);
	}
	// wait one tick so the enemies and gates have run their own BeginPlay (walk speed, closed position)
	GetWorldTimerManager().SetTimerForNextTick([this]()
	{
		for (ANagaraEnemy* Enemy : Enemies)
		{
			if (Enemy && State == ENagaraEncounterState::Dormant)
			{
				Enemy->SetPassive(true);
			}
		}
		if (State == ENagaraEncounterState::Dormant)
		{
			SetGates(LockGates, true);
			SetGates(RewardGates, false);
		}
		Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraEncounter::OnTriggerOverlap);
	});
}

void ANagaraEncounter::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (State == ENagaraEncounterState::Dormant && OtherActor && OtherActor->ActorHasTag(TEXT("Player")))
	{
		StartEncounter();
	}
}

void ANagaraEncounter::StartEncounter()
{
	if (State != ENagaraEncounterState::Dormant)
	{
		return;
	}
	SetState(ENagaraEncounterState::Active);
	SetGates(LockGates, false);
	for (ANagaraEnemy* Enemy : Enemies)
	{
		if (Enemy && Enemy->IsCombatAlive())
		{
			Enemy->SetPassive(false);
		}
	}
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(StartTitle, StartObjective, 2.5f);
		Route->SetObjective(StartObjective);
	}
	GetWorldTimerManager().SetTimer(PollTimer, this, &ANagaraEncounter::Poll, 0.25f, true);
	Poll();
}

void ANagaraEncounter::ResetForCheckpoint()
{
	if (State != ENagaraEncounterState::Active)
	{
		return; // Cleared fights stay cleared; Dormant fights haven't woken yet
	}
	GetWorldTimerManager().ClearTimer(PollTimer);
	SetState(ENagaraEncounterState::Dormant);
	SetGates(LockGates, true);
	SetGates(RewardGates, false);
	for (int32 i = 0; i < Enemies.Num(); ++i)
	{
		if (ANagaraEnemy* Enemy = Enemies[i]; IsValid(Enemy) && Enemy->IsCombatAlive())
		{
			const FTransform Home = InitialEnemyTransforms.IsValidIndex(i) ? InitialEnemyTransforms[i] : Enemy->GetActorTransform();
			Enemy->ResetEncounterEnemy(Home, true);
		}
	}
}

int32 ANagaraEncounter::CountAlive() const
{
	int32 Alive = 0;
	for (const ANagaraEnemy* Enemy : Enemies)
	{
		// destroyed enemies (removed after death) are null or pending kill
		if (IsValid(Enemy) && Enemy->IsCombatAlive())
		{
			++Alive;
		}
	}
	return Alive;
}

void ANagaraEncounter::Poll()
{
	if (State != ENagaraEncounterState::Active || CountAlive() > 0)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(PollTimer);
	SetState(ENagaraEncounterState::Cleared);
	SetGates(LockGates, true);
	SetGates(RewardGates, true);
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(NSLOCTEXT("Nagara", "Cleared", "VICTORY"), ClearedObjective, 2.5f);
		Route->SetObjective(ClearedObjective);
	}
}

void ANagaraEncounter::SetGates(const TArray<TObjectPtr<AActor>>& Gates, bool bOpen)
{
	for (AActor* Gate : Gates)
	{
		if (Gate && Gate->Implements<UNagaraActivatable>())
		{
			INagaraActivatable::Execute_SetActivated(Gate, bOpen, this);
		}
	}
}

void ANagaraEncounter::SetState(ENagaraEncounterState NewState)
{
	State = NewState;
	UE_LOG(LogNagaraEncounter, Display, TEXT("NAGARA_ROUTE encounter %s -> %s (%d alive)"), *GetName(),
		*UEnum::GetValueAsString(NewState), CountAlive());
	OnStateChanged.Broadcast(NewState);
}
