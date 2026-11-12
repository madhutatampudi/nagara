// NAGARA - room module.

#include "NagaraRoomModule.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraCombatComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

ANagaraRoomModule::ANagaraRoomModule()
{
	PrimaryActorTick.bCanEverTick = false;

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->SetBoxExtent(FVector(1000.f, 1000.f, 400.f));
	Bounds->SetCollisionProfileName(TEXT("Trigger"));
	Bounds->SetGenerateOverlapEvents(true);
	Bounds->SetCanEverAffectNavigation(false);
	Bounds->ShapeColor = FColor(60, 200, 90);
	RootComponent = Bounds;
}

void ANagaraRoomModule::BeginPlay()
{
	Super::BeginPlay();
	Bounds->OnComponentBeginOverlap.AddDynamic(this, &ANagaraRoomModule::OnBoundsOverlap);
	// the player may already be standing inside (start room): handle it once everything has begun play
	GetWorldTimerManager().SetTimerForNextTick([this]()
	{
		TArray<AActor*> Inside;
		Bounds->GetOverlappingActors(Inside);
		for (AActor* A : Inside)
		{
			OnBoundsOverlap(Bounds, A, nullptr, 0, false, FHitResult());
		}
	});
}

void ANagaraRoomModule::OnBoundsOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || !OtherActor->ActorHasTag(TEXT("Player")))
	{
		return;
	}
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->NotifyRoomEntered(this);
	}
	if (Entrances.Num() > 0)
	{
		if (UNagaraCombatComponent* Combat = OtherActor->FindComponentByClass<UNagaraCombatComponent>())
		{
			FTransform Respawn = GetEntranceWorld(0);
			Respawn.SetScale3D(FVector::OneVector);
			Respawn.AddToTranslation(FVector(0.f, 0.f, 100.f));
			Combat->SetRespawnTransform(Respawn);
		}
	}
}

FTransform ANagaraRoomModule::GetEntranceWorld(int32 Index) const
{
	return Entrances.IsValidIndex(Index) ? Entrances[Index] * GetActorTransform() : GetActorTransform();
}

FTransform ANagaraRoomModule::GetExitWorld(int32 Index) const
{
	return Exits.IsValidIndex(Index) ? Exits[Index] * GetActorTransform() : GetActorTransform();
}

FNagaraRoomInfo ANagaraRoomModule::MakeInfo() const
{
	FNagaraRoomInfo Info;
	Info.RouteIndex = RouteIndex;
	Info.Type = RoomType;
	Info.NumEntrances = Entrances.Num();
	Info.NumExits = Exits.Num();
	return Info;
}
