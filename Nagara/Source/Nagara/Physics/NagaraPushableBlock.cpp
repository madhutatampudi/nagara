// NAGARA - heavy stone block the player pushes by walking into it. Slides without tipping over.

#include "NagaraPushableBlock.h"
#include "NagaraPhysicsObjectComponent.h"
#include "Components/StaticMeshComponent.h"

ANagaraPushableBlock::ANagaraPushableBlock()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	Mesh->SetGenerateOverlapEvents(true);
	Mesh->BodyInstance.bSimulatePhysics = true;
	// slide, don't tumble: only yaw rotation allowed
	Mesh->BodyInstance.bLockXRotation = true;
	Mesh->BodyInstance.bLockYRotation = true;
	Mesh->BodyInstance.LinearDamping = 2.f;
	Mesh->BodyInstance.AngularDamping = 4.f;

	PhysicsObject = CreateDefaultSubobject<UNagaraPhysicsObjectComponent>(TEXT("PhysicsObject"));
	PhysicsObject->Priority = 10; // puzzle pieces keep their slot
}

void ANagaraPushableBlock::BeginPlay()
{
	Mesh->SetMassOverrideInKg(NAME_None, MassKg, true);
	Super::BeginPlay();
}
