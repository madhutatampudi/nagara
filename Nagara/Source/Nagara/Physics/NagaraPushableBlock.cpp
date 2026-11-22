// NAGARA - heavy stone block the player pushes by walking into it. Slides without tipping over.

#include "NagaraPushableBlock.h"
#include "NagaraPhysicsObjectComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ANagaraPushableBlock::ANagaraPushableBlock()
{
	PrimaryActorTick.bCanEverTick = true;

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

void ANagaraPushableBlock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The hero pushes by walking into the stone: while his input points at it from close by, the stone slides
	// away from him at PushSpeed. Otherwise it keeps whatever speed the physics gives it (damping slows it).
	ACharacter* Hero = Cast<ACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Hero || !Mesh->IsSimulatingPhysics())
	{
		return;
	}
	const FVector ToStone = (GetActorLocation() - Hero->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	const float Dist = ToStone.Size();
	if (Dist > PushReach || Dist < KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FVector Input = Hero->GetCharacterMovement()->GetLastInputVector() * FVector(1.f, 1.f, 0.f);
	if (Input.SizeSquared() < 0.01f)
	{
		return;
	}
	const FVector Dir = Input.GetSafeNormal();
	// only a push when the input points at the stone, not sideways past it
	if (FVector::DotProduct(Dir, ToStone.GetSafeNormal()) < 0.5f)
	{
		return;
	}
	const FVector Velocity = Dir * PushSpeed;
	Mesh->SetPhysicsLinearVelocity(FVector(Velocity.X, Velocity.Y, Mesh->GetPhysicsLinearVelocity().Z), false);
}
