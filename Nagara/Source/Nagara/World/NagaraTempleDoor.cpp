// NAGARA - the temple's back door (see the header).

#include "NagaraTempleDoor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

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

void ANagaraTempleDoor::Close()
{
	bOpen = false;
	Slab->SetMobility(EComponentMobility::Movable);
	Slab->SetCollisionProfileName(TEXT("BlockAll"));
	Slab->SetVisibility(true);
}

// PLACEHOLDER (2026-12-08): the boss design will call Open() when the boss falls; until then this console command does it for tests.
static FAutoConsoleCommandWithWorldAndArgs GNagaraOpenBackDoorCmd(
	TEXT("nagara.OpenBackDoor"), TEXT("PLACEHOLDER: open the temple's back door (the boss design wires the real trigger)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		int32 Opened = 0;
		for (TActorIterator<ANagaraTempleDoor> It(World); It; ++It) { if (!It->IsFrontSeal()) { It->Open(); ++Opened; } }
		UE_LOG(LogTemp, Display, TEXT("NAGARA_CITY nagara.OpenBackDoor opened %d door(s)"), Opened);
	}));
