// NAGARA - generic budget-managed physics prop (crates, pots, loose stones), boulders, and breakable debris pieces.

#include "NagaraPhysicsProp.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraPhysicsObjectComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

// ---------------------------------------------------------------- Prop

ANagaraPhysicsProp::ANagaraPhysicsProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	Mesh->SetGenerateOverlapEvents(true);
	Mesh->BodyInstance.bSimulatePhysics = true;

	PhysicsObject = CreateDefaultSubobject<UNagaraPhysicsObjectComponent>(TEXT("PhysicsObject"));
}

void ANagaraPhysicsProp::BeginPlay()
{
	if (MassKg > 0.f)
	{
		Mesh->SetMassOverrideInKg(NAME_None, MassKg, true);
	}
	Super::BeginPlay();
}

// ---------------------------------------------------------------- Boulder

ANagaraBoulder::ANagaraBoulder()
{
	MassKg = 150.f;
	Mesh->BodyInstance.bNotifyRigidBodyCollision = true; // needed for OnComponentHit
	Mesh->BodyInstance.AngularDamping = 0.2f;
}

void ANagaraBoulder::BeginPlay()
{
	Super::BeginPlay();
	Mesh->OnComponentHit.AddDynamic(this, &ANagaraBoulder::OnBoulderHit);
}

void ANagaraBoulder::OnBoulderHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!OtherActor || OtherActor == this || !OtherActor->Implements<UNagaraImpactReceiver>())
	{
		return;
	}

	const FVector Velocity = Mesh->GetPhysicsLinearVelocity();
	const float Mass = FMath::Max(Mesh->GetMass(), 1.f);
	const FVector MomFromVel = Velocity * Mass;
	// Chaos bounces a sphere before OnComponentHit fires; -NormalImpulse captures the pre-bounce collision momentum
	const FVector MomFromHit = -NormalImpulse;
	const FVector Impulse = (MomFromHit.SizeSquared() > MomFromVel.SizeSquared()) ? MomFromHit : MomFromVel;
	if (Impulse.Size() < MinImpactSpeed * Mass)
	{
		return;
	}

	// a rolling contact fires every frame; report the same target at most twice per second
	const double Now = GetWorld()->GetTimeSeconds();
	if (LastReportedTarget.Get() == OtherActor && Now - LastReportTime < 0.5)
	{
		return;
	}
	LastReportedTarget = OtherActor;
	LastReportTime = Now;

	INagaraImpactReceiver::Execute_ReceiveImpact(OtherActor, Impulse, Hit.ImpactPoint, this);
}

// ---------------------------------------------------------------- Debris piece

ANagaraDebrisPiece::ANagaraDebrisPiece()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(TEXT("NagaraDebris"));
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->BodyInstance.bSimulatePhysics = true;
	Mesh->CastShadow = false; // many small pieces; shadows are not worth the cost
}
