// NAGARA - a dropped piece of gear (see NagaraLootDrop.h).

#include "NagaraLootDrop.h"
#include "NagaraCombatComponent.h"
#include "NagaraProfileSave.h"
#include "NagaraRouteSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraLoot, Log, All);

namespace
{
	/** Beam brightness by tier: a common drop is a faint glint, a legendary one a pillar you see across the valley
	 *  (Common, Magic, Rare, Legendary, Set; 2026-11-30 round 2: commons were as bright as rares) */
	float LootBeamIntensity(ENagaraGearTier T)
	{
		static const float I[] = { 0.3f, 0.75f, 1.0f, 1.3f, 1.2f };   // round 4: bright emissive tone-maps to white; height and pulse carry the rank
		return I[FMath::Clamp(int32(T), 0, 4)];
	}

	/** Beam height (cm) by tier, same order */
	float LootBeamHeight(ENagaraGearTier T)
	{
		static const float H[] = { 220.f, 450.f, 900.f, 1600.f, 1300.f };
		return H[FMath::Clamp(int32(T), 0, 4)];
	}
}

ANagaraLootDrop::ANagaraLootDrop()
{
	PrimaryActorTick.bCanEverTick = true;
	DropSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Loot/S_Loot_Drop.S_Loot_Drop")));
	LegendarySound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Loot/S_Loot_Legendary.S_Loot_Legendary")));
	PickupSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Loot/S_Loot_Pickup.S_Loot_Pickup")));
	TierPitch = { 0.80f, 1.00f, 1.12f, 1.26f, 1.19f };
	TierVolume = { 0.35f, 0.55f, 0.80f, 1.00f, 1.00f };
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamBase(TEXT("/Game/World/Loot/M_LootBeam.M_LootBeam"));

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetSphereRadius(120.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);
	RootComponent = Trigger;

	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Trigger);
	Beam->SetStaticMesh(Cylinder.Object);
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
	Beam->SetCanEverAffectNavigation(false);
	if (BeamBase.Object) { Beam->SetMaterial(0, BeamBase.Object); }

	Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
	Core->SetupAttachment(Trigger);
	Core->SetStaticMesh(Sphere.Object);
	Core->SetRelativeScale3D(FVector(0.28f));
	Core->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Core->SetCastShadow(false);
	Core->SetCanEverAffectNavigation(false);
	if (BeamBase.Object) { Core->SetMaterial(0, BeamBase.Object); }

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Trigger);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Glow->SetAttenuationRadius(500.f);
	Glow->SetCastShadows(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Trigger);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(26.f);
}

bool ANagaraLootDrop::AreSoundsReady()
{
	const ANagaraLootDrop* D = GetDefault<ANagaraLootDrop>();
	return D->DropSound.LoadSynchronous() && D->LegendarySound.LoadSynchronous() && D->PickupSound.LoadSynchronous();
}

FString ANagaraLootDrop::DisplayName(const FNagaraGearItem& I)
{
	return NagaraLoot::ItemName(I);
}

FString ANagaraLootDrop::Summary(const FNagaraGearItem& I)
{
	FString S;
	for (const FNagaraAffixRoll& R : I.Main)
	{
		S += FString::Printf(TEXT("%s%s"), S.IsEmpty() ? TEXT("") : TEXT("   "), *NagaraLoot::FormatAffix(R.Affix, R.Value));
	}
	if (I.Affixes.Num() > 0)
	{
		S += FString::Printf(TEXT("   |   %d %s"), I.Affixes.Num(), I.Affixes.Num() == 1 ? TEXT("AFFIX") : TEXT("AFFIXES"));
	}
	return S;
}

void ANagaraLootDrop::InitItem(const FNagaraGearItem& InItem, bool bAnnounce)
{
	Item = InItem;
	BeamColour = NagaraLoot::TierColour(Item.Tier);
	const float Intensity = LootBeamIntensity(Item.Tier);
	BeamMat = Beam->CreateDynamicMaterialInstance(0);
	if (BeamMat)
	{
		BeamMat->SetVectorParameterValue(TEXT("Color"), BeamColour);
		BeamMat->SetScalarParameterValue(TEXT("Intensity"), Intensity);
	}
	CoreMat = Core->CreateDynamicMaterialInstance(0);
	if (CoreMat)
	{
		CoreMat->SetVectorParameterValue(TEXT("Color"), BeamColour);
		CoreMat->SetScalarParameterValue(TEXT("Intensity"), Intensity * 2.f);
	}
	Glow->SetLightColor(BeamColour);
	Glow->SetIntensity(1500.f * Intensity);
	Label->SetText(FText::FromString(DisplayName(Item)));
	Label->SetTextRenderColor(BeamColour.ToFColor(true));
	// rarer drops stand taller, and the best ones pulse and carry a bigger core
	BeamHeight = LootBeamHeight(Item.Tier);
	bPulse = Item.Tier == ENagaraGearTier::Legendary || Item.Tier == ENagaraGearTier::Set;
	BaseGlow = 1500.f * Intensity;
	Core->SetRelativeScale3D(FVector(bPulse ? 0.42f : (Item.Tier == ENagaraGearTier::Common ? 0.18f : 0.28f)));
	Label->SetWorldSize(Item.Tier >= ENagaraGearTier::Rare ? 32.f : 22.f);
	// the drop rings: higher and louder the rarer it is
	const int32 T = FMath::Clamp(int32(Item.Tier), 0, 4);
	if (USoundBase* Glint = DropSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Glint, GetActorLocation(), TierVolume.IsValidIndex(T) ? TierVolume[T] : 1.f,
			TierPitch.IsValidIndex(T) ? TierPitch[T] : 1.f);
	}
	// the best drops announce themselves (no slow motion here: finishers own the global time dilation)
	if (bPulse && bAnnounce)
	{
		if (USoundBase* Swell = LegendarySound.LoadSynchronous())
		{
			UGameplayStatics::PlaySound2D(this, Swell);
		}
		if (UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr)
		{
			Route->ShowBanner(Item.Tier == ENagaraGearTier::Set ? NSLOCTEXT("NagaraLoot", "SetFell", "A SET PIECE FELL")
				: NSLOCTEXT("NagaraLoot", "LegendaryFell", "A LEGENDARY FELL"), FText::FromString(DisplayName(Item)), 3.f);
		}
	}
}

void ANagaraLootDrop::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraLootDrop::OnTriggerOverlap);
	Beam->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.01f));
}

void ANagaraLootDrop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	// the beam rises out of the ground, then breathes a little
	const float Rise = FMath::Clamp(Age / FMath::Max(RiseTime, 0.05f), 0.f, 1.f);
	const float Ease = 1.f - FMath::Square(1.f - Rise);
	const float H = FMath::Max(1.f, BeamHeight * Ease);
	const float Breath = 1.f + 0.08f * FMath::Sin(Age * 2.2f);
	Beam->SetRelativeScale3D(FVector(0.12f * Breath, 0.12f * Breath, H / 100.f));
	Beam->SetRelativeLocation(FVector(0.f, 0.f, H * 0.5f));
	Core->SetRelativeLocation(FVector(0.f, 0.f, 40.f + 8.f * FMath::Sin(Age * 2.6f)));
	if (bPulse)
	{
		Glow->SetIntensity(BaseGlow * (1.f + 0.45f * FMath::Sin(Age * 3.2f)));
	}
	// the name turns to face the camera
	if (const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (PC->PlayerCameraManager)
		{
			const FVector To = PC->PlayerCameraManager->GetCameraLocation() - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
		}
	}
}

void ANagaraLootDrop::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bTaken || !OtherActor || !OtherActor->ActorHasTag(TEXT("Player")))
	{
		return;
	}
	const UNagaraCombatComponent* Combat = OtherActor->FindComponentByClass<UNagaraCombatComponent>();
	if (!Combat || !Combat->IsAlive())
	{
		return;
	}
	UNagaraProfileSubsystem* Profiles = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>() : nullptr;
	UNagaraProfileSave* Profile = Profiles ? Profiles->GetProfile() : nullptr;
	UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr;
	if (!Profile || !NagaraProfile::AddToBag(*Profile, Item))
	{
		if (Route) { Route->ShowBanner(NSLOCTEXT("NagaraLoot", "BagFull", "BAG FULL"), FText::FromString(DisplayName(Item)), 2.f); }
		return;
	}
	bTaken = true;
	Profiles->Save();
	if (USoundBase* Blip = PickupSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(this, Blip);
	}
	if (Route) { Route->ShowBanner(FText::FromString(DisplayName(Item)), FText::FromString(Summary(Item)), 2.5f); }
	UE_LOG(LogNagaraLoot, Display, TEXT("NAGARA_LOOT picked up %s (id %d, item level %d), bag %d"), *DisplayName(Item), Item.Id, Item.ItemLevel,
		Profile->Bag.Num());
	Destroy();
}
