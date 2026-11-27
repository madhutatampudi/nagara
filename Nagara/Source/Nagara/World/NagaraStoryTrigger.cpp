// NAGARA - Story trigger volume implementation.

#include "NagaraStoryTrigger.h"
#include "NagaraCharacter.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

ANagaraStoryTrigger::ANagaraStoryTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	RootComponent = Trigger;
	Trigger->SetBoxExtent(BoxExtent);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
}

void ANagaraStoryTrigger::BeginPlay()
{
	Super::BeginPlay();
	Trigger->SetBoxExtent(BoxExtent);
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraStoryTrigger::OnTriggerOverlap);
}

void ANagaraStoryTrigger::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!Cast<ANagaraCharacter>(OtherActor))
	{
		return;
	}
	UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (!Story || !Story->IsStoryActive())
	{
		return;
	}
	if (!RequireFlag.IsNone() && !Story->HasFlag(RequireFlag))
	{
		return;
	}
	if (!TriggerId.IsNone() && !Story->MarkLineHeard(TriggerId))
	{
		return;
	}
	if (!SetFlag.IsNone())
	{
		Story->MarkFlag(SetFlag);
	}
	if (UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr)
	{
		if (!WhisperLine.IsEmpty())
		{
			Route->ShowWhisper(WhisperSpeaker, WhisperLine, WhisperDuration);
		}
		if (!BannerTitle.IsEmpty())
		{
			Route->ShowBanner(BannerTitle, BannerSubtitle, 3.2f);
		}
		if (!NewObjective.IsEmpty())
		{
			Route->SetObjective(NewObjective);
			Story->SetStoredObjective(NewObjective);
		}
		if (bUpdateGuideTarget)
		{
			Route->SetGuideTarget(GuideTarget, true);
		}
	}
}
