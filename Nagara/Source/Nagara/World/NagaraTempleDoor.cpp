// NAGARA - the temple's back door (see the header).

#include "NagaraTempleDoor.h"
#include "Components/StaticMeshComponent.h"

ANagaraTempleDoor::ANagaraTempleDoor()
{
	PrimaryActorTick.bCanEverTick = false;
	Slab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Slab"));
	Slab->SetMobility(EComponentMobility::Static);
	Slab->SetCollisionProfileName(TEXT("BlockAll"));
	Slab->SetCanEverAffectNavigation(true);
	RootComponent = Slab;
}

void ANagaraTempleDoor::Setup(UStaticMesh* Cube, UMaterialInterface* Material, const FVector& Size)
{
	Slab->SetMobility(EComponentMobility::Movable);
	Slab->SetStaticMesh(Cube);
	if (Material)
	{
		Slab->SetMaterial(0, Material);
	}
	Slab->SetRelativeScale3D(Size / 100.f);
	Slab->AddLocalOffset(FVector(0.f, 0.f, Size.Z * 0.5f));
	Slab->SetMobility(EComponentMobility::Static);
}

void ANagaraTempleDoor::Open()
{
	bOpen = true;
	Slab->SetMobility(EComponentMobility::Movable);
	Slab->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Slab->SetVisibility(false);
}
