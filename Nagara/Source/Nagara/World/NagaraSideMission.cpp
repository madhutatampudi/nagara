// NAGARA - world 1's playable side missions (see the header). Every text below is PLACEHOLDER functional text, not lore.

#include "NagaraSideMission.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraCombatTypes.h"
#include "NagaraEnemy.h"
#include "NagaraInteractable.h"
#include "NagaraLootDrop.h"
#include "NagaraMapGenerator.h"
#include "NagaraProfileSave.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraTerrainActor.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraMission, Log, All);

namespace
{
	float MissionFlatDist(const FVector& A, const FVector& B) { return FVector::Dist2D(A, B); }
}

ANagaraSideMission::ANagaraSideMission()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ANagaraSideMission::SpawnAll(ANagaraMapGenerator* Gen)
{
	UWorld* World = Gen ? Gen->GetWorld() : nullptr;
	ANagaraTerrain* TerrainActor = Gen ? Gen->GetTerrain() : nullptr;
	if (!World || !TerrainActor || Gen->GetMissionSites().Num() == 0)
	{
		return;
	}
	int32 Count = 0;
	for (const FNagaraMissionSite& S : Gen->GetMissionSites())
	{
		if (!NagaraSideMission::IsPlayable(S.Kind))
		{
			continue;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ANagaraSideMission* M = World->SpawnActor<ANagaraSideMission>(ANagaraSideMission::StaticClass(), FTransform::Identity, Params))
		{
			M->Setup(S, TerrainActor, Gen->RaiderClass, Gen->LootTuning);
			++Count;
		}
	}
	UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION spawned %d side missions"), Count);
	if (FParse::Param(FCommandLine::Get(), TEXT("NagaraMissionCheck")))
	{
		World->SpawnActor<ANagaraSideMissionCheck>();
	}
}

void ANagaraSideMission::Setup(const FNagaraMissionSite& InSite, ANagaraTerrain* InTerrain, TSubclassOf<ANagaraEnemy> InRaiderClass, const FNagaraLootTuning& InTuning)
{
	Site = InSite;
	Terrain = InTerrain;
	RaiderClass = InRaiderClass;
	LootTuning = InTuning;
	auto Ground = [&](const FVector2D& Local)
	{
		FVector P = InTerrain->ToWorld(Local, 0.f);
		P.Z = InTerrain->GroundZAt(P);
		return P;
	};
	SiteWorld = Ground(Site.Local);
	ClueWorld = Ground(Site.ClueLocal);
	SetActorLocation(SiteWorld);
	UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION %s at %s"), NagaraMissions::KindName(Site.Kind), *SiteWorld.ToCompactString());
}

void ANagaraSideMission::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Reason == EEndPlayReason::Destroyed)
	{
		DestroyEnemies();
	}
	Super::EndPlay(Reason);
}

// ------------------------------------------------------------------ places

FVector ANagaraSideMission::ApproachPoint() const
{
	return Site.Kind == ENagaraMissionKind::CacheHunt ? ClueWorld : SiteWorld + FVector(-3500.f, 0.f, 0.f);
}

FVector ANagaraSideMission::EntryPoint() const
{
	return Site.Kind == ENagaraMissionKind::CacheHunt ? SiteWorld : SiteWorld + FVector(-300.f, 0.f, 0.f);
}

void ANagaraSideMission::PlaceHero(ANagaraCharacter* Hero, const FVector& At) const
{
	if (!Hero || !Terrain.IsValid())
	{
		return;
	}
	Hero->GetCharacterMovement()->StopMovementImmediately();
	FVector P = At;
	Terrain->UpdateAround(At);   // stream the ground in at once, as the map check's teleport does
	P.Z = Terrain->GroundZAt(At) + Hero->GetSimpleCollisionHalfHeight() + 10.f;
	Hero->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
}

FVector ANagaraSideMission::GroundAround(float Radius, float AngleDeg) const
{
	const float A = FMath::DegreesToRadians(AngleDeg);
	FVector P = SiteWorld + FVector(FMath::Cos(A) * Radius, FMath::Sin(A) * Radius, 0.f);
	if (Terrain.IsValid())
	{
		P.Z = Terrain->GroundZAt(P);
	}
	return P;
}

// ------------------------------------------------------------------ state machine

bool ANagaraSideMission::Apply(ENagaraSideMissionEvent Event)
{
	const ENagaraSideMissionState Old = State;
	State = NagaraSideMission::Next(State, Event);
	if (State == Old)
	{
		return false;
	}
	UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION %s %s -> %s"), NagaraMissions::KindName(Site.Kind),
		NagaraSideMission::StateName(Old), NagaraSideMission::StateName(State));
	OnEntered(State);
	return true;
}

void ANagaraSideMission::OnEntered(ENagaraSideMissionState NewState)
{
	const UWorld* World = GetWorld();
	switch (NewState)
	{
	case ENagaraSideMissionState::Found:
		if (Site.Kind == ENagaraMissionKind::CacheHunt)
		{
			Announce(NSLOCTEXT("NagaraMission", "CacheTitle", "CLUE"), NSLOCTEXT("NagaraMission", "CacheFound", "Search near the stone"));   // PLACEHOLDER
		}
		break;
	case ENagaraSideMissionState::Active:
		BeginActive();
		break;
	case ENagaraSideMissionState::Done:
		HideRing();
		GiveReward();
		if (UNagaraRouteSubsystem* Route = World ? World->GetSubsystem<UNagaraRouteSubsystem>() : nullptr)
		{
			Route->ForestMissionDone(Site.Kind, bQuiet);
		}
		Announce(NSLOCTEXT("NagaraMission", "DoneTitle", "MISSION COMPLETE"), NSLOCTEXT("NagaraMission", "DoneSub", "Reward dropped"));   // PLACEHOLDER
		RestoreObjectiveLine();
		SetActorTickEnabled(false);
		break;
	case ENagaraSideMissionState::Failed:
		HideRing();
		RestoreObjectiveLine();
		DestroyEnemies();
		FailedAt = World ? World->GetTimeSeconds() : 0.0;
		Announce(NSLOCTEXT("NagaraMission", "FailTitle", "TRIAL FAILED"), NSLOCTEXT("NagaraMission", "FailSub", "Return to the circle"));   // PLACEHOLDER
		break;
	default:
		break;
	}
}

bool ANagaraSideMission::CanStart() const
{
	return Site.Kind == ENagaraMissionKind::CacheHunt || (RaiderClass && Terrain.IsValid());
}

void ANagaraSideMission::StartNow()
{
	if (!CanStart())
	{
		return;
	}
	// a cache has no fight: walking onto it starts it and finishes it
	if (Apply(ENagaraSideMissionEvent::Start) && Site.Kind == ENagaraMissionKind::CacheHunt)
	{
		Apply(ENagaraSideMissionEvent::Complete);
	}
}

void ANagaraSideMission::ForceStart()
{
	Apply(ENagaraSideMissionEvent::Discover);
	StartNow();
}

void ANagaraSideMission::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Hero)
	{
		return;
	}
	switch (State)
	{
	case ENagaraSideMissionState::Hidden: TickHidden(Hero); break;
	case ENagaraSideMissionState::Found: TickFound(Hero); break;
	case ENagaraSideMissionState::Active: TickActive(Hero, DeltaSeconds); break;
	case ENagaraSideMissionState::Failed:
		if (GetWorld()->GetTimeSeconds() - FailedAt > 2.0)
		{
			Apply(ENagaraSideMissionEvent::Retry);
		}
		break;
	default: break;
	}
}

void ANagaraSideMission::TickHidden(const ANagaraCharacter* Hero)
{
	const FVector P = Hero->GetActorLocation();
	const bool bCache = Site.Kind == ENagaraMissionKind::CacheHunt;
	// a cache is found at its clue stone; the others from far off
	if (bCache ? NagaraSideMission::InRadius(MissionFlatDist(P, ClueWorld), NagaraSideMission::ClueRadius)
		: NagaraSideMission::InRadius(MissionFlatDist(P, SiteWorld), NagaraSideMission::DiscoverRadius))
	{
		Apply(ENagaraSideMissionEvent::Discover);
	}
}

void ANagaraSideMission::TickFound(const ANagaraCharacter* Hero)
{
	if (NagaraSideMission::InRadius(MissionFlatDist(Hero->GetActorLocation(), SiteWorld), NagaraSideMission::StartRadius(Site.Kind)))
	{
		StartNow();
	}
}

// ------------------------------------------------------------------ playing

ANagaraEnemy* ANagaraSideMission::SpawnRaider(const FVector& Ground, bool bElite, bool bAsleep, float Yaw)
{
	UWorld* World = GetWorld();
	if (!World || !RaiderClass)
	{
		return nullptr;
	}
	const float Scale = bElite ? 1.25f : 1.f;
	const FTransform Xf(FRotator(0.f, Yaw, 0.f), Ground + FVector(0.f, 0.f, 100.f * Scale + 5.f), FVector(Scale));
	ANagaraEnemy* E = World->SpawnActorDeferred<ANagaraEnemy>(RaiderClass, Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!E)
	{
		return nullptr;
	}
	E->bPassive = bAsleep;
	if (bElite)
	{
		// the bounty's target: elite, about three times a raider's health (design 04, section 2)
		E->ConfigureStats(270.f, 19.f, 29.f);
		E->ApplyEliteTuning();
	}
	else
	{
		E->ConfigureStats(90.f, 12.f, 20.f);
	}
	E->FinishSpawning(Xf);
	Enemies.Add(E);
	return E;
}

void ANagaraSideMission::BeginActive()
{
	Wave = 0;
	OutsideTime = 0.f;
	RaidersWoken = 0;
	bQuiet = false;
	DestroyEnemies();
	switch (Site.Kind)
	{
	case ENagaraMissionKind::Bounty:
		SpawnBounty();
		Announce(NSLOCTEXT("NagaraMission", "BountyTitle", "BOUNTY"), NSLOCTEXT("NagaraMission", "BountySub", "Defeat the bounty target"));   // PLACEHOLDER
		SetObjectiveLine(NSLOCTEXT("NagaraMission", "BountyObj", "Defeat the bounty target"));
		break;
	case ENagaraMissionKind::ShrineTrial:
		SpawnWave(0);
		Announce(NSLOCTEXT("NagaraMission", "ShrineTitle", "SHRINE TRIAL"), NSLOCTEXT("NagaraMission", "ShrineSub", "Hold the circle"));   // PLACEHOLDER
		break;
	case ENagaraMissionKind::Rescue:
		SpawnRescueCamp();
		Announce(NSLOCTEXT("NagaraMission", "RescueTitle", "RESCUE"), NSLOCTEXT("NagaraMission", "RescueSub", "Free the prisoner"));   // PLACEHOLDER
		SetObjectiveLine(NSLOCTEXT("NagaraMission", "RescueObj", "Free the prisoner"));
		break;
	default:
		break;
	}
}

void ANagaraSideMission::SpawnBounty()
{
	// the target stands in the middle, its guards round it
	SpawnRaider(GroundAround(500.f, 0.f), true, false, 180.f);
	for (int32 i = 0; i < NagaraSideMission::BountyGuards; ++i)
	{
		const float Angle = 90.f + 120.f * i;
		SpawnRaider(GroundAround(850.f, Angle), false, false, Angle + 180.f);
	}
}

void ANagaraSideMission::SpawnWave(int32 InWave)
{
	Wave = InWave;
	DestroyEnemies();
	const float Ring = NagaraSideMission::ShrineRingRadius(InWave);
	ShowRing(Ring);
	const int32 N = NagaraSideMission::ShrineWaveSize(InWave);
	for (int32 i = 0; i < N; ++i)
	{
		const float Angle = 360.f * i / N + 30.f * InWave;
		SpawnRaider(GroundAround(Ring * 0.7f, Angle), false, false, Angle + 180.f);
	}
	if (NagaraSideMission::ShrineWaveHasElite(InWave))
	{
		SpawnRaider(GroundAround(Ring * 0.4f, 15.f), true, false, 195.f);
	}
	SetObjectiveLine(FText::Format(NSLOCTEXT("NagaraMission", "ShrineObj", "Defeat wave {0} of {1}: stay in the ring"),   // PLACEHOLDER
		FText::AsNumber(InWave + 1), FText::AsNumber(NagaraSideMission::ShrineWaves)));
}

void ANagaraSideMission::ShowRing(float Radius)
{
	// one instanced component of flat cube segments, each set on the ground under it so the ring follows uneven land
	if (!RingMarks)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Cube)
		{
			return;
		}
		RingMarks = NewObject<UInstancedStaticMeshComponent>(this, TEXT("RingMarks"));
		RingMarks->SetStaticMesh(Cube);
		if (UMaterialInterface* Gold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Combat/Materials/MI_Astra_Gold"), nullptr, LOAD_NoWarn))
		{
			RingMarks->SetMaterial(0, Gold);
		}
		RingMarks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RingMarks->SetGenerateOverlapEvents(false);
		RingMarks->SetCastShadow(false);
		RingMarks->SetMobility(EComponentMobility::Movable);
		RingMarks->SetupAttachment(RootComponent);
		RingMarks->RegisterComponent();
	}
	RingMarks->ClearInstances();
	constexpr int32 Segments = 72;
	const float Step = 2.f * UE_PI * Radius / Segments;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float Deg = 360.f * i / Segments;
		FVector P = GroundAround(Radius, Deg);
		P.Z += 12.f;
		// tilt each piece along the slope between its two neighbours' ground points
		const FVector A = GroundAround(Radius, Deg - 360.f / Segments);
		const FVector B = GroundAround(Radius, Deg + 360.f / Segments);
		const FRotator Rot = (B - A).Rotation();
		RingMarks->AddInstance(FTransform(Rot, P, FVector(Step * 1.1f / 100.f, 0.35f, 0.04f)), true);
	}
}

void ANagaraSideMission::HideRing()
{
	if (RingMarks)
	{
		RingMarks->ClearInstances();
	}
}

void ANagaraSideMission::SpawnRescueCamp()
{
	UWorld* World = GetWorld();
	// the captive stands in the middle; the camp sleeps 12 m away, beyond the raiders' wake radius
	if (World)
	{
		const FTransform Xf(FRotator::ZeroRotator, SiteWorld);
		if (ANagaraInteractable* C = World->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			C->InteractId = FName(*FString::Printf(TEXT("SideMissionCaptive_%d"), int32(GetUniqueID())));
			C->Kind = ENagaraInteractKind::Talk;
			C->PromptLabel = NSLOCTEXT("NagaraMission", "FreePrompt", "Free the prisoner");   // PLACEHOLDER
			C->bReusable = false;
			C->InteractRadius = NagaraSideMission::FreeRadius;
			// an existing Manny stands in for the captive (no bound or kneeling clip exists in the project: idle only)
			if (USkeletalMesh* Manny = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")))
			{
				C->SetNpcCharacter(Manny, LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")), nullptr);
			}
			C->FinishSpawning(Xf);
			Captive = C;
		}
	}
	for (int32 i = 0; i < 3; ++i)
	{
		const float Angle = 60.f + 120.f * i;
		SpawnRaider(GroundAround(1200.f, Angle), false, true, Angle + 180.f);
	}
}

void ANagaraSideMission::TickActive(const ANagaraCharacter* Hero, float DeltaSeconds)
{
	const FVector P = Hero->GetActorLocation();
	switch (Site.Kind)
	{
	case ENagaraMissionKind::Bounty:
		// an empty list means nothing could be spawned: no fight, so no reward
		if (Enemies.Num() > 0 && CountAlive() == 0)
		{
			Apply(ENagaraSideMissionEvent::Complete);
		}
		break;
	case ENagaraMissionKind::ShrineTrial:
	{
		const float Ring = NagaraSideMission::ShrineRingRadius(Wave);
		OutsideTime = NagaraSideMission::ShrineOutsideTime(OutsideTime, DeltaSeconds, MissionFlatDist(P, SiteWorld) > Ring);
		if (NagaraSideMission::ShrineLeaveFails(OutsideTime))
		{
			Apply(ENagaraSideMissionEvent::Fail);
		}
		else if (Enemies.Num() > 0 && CountAlive() == 0)
		{
			if (Wave + 1 >= NagaraSideMission::ShrineWaves)
			{
				Apply(ENagaraSideMissionEvent::Complete);
			}
			else
			{
				SpawnWave(Wave + 1);
			}
		}
		break;
	}
	case ENagaraMissionKind::Rescue:
		for (ANagaraEnemy* E : Enemies)
		{
			if (IsValid(E) && E->IsCombatAlive() && E->bPassive && NagaraSideMission::InRadius(MissionFlatDist(P, E->GetActorLocation()), NagaraSideMission::RaiderWakeRadius))
			{
				E->SetPassive(false);
				++RaidersWoken;
			}
		}
		if (Captive && !Captive->CanInteractNow())
		{
			bQuiet = NagaraSideMission::IsQuiet(RaidersWoken);
			Apply(ENagaraSideMissionEvent::Complete);
		}
		break;
	default:
		break;
	}
}

int32 ANagaraSideMission::CountAlive() const
{
	int32 Alive = 0;
	for (const ANagaraEnemy* E : Enemies)
	{
		if (IsValid(E) && E->IsCombatAlive())
		{
			++Alive;
		}
	}
	return Alive;
}

void ANagaraSideMission::KillEnemies(AActor* By)
{
	for (ANagaraEnemy* E : Enemies)
	{
		if (IsValid(E) && E->IsCombatAlive())
		{
			FNagaraHit Kill;
			Kill.Damage = 99999.f;
			Kill.bGuardBreak = true;
			Kill.bUnblockable = true;
			Kill.Instigator = By;
			Kill.Origin = By ? By->GetActorLocation() : E->GetActorLocation();
			Kill.ImpactPoint = E->GetActorLocation();
			E->ReceiveCombatHit(Kill);
		}
	}
}

void ANagaraSideMission::DestroyEnemies()
{
	for (ANagaraEnemy* E : Enemies)
	{
		if (IsValid(E) && E->IsCombatAlive())
		{
			E->Destroy();
		}
	}
	Enemies.Reset();
}

// ------------------------------------------------------------------ reward and HUD

void ANagaraSideMission::GiveReward()
{
	UGameInstance* GI = GetGameInstance();
	UNagaraProfileSubsystem* Profiles = GI ? GI->GetSubsystem<UNagaraProfileSubsystem>() : nullptr;
	UNagaraProfileSave* Profile = Profiles ? Profiles->GetProfile() : nullptr;
	if (!Profile || !GetWorld())
	{
		UE_LOG(LogNagaraMission, Warning, TEXT("NAGARA_MISSION %s: no profile, no reward"), NagaraMissions::KindName(Site.Kind));
		return;
	}
	const FNagaraMissionReward R = NagaraSideMission::RewardFor(Site.Kind, bQuiet);
	const UNagaraRunSubsystem* Run = GI->GetSubsystem<UNagaraRunSubsystem>();
	const int32 ItemLevel = Run ? FMath::Max(Run->GetLevel(), 1) : 1;
	FRandomStream Rng(int32(Site.Local.X) * 31 + int32(Site.Local.Y) + (Run ? Run->GetSeed() : 0));
	const uint32 Owned = uint32(Profile->OwnedSetMask);
	TArray<FNagaraGearItem> Items = NagaraLoot::RollDrops(R.Source, ItemLevel, Owned, Profile->NextItemId, Rng, LootTuning);
	if (R.bBonusRare)
	{
		Items.Add(NagaraLoot::RollItem(ENagaraGearTier::Rare, ItemLevel, Owned, Profile->NextItemId, Rng, LootTuning, R.Source));
	}
	Profile->Gold += R.Gold;
	RewardItems = Items.Num();
	RewardGold = R.Gold;
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const FVector P = SiteWorld + FVector(FMath::Cos(i * 2.1f) * 120.f, FMath::Sin(i * 2.1f) * 120.f, 0.f);
		const float Z = Terrain.IsValid() ? Terrain->GroundZAt(P) : SiteWorld.Z;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ANagaraLootDrop* D = GetWorld()->SpawnActor<ANagaraLootDrop>(ANagaraLootDrop::StaticClass(), FVector(P.X, P.Y, Z + 10.f), FRotator::ZeroRotator, Params))
		{
			D->InitItem(Items[i]);
		}
	}
	UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION %s reward: %d items (source %d, bonus Rare %d), %d gold, quiet %d"),
		NagaraMissions::KindName(Site.Kind), Items.Num(), int32(R.Source), R.bBonusRare ? 1 : 0, R.Gold, bQuiet ? 1 : 0);
}

void ANagaraSideMission::Announce(const FText& Title, const FText& Subtitle) const
{
	if (UWorld* World = GetWorld())
	{
		if (UNagaraRouteSubsystem* Route = World->GetSubsystem<UNagaraRouteSubsystem>())
		{
			Route->ShowBanner(Title, Subtitle, 2.5f);
		}
	}
}

void ANagaraSideMission::SetObjectiveLine(const FText& Line)
{
	if (UWorld* World = GetWorld())
	{
		if (UNagaraRouteSubsystem* Route = World->GetSubsystem<UNagaraRouteSubsystem>())
		{
			if (!bSavedObjective)
			{
				SavedObjective = Route->GetObjective();
				bSavedObjective = true;
			}
			Route->SetObjective(Line);
		}
	}
}

void ANagaraSideMission::RestoreObjectiveLine()
{
	if (bSavedObjective)
	{
		if (UWorld* World = GetWorld())
		{
			if (UNagaraRouteSubsystem* Route = World->GetSubsystem<UNagaraRouteSubsystem>())
			{
				Route->SetObjective(SavedObjective);
			}
		}
		bSavedObjective = false;
	}
}

// ------------------------------------------------------------------ console: nagara.Mission

namespace
{
	void SideMissionConsoleCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		ANagaraCharacter* Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
		TArray<ANagaraSideMission*> All;
		for (TActorIterator<ANagaraSideMission> It(World); It; ++It)
		{
			All.Add(*It);
		}
		if (Args.Num() == 0)
		{
			for (const ANagaraSideMission* M : All)
			{
				UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION list: %s %s at %s"), NagaraMissions::KindName(M->GetKind()),
					NagaraSideMission::StateName(M->GetMissionState()), *M->GetSiteWorld().ToCompactString());
			}
			UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION usage: nagara.Mission bounty|shrine|rescue|cache [start]"));
			return;
		}
		ENagaraMissionKind Kind = ENagaraMissionKind::Bounty;
		if (Args[0].StartsWith(TEXT("b"))) { Kind = ENagaraMissionKind::Bounty; }
		else if (Args[0].StartsWith(TEXT("s"))) { Kind = ENagaraMissionKind::ShrineTrial; }
		else if (Args[0].StartsWith(TEXT("r"))) { Kind = ENagaraMissionKind::Rescue; }
		else if (Args[0].StartsWith(TEXT("c"))) { Kind = ENagaraMissionKind::CacheHunt; }
		else
		{
			UE_LOG(LogNagaraMission, Warning, TEXT("NAGARA_MISSION unknown kind '%s'"), *Args[0]);
			return;
		}
		ANagaraSideMission* Found = nullptr;
		for (ANagaraSideMission* M : All)
		{
			if (M->GetKind() == Kind) { Found = M; break; }
		}
		if (!Found || !Hero)
		{
			UE_LOG(LogNagaraMission, Warning, TEXT("NAGARA_MISSION no %s mission in this world, or no hero"), NagaraMissions::KindName(Kind));
			return;
		}
		const bool bStart = Args.Num() > 1 && Args[1].StartsWith(TEXT("st"));
		Found->PlaceHero(Hero, bStart ? Found->EntryPoint() : Found->ApproachPoint());
		if (bStart)
		{
			Found->ForceStart();
		}
		UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_MISSION jumped to %s (%s)"), NagaraMissions::KindName(Kind), NagaraSideMission::StateName(Found->GetMissionState()));
	}
}

static FAutoConsoleCommandWithWorldAndArgs GNagaraMissionCmd(
	TEXT("nagara.Mission"),
	TEXT("Jump to a side mission: nagara.Mission bounty|shrine|rescue|cache [start]. No argument lists them. (PLACEHOLDER dev command)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(&SideMissionConsoleCommand));

// ------------------------------------------------------------------ -NagaraMissionCheck

ANagaraSideMissionCheck::ANagaraSideMissionCheck()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
}

void ANagaraSideMissionCheck::BeginPlay()
{
	Super::BeginPlay();
	StepStart = GetWorld()->GetTimeSeconds();
}

void ANagaraSideMissionCheck::Record(const TCHAR* Name, bool bPass, const FString& Detail)
{
	++(bPass ? Passed : Failed);
	UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_CHECK [%s] %s: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name, *Detail);
}

ANagaraSideMission* ANagaraSideMissionCheck::FindMission(ENagaraMissionKind Kind) const
{
	for (TActorIterator<ANagaraSideMission> It(GetWorld()); It; ++It)
	{
		if (It->GetKind() == Kind)
		{
			return *It;
		}
	}
	return nullptr;
}

void ANagaraSideMissionCheck::Teleport(ANagaraSideMission* M, ANagaraCharacter* Hero, const FVector& At)
{
	// the ground streams in around the hero: keep putting the hero back for 1.5 s so nothing is judged mid-fall
	PlaceAt = At;
	PlaceBy = M;
	PlaceUntil = GetWorld()->GetTimeSeconds() + 1.5;
	M->PlaceHero(Hero, At);
}

void ANagaraSideMissionCheck::NextStep()
{
	++Step;
	StepStart = GetWorld()->GetTimeSeconds();
}

void ANagaraSideMissionCheck::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	static const ENagaraMissionKind Kinds[] = { ENagaraMissionKind::Bounty, ENagaraMissionKind::ShrineTrial, ENagaraMissionKind::Rescue, ENagaraMissionKind::CacheHunt };
	UWorld* World = GetWorld();
	if (!World || KindIndex < 0)
	{
		return;
	}
	const double T = World->GetTimeSeconds() - StepStart;
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
	if (!Hero || (KindIndex == 0 && Step == 0 && T < Warmup))
	{
		return;   // the ground and the hero need a few seconds
	}
	if (Hero->GetCombat())
	{
		Hero->GetCombat()->Heal(Hero->GetCombat()->GetMaxHP());   // the enemies must not end the check
	}
	if (World->GetTimeSeconds() < PlaceUntil && PlaceBy.IsValid())
	{
		PlaceBy->PlaceHero(Hero, PlaceAt);
		return;
	}
	if (KindIndex >= int32(UE_ARRAY_COUNT(Kinds)))
	{
		if (UNagaraRouteSubsystem* Route = World->GetSubsystem<UNagaraRouteSubsystem>(); Route && Route->IsForestDraft())
		{
			// Let the real reveal and the cache line reach the HUD before exiting the scripted walk.
			if (!Route->ForestQueueEmpty() && T < 24.0) { return; }
			Record(TEXT("Draft.Aftermath"), Route->ForestQueueEmpty() && Route->HasForestLine(TEXT("BO01"))
				&& Route->HasForestLine(TEXT("SH01")) && Route->HasForestLine(TEXT("CA01")),
				TEXT("bounty, trial and cache responses displayed"));
			Record(TEXT("Draft.Quiet"), Route->HasForestLine(TEXT("RE01")) && !Route->HasForestLine(TEXT("RE02"))
				&& Route->HasForestLine(TEXT("RE03")) && Route->HasForestLine(TEXT("RE04")),
				TEXT("quiet rescue and both family lines, no alarm line"));
		}
		UE_LOG(LogNagaraMission, Display, TEXT("NAGARA_CHECK side missions: %d passed, %d failed"), Passed, Failed);
		KindIndex = -1;
		FPlatformMisc::RequestExit(false, TEXT("NagaraMissionCheck"));
		return;
	}
	const ENagaraMissionKind Kind = Kinds[KindIndex];
	const FString Name = NagaraMissions::KindName(Kind);
	ANagaraSideMission* M = FindMission(Kind);
	if (!M)
	{
		Record(*(Name + TEXT(".Site")), false, TEXT("no mission of this kind in the world (no site, or not world 1)"));
		++KindIndex; Step = 0; StepStart = World->GetTimeSeconds();
		return;
	}
	const bool bCache = Kind == ENagaraMissionKind::CacheHunt;
	const double Limit = Kind == ENagaraMissionKind::ShrineTrial ? 30.0 : 8.0;
	auto Skip = [&](const TCHAR* Why)
	{
		Record(*(Name + TEXT(".Flow")), false, FString::Printf(TEXT("%s (state %s)"), Why, NagaraSideMission::StateName(M->GetMissionState())));
		++KindIndex; Step = 0; StepStart = World->GetTimeSeconds();
	};

	switch (Step)
	{
	case 0:   // stand in sight of it (a cache: at its clue stone)
		Teleport(M, Hero, M->ApproachPoint());
		NextStep();
		break;
	case 1:
		if (M->GetMissionState() == ENagaraSideMissionState::Found)
		{
			Record(*(Name + TEXT(".Found")), true, TEXT("hidden -> found by walking into sight"));
			NextStep();
		}
		else if (T > Limit) { Skip(TEXT("never became Found")); }

		break;
	case 2:   // walk into the trigger
		Teleport(M, Hero, M->EntryPoint());
		NextStep();
		break;
	case 3:
	{
		const ENagaraSideMissionState Want = bCache ? ENagaraSideMissionState::Done : ENagaraSideMissionState::Active;
		if (M->GetMissionState() == Want)
		{
			Record(*(Name + TEXT(".Started")), bCache || M->CountAlive() > 0 || Kind == ENagaraMissionKind::Rescue,
				FString::Printf(TEXT("state %s, %d enemies alive"), NagaraSideMission::StateName(M->GetMissionState()), M->CountAlive()));
			NextStep();
		}
		else if (T > Limit) { Skip(TEXT("never became Active")); }
		break;
	}
	case 4:   // play it, without input
		if (T > 1.0)
		{
			if (Kind == ENagaraMissionKind::Rescue)
			{
				if (M->GetCaptive()) { M->GetCaptive()->Interact(Hero); }
				else { Skip(TEXT("no captive spawned")); break; }
			}
			else if (!bCache)
			{
				M->KillEnemies(Hero);
			}
			NextStep();
		}
		break;
	case 5:
		if (M->GetMissionState() == ENagaraSideMissionState::Done)
		{
			Record(*(Name + TEXT(".Done")), true, FString::Printf(TEXT("completed in %.1f s"), T));
			NextStep();
		}
		else if (T > Limit)
		{
			Skip(TEXT("never became Done"));
		}
		else if (Kind == ENagaraMissionKind::ShrineTrial)
		{
			M->KillEnemies(Hero);   // each wave in turn
		}
		break;
	case 6:
		Record(*(Name + TEXT(".Reward")), M->GetRewardItems() >= 1, FString::Printf(TEXT("%d items, %d gold"), M->GetRewardItems(), M->GetRewardGold()));
		if (Kind == ENagaraMissionKind::Rescue)
		{
			Record(TEXT("Rescue.Quiet"), M->WasQuiet(), TEXT("freed before any raider woke"));
		}
		++KindIndex; Step = 0; StepStart = World->GetTimeSeconds();
		break;
	default:
		break;
	}
}
