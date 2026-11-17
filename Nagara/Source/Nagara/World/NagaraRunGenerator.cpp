// NAGARA - seeded run generator.

#include "NagaraRunGenerator.h"
#include "NagaraBreakableActor.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEncounter.h"
#include "NagaraEnemy.h"
#include "NagaraGate.h"
#include "NagaraPerfGoal.h"
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRoomModule.h"
#include "NagaraRouteGoal.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraTraps.h"
#include "Components/BoxComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraGen, Log, All);

namespace
{
	constexpr float WallThickness = 100.f;

	void DisableNavOnRunGen(AActor* Actor)
	{
		if (!Actor)
		{
			return;
		}
		TInlineComponentArray<UPrimitiveComponent*> Prims(Actor);
		for (UPrimitiveComponent* Prim : Prims)
		{
			Prim->SetCanEverAffectNavigation(false);
		}
	}
}

ANagaraRunGenerator::ANagaraRunGenerator()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	CubeMesh = Cube.Object;
	CylinderMesh = Cylinder.Object;
	SphereMesh = Sphere.Object;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
}

// ------------------------------------------------------------------ building blocks

void ANagaraRunGenerator::AddShape(UStaticMesh* Mesh, UMaterialInterface* Material, bool bCollide, const FTransform& T)
{
	for (FBatch& B : Batches)
	{
		if (B.Mesh == Mesh && B.Material == Material && B.bCollide == bCollide)
		{
			B.Instances.Add(T);
			return;
		}
	}
	FBatch& B = Batches.AddDefaulted_GetRef();
	B.Mesh = Mesh;
	B.Material = Material;
	B.bCollide = bCollide;
	B.Instances.Add(T);
}

void ANagaraRunGenerator::AddBox(const FVector& Min, const FVector& Max, UMaterialInterface* Material, bool bCollide)
{
	AddShape(CubeMesh, Material, bCollide, FTransform(FQuat::Identity, (Min + Max) * 0.5f, (Max - Min) / 100.f));
}

void ANagaraRunGenerator::AddCylinder(const FVector& Base, float Radius, float Height, UMaterialInterface* Material, bool bCollide)
{
	AddShape(CylinderMesh, Material, bCollide,
		FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, Height * 0.5f), FVector(Radius / 50.f, Radius / 50.f, Height / 100.f)));
}

void ANagaraRunGenerator::AddLight(const FVector& Location, float Intensity, const FLinearColor& Color, float Radius)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(RootComponent);
	Light->RegisterComponent();
	Light->SetWorldLocation(Location);
	Light->SetIntensity(Intensity);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(Radius);
	Light->SetCastShadows(false);
	Light->SetVolumetricScatteringIntensity(0.15f);
}

void ANagaraRunGenerator::FlushBatches()
{
	for (const FBatch& B : Batches)
	{
		UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		Comp->SetMobility(EComponentMobility::Static);
		Comp->SetStaticMesh(B.Mesh);
		if (B.Material)
		{
			Comp->SetMaterial(0, B.Material);
		}
		Comp->SetCollisionProfileName(B.bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Comp->SetCanEverAffectNavigation(B.bCollide);
		Comp->SetupAttachment(RootComponent);
		Comp->RegisterComponent();
		Comp->AddInstances(B.Instances, false, true);
		BatchComponents.Add(Comp);
	}
	Batches.Reset();
}

FVector ANagaraRunGenerator::DirVector(int32 Dir) const
{
	const FIntPoint O = NagaraRun::DirOffset(Dir);
	return FVector(O.X, O.Y, 0.f);
}

FVector ANagaraRunGenerator::RoomCenter(int32 RoomIndex) const
{
	const FIntPoint Cell = Layout.Rooms[RoomIndex].Cell;
	return GetActorLocation() + FVector(Cell.X * CellSize, Cell.Y * CellSize, 0.f);
}

FVector ANagaraRunGenerator::DoorLocation(int32 RoomIndex, int32 Dir) const
{
	return RoomCenter(RoomIndex) + DirVector(Dir) * (CellSize * 0.5f);
}

int32 ANagaraRunGenerator::FindRoomIndexAt(const FVector& WorldLocation) const
{
	const FVector Local = WorldLocation - GetActorLocation();
	return Layout.FindRoomAt(FIntPoint(FMath::RoundToInt(Local.X / CellSize), FMath::RoundToInt(Local.Y / CellSize)));
}

// ------------------------------------------------------------------ lifecycle

void ANagaraRunGenerator::BeginPlay()
{
	Super::BeginPlay();

	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	int32 CheckRuns = 0;
	bCheck = FParse::Param(FCommandLine::Get(), TEXT("NagaraRunCheck")) || FParse::Value(FCommandLine::Get(), TEXT("NagaraRunCheck="), CheckRuns);
	bShots = FParse::Param(FCommandLine::Get(), TEXT("NagaraShot"));
	if (bCheck && Run->CheckRunsTotal == 0)
	{
		Run->CheckRunsTotal = CheckRuns > 0 ? CheckRuns : 5;
	}

	const double Start = FPlatformTime::Seconds();
	const int32 Seed = Run->BeginRun(FixedSeed);
	Layout = NagaraRun::Generate(Seed, MainRooms, Branches);
	DropRng.Initialize(Seed ^ 0x5F3759DF);
	for (int32 i = 0; i < Layout.Rooms.Num(); ++i)
	{
		BuildRoom(i);
	}
	FlushBatches();
	BuildMs = (FPlatformTime::Seconds() - Start) * 1000.0;

	const FString Problem = NagaraRun::Validate(Layout);
	UE_LOG(LogNagaraGen, Display, TEXT("NAGARA_RUN built seed %d in %.1f ms: %d rooms, %d enemies, %d traps, %d pickups. %s  [%s]"),
		Seed, BuildMs, Layout.Rooms.Num(), NumEnemies, NumTraps, PlacedPickups.Num(), *NagaraRun::Describe(Layout),
		Problem.IsEmpty() ? TEXT("layout valid") : *Problem);

	// the player pawn and the other actors finish their own BeginPlay first
	GetWorldTimerManager().SetTimerForNextTick(this, &ANagaraRunGenerator::SetUpPlayer);
	CheckStageTime = GetWorld()->GetTimeSeconds();
}

void ANagaraRunGenerator::SetUpPlayer()
{
	Player = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	ANagaraCharacter* P = Player.Get();
	if (!P)
	{
		return;
	}
	const FVector Spawn = RoomCenter(0) + FVector(-600.f, 0.f, 100.f);
	P->GetCharacterMovement()->StopMovementImmediately();
	P->SetActorLocationAndRotation(Spawn, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
	{
		PC->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
	}
	if (UNagaraCombatComponent* Combat = P->GetCombat())
	{
		Combat->bRespawnOnDeath = false; // death ends the run: the loop takes over
		Combat->OnDied.AddUObject(this, &ANagaraRunGenerator::OnPlayerDied);
	}
	const UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(FText::FromString(FString::Printf(TEXT("LOOP %d"), Run->GetLoop())),
			FText::FromString(FString::Printf(TEXT("Seed %d"), Run->GetSeed())), 4.f);
	}
}

void ANagaraRunGenerator::OnPlayerDied()
{
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(NSLOCTEXT("Nagara", "Fell", "YOU FELL"), NSLOCTEXT("Nagara", "TimeTurns", "Time turns back..."), 10.f);
		Route->SetObjective(FText::GetEmpty());
	}
	GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>()->EndRun(this, false, 4.f);
}

void ANagaraRunGenerator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PollRewards();

	if (bCheck)
	{
		TickCheck(DeltaSeconds);
		return;
	}
	if (bShots)
	{
		// -NagaraShot: stand still and capture the HUD in two states for review, then quit
		const double T = GetWorld()->GetTimeSeconds() - CheckStageTime;
		auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / Name, true, false); };
		if (CheckStage == 0 && T > 6.0) { Shot(TEXT("NagaraHUD_Moves.png")); CheckStage = 1; }
		else if (CheckStage == 1 && T > 9.5)
		{
			if (ANagaraCharacter* P = Player.Get())
			{
				FNagaraHit Hit;
				Hit.Damage = 76.f;
				Hit.bGuardBreak = true;
				Hit.Instigator = this;
				Hit.Origin = P->GetActorLocation() + P->GetActorForwardVector() * 100.f;
				Hit.ImpactPoint = P->GetActorLocation();
				P->ReceiveCombatHit(Hit);
				P->GetCombat()->Astra();
			}
			UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
			Run->AddBuff(TEXT("Might"));
			Run->AddBuff(TEXT("Might"));
			Run->AddBuff(TEXT("Ward"));
			CheckStage = 2;
		}
		else if (CheckStage == 2 && T > 12.5) { Shot(TEXT("NagaraHUD_LowHealth.png")); CheckStage = 3; }
		else if (CheckStage == 3 && T > 14.0) { CheckStage = 4; FPlatformMisc::RequestExit(false, TEXT("NagaraShot")); }
	}
	const UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>();
	if (!bVictoryHandled && Route && Route->IsRouteComplete())
	{
		bVictoryHandled = true;
		GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>()->EndRun(this, true, 8.f);
	}
}

void ANagaraRunGenerator::PollRewards()
{
	// encounter rewards appear when the fight is won
	for (int32 i = PendingRewards.Num() - 1; i >= 0; --i)
	{
		const ANagaraEncounter* Enc = PendingRewards[i].Encounter.Get();
		if (!Enc || Enc->GetState() == ENagaraEncounterState::Cleared)
		{
			if (Enc)
			{
				SpawnPickup(PendingRewards[i].Location, PendingRewards[i].Type, PendingRewards[i].bRare);
			}
			PendingRewards.RemoveAtSwap(i);
		}
	}
	// defeated enemies sometimes drop something where they fell
	for (int32 i = TrackedEnemies.Num() - 1; i >= 0; --i)
	{
		ANagaraEnemy* E = TrackedEnemies[i].Enemy.Get();
		if (E && E->IsCombatAlive())
		{
			TrackedEnemies[i].LastLocation = E->GetActorLocation();
			continue;
		}
		if (DropRng.FRand() < EnemyDropChance)
		{
			FVector Loc = TrackedEnemies[i].LastLocation;
			Loc.Z = RoomCenter(0).Z + 90.f;
			SpawnPickup(Loc, ANagaraPickup::RollType(DropRng, false), false);
		}
		TrackedEnemies.RemoveAtSwap(i);
	}
}

// ------------------------------------------------------------------ spawning helpers

ANagaraGate* ANagaraRunGenerator::SpawnGate(const FVector& Location, int32 Dir)
{
	if (!GateClass)
	{
		return nullptr;
	}
	ANagaraGate* Gate = GetWorld()->SpawnActor<ANagaraGate>(GateClass, Location, FRotator(0.f, Dir % 2 == 0 ? 0.f : 90.f, 0.f));
	DisableNavOnRunGen(Gate); // the navmesh shows the run as it is once gates are open
	return Gate;
}

ANagaraGate* ANagaraRunGenerator::GetDoorGate(int32 RoomIndex, int32 Dir)
{
	// one gate per doorway, shared by the rooms on both sides
	const FIntPoint Cell = Layout.Rooms[RoomIndex].Cell;
	const FIntPoint Off = NagaraRun::DirOffset(Dir);
	const FIntVector Key(Cell.X * 2 + Off.X, Cell.Y * 2 + Off.Y, 0);
	if (const TWeakObjectPtr<ANagaraGate>* Found = DoorGates.Find(Key))
	{
		return Found->Get();
	}
	ANagaraGate* Gate = SpawnGate(DoorLocation(RoomIndex, Dir), Dir);
	DoorGates.Add(Key, Gate);
	return Gate;
}

ANagaraPickup* ANagaraRunGenerator::SpawnPickup(const FVector& Location, ENagaraPickupType Type, bool bRare)
{
	const FTransform T(FRotator::ZeroRotator, Location);
	ANagaraPickup* Pickup = GetWorld()->SpawnActorDeferred<ANagaraPickup>(ANagaraPickup::StaticClass(), T, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Pickup)
	{
		Pickup->Type = Type;
		Pickup->bRare = bRare;
		Pickup->FinishSpawning(T);
	}
	return Pickup;
}

ANagaraEnemy* ANagaraRunGenerator::SpawnEnemy(const FVector& Location, const FVector& FaceToward, bool bWarden, int32 Difficulty)
{
	if (!RaiderClass)
	{
		return nullptr;
	}
	const float Scale = bWarden ? 1.25f : 1.f;
	FRotator Facing = (FaceToward - Location).GetSafeNormal2D().Rotation();
	Facing.Pitch = 0.f;
	const FTransform T(Facing, Location + FVector(0.f, 0.f, 100.f * Scale + 5.f), FVector(Scale));
	ANagaraEnemy* E = GetWorld()->SpawnActorDeferred<ANagaraEnemy>(RaiderClass, T, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (E)
	{
		E->bPassive = true; // the encounter wakes it
		if (bWarden)
		{
			E->ConfigureStats(220.f, 18.f, 28.f);
			E->MaxPoise = 60.f;
			E->GuardChance = 0.4f;
		}
		else
		{
			E->ConfigureStats(90.f + 15.f * (Difficulty - 1), 12.f + (Difficulty - 1), 20.f + 2.f * (Difficulty - 1));
		}
		E->FinishSpawning(T);
		FTrackedEnemy& Tracked = TrackedEnemies.AddDefaulted_GetRef();
		Tracked.Enemy = E;
		Tracked.LastLocation = Location;
		++NumEnemies;
	}
	return E;
}

void ANagaraRunGenerator::SpawnSpikes(const FVector& Location, float Offset)
{
	const FTransform T(FRotator::ZeroRotator, Location + FVector(0.f, 0.f, 80.f));
	ANagaraSpikeTrap* Trap = GetWorld()->SpawnActorDeferred<ANagaraSpikeTrap>(ANagaraSpikeTrap::StaticClass(), T, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Trap)
	{
		Trap->CycleOffset = Offset;
		Trap->FinishSpawning(T);
		Trap->SetTrapMaterials(RuinMat, DangerMat);
		++NumTraps;
	}
}

void ANagaraRunGenerator::SpawnSwing(const FVector& Location, int32 Dir, float Phase)
{
	const FTransform T(FRotator(0.f, Dir * 90.f, 0.f), Location);
	ANagaraSwingTrap* Trap = GetWorld()->SpawnActorDeferred<ANagaraSwingTrap>(ANagaraSwingTrap::StaticClass(), T, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Trap)
	{
		Trap->PhaseOffset = Phase;
		Trap->FinishSpawning(T);
		Trap->SetTrapMaterials(BarkMat, RopeMat);
		++NumTraps;
	}
}

// ------------------------------------------------------------------ rooms

void ANagaraRunGenerator::BuildRoom(int32 RoomIndex)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	FRandomStream Rng(Layout.Seed * 7919 + Room.Variant * 31 + RoomIndex * 131);
	BuildShell(RoomIndex);
	switch (Room.Type)
	{
	case ENagaraRoomType::Start: BuildStart(RoomIndex, Rng); break;
	case ENagaraRoomType::Combat: BuildCombat(RoomIndex, Rng, false); break;
	case ENagaraRoomType::Elite: BuildCombat(RoomIndex, Rng, true); break;
	case ENagaraRoomType::TrapPuzzle: BuildTrapPuzzle(RoomIndex, Rng); break;
	case ENagaraRoomType::Secret: BuildBranch(RoomIndex, Rng, true); break;
	case ENagaraRoomType::Treasure: BuildBranch(RoomIndex, Rng, false); break;
	case ENagaraRoomType::Landmark: BuildLandmark(RoomIndex, Rng); break;
	default: BuildPath(RoomIndex, Rng); break;
	}
	SpawnRoomModule(RoomIndex);
}

void ANagaraRunGenerator::BuildShell(int32 RoomIndex)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	const FVector C = RoomCenter(RoomIndex);
	const float Half = CellSize * 0.5f;
	// the gap is a little wider than the gate so a rising gate never scrapes the wall
	const float Gap = DoorWidth * 0.5f + 10.f;

	AddBox(C + FVector(-Half, -Half, -100.f), C + FVector(Half, Half, 0.f), GroundMat);

	for (int32 Dir = 0; Dir < NagaraRun::NumDirs; ++Dir)
	{
		const FVector D = DirVector(Dir);
		const FVector S(FMath::Abs(D.Y), FMath::Abs(D.X), 0.f); // along the wall
		auto Segment = [&](float SideMin, float SideMax, float ZMin, float ZMax, UMaterialInterface* Mat, bool bCollide)
		{
			const FVector A = C + D * (Half - WallThickness) + S * SideMin;
			const FVector B = C + D * Half + S * SideMax;
			AddBox(FVector(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), C.Z + ZMin), FVector(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), C.Z + ZMax), Mat, bCollide);
		};
		if (Room.HasDoor(Dir))
		{
			Segment(-Half, -Gap, 0.f, WallHeight, WallMat, true);
			Segment(Gap, Half, 0.f, WallHeight, WallMat, true);
			// lintel: out of reach, so no collision (a colliding lintel would stop the gate from rising)
			Segment(-Gap, Gap, 450.f, WallHeight, RuinMat, false);
			// worn path from the doorway to the middle of the room
			const FVector A = C - S * 150.f;
			const FVector B = C + D * (Half - WallThickness) + S * 150.f;
			AddBox(FVector(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), C.Z), FVector(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), C.Z + 1.f), PathMat, false);
		}
		else
		{
			Segment(-Half, Half, 0.f, WallHeight, WallMat, true);
		}
	}
}

void ANagaraRunGenerator::DressRoom(int32 RoomIndex, FRandomStream& Rng, int32 MinTrees, int32 MaxTrees)
{
	// everything goes in the four corners, well away from the doorway lanes and the middle of the room
	const FVector C = RoomCenter(RoomIndex);
	TArray<FVector> Used;
	auto Spot = [&](float MinDist) -> FVector
	{
		FVector P = C;
		for (int32 Try = 0; Try < 12; ++Try)
		{
			P = C + FVector((Rng.RandRange(0, 1) ? 1.f : -1.f) * Rng.FRandRange(650.f, 1250.f), (Rng.RandRange(0, 1) ? 1.f : -1.f) * Rng.FRandRange(650.f, 1250.f), 0.f);
			bool bFree = true;
			for (const FVector& U : Used)
			{
				bFree &= FVector::Dist2D(U, P) >= MinDist;
			}
			if (bFree)
			{
				break;
			}
		}
		Used.Add(P);
		return P;
	};

	const int32 Trees = Rng.RandRange(MinTrees, MaxTrees);
	for (int32 i = 0; i < Trees; ++i)
	{
		const FVector P = Spot(260.f);
		const float Height = Rng.FRandRange(1100.f, 1800.f);
		AddCylinder(P, Rng.FRandRange(38.f, 62.f), Height, BarkMat);
		UMaterialInterface* Leaf = Rng.FRand() < 0.6f ? LeafMat : LeafDarkMat;
		for (int32 k = 0; k < 2; ++k)
		{
			const float Size = Rng.FRandRange(5.f, 8.f) * (1.f - 0.3f * k);
			AddShape(SphereMesh, Leaf, false, FTransform(FQuat::Identity,
				P + FVector(Rng.FRandRange(-80.f, 80.f), Rng.FRandRange(-80.f, 80.f), Height - 100.f + k * 350.f), FVector(Size, Size, Size * 0.7f)));
		}
	}
	const int32 Rocks = Rng.RandRange(0, 2);
	for (int32 i = 0; i < Rocks; ++i)
	{
		const FVector P = Spot(300.f);
		AddShape(SphereMesh, WallMat, true, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(), P + FVector(0.f, 0.f, 40.f),
			FVector(Rng.FRandRange(1.4f, 2.2f), Rng.FRandRange(1.2f, 1.8f), Rng.FRandRange(0.9f, 1.3f))));
	}
	const int32 Pillars = Rng.RandRange(0, 2);
	for (int32 i = 0; i < Pillars; ++i)
	{
		AddCylinder(Spot(250.f), 35.f, Rng.FRandRange(180.f, 520.f), RuinMat);
	}
}

void ANagaraRunGenerator::BuildStart(int32 RoomIndex, FRandomStream& Rng)
{
	DressRoom(RoomIndex, Rng, 4, 6);
	// a lamp against the back wall, behind where the hero wakes
	const FVector C = RoomCenter(RoomIndex);
	const FVector Base = C + FVector(-1150.f, 0.f, 0.f);
	AddBox(Base + FVector(-200.f, -200.f, 0.f), Base + FVector(200.f, 200.f, 80.f), RuinMat);
	AddCylinder(Base + FVector(0.f, 0.f, 80.f), 30.f, 360.f, RuinMat);
	AddShape(SphereMesh, GoldMat, false, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 470.f), FVector(0.45f)));
	AddLight(Base + FVector(120.f, 0.f, 480.f), 2500.f, FLinearColor(1.f, 0.62f, 0.25f), 1600.f);
}

void ANagaraRunGenerator::BuildPath(int32 RoomIndex, FRandomStream& Rng)
{
	DressRoom(RoomIndex, Rng, 5, 8);
	if (Rng.FRand() < 0.7f)
	{
		const FVector At = RoomCenter(RoomIndex) + FVector(Rng.FRandRange(-250.f, 250.f), Rng.FRandRange(-250.f, 250.f), 90.f);
		PlacedPickups.Add(SpawnPickup(At, ANagaraPickup::RollType(Rng, false), false));
	}
}

void ANagaraRunGenerator::BuildCombat(int32 RoomIndex, FRandomStream& Rng, bool bElite)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	const FVector C = RoomCenter(RoomIndex);
	DressRoom(RoomIndex, Rng, 2, 4);

	// enemies wait on the far side from the doorway the player comes through
	const FVector Into = -DirVector(Room.EntranceDir);
	const int32 Raiders = bElite ? (Room.Variant % 2 == 0 ? 1 : 0) : FMath::Clamp(2 + (Room.Difficulty >= 3 ? 1 : 0), 2, 3);
	const int32 Count = Raiders + (bElite ? 1 : 0);
	TArray<TObjectPtr<ANagaraEnemy>> Enemies;
	for (int32 k = 0; k < Count; ++k)
	{
		const float Angle = (k - (Count - 1) * 0.5f) * 45.f;
		const FVector At = C + Into.RotateAngleAxis(Angle, FVector::UpVector) * Rng.FRandRange(600.f, 760.f);
		const bool bWarden = bElite && k == 0;
		if (ANagaraEnemy* E = SpawnEnemy(At, C - Into * 1000.f, bWarden, Room.Difficulty))
		{
			Enemies.Add(E);
		}
	}

	const FTransform T(FRotator::ZeroRotator, C + FVector(0.f, 0.f, 300.f));
	ANagaraEncounter* Enc = GetWorld()->SpawnActorDeferred<ANagaraEncounter>(ANagaraEncounter::StaticClass(), T, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Enc)
	{
		return;
	}
	Enc->Enemies = Enemies;
	for (int32 Dir = 0; Dir < NagaraRun::NumDirs; ++Dir)
	{
		const int32 Neighbour = Room.HasDoor(Dir) ? Layout.FindRoomAt(Room.Cell + NagaraRun::DirOffset(Dir)) : INDEX_NONE;
		const bool bSealedBySecretWall = Neighbour != INDEX_NONE && Layout.Rooms[Neighbour].Type == ENagaraRoomType::Secret;
		if (Room.HasDoor(Dir) && !bSealedBySecretWall)
		{
			if (ANagaraGate* Gate = GetDoorGate(RoomIndex, Dir))
			{
				Enc->LockGates.Add(Gate);
			}
		}
	}
	if (bElite)
	{
		Enc->StartTitle = NSLOCTEXT("Nagara", "EliteTitle", "A STRONGER FOE");
		Enc->StartObjective = NSLOCTEXT("Nagara", "EliteObj", "Defeat the warden");
	}
	Enc->GetTrigger()->SetBoxExtent(FVector(850.f, 850.f, 300.f));
	Enc->FinishSpawning(T);
	Encounters.Add(Enc);

	FPendingReward& Reward = PendingRewards.AddDefaulted_GetRef();
	Reward.Encounter = Enc;
	Reward.Location = C + FVector(0.f, 0.f, 90.f);
	Reward.bRare = bElite;
	Reward.Type = ANagaraPickup::RollType(Rng, bElite);
}

void ANagaraRunGenerator::BuildTrapPuzzle(int32 RoomIndex, FRandomStream& Rng)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	const FVector C = RoomCenter(RoomIndex);
	DressRoom(RoomIndex, Rng, 3, 5);

	const int32 In = Room.EntranceDir;
	const int32 Out = Room.ExitDir;
	// traps sit in the doorways so they cannot be walked around
	const FVector InSpikes = DoorLocation(RoomIndex, In) - DirVector(In) * 160.f;
	const FVector OutSpikes = DoorLocation(RoomIndex, Out) - DirVector(Out) * 160.f;
	const FVector InSwing = DoorLocation(RoomIndex, In) - DirVector(In) * 270.f;
	const FVector OutSwing = DoorLocation(RoomIndex, Out) - DirVector(Out) * 270.f;

	switch (Room.Variant % 3)
	{
	case 0:
		SpawnSpikes(InSpikes, Rng.FRandRange(0.f, 3.f));
		SpawnSwing(OutSwing, Out, Rng.FRand());
		break;

	case 1:
	{
		// push the stone onto the plate to open the way on
		SpawnSwing(InSwing, In, Rng.FRand());
		ANagaraGate* Gate = SpawnGate(DoorLocation(RoomIndex, Out) - DirVector(Out) * 130.f, Out);
		if (PlateClass && BlockClass && Gate)
		{
			ANagaraPressurePlate* Plate = GetWorld()->SpawnActor<ANagaraPressurePlate>(PlateClass, C + FVector(350.f, 350.f, 0.f), FRotator::ZeroRotator);
			if (Plate)
			{
				Plate->AddTarget(Gate, true);
			}
			DisableNavOnRunGen(GetWorld()->SpawnActor<ANagaraPushableBlock>(BlockClass, C + FVector(-300.f, 350.f, 76.f), FRotator::ZeroRotator));
		}
		break;
	}

	default:
		// a reward sitting on a spike plate: grab it between cycles
		SpawnSpikes(InSpikes, Rng.FRandRange(0.f, 3.f));
		SpawnSpikes(OutSpikes, Rng.FRandRange(0.f, 3.f));
		SpawnSpikes(C, Rng.FRandRange(0.f, 3.f));
		PlacedPickups.Add(SpawnPickup(C + FVector(0.f, 0.f, 90.f), ANagaraPickup::RollType(Rng, false), false));
		break;
	}
}

void ANagaraRunGenerator::BuildBranch(int32 RoomIndex, FRandomStream& Rng, bool bSecret)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	const FVector C = RoomCenter(RoomIndex);
	DressRoom(RoomIndex, Rng, 3, 6);

	PlacedPickups.Add(SpawnPickup(C + FVector(0.f, 0.f, 90.f), ANagaraPickup::RollType(Rng, true), true));
	AddLight(C + FVector(0.f, 0.f, 300.f), 1500.f, FLinearColor(1.f, 0.7f, 0.3f), 900.f);

	const int32 In = Room.EntranceDir;
	if (bSecret)
	{
		// hidden behind a cracked wall that a charged heavy breaks
		if (BreakableClass)
		{
			DisableNavOnRunGen(GetWorld()->SpawnActor<ANagaraBreakableActor>(BreakableClass, DoorLocation(RoomIndex, In) + FVector(0.f, 0.f, 150.f),
				FRotator(0.f, In % 2 == 0 ? 0.f : 90.f, 0.f)));
		}
	}
	else
	{
		// an open cache, guarded by spikes in the doorway, with a second smaller reward
		SpawnSpikes(DoorLocation(RoomIndex, In) - DirVector(In) * 160.f, Rng.FRandRange(0.f, 3.f));
		PlacedPickups.Add(SpawnPickup(C + FVector(260.f, 0.f, 90.f), ANagaraPickup::RollType(Rng, false), false));
	}
}

void ANagaraRunGenerator::BuildLandmark(int32 RoomIndex, FRandomStream& Rng)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	const FVector C = RoomCenter(RoomIndex);
	DressRoom(RoomIndex, Rng, 2, 3);

	AddBox(C + FVector(-600.f, -600.f, 0.f), C + FVector(600.f, 600.f, 40.f), RuinMat);
	for (const FVector2D& Corner : { FVector2D(-500.f, -500.f), FVector2D(-500.f, 500.f), FVector2D(500.f, -500.f), FVector2D(500.f, 500.f) })
	{
		AddCylinder(C + FVector(Corner.X, Corner.Y, 40.f), 40.f, 700.f, RuinMat);
	}
	AddCylinder(C + FVector(0.f, 0.f, 40.f), 45.f, 600.f, GoldMat);
	AddShape(SphereMesh, GoldMat, false, FTransform(FQuat::Identity, C + FVector(0.f, 0.f, 720.f), FVector(1.2f)));
	AddLight(C + FVector(0.f, 0.f, 760.f), 6000.f, FLinearColor(1.f, 0.5f, 0.15f), 3500.f);

	// the goal waits on the far side of the flame
	const FVector Into = -DirVector(Room.EntranceDir);
	ANagaraRouteGoal* GoalActor = GetWorld()->SpawnActor<ANagaraRouteGoal>(ANagaraRouteGoal::StaticClass(), C + Into * 950.f + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator);
	if (GoalActor)
	{
		if (GoldMat)
		{
			GoalActor->GetRelic()->SetMaterial(0, GoldMat);
		}
		Goal = GoalActor;
	}
}

void ANagaraRunGenerator::SpawnRoomModule(int32 RoomIndex)
{
	const FNagaraRunRoom& Room = Layout.Rooms[RoomIndex];
	const float Half = CellSize * 0.5f;
	const FTransform T(FRotator::ZeroRotator, RoomCenter(RoomIndex) + FVector(0.f, 0.f, 400.f));
	ANagaraRoomModule* Module = GetWorld()->SpawnActorDeferred<ANagaraRoomModule>(ANagaraRoomModule::StaticClass(), T, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Module)
	{
		return;
	}
	Module->RouteIndex = Room.MainIndex != INDEX_NONE ? Room.MainIndex : 100 + RoomIndex;
	Module->RoomType = Room.Type;
	Module->Difficulty = Room.Difficulty;
	Module->GetBounds()->SetBoxExtent(FVector(Half - 160.f, Half - 160.f, 400.f));

	// room titles are descriptive placeholders, not lore (Story Bible 2A)
	const TCHAR* Name = TEXT("");
	const TCHAR* Objective = TEXT("Keep moving");
	switch (Room.Type)
	{
	case ENagaraRoomType::Start: Objective = TEXT("Find a way through the forest"); break;
	case ENagaraRoomType::Path: Name = TEXT("FOREST PATH"); break;
	case ENagaraRoomType::Combat: Name = TEXT("RAIDER CAMP"); Objective = TEXT("Cross the camp"); break;
	case ENagaraRoomType::TrapPuzzle: Name = TEXT("OLD TRAPS");
		Objective = Room.Variant % 3 == 1 ? TEXT("Push the stone onto the plate to open the way") : TEXT("Get past the traps"); break;
	case ENagaraRoomType::Secret: Name = TEXT("HIDDEN HOLLOW"); Objective = TEXT("Take what was hidden"); break;
	case ENagaraRoomType::Treasure: Name = TEXT("OLD CACHE"); Objective = TEXT("Take what was left"); break;
	case ENagaraRoomType::Elite: Name = TEXT("WARDEN'S GROUND"); Objective = TEXT("Something stronger waits here"); break;
	case ENagaraRoomType::Landmark: Name = TEXT("THE SHRINE"); Objective = TEXT("Reach the relic beyond the flame"); break;
	default: break;
	}
	Module->DisplayName = FText::FromString(Name);
	Module->Objective = FText::FromString(Objective);

	if (Room.EntranceDir != INDEX_NONE)
	{
		const FVector D = DirVector(Room.EntranceDir);
		Module->Entrances.Add(FTransform((-D).Rotation(), D * (Half - 320.f) + FVector(0.f, 0.f, -400.f)));
	}
	else
	{
		Module->Entrances.Add(FTransform(FRotator::ZeroRotator, FVector(-600.f, 0.f, -400.f)));
	}
	if (Room.ExitDir != INDEX_NONE)
	{
		const FVector D = DirVector(Room.ExitDir);
		Module->Exits.Add(FTransform(D.Rotation(), D * Half + FVector(0.f, 0.f, -400.f)));
	}
	Module->FinishSpawning(T);
}

// ------------------------------------------------------------------ multi-seed check

void ANagaraRunGenerator::CheckRecord(const FString& Name, bool bPass, const FString& Detail)
{
	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	(bPass ? Run->CheckPassed : Run->CheckFailed)++;
	CheckLocalFails += bPass ? 0 : 1;
	Run->CheckRows.Add(FString::Printf(TEXT("%d,%d,%s,%s,\"%s\""), Run->GetLoop(), Layout.Seed, *Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail.Replace(TEXT("\""), TEXT("'"))));
	UE_LOG(LogNagaraGen, Display, TEXT("NAGARA_CHECK seed %-11d %-10s %s  %s"), Layout.Seed, *Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);
}

void ANagaraRunGenerator::CheckFinishRun()
{
	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	++Run->CheckRunsDone;
	if (Run->CheckRunsDone < Run->CheckRunsTotal)
	{
		Run->EndRun(this, true, 1.f); // next seed
		CheckStage = 99;
		return;
	}
	// last run: die on purpose and confirm the loop carries on with a new seed
	Run->CheckExpectLoopAfterDeath = Run->GetLoop() + 1;
	if (ANagaraCharacter* P = Player.Get())
	{
		FNagaraHit Hit;
		Hit.Damage = 100000.f;
		Hit.bGuardBreak = true;
		Hit.Instigator = this;
		Hit.Origin = P->GetActorLocation() + P->GetActorForwardVector() * 100.f;
		Hit.ImpactPoint = P->GetActorLocation();
		P->ReceiveCombatHit(Hit);
	}
	CheckStage = 99;
}

void ANagaraRunGenerator::TickCheck(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	const double Now = World->GetTimeSeconds();
	const double T = Now - CheckStageTime;
	ANagaraCharacter* P = Player.Get();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	auto Next = [&](int32 Stage) { CheckStage = Stage; CheckStageTime = Now; };

	switch (CheckStage)
	{
	case 0: // wait for the navmesh to finish building around the new rooms
	{
		if (T < 2.0 || !P || (Nav && Nav->IsNavigationBuildInProgress() && T < 40.0))
		{
			return;
		}
		if (Run->CheckExpectLoopAfterDeath != 0)
		{
			CheckRecord(TEXT("DeathLoop"), Run->GetLoop() == Run->CheckExpectLoopAfterDeath && Run->GetDeaths() >= 1,
				FString::Printf(TEXT("after death: loop %d (expected %d), new seed %d, deaths %d"), Run->GetLoop(), Run->CheckExpectLoopAfterDeath, Run->GetSeed(), Run->GetDeaths()));
			FString Csv = TEXT("Loop,Seed,Check,Result,Detail\n");
			for (const FString& Row : Run->CheckRows)
			{
				Csv += Row + TEXT("\n");
			}
			const FString Path = FPaths::ProjectSavedDir() / TEXT("Profiling") / FString::Printf(TEXT("NagaraRunCheck_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
			FFileHelper::SaveStringToFile(Csv, *Path);
			UE_LOG(LogNagaraGen, Display, TEXT("NAGARA_CHECK SUMMARY %d/%d passed over %d runs -> %s"), Run->CheckPassed, Run->CheckPassed + Run->CheckFailed, Run->CheckRunsTotal, *Path);
			Next(100);
			return;
		}

		// ---- layout
		const FString Problem = NagaraRun::Validate(Layout);
		CheckRecord(TEXT("Layout"), Problem.IsEmpty(), Problem.IsEmpty()
			? FString::Printf(TEXT("%d rooms, built in %.1f ms: %s"), Layout.Rooms.Num(), BuildMs, *NagaraRun::Describe(Layout)) : Problem);

		// ---- everything the player needs is reachable on foot
		const FVector From = RoomCenter(0) + FVector(-600.f, 0.f, 50.f);
		auto Reachable = [&](const FVector& To, float* OutLength = nullptr)
		{
			UNavigationPath* Path = Nav ? UNavigationSystemV1::FindPathToLocationSynchronously(World, From, To, P) : nullptr;
			const bool bOk = Path && Path->IsValid() && !Path->IsPartial();
			if (OutLength) { *OutLength = Path ? float(Path->GetPathLength()) : 0.f; }
			return bOk;
		};
		float GoalLength = 0.f;
		const bool bGoal = Goal.IsValid() && Reachable(Goal->GetActorLocation(), &GoalLength);
		int32 RoomsOk = 0;
		FString Unreached;
		for (int32 i = 0; i < Layout.Rooms.Num(); ++i)
		{
			// just inside the doorway the player arrives through (room centres can hold a pillar or dais)
			if (i == 0) { ++RoomsOk; continue; } // the check starts here
			const FVector Target = DoorLocation(i, Layout.Rooms[i].EntranceDir) - DirVector(Layout.Rooms[i].EntranceDir) * 450.f + FVector(0.f, 0.f, 50.f);
			if (Reachable(Target)) { ++RoomsOk; } else { Unreached += FString::Printf(TEXT("%d "), i); }
		}
		CheckRecord(TEXT("Paths"), bGoal && RoomsOk == Layout.Rooms.Num(),
			FString::Printf(TEXT("start to goal %s (%.0f m); %d/%d rooms reachable %s"), bGoal ? TEXT("complete") : TEXT("BROKEN"), GoalLength / 100.f, RoomsOk, Layout.Rooms.Num(), *Unreached));

		int32 PickupsOk = 0;
		for (const TWeakObjectPtr<ANagaraPickup>& Pickup : PlacedPickups)
		{
			PickupsOk += Pickup.IsValid() && Reachable(Pickup->GetActorLocation()) ? 1 : 0;
		}
		int32 EnemiesOk = 0;
		for (const FTrackedEnemy& Tracked : TrackedEnemies)
		{
			FNavLocation Out;
			const ANagaraEnemy* E = Tracked.Enemy.Get();
			EnemiesOk += E && Nav && Nav->ProjectPointToNavigation(E->GetActorLocation() - FVector(0.f, 0.f, E->GetSimpleCollisionHalfHeight()), Out, FVector(60.f, 60.f, 150.f)) ? 1 : 0;
		}
		CheckRecord(TEXT("Rewards"), PickupsOk == PlacedPickups.Num() && EnemiesOk == TrackedEnemies.Num() && PendingRewards.Num() >= 2,
			FString::Printf(TEXT("%d/%d placed pickups reachable, %d fight rewards pending, %d/%d enemies on navmesh, %d traps"),
				PickupsOk, PlacedPickups.Num(), PendingRewards.Num(), EnemiesOk, TrackedEnemies.Num(), NumTraps));

		CheckFrames = 0;
		CheckFpsStart = FPlatformTime::Seconds();
		Next(1);
		return;
	}

	case 1: // frame rate at the start of the run
	{
		++CheckFrames;
		const double Elapsed = FPlatformTime::Seconds() - CheckFpsStart;
		if (Elapsed < 2.5)
		{
			return;
		}
		const float Fps = float(CheckFrames / Elapsed);
		const float FpsGoal = NagaraWorld::PerfGoalFps(60.f);
		CheckRecord(TEXT("Perf"), Fps >= FpsGoal, FString::Printf(TEXT("%.0f fps at the start room (need %.0f)"), Fps, FpsGoal));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / FString::Printf(TEXT("NagaraRun_Loop%d_Start.png"), Run->GetLoop()), true, false);

		// ---- play the first fight for real: wake it, win it, collect the reward
		CheckEncounter = Encounters.Num() > 0 ? Encounters[0] : nullptr;
		if (!CheckEncounter.IsValid() || !P)
		{
			CheckRecord(TEXT("Fight"), false, TEXT("no encounter in this run"));
			CheckFinishRun();
			return;
		}
		const FVector Center = CheckEncounter->GetActorLocation();
		P->GetCharacterMovement()->StopMovementImmediately();
		P->SetActorLocation(FVector(Center.X, Center.Y, RoomCenter(0).Z + 100.f), false, nullptr, ETeleportType::TeleportPhysics);
		Next(2);
		return;
	}

	case 2:
	{
		if (T < 1.5)
		{
			return;
		}
		ANagaraEncounter* Enc = CheckEncounter.Get();
		bool bClosed = Enc != nullptr;
		int32 Awake = 0;
		if (Enc)
		{
			for (AActor* G : Enc->LockGates)
			{
				const ANagaraGate* Gate = Cast<ANagaraGate>(G);
				bClosed &= Gate && !Gate->IsOpen() && Gate->GetOpenAlpha() < 0.1f;
			}
			for (ANagaraEnemy* E : Enc->Enemies)
			{
				Awake += E && !E->bPassive ? 1 : 0;
			}
		}
		CheckSummary = FString::Printf(TEXT("active %d, %d gates shut %d, awake %d/%d"),
			Enc && Enc->GetState() == ENagaraEncounterState::Active, Enc ? Enc->LockGates.Num() : 0, bClosed, Awake, Enc ? Enc->Enemies.Num() : 0);
		if (!Enc || Enc->GetState() != ENagaraEncounterState::Active || !bClosed || Awake != Enc->Enemies.Num())
		{
			CheckRecord(TEXT("Fight"), false, CheckSummary);
			CheckFinishRun();
			return;
		}
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / FString::Printf(TEXT("NagaraRun_Loop%d_Fight.png"), Run->GetLoop()), true, false);
		if (P)
		{
			const int32 RoomIdx = FindRoomIndexAt(Enc->GetActorLocation());
			const FVector Back = RoomIdx != INDEX_NONE ? DirVector(Layout.Rooms[RoomIdx].EntranceDir) : FVector(-1.f, 0.f, 0.f);
			P->SetActorLocation(FVector(Enc->GetActorLocation().X, Enc->GetActorLocation().Y, RoomCenter(0).Z + 100.f) + Back * 600.f,
				false, nullptr, ETeleportType::TeleportPhysics);
		}
		for (ANagaraEnemy* E : Enc->Enemies)
		{
			if (IsValid(E))
			{
				FNagaraHit Hit;
				Hit.Damage = 100000.f;
				Hit.PoiseDamage = 1000.f;
				Hit.bGuardBreak = true;
				Hit.Instigator = P;
				Hit.Origin = P ? P->GetActorLocation() : E->GetActorLocation();
				Hit.ImpactPoint = E->GetActorLocation();
				E->ReceiveCombatHit(Hit);
			}
		}
		Next(3);
		return;
	}

	case 3:
	{
		ANagaraEncounter* Enc = CheckEncounter.Get();
		const bool bCleared = Enc && Enc->GetState() == ENagaraEncounterState::Cleared;
		if ((!bCleared && T < 6.0) || (bCleared && T < 3.0))
		{
			return;
		}
		// gates must have physically risen, not just been told to open
		float MinAlpha = 1.f;
		if (Enc)
		{
			for (AActor* G : Enc->LockGates)
			{
				const ANagaraGate* Gate = Cast<ANagaraGate>(G);
				MinAlpha = FMath::Min(MinAlpha, Gate ? Gate->GetOpenAlpha() : 0.f);
			}
		}
		ANagaraPickup* Reward = nullptr;
		for (TActorIterator<ANagaraPickup> It(World); It; ++It)
		{
			if (Enc && FVector::Dist2D(It->GetActorLocation(), Enc->GetActorLocation()) < 150.f)
			{
				Reward = *It;
			}
		}
		CheckSummary += FString::Printf(TEXT("; cleared %d, gates open %.0f%%, reward %s"), bCleared, MinAlpha * 100.f, Reward ? TEXT("spawned") : TEXT("MISSING"));
		if (!bCleared || MinAlpha < 0.9f || !Reward || !P)
		{
			CheckRecord(TEXT("Fight"), false, CheckSummary);
			CheckFinishRun();
			return;
		}
		P->SetActorLocation(Reward->GetActorLocation() + FVector(0.f, 0.f, 20.f), false, nullptr, ETeleportType::TeleportPhysics);
		Next(4);
		return;
	}

	case 4:
	{
		if (T < 1.0)
		{
			return;
		}
		int32 Near = 0;
		for (TActorIterator<ANagaraPickup> It(World); It; ++It)
		{
			Near += CheckEncounter.IsValid() && FVector::Dist2D(It->GetActorLocation(), CheckEncounter->GetActorLocation()) < 150.f ? 1 : 0;
		}
		CheckRecord(TEXT("Fight"), Near == 0, CheckSummary + FString::Printf(TEXT("; reward %s; run buffs [%s]"), Near == 0 ? TEXT("collected") : TEXT("NOT collected"), *Run->GetBuffSummary()));
		CheckFinishRun();
		return;
	}

	case 100: // all done
		if (T > 2.0)
		{
			Next(101);
			FPlatformMisc::RequestExit(false, TEXT("NagaraRunCheck"));
		}
		return;

	default:
		return;
	}
}
