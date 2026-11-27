// NAGARA - sliding gate opened by a switch (pressure plate, lever).

#include "NagaraGate.h"
#include "Components/StaticMeshComponent.h"

ANagaraGate::ANagaraGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // only ticks while moving

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Door"));
	Door->SetupAttachment(Root);
	Door->SetMobility(EComponentMobility::Movable);
	Door->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
}

void ANagaraGate::BeginPlay()
{
	Super::BeginPlay();
	ClosedLocation = Door->GetRelativeLocation();
}

void ANagaraGate::SetActivated_Implementation(bool bActive, AActor* ActivatedBy)
{
	bOpen = bActive;
	SetActorTickEnabled(true);
}

void ANagaraGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector Target = ClosedLocation + (bOpen ? OpenOffset : FVector::ZeroVector);
	const FVector Current = Door->GetRelativeLocation();
	const FVector Next = FMath::VInterpConstantTo(Current, Target, DeltaSeconds, Speed);
	Door->SetRelativeLocation(Next, true); // sweep so a closing gate stops on objects instead of clipping

	if (Next.Equals(Target, 0.5f))
	{
		SetActorTickEnabled(false);
	}
}

float ANagaraGate::GetOpenAlpha() const
{
	const float Full = OpenOffset.Size();
	return Full > KINDA_SMALL_NUMBER ? FVector::Dist(Door->GetRelativeLocation(), ClosedLocation) / Full : 0.f;
}

void ANagaraGate::SetGateMaterial(UMaterialInterface* Mat)
{
	if (Door && Mat)
	{
		Door->SetMaterial(0, Mat);
	}
}
