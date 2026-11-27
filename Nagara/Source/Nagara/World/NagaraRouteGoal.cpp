// NAGARA - route goal / secret relic.

#include "NagaraRouteGoal.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraCombatComponent.h"
#include "NagaraStorySubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ANagaraRouteGoal::ANagaraRouteGoal()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetSphereRadius(160.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);
	RootComponent = Trigger;

	Relic = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Relic"));
	Relic->SetupAttachment(Trigger);
	Relic->SetStaticMesh(SphereMesh.Object);
	Relic->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.9f));
	Relic->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Relic->SetCanEverAffectNavigation(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Trigger);
	Glow->SetIntensity(2500.f);
	Glow->SetAttenuationRadius(900.f);
	Glow->SetLightColor(FLinearColor(1.f, 0.7f, 0.25f));
	Glow->SetCastShadows(false);

	RewardName = NSLOCTEXT("Nagara", "Relic", "Ember Relic - health restored");
}

void ANagaraRouteGoal::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraRouteGoal::OnTriggerOverlap);
}

void ANagaraRouteGoal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bCollected)
	{
		const float T = float(GetWorld()->GetTimeSeconds());
		Relic->SetRelativeLocation(FVector(0.f, 0.f, 20.f * FMath::Sin(T * 2.f)));
		Relic->AddRelativeRotation(FRotator(0.f, 60.f * DeltaSeconds, 0.f));
	}
}

void ANagaraRouteGoal::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bCollected || !OtherActor || !OtherActor->ActorHasTag(TEXT("Player")))
	{
		return;
	}
	UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>();
	if (!Route)
	{
		return;
	}
	bCollected = true;
	if (bIsSecret)
	{
		if (UNagaraCombatComponent* Combat = OtherActor->FindComponentByClass<UNagaraCombatComponent>())
		{
			Combat->Heal(Combat->GetMaxHP());
		}
		Route->NotifySecretFound(RewardName);
		Relic->SetVisibility(false);
		Glow->SetIntensity(600.f);
	}
	else
	{
		UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
		if (Story && Story->IsStoryActive())
		{
			Route->ShowBanner(
				NSLOCTEXT("NagaraStory", "ActDoneBanner", "SHRINE RECLAIMED"),
				NSLOCTEXT("NagaraStory", "ActDoneSub", "Chapters I & II complete — explore freely or press Esc to pause"),
				6.f);
			Route->SetObjective(NSLOCTEXT("NagaraStory", "ActDoneObj", "Relic claimed — press Esc to pause or return to Title"));
		}
		else
		{
			Route->NotifyRouteComplete();
		}
		Glow->SetIntensity(8000.f);
	}
}
