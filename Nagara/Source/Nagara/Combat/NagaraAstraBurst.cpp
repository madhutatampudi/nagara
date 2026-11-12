// NAGARA - placeholder blast effect.

#include "NagaraAstraBurst.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

ANagaraAstraBurst::ANagaraAstraBurst()
{
	PrimaryActorTick.bCanEverTick = true;

	Ring = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
	RootComponent = Ring;
	Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ring->SetCastShadow(false);
	Ring->SetMobility(EComponentMobility::Movable);

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Ring);
	Flash->SetAbsolute(false, false, true); // keep the light unscaled while the ring grows
	Flash->SetRelativeLocation(FVector(0, 0, 80.f));
	Flash->SetLightColor(FLinearColor(1.f, 0.45f, 0.1f));
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(1200.f);
	Flash->SetCastShadows(false);

	InitialLifeSpan = 3.f;
}

void ANagaraAstraBurst::Play(float Radius)
{
	TargetRadius = Radius;
	Elapsed = 0.f;
	Ring->SetWorldScale3D(FVector(0.05f, 0.05f, RingHeightScale));
	Flash->SetIntensity(FlashIntensity);
}

void ANagaraAstraBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	// basic shape meshes are 100 cm across, so scale = diameter / 100
	const float Diameter = FMath::InterpEaseOut(10.f, TargetRadius * 2.f, Alpha, 2.f);
	Ring->SetWorldScale3D(FVector(Diameter / 100.f, Diameter / 100.f, RingHeightScale * (1.f - Alpha * 0.8f)));
	Flash->SetIntensity(FlashIntensity * (1.f - Alpha));

	if (Alpha >= 1.f)
	{
		Destroy();
	}
}
