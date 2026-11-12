// NAGARA - ragdoll test dummy: stands animated, collapses into ragdoll on a strong impact, then gets back up.

#include "NagaraRagdollDummy.h"
#include "NagaraPhysicsSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

ANagaraRagdollDummy::ANagaraRagdollDummy()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));
}

void ANagaraRagdollDummy::BeginPlay()
{
	Super::BeginPlay();
	InitialActorTransform = GetActorTransform();
	InitialMeshRelative = GetMesh()->GetRelativeTransform();
	InitialMeshProfile = GetMesh()->GetCollisionProfileName();
}

void ANagaraRagdollDummy::ReceiveImpact_Implementation(const FVector& Impulse, const FVector& Location, AActor* Source)
{
	if (Impulse.Size() >= RagdollImpulseThreshold)
	{
		StartRagdoll(Impulse, Location);
	}
}

void ANagaraRagdollDummy::StartRagdoll(FVector Impulse, FVector Location)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (bRagdolling || !MeshComp || !MeshComp->GetPhysicsAsset())
	{
		return;
	}
	bRagdolling = true;

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
	MeshComp->SetAllBodiesSimulatePhysics(true);
	MeshComp->SetSimulatePhysics(true);
	MeshComp->WakeAllRigidBodies();
	MeshComp->bBlendPhysics = true;

	// convert the impulse into a launch speed for the whole body, clamped so it stays readable
	const float LaunchSpeed = FMath::Clamp(Impulse.Size() / BodyMassKg, 150.f, 1200.f);
	MeshComp->AddImpulseToAllBodiesBelow(Impulse.GetSafeNormal() * LaunchSpeed, NAME_None, true, true);

	if (UNagaraPhysicsSubsystem* Physics = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>())
	{
		Physics->RegisterRagdoll(MeshComp);
	}

	if (AutoResetDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(ResetTimer, this, &ANagaraRagdollDummy::ResetFromRagdoll, AutoResetDelay, false);
	}
}

void ANagaraRagdollDummy::ResetFromRagdoll()
{
	if (!bRagdolling)
	{
		return;
	}
	bRagdolling = false;
	GetWorldTimerManager().ClearTimer(ResetTimer);

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (UNagaraPhysicsSubsystem* Physics = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>())
	{
		Physics->UnregisterRagdoll(MeshComp);
	}

	MeshComp->SetSimulatePhysics(false);
	MeshComp->SetAllBodiesSimulatePhysics(false);
	MeshComp->bBlendPhysics = false;
	MeshComp->SetCollisionProfileName(InitialMeshProfile);
	MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	MeshComp->SetRelativeTransform(InitialMeshRelative);

	SetActorTransform(InitialActorTransform, false, nullptr, ETeleportType::TeleportPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
