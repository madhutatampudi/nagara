// NAGARA - checkpoint volume implementation.

#include "NagaraCheckpoint.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ANagaraCheckpoint::ANagaraCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	RootComponent = Trigger;
	Trigger->SetBoxExtent(FVector(260.f, 260.f, 160.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);

	MarkerStone = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MarkerStone"));
	MarkerStone->SetupAttachment(RootComponent);
	MarkerStone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MarkerStone->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	if (CylFinder.Succeeded())
	{
		MarkerStone->SetStaticMesh(CylFinder.Object);
		MarkerStone->SetRelativeScale3D(FVector(0.36f, 0.36f, 0.95f));
		MarkerStone->SetRelativeLocation(FVector(0.f, -205.f, 48.f));
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> StoneMatFinder(TEXT("/Game/World/Materials/MI_Forest_RuinStone"));
	if (StoneMatFinder.Succeeded())
	{
		MarkerStone->SetMaterial(0, StoneMatFinder.Object);
	}

	MarkerGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("MarkerGlow"));
	MarkerGlow->SetupAttachment(MarkerStone);
	MarkerGlow->SetLightColor(FLinearColor(1.f, 0.62f, 0.16f));
	MarkerGlow->SetIntensity(850.f);
	MarkerGlow->SetAttenuationRadius(380.f);
	MarkerGlow->SetCastShadows(false);
	MarkerGlow->SetVisibility(false);
}

void ANagaraCheckpoint::ConfigureVisualMarker(bool bShowEmberStone)
{
	if (MarkerStone) { MarkerStone->SetVisibility(false); }
	if (MarkerGlow) { MarkerGlow->SetVisibility(bShowEmberStone); }
}

void ANagaraCheckpoint::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraCheckpoint::OnTriggerOverlap);
}

void ANagaraCheckpoint::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(OtherActor);
	if (!Hero)
	{
		return;
	}
	UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (!Story || !Story->IsStoryActive())
	{
		return;
	}
	if (bActivated && !bAllowRevisit)
	{
		return;
	}

	const FTransform SafeXf(GetActorRotation(), GetActorLocation() + RespawnOffset);
	if (Story->TrySetCheckpoint(CheckpointId, MissionIndex, BeatIndex, SafeXf, bIsCampHub, bAllowRevisit))
	{
		bActivated = true;
		if (!SetWorldFlag.IsNone())
		{
			Story->MarkFlag(SetWorldFlag);
		}
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			Combat->SetRespawnTransform(SafeXf);
			if (bIsCampHub)
			{
				Combat->Heal(Combat->GetMaxHP());
			}
		}
		if (UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr)
		{
			if (!ObjectiveAfter.IsEmpty())
			{
				Route->SetObjective(ObjectiveAfter);
				Story->SetStoredObjective(ObjectiveAfter);
			}
			if (!BannerTitle.IsEmpty())
			{
				Route->ShowBanner(BannerTitle, BannerSubtitle, 3.2f);
			}
			if (bUpdateGuideTarget)
			{
				Route->SetGuideTarget(NextGuideTarget, true);
			}
		}
		if (MarkerGlow && MarkerStone->IsVisible())
		{
			MarkerGlow->SetLightColor(FLinearColor(0.25f, 0.95f, 0.55f));
		}
	}
}
