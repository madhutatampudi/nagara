// NAGARA - pressure plate that activates linked actors when enough weight rests on it.

#include "NagaraPressurePlate.h"
#include "NagaraPhysicsBudget.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraPhysicsObjectComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "Engine/World.h"

ANagaraPressurePlate::ANagaraPressurePlate()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	Plate->SetupAttachment(Root);
	Plate->SetMobility(EComponentMobility::Movable);
	// visual only: a colliding disc forms a rim that a sliding block can't get over
	Plate->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetBoxExtent(FVector(90.f, 90.f, 40.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
}

void ANagaraPressurePlate::BeginPlay()
{
	Super::BeginPlay();

	PlateRestLocation = Plate->GetRelativeLocation();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraPressurePlate::OnTriggerOverlapChanged);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &ANagaraPressurePlate::OnTriggerEndOverlap);

	// re-check periodically: objects can slide partly on/off without new overlap events
	GetWorldTimerManager().SetTimer(EvaluateTimer, this, &ANagaraPressurePlate::Evaluate, 0.25f, true);
	Evaluate();
}

void ANagaraPressurePlate::OnTriggerOverlapChanged(UPrimitiveComponent*, AActor*, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	Evaluate();
}

void ANagaraPressurePlate::OnTriggerEndOverlap(UPrimitiveComponent*, AActor*, UPrimitiveComponent*, int32)
{
	Evaluate();
}

void ANagaraPressurePlate::Evaluate()
{
	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping);

	float Mass = 0.f;
	for (const AActor* Actor : Overlapping)
	{
		if (Actor == this)
		{
			continue;
		}
		if (Actor->IsA<ACharacter>())
		{
			Mass += CharacterMassKg;
		}
		else if (const UNagaraPhysicsObjectComponent* PhysObj = Actor->FindComponentByClass<UNagaraPhysicsObjectComponent>())
		{
			if (UPrimitiveComponent* Body = PhysObj->GetManagedBody())
			{
				const float BodyMass = Body->GetMass();
				Mass += BodyMass > 0.f ? BodyMass : Body->CalculateMass();
			}
		}
	}
	MassOnPlate = Mass;

	const bool bNewActive = NagaraPhysics::ComputePlateState(MassOnPlate, RequiredMassKg, bLatch, bActive);
	if (bNewActive == bActive)
	{
		return;
	}

	bActive = bNewActive;
	Plate->SetRelativeLocation(PlateRestLocation - FVector(0.f, 0.f, bActive ? PressDepth : 0.f));

	for (AActor* Target : Targets)
	{
		if (Target && Target->Implements<UNagaraActivatable>())
		{
			INagaraActivatable::Execute_SetActivated(Target, bActive, this);
		}
	}
	OnPlateChanged.Broadcast(bActive);
}
