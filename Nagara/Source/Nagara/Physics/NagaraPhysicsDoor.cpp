// NAGARA - hinged door that swings when pushed, using a physics constraint with swing limits.

#include "NagaraPhysicsDoor.h"
#include "NagaraPhysicsObjectComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"

ANagaraPhysicsDoor::ANagaraPhysicsDoor()
{
	PrimaryActorTick.bCanEverTick = false;

	Hinge = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("Hinge"));
	RootComponent = Hinge;

	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Hinge);
	Leaf->SetMobility(EComponentMobility::Movable);
	Leaf->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	Leaf->BodyInstance.bSimulatePhysics = true;
	Leaf->BodyInstance.AngularDamping = 3.f; // stops the door flapping forever

	// Swing1 = rotation about the hinge's vertical (Z) axis. Everything else locked.
	Hinge->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, MaxSwingAngle);
	Hinge->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.f);
	Hinge->SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.f);
	Hinge->SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.f);
	Hinge->SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.f);
	Hinge->SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.f);
	Hinge->SetDisableCollision(true);

	PhysicsObject = CreateDefaultSubobject<UNagaraPhysicsObjectComponent>(TEXT("PhysicsObject"));
	PhysicsObject->Priority = 5;
}

void ANagaraPhysicsDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Place the leaf so its near vertical edge sits on the hinge and its bottom on the ground,
	// whatever mesh and scale the designer picks.
	if (const UStaticMesh* StaticMesh = Leaf->GetStaticMesh())
	{
		const FBox Local = StaticMesh->GetBoundingBox();
		const FVector Scale = Leaf->GetRelativeScale3D();
		const FVector Min = Local.Min * Scale;
		const FVector Center = Local.GetCenter() * Scale;
		Leaf->SetRelativeLocation(FVector(-Center.X, -Min.Y, -Min.Z));
	}
}

void ANagaraPhysicsDoor::BeginPlay()
{
	Hinge->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, MaxSwingAngle);
	Leaf->SetMassOverrideInKg(NAME_None, MassKg, true);

	// constrain the leaf to the world at the hinge
	Hinge->SetConstrainedComponents(Leaf, NAME_None, nullptr, NAME_None);

	Super::BeginPlay();
}
