// NAGARA - melee hit sparks.

#include "NagaraHitSparks.h"
#include "UObject/ConstructorHelpers.h"

ANagaraHitSparks::ANagaraHitSparks()
{
	InitialLifeSpan = 0.f; // persistent: the base class sets a 25 s safety net that would kill the reused actor

	// the Astra materials (MI_Astra_Emerald / MI_Astra_Gold, made by phase6_astras.py)
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EmeraldMat(TEXT("/Game/Combat/Materials/MI_Astra_Emerald.MI_Astra_Emerald"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GoldMat(TEXT("/Game/Combat/Materials/MI_Astra_Gold.MI_Astra_Gold"));
	if (EmeraldMat.Succeeded())
	{
		EnergyMaterial = EmeraldMat.Object;
	}
	if (GoldMat.Succeeded())
	{
		GoldMaterial = GoldMat.Object;
	}

	// a blow needs only a few of each: keep the pools small so the persistent actor costs little
	EnergyCapacity = 24;
	GoldCapacity = 32;
	StoneCapacity = 0;
	RingCapacity = 4;
	LightRadius = 300.f;
}

void ANagaraHitSparks::PlayHit(const FVector& Location, const FVector& Normal, bool bBlocked)
{
	// lift the burst a few cm off the surface so it does not sink into the mesh it hit
	const FVector Center = Location + Normal.GetSafeNormal() * 4.f;

	if (bBlocked)
	{
		SpawnRing(Center, 6.f, BlockRingRadius, BlockRingLife, 4.f, false);
		SpawnSparks(NagaraAstraPool::Energy, Center, Budget(BlockSparkCount, 0), 150.f, 450.f, 0.5f, BlockRingLife, 0.05f);
		return;
	}

	SpawnSparks(NagaraAstraPool::Gold, Center, Budget(SparkCount, 0), SparkSpeedMin, SparkSpeedMax, 0.5f, SparkLife);
}

void ANagaraHitSparks::PlayDeflect(const FVector& Location, const FVector& Normal)
{
	const FVector Center = Location + Normal.GetSafeNormal() * 6.f;
	SpawnRing(Center, 12.f, 82.f, 0.24f, 6.f, true);
	SpawnSparks(NagaraAstraPool::Gold, Center, Budget(14, 0), 450.f, 900.f, 0.45f, 0.32f, 0.02f);
	SpawnSparks(NagaraAstraPool::Energy, Center, Budget(6, 0), 320.f, 650.f, 0.35f, 0.22f, 0.02f);
}
