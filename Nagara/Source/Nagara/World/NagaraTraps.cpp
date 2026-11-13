// NAGARA - forest traps.

#include "NagaraTraps.h"
#include "NagaraCombatTarget.h"
#include "NagaraWorldTypes.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraTrap, Log, All);

namespace
{
	UStaticMeshComponent* MakeVisualMesh(AActor* Owner, FName Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* C = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		return C;
	}

	/** Hits every combat target overlapping Box that the memory allows */
	int32 HitOverlaps(UBoxComponent* Box, AActor* Trap, FNagaraTrapHitMemory& Memory, double Now, float Cooldown,
		float Damage, float Knockback, float Launch, const FVector& PushDir)
	{
		TArray<AActor*> Victims;
		Box->GetOverlappingActors(Victims);
		int32 Hits = 0;
		for (AActor* Victim : Victims)
		{
			INagaraCombatTarget* Target = Cast<INagaraCombatTarget>(Victim);
			if (!Target || !Target->IsCombatAlive() || !Memory.CanHit(Victim, Now, Cooldown))
			{
				continue;
			}
			Memory.Remember(Victim, Now);
			FNagaraHit Hit;
			Hit.Damage = Damage;
			Hit.PoiseDamage = Damage;
			Hit.Knockback = Knockback;
			Hit.Launch = Launch;
			Hit.Instigator = Trap;
			// knockback pushes away from the origin, so place it behind the victim along the push direction
			Hit.Origin = PushDir.IsNearlyZero() ? Box->GetComponentLocation() : Victim->GetActorLocation() - PushDir.GetSafeNormal() * 100.f;
			Hit.ImpactPoint = Victim->GetActorLocation();
			const ENagaraHitResult Result = Target->ReceiveCombatHit(Hit);
			UE_LOG(LogNagaraTrap, Display, TEXT("NAGARA_ROUTE trap %s hit %s: %s"), *Trap->GetName(), *Victim->GetName(), *UEnum::GetValueAsString(Result));
			++Hits;
		}
		return Hits;
	}
}

bool FNagaraTrapHitMemory::CanHit(AActor* Victim, double Now, float Cooldown) const
{
	const double* Last = LastHit.Find(Victim);
	return !Last || Now - *Last >= Cooldown;
}

// ------------------------------------------------------------------ swing trap

ANagaraSwingTrap::ANagaraSwingTrap()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Root);

	Rope = MakeVisualMesh(this, TEXT("Rope"), CylinderMesh.Object);
	Rope->SetupAttachment(Pivot);

	Log = MakeVisualMesh(this, TEXT("Log"), CylinderMesh.Object);
	Log->SetupAttachment(Pivot);

	HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(Log);
	HitBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	HitBox->SetGenerateOverlapEvents(true);
	HitBox->SetCanEverAffectNavigation(false);

	LayoutParts();
}

void ANagaraSwingTrap::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LayoutParts();
}

void ANagaraSwingTrap::LayoutParts()
{
	// the log lies along the actor's X axis and swings sideways (around X), across a path running along X
	Pivot->SetRelativeLocation(FVector(0.f, 0.f, PivotHeight));
	Rope->SetRelativeLocation(FVector(0.f, 0.f, -RopeLength * 0.5f));
	Rope->SetRelativeScale3D(FVector(0.08f, 0.08f, RopeLength / 100.f));
	Log->SetRelativeLocation(FVector(0.f, 0.f, -RopeLength));
	Log->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Log->SetRelativeScale3D(FVector(0.7f, 0.7f, 3.0f));        // 70 cm thick, 300 cm long
	HitBox->SetBoxExtent(FVector(55.f, 55.f, 55.f));          // in log space (scaled): ~77 x 77 x 330 cm
}

FVector ANagaraSwingTrap::GetLogLocation() const
{
	return Log->GetComponentLocation();
}

void ANagaraSwingTrap::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bRunning)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const float Angle = NagaraWorld::SwingAngleAt(float(Now), Amplitude, Period, PhaseOffset);
	Pivot->SetRelativeRotation(FRotator(0.f, 0.f, Angle));

	// push the victim the way the log is moving
	const FVector LogLoc = Log->GetComponentLocation();
	const FVector Push = FVector(LogLoc - PrevLogLocation).GetSafeNormal2D();
	PrevLogLocation = LogLoc;
	HitOverlaps(HitBox, this, Memory, Now, Period * 0.4f, Damage, Knockback, Launch, Push);
}

// ------------------------------------------------------------------ spike trap

ANagaraSpikeTrap::ANagaraSpikeTrap()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));

	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	Area->SetBoxExtent(FVector(150.f, 150.f, 80.f));
	Area->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Area->SetGenerateOverlapEvents(true);
	Area->SetCanEverAffectNavigation(false);
	RootComponent = Area;

	// 300 x 300 cm plate sitting on the floor (actor origin is 80 cm above the floor)
	Base = MakeVisualMesh(this, TEXT("Base"), CubeMesh.Object);
	Base->SetupAttachment(Area);
	Base->SetRelativeLocation(FVector(0.f, 0.f, -79.f));
	Base->SetRelativeScale3D(FVector(3.f, 3.f, 0.02f));

	SpikeRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SpikeRoot"));
	SpikeRoot->SetupAttachment(Area);

	for (int32 ix = 0; ix < 3; ++ix)
	{
		for (int32 iy = 0; iy < 3; ++iy)
		{
			UStaticMeshComponent* Spike = MakeVisualMesh(this, *FString::Printf(TEXT("Spike_%d_%d"), ix, iy), ConeMesh.Object);
			Spike->SetupAttachment(SpikeRoot);
			Spike->SetRelativeLocation(FVector((ix - 1) * 95.f, (iy - 1) * 95.f, 0.f));
			Spike->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.9f)); // cone pivot is at its centre: 90 cm tall
			Spikes.Add(Spike);
		}
	}
	// hidden: spike tips just below the plate
	SpikeRoot->SetRelativeLocation(FVector(0.f, 0.f, -80.f - 45.f));
}

void ANagaraSpikeTrap::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bRunning)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	float Alpha = 0.f;
	const ENagaraSpikePhase Phase = NagaraWorld::SpikePhaseAt(float(Now) + CycleOffset, RestTime, WarnTime, UpTime, DownTime, Alpha);
	// cone centre is 45 cm below its tip; floor is 80 cm below the actor origin
	SpikeRoot->SetRelativeLocation(FVector(0.f, 0.f, -80.f - 45.f + Alpha * SpikeHeight));

	if (Phase == ENagaraSpikePhase::Up)
	{
		HitOverlaps(Area, this, Memory, Now, UpTime + 0.05f, Damage, 0.f, Launch, FVector::ZeroVector);
	}
}

void ANagaraSwingTrap::SetTrapMaterials(UMaterialInterface* LogMat, UMaterialInterface* RopeMat)
{
	if (LogMat) { Log->SetMaterial(0, LogMat); }
	if (RopeMat) { Rope->SetMaterial(0, RopeMat); }
}

void ANagaraSpikeTrap::SetTrapMaterials(UMaterialInterface* BaseMat, UMaterialInterface* SpikeMat)
{
	if (BaseMat) { Base->SetMaterial(0, BaseMat); }
	if (SpikeMat)
	{
		for (UStaticMeshComponent* Spike : Spikes) { Spike->SetMaterial(0, SpikeMat); }
	}
}
