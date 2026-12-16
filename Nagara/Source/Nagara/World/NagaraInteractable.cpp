// NAGARA - interactable actor implementation.

#include "NagaraInteractable.h"
#include "Nagara.h"
#include "NagaraNpcAnimInstance.h"
#include "NagaraBoonScreen.h"
#include "NagaraBoonOffer.h"
#include "NagaraGearScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCLI.h"
#include "NagaraCombatComponent.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "NagaraStoryTypes.h"
#include "NagaraUIManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

ANagaraInteractable::ANagaraInteractable()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	RootComponent = Trigger;
	Trigger->SetSphereRadius(InteractRadius);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	if (CylFinder.Succeeded())
	{
		Visual->SetStaticMesh(CylFinder.Object);
		Visual->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.6f));
		Visual->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	}

	Beacon = CreateDefaultSubobject<UPointLightComponent>(TEXT("Beacon"));
	Beacon->SetupAttachment(RootComponent);
	Beacon->SetRelativeLocation(FVector(0.f, 0.f, 165.f));
	Beacon->SetLightColor(FLinearColor(1.f, 0.78f, 0.25f));
	Beacon->SetIntensity(2400.f);
	Beacon->SetAttenuationRadius(380.f);
	Beacon->SetCastShadows(false);

	NpcVisual = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NpcVisual"));
	NpcVisual->SetupAttachment(RootComponent);
	NpcVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NpcVisual->SetVisibility(false);
}

void ANagaraInteractable::SetVisualMeshAndColor(UStaticMesh* Mesh, const FLinearColor& LightColor, float ScaleZ)
{
	if (Mesh && Visual)
	{
		Visual->SetStaticMesh(Mesh);
		Visual->SetRelativeScale3D(FVector(0.6f, 0.6f, ScaleZ));
		Visual->SetRelativeLocation(FVector(0.f, 0.f, 50.f * ScaleZ));
	}
	if (Beacon)
	{
		Beacon->SetLightColor(LightColor);
	}
}

void ANagaraInteractable::SetVillager(const TCHAR* Who)
{
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/World/Places/Villagers/SKM_%s"), Who));
	if (!Mesh)
	{
		UE_LOG(LogNagara, Warning, TEXT("Villager %s has no body: a mannequin stands in"), Who);
		Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"));
	}
	SetNpcCharacter(Mesh, LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")), nullptr);
}

void ANagaraInteractable::SetNpcCharacter(USkeletalMesh* Mesh, UAnimationAsset* IdleAnim, UMaterialInterface* BodyMat)
{
	if (!NpcVisual || !Mesh)
	{
		return;
	}
	if (Visual)
	{
		Visual->SetVisibility(false);
	}
	NpcVisual->SetSkeletalMeshAsset(Mesh);
	if (BodyMat)
	{
		for (int32 Slot = 0; Slot < NpcVisual->GetNumMaterials(); ++Slot)
		{
			NpcVisual->SetMaterial(Slot, BodyMat);
		}
	}
	NpcVisual->SetRelativeScale3D(FVector(1.0f));
	NpcVisual->SetRelativeLocation(FVector::ZeroVector);
	NpcVisual->SetVisibility(true);
	if (Beacon)
	{
		Beacon->SetIntensity(0.f);
		Beacon->SetVisibility(false);
	}
	if (IdleAnim)
	{
		const bool bCaptive = InteractId.ToString().StartsWith(TEXT("SideMissionCaptive_"));
		if (bCaptive || InteractId == TEXT("M1_TorvanBoon") || InteractId == TEXT("M1_MarenNPC"))
		{
			// The mannequin's +Y faces the authored approach (+X). The rescue
			// camp has no authored heading, so face the approach at spawn only.
			float Yaw = -90.f;
			if (bCaptive)
			{
				if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
				{
					const FVector Local = GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
					Yaw += float(Local.Rotation().Yaw);
				}
			}
			NpcVisual->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
			NpcVisual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			// Save the phase on the component so deferred spawning and later
			// animation reinitialization both restore the same looping sequence.
			FSingleAnimationPlayData& Idle = NpcVisual->AnimationData;
			Idle.AnimToPlay = IdleAnim;
			Idle.SavedPosition = IdleAnim->GetPlayLength() * (bCaptive ? 0.37f : Kind == ENagaraInteractKind::Talk ? 0.71f : 0.11f);
			Idle.SavedPlayRate = bCaptive ? 1.08f : Kind == ENagaraInteractKind::Talk ? 1.01f : 0.91f;
			NpcVisual->SetAnimInstanceClass(UNagaraNpcAnimInstance::StaticClass());
			return;
		}
		NpcVisual->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		NpcVisual->SetAnimation(IdleAnim);
		NpcVisual->Play(true);
	}
}

void ANagaraInteractable::BeginPlay()
{
	Super::BeginPlay();
	Trigger->SetSphereRadius(InteractRadius);
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANagaraInteractable::OnOverlapBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &ANagaraInteractable::OnOverlapEnd);

	if (Visual && (!NpcVisual || !NpcVisual->IsVisible()))
	{
		const TCHAR* MatPath = TEXT("/Game/World/Materials/MI_Forest_RuinStone");
		switch (Kind)
		{
		case ENagaraInteractKind::HealCamp:
			// Ember Hearth uses AddAmberFlame + stone ring geometry directly; keep cylinder base hidden so no white bloom cube appears
			Visual->SetVisibility(false);
			return;
		case ENagaraInteractKind::OfferBoon:
			if (bRunShrine)
			{
				// marker: the small glowing shrine cluster already used round the skeleton shrine (PLACEHOLDER); its own material stays
				if (UStaticMesh* Marker = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/World/POI/SM_Shrine_Prop_FungiCluster/SM_Shrine_Prop_FungiCluster.SM_Shrine_Prop_FungiCluster")))
				{
					Visual->SetStaticMesh(Marker);
					Visual->SetRelativeScale3D(FVector(1.4f));
					Visual->SetRelativeLocation(FVector::ZeroVector);
					return;
				}
			}
			MatPath = TEXT("/Game/Physics/Materials/MI_Nagara_Gold");
			Visual->SetRelativeScale3D(FVector(0.48f, 0.48f, 1.25f));
			Visual->SetRelativeLocation(FVector(0.f, 0.f, 62.f));
			break;
		case ENagaraInteractKind::OpenStash:
			// PLACEHOLDER chest: a low gold box until a modelled chest exists
			MatPath = TEXT("/Game/Physics/Materials/MI_Nagara_Gold");
			Visual->SetRelativeScale3D(FVector(1.1f, 0.7f, 0.6f));
			Visual->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
			break;
		case ENagaraInteractKind::TravelMap:
			MatPath = TEXT("/Game/Combat/Materials/MI_Astra_Barrier");
			Visual->SetRelativeScale3D(FVector(0.15f, 0.15f, 0.15f));
			Visual->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
			break;
		default:
			Visual->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.35f));
			Visual->SetRelativeLocation(FVector(0.f, 0.f, 67.f));
			break;
		}
		if (UMaterialInterface* StyledMat = LoadObject<UMaterialInterface>(nullptr, MatPath))
		{
			Visual->SetMaterial(0, StyledMat);
		}
	}
}

void ANagaraInteractable::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(OtherActor))
	{
		Hero->RegisterNearbyInteractable(this);
	}
}

void ANagaraInteractable::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(OtherActor))
	{
		Hero->UnregisterNearbyInteractable(this);
	}
}

void ANagaraInteractable::Interact(ANagaraCharacter* Hero)
{
	if (!Hero || !CanInteractNow())
	{
		return;
	}
	if (UNagaraNpcAnimInstance* Npc = Cast<UNagaraNpcAnimInstance>(NpcVisual->GetAnimInstance()))
	{
		Npc->ReactToHero();
	}

	UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr;
	UNagaraCombatComponent* Combat = Hero->GetCombat();
	APlayerController* PC = Cast<APlayerController>(Hero->GetController());

	if (Story)
	{
		if (!FlagToMark.IsNone()) { Story->MarkFlag(FlagToMark); }
		if (!SurvivorToReunite.IsNone())
		{
			Story->ReuniteSurvivor(SurvivorToReunite);
			if (Combat) { Combat->RefreshWornGear(); }
		}
	}
	if (Route)
	{
		if (!DialogueLine.IsEmpty())
		{
			Route->ShowWhisper(SpeakerName, DialogueLine, 5.f);
		}
		if (!FollowupObjective.IsEmpty())
		{
			Route->SetObjective(FollowupObjective);
			if (Story) { Story->SetStoredObjective(FollowupObjective); }
		}
		if (bUpdateGuideTarget)
		{
			Route->SetGuideTarget(GuideTarget, true);
		}
	}

	switch (Kind)
	{
	case ENagaraInteractKind::HealCamp:
		if (Combat)
		{
			Combat->Heal(Combat->GetMaxHP());
			Combat->AddAstraEnergy(Combat->GetMaxAstraEnergy());
			Combat->SetFeedback(TEXT("RESTED AT EMBER CAMP"), FLinearColor(0.25f, 1.f, 0.55f));
		}
		break;

	case ENagaraInteractKind::OfferBoon:
		if (bRunShrine)
		{
			// open world: seeded from the run seed, once per run; nothing is spent if another screen is open
			if (!NagaraBoonOffer::OfferOpening(Hero)) { return; }
			bConsumed = true;
			if (Beacon) { Beacon->SetIntensity(400.f); }
			Hero->UnregisterNearbyInteractable(this);
			return;
		}
		if (!bBoonGranted && Combat)
		{
			bBoonGranted = true;
			FRandomStream Rng(int32(GetTypeHash(InteractId) & 0x7fffffff) + 77);
			TArray<FName> Draft = NagaraBoonRules::RollDraft(NagaraBoonRules::DefaultPool(), Combat->GetActiveBoons(), bEliteBoonPool, Rng, 3);
			if (Draft.Num() > 0)
			{
				if (NagaraCLI::IsAutomatedCheck() || !PC)
				{
					Combat->ApplyBoon(Draft[0]);
					if (Story && Story->IsStoryActive()) { Story->AddStoryBoon(Draft[0]); }
				}
				else
				{
					UNagaraBoonScreen::OpenDraft(PC, Draft, SpeakerName.IsEmpty() ? PromptLabel : SpeakerName, Story && Story->IsStoryActive());
				}
			}
		}
		break;

	case ENagaraInteractKind::TravelMap:
		if (!DestinationMap.IsEmpty() && FPackageName::DoesPackageExist(DestinationMap))
		{
			if (Story && Story->IsStoryActive())
			{
				Story->SetMissionProgress(DestinationMission, 0);
			}
			if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->ClearAll(true); }
			UGameplayStatics::OpenLevel(this, FName(*DestinationMap));
		}
		break;

	case ENagaraInteractKind::OpenStash:
		// scripted checks open it too, with the game left running
		UNagaraGearScreen::OpenStash(PC, !NagaraCLI::IsAutomatedCheck());
		break;

	default:
		break;
	}

	if (!bReusable)
	{
		bConsumed = true;
		if (Beacon) { Beacon->SetIntensity(400.f); }
		Hero->UnregisterNearbyInteractable(this);
	}
}
