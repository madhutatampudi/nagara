// NAGARA - run pickups.

#include "NagaraPickup.h"
#include "NagaraBoonScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCLI.h"
#include "NagaraCombatComponent.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "NagaraStoryTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraPickup, Log, All);

ANagaraPickup::ANagaraPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SphereMesh = Sphere.Object;
	ConeMesh = Cone.Object;
	CubeMesh = Cube.Object;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetSphereRadius(110.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);
	RootComponent = Trigger;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Trigger);
	Visual->SetStaticMesh(SphereMesh);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCanEverAffectNavigation(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Trigger);
	Glow->SetIntensity(1200.f);
	Glow->SetAttenuationRadius(450.f);
	Glow->SetCastShadows(false);
}

FLinearColor ANagaraPickup::ColorFor(ENagaraPickupType InType)
{
	switch (InType)
	{
	case ENagaraPickupType::Health: return FLinearColor(0.75f, 0.05f, 0.05f);
	case ENagaraPickupType::AstraCharge: return FLinearColor(0.05f, 0.8f, 0.35f);
	case ENagaraPickupType::Might: return FLinearColor(1.f, 0.4f, 0.05f);
	case ENagaraPickupType::Swiftness: return FLinearColor(0.2f, 0.6f, 1.f);
	case ENagaraPickupType::ItemHealthPotion: return FLinearColor(0.95f, 0.1f, 0.12f);
	case ENagaraPickupType::ItemAstraElixir: return FLinearColor(0.15f, 0.55f, 1.f);
	case ENagaraPickupType::ItemHerbPouch: return FLinearColor(0.35f, 0.9f, 0.3f);
	case ENagaraPickupType::ItemRation: return FLinearColor(1.f, 0.62f, 0.25f);
	default: return FLinearColor(0.85f, 0.7f, 0.2f);
	}
}

ENagaraPickupType ANagaraPickup::RollType(FRandomStream& Rng, bool bRareRoll)
{
	const int32 Roll = Rng.RandRange(0, 99);
	if (bRareRoll)
	{
		return Roll < 34 ? ENagaraPickupType::Might : (Roll < 67 ? ENagaraPickupType::Ward : ENagaraPickupType::Swiftness);
	}
	if (Roll < 40) { return ENagaraPickupType::Health; }
	if (Roll < 58) { return ENagaraPickupType::AstraCharge; }
	if (Roll < 74) { return ENagaraPickupType::Might; }
	if (Roll < 88) { return ENagaraPickupType::Ward; }
	return ENagaraPickupType::Swiftness;
}

void ANagaraPickup::BeginPlay()
{
	Super::BeginPlay();

	// a different silhouette per kind, so they read without colour
	UStaticMesh* Mesh = SphereMesh;
	FVector Scale(0.35f);
	switch (Type)
	{
	case ENagaraPickupType::Health: Mesh = SphereMesh; Scale = FVector(0.35f); break;
	case ENagaraPickupType::AstraCharge: Mesh = ConeMesh; Scale = FVector(0.35f, 0.35f, 0.6f); break;
	case ENagaraPickupType::Might: Mesh = CubeMesh; Scale = FVector(0.3f); break;
	case ENagaraPickupType::Swiftness: Mesh = ConeMesh; Scale = FVector(0.25f, 0.25f, 0.8f); break;
	case ENagaraPickupType::Ward: Mesh = CubeMesh; Scale = FVector(0.42f, 0.42f, 0.12f); break;
	// items: small, each its own shape (a flask, a vial, a pouch, a loaf), tinted by their light
	case ENagaraPickupType::ItemHealthPotion: Mesh = SphereMesh; Scale = FVector(0.22f, 0.22f, 0.28f); break;
	case ENagaraPickupType::ItemAstraElixir: Mesh = ConeMesh; Scale = FVector(0.16f, 0.16f, 0.36f); break;
	case ENagaraPickupType::ItemHerbPouch: Mesh = SphereMesh; Scale = FVector(0.26f, 0.26f, 0.2f); break;
	case ENagaraPickupType::ItemRation: Mesh = CubeMesh; Scale = FVector(0.32f, 0.16f, 0.12f); break;
	}
	Visual->SetStaticMesh(Mesh);
	Visual->SetRelativeScale3D(Scale * (bRare ? 1.35f : 1.f));
	if (Type == ENagaraPickupType::Might || Type == ENagaraPickupType::AstraCharge)
	{
		Visual->SetRelativeRotation(FRotator(45.f, 0.f, 45.f));
	}
	const FLinearColor Color = ColorFor(Type);
	if (UMaterialInterface* MatBase = LoadObject<UMaterialInterface>(nullptr,
		Type == ENagaraPickupType::AstraCharge ? TEXT("/Game/Combat/Materials/MI_Astra_Barrier") : TEXT("/Game/Physics/Materials/MI_Nagara_Gold")))
	{
		Visual->SetMaterial(0, MatBase);
	}
	else if (UMaterialInstanceDynamic* Mat = Visual->CreateDynamicMaterialInstance(0))
	{
		Mat->SetVectorParameterValue(TEXT("Color"), Color);
	}
	Glow->SetLightColor(Color);
	Glow->SetIntensity(bRare ? 3000.f : 1200.f);
	Phase = float(GetActorLocation().X + GetActorLocation().Y) * 0.01f;

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraPickup::OnTriggerOverlap);
}

void ANagaraPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float T = float(GetWorld()->GetTimeSeconds()) + Phase;
	Visual->SetRelativeLocation(FVector(0.f, 0.f, 12.f * FMath::Sin(T * 2.4f)));
	Visual->AddRelativeRotation(FRotator(0.f, 90.f * DeltaSeconds, 0.f));
}

void ANagaraPickup::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bCollected || !OtherActor || !OtherActor->ActorHasTag(TEXT("Player")))
	{
		return;
	}
	UNagaraCombatComponent* Combat = OtherActor->FindComponentByClass<UNagaraCombatComponent>();
	if (!Combat || !Combat->IsAlive())
	{
		return;
	}
	bCollected = true;
	if (bBoonDraft)
	{
		const int32 SeedOffset = FMath::RoundToInt(GetActorLocation().X + GetActorLocation().Y);
		FRandomStream Rng(SeedOffset == 0 ? 404 : SeedOffset);
		TArray<FName> Draft = NagaraBoonRules::RollDraft(NagaraBoonRules::DefaultPool(), Combat->GetActiveBoons(), bRare || bRareRoll, Rng, 3);
		UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
		APlayerController* PC = Cast<APlayerController>(Cast<APawn>(OtherActor) ? Cast<APawn>(OtherActor)->GetController() : nullptr);
		if (Draft.Num() > 0)
		{
			if (NagaraCLI::IsAutomatedCheck() || !PC)
			{
				Combat->ApplyBoon(Draft[0]);
				if (Story && Story->IsStoryActive()) { Story->AddStoryBoon(Draft[0]); }
			}
			else
			{
				UNagaraBoonScreen::OpenDraft(PC, Draft, NSLOCTEXT("NagaraBoon", "AltarTitle", "TECHNIQUE SHARD"), Story && Story->IsStoryActive());
			}
		}
		Destroy();
		return;
	}
	if (IsItem(Type))
	{
		// a quick-slot item goes into the run's carried count; a full stack leaves it lying there
		UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
		const ENagaraItem Item = ItemOf(Type);
		if (!Run || Run->AddItem(Item, 1, Combat->ItemTuning.MaxCarry) == 0)
		{
			bCollected = false;
			Combat->SetFeedback(FString::Printf(TEXT("%s: CARRYING ALL YOU CAN"), NagaraItems::Name(Item)), FLinearColor(0.75f, 0.68f, 0.55f));
			return;
		}
		Combat->SetFeedback(FString::Printf(TEXT("+1 %s"), NagaraItems::Name(Item)), ColorFor(Type));
		UE_LOG(LogNagaraPickup, Display, TEXT("NAGARA_RUN pickup item %s collected"), NagaraItems::Name(Item));
		Destroy();
		return;
	}
	const float Strength = bRare ? 2.f : 1.f;
	FString Title;
	FString Detail;
	FString BuffName;
	switch (Type)
	{
	case ENagaraPickupType::Health:
		Combat->Heal(35.f * Strength);
		Title = TEXT("HEALTH RESTORED");
		Detail = FString::Printf(TEXT("+%.0f health"), 35.f * Strength);
		break;
	case ENagaraPickupType::AstraCharge:
		Combat->ReduceAstraCooldown(1000.f);
		Combat->AddAstraEnergy(Combat->GetMaxAstraEnergy()); // the four Astras also need energy
		Title = TEXT("ASTRA CHARGED");
		Detail = TEXT("Astra is ready");
		break;
	case ENagaraPickupType::Might:
		Combat->DamageMultiplier += 0.15f * Strength;
		Title = TEXT("MIGHT");
		Detail = FString::Printf(TEXT("+%.0f%% damage until the loop resets"), 15.f * Strength);
		BuffName = TEXT("Might");
		break;
	case ENagaraPickupType::Swiftness:
		Combat->SpeedMultiplier += 0.08f * Strength;
		Title = TEXT("SWIFTNESS");
		Detail = FString::Printf(TEXT("+%.0f%% speed until the loop resets"), 8.f * Strength);
		BuffName = TEXT("Swiftness");
		break;
	case ENagaraPickupType::Ward:
		Combat->DamageTakenMultiplier *= bRare ? 0.78f : 0.88f;
		Title = TEXT("WARD");
		Detail = FString::Printf(TEXT("-%d%% damage taken until the loop resets"), bRare ? 22 : 12);
		BuffName = TEXT("Ward");
		break;
	default:
		break; // the items are handled above
	}
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(FText::FromString(Title), FText::FromString(Detail), 2.f);
	}
	if (!BuffName.IsEmpty())
	{
		if (UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr)
		{
			Run->AddBuff(BuffName);
			if (bRare) { Run->AddBuff(BuffName); }
		}
	}
	UE_LOG(LogNagaraPickup, Display, TEXT("NAGARA_RUN pickup %s%s collected"), *Title, bRare ? TEXT(" (rare)") : TEXT(""));
	Destroy();
}
