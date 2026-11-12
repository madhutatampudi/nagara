// NAGARA - marks an actor's physics body as managed by the physics budget.

#include "NagaraPhysicsObjectComponent.h"
#include "NagaraPhysicsSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

UNagaraPhysicsObjectComponent::UNagaraPhysicsObjectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNagaraPhysicsObjectComponent::BeginPlay()
{
	Super::BeginPlay();

	// pick the first primitive configured to simulate
	TInlineComponentArray<UPrimitiveComponent*> Primitives(GetOwner());
	for (UPrimitiveComponent* Prim : Primitives)
	{
		if (Prim && Prim->BodyInstance.bSimulatePhysics)
		{
			ManagedBody = Prim;
			break;
		}
	}

	bBudgetActive = ManagedBody.IsValid() && ManagedBody->IsSimulatingPhysics();

	if (ManagedBody.IsValid())
	{
		if (UNagaraPhysicsSubsystem* Subsystem = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>())
		{
			Subsystem->RegisterObject(this);
		}
	}
}

void UNagaraPhysicsObjectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UNagaraPhysicsSubsystem* Subsystem = World->GetSubsystem<UNagaraPhysicsSubsystem>())
		{
			Subsystem->UnregisterObject(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

bool UNagaraPhysicsObjectComponent::ApplyBudgetState(bool bShouldSimulate, bool bForce)
{
	UPrimitiveComponent* Body = ManagedBody.Get();
	if (!Body || bShouldSimulate == bBudgetActive)
	{
		return false;
	}

	if (bShouldSimulate)
	{
		Body->SetSimulatePhysics(true);
		Body->WakeAllRigidBodies();
		bBudgetActive = true;
		return true;
	}

	// don't freeze something mid-flight (retried next update) unless the hard cap forces it
	if (!bForce && Body->GetPhysicsLinearVelocity().Size() > FreezeSpeedThreshold)
	{
		return false;
	}

	Body->SetSimulatePhysics(false);
	bBudgetActive = false;
	return true;
}

FVector UNagaraPhysicsObjectComponent::GetBodyLocation() const
{
	if (const UPrimitiveComponent* Body = ManagedBody.Get())
	{
		return Body->GetComponentLocation();
	}
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}
