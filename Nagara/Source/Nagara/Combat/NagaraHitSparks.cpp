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
	EnergyCapacity = 52;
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

void ANagaraHitSparks::ShedEdge(const FVector& Grip, const FVector& Tip, const FVector& Travel, int32 Tier)
{
	// Birth positions stay on the posed mesh, excluding the handle and gameplay reach bonus.
	const FVector Tangent = Travel.GetSafeNormal();
	const int32 Count = Budget(Tier + 1, 0);
	for (int32 I = 0; I < Count; ++I)
	{
		const float U = Rng.FRandRange(0.35f, 1.f);
		const FVector From = FMath::Lerp(Grip, Tip, U);
		const FVector Drift = Tangent * (55.f + 65.f * U) + Rng.VRand() * 72.f + FVector(0,0,36);
		const float Diameter = Rng.FRandRange(.006f,.014f);
		const FVector Size(Diameter * 2.3f,Diameter,Diameter);
		SpawnParticle(I == 1 ? NagaraAstraPool::Gold : NagaraAstraPool::Energy, From, Drift, Size, Size * .18f,
			Rng.FRandRange(.095f,.17f), -450.f, 3.5f, 0.f, NagaraAstraParticleFlags::Stretch | NagaraAstraParticleFlags::NoGrow);
	}
}

void ANagaraHitSparks::ContactFan(const FVector& Center, const FVector& Direction, bool bHeavy)
{
	const int32 Count = Budget(bHeavy ? 11 : 5, 0);
	for (int32 I=0; I<Count; ++I)
	{
		const FVector Vel = (Direction + Rng.VRand() * .8f + FVector(0,0,.28)).GetSafeNormal() * Rng.FRandRange(190.f,bHeavy ? 810.f : 520.f);
		SpawnParticle(NagaraAstraPool::Gold, Center, Vel, FVector(.048,.014,.014), FVector(.012,.004,.004),
			Rng.FRandRange(.11f,.26f),-1150.f,3.f,0.f,NagaraAstraParticleFlags::Stretch | NagaraAstraParticleFlags::NoGrow);
	}
}

void ANagaraHitSparks::PlayDeflect(const FVector& Location, const FVector& Normal)
{
	const FVector Center = Location + Normal.GetSafeNormal() * 6.f;
	SpawnRing(Center, 12.f, 82.f, 0.24f, 6.f, true);
	SpawnSparks(NagaraAstraPool::Gold, Center, Budget(14, 0), 450.f, 900.f, 0.45f, 0.32f, 0.02f);
	SpawnSparks(NagaraAstraPool::Energy, Center, Budget(6, 0), 320.f, 650.f, 0.35f, 0.22f, 0.02f);
}
