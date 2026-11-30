// NAGARA - procedural blood (see NagaraBloodBurst.h).

#include "NagaraBloodBurst.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ANagaraBloodBurst::ANagaraBloodBurst()
{
	InitialLifeSpan = 0.f; // persistent: the base class sets a 25 s safety net that would kill the reused actor

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DropMat(TEXT("/Game/Combat/Materials/M_BloodDrop.M_BloodDrop"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SplatMat(TEXT("/Game/Combat/Materials/M_BloodSplat.M_BloodSplat"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (DropMat.Succeeded())
	{
		StoneMaterial = DropMat.Object;
	}
	if (SplatMat.Succeeded())
	{
		SplatMaterial = SplatMat.Object;
	}
	if (StonePool && Sphere.Succeeded())
	{
		StonePool->SetStaticMesh(Sphere.Object);   // round droplets (the stone pool is a cube by default)
	}
	StoneColor = DropColor;
	DecalMaterial = nullptr;   // the splat is laid here with its own delay, not by the base's crack decal

	// only droplets: the other pools stay tiny so the persistent actor costs little
	EnergyCapacity = 0;
	GoldCapacity = 0;
	StoneCapacity = 48;
	RingCapacity = 1;
	LightRadius = 0.f;
}

void ANagaraBloodBurst::PlayBlood(const FVector& Location, const FVector& Dir, float Strength)
{
	Strength = FMath::Clamp(Strength, 0.3f, 3.f);
	const FVector Flat = Dir.GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : Dir.GetSafeNormal2D();

	// droplets: mostly along the blow, a little spread, thrown up a bit, falling
	LastDrops = 0;
	const int32 Num = Budget(FMath::RoundToInt(DropCount * Strength), 1);
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector Out = (Flat + Rng.VRand() * DropSpread + FVector::UpVector * DropLift * Rng.FRandRange(0.6f, 1.4f)).GetSafeNormal();
		const float Speed = Rng.FRandRange(DropSpeedMin, DropSpeedMax) * FMath::Sqrt(Strength);
		const float Size = Rng.FRandRange(DropSizeMin, DropSizeMax) / 100.f;   // the sphere is 100 cm across
		if (SpawnParticle(NagaraAstraPool::Stone, Location + Rng.VRand() * 6.f, Out * Speed, FVector(Size), FVector(Size * 0.55f),
			DropLife * Rng.FRandRange(0.8f, 1.2f), DropGravity, 0.4f, 0.f, NagaraAstraParticleFlags::Stretch | NagaraAstraParticleFlags::NoGrow))
		{
			++LastDrops;
		}
	}

	// the splat, where the droplets come down, once per short interval
	UWorld* World = GetWorld();
	if (!World || !SplatMaterial || World->GetTimeSeconds() - LastSplatTime < SplatMinInterval)
	{
		return;
	}
	LastSplatTime = World->GetTimeSeconds();
	const FVector Land = Location + Flat * SplatDistance * Rng.FRandRange(0.6f, 1.2f) * FMath::Sqrt(Strength);
	const FVector Ground(Land.X, Land.Y, GroundZ(Land));
	const float Radius = Rng.FRandRange(SplatRadiusMin, SplatRadiusMax) * FMath::Sqrt(Strength);
	// decals project along their X axis: point it down, shallow enough not to climb walls far
	if (UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(this, SplatMaterial, FVector(60.f, Radius, Radius * Rng.FRandRange(0.7f, 1.f)),
		Ground, FRotator(-90.f, Rng.FRandRange(0.f, 360.f), 0.f), SplatDelay + SplatLife + 0.5f))
	{
		Decal->SetFadeScreenSize(0.f);
		Decal->SetSortOrder(5);
		if (UMaterialInstanceDynamic* MID = Decal->CreateDynamicMaterialInstance())
		{
			MID->SetVectorParameterValue(TEXT("Color"), BloodColor);
		}
		Decal->SetFadeIn(SplatDelay, 0.12f);
		Decal->SetFadeOut(SplatDelay + SplatLife * 0.6f, SplatLife * 0.4f, false);
		++SplatsSpawned;
	}
}
