// NAGARA - wind/force volume.

#include "NagaraWindZone.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

ANagaraWindZone::ANagaraWindZone()
{
	PrimaryActorTick.bCanEverTick = true;

	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	RootComponent = Volume;
	Volume->SetBoxExtent(FVector(500.f, 400.f, 300.f));
	Volume->SetCollisionProfileName(TEXT("Trigger"));
	Volume->SetGenerateOverlapEvents(true);

	Direction = CreateDefaultSubobject<UArrowComponent>(TEXT("Direction"));
	Direction->SetupAttachment(Volume);
	Direction->ArrowSize = 4.f;
}

void ANagaraWindZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TArray<UPrimitiveComponent*> Overlapping;
	Volume->GetOverlappingComponents(Overlapping);
	if (Overlapping.Num() == 0)
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Gust = 1.f + GustAmount * FMath::Sin(Time * GustFrequency * UE_TWO_PI);
	const FVector Dir = GetActorForwardVector();

	for (UPrimitiveComponent* Prim : Overlapping)
	{
		if (!Prim || Prim->GetOwner() == this)
		{
			continue;
		}

		if (ACharacter* Character = Cast<ACharacter>(Prim->GetOwner()))
		{
			// characters: push through movement, once per character (via its capsule)
			if (Prim == Character->GetRootComponent())
			{
				UCharacterMovementComponent* Move = Character->GetCharacterMovement();
				if (Move && Move->MovementMode != MOVE_None)
				{
					Move->AddForce(Dir * CharacterAcceleration * Gust * Move->Mass);
				}
			}
			// ragdolled characters fall through to the physics-body push below
			if (!Prim->IsSimulatingPhysics())
			{
				continue;
			}
		}

		if (!Prim->IsSimulatingPhysics())
		{
			continue;
		}

		if (USkeletalMeshComponent* Skel = Cast<USkeletalMeshComponent>(Prim))
		{
			Skel->AddForceToAllBodiesBelow(Dir * BodyAcceleration * Gust, NAME_None, true, true);
		}
		else
		{
			Prim->AddForce(Dir * BodyAcceleration * Gust, NAME_None, true);
		}
	}
}
