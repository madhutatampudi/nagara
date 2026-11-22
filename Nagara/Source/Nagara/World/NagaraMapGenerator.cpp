// NAGARA - open level generator.

#include "NagaraMapGenerator.h"
#include "NagaraBreakableActor.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEnemy.h"
#include "NagaraGate.h"
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRouteGoal.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraPerfGoal.h"
#include "NagaraTerrainActor.h"
#include "ContentStreaming.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "UObject/UObjectIterator.h"
#include "NagaraTraps.h"
#include "Camera/CameraActor.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Materials/MaterialInstanceDynamic.h"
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
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraMap, Log, All);

namespace
{
	void DisableNavOn(AActor* Actor)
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

	struct FCheckRamp
	{
		FVector Base = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		float TopZ = 0.f;
		int32 LowDistance = 0;
	};
	// ramps of the level being checked (one generator per world)
	TArray<FCheckRamp> GRamps;
}

ANagaraMapGenerator::ANagaraMapGenerator()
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

void ANagaraMapGenerator::AddShape(UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& T, bool bCollide, bool bVisible, bool bShadow, float CullDistance)
{
	if (!Mesh)
	{
		return;
	}
	++NumInstances;
	for (FBatch& B : Batches)
	{
		if (B.Mesh == Mesh && B.Material == Material && B.bCollide == bCollide && B.bVisible == bVisible && B.bShadow == bShadow && B.CullDistance == CullDistance)
		{
			B.Instances.Add(T);
			return;
		}
	}
	FBatch& B = Batches.AddDefaulted_GetRef();
	B.Mesh = Mesh;
	B.Material = Material;
	B.bCollide = bCollide;
	B.bVisible = bVisible;
	B.bShadow = bShadow;
	B.CullDistance = CullDistance;
	B.Instances.Add(T);
}

void ANagaraMapGenerator::AddBox(const FVector& Min, const FVector& Max, UMaterialInterface* Material, bool bCollide)
{
	AddShape(CubeMesh, Material, FTransform(FQuat::Identity, (Min + Max) * 0.5f, (Max - Min) / 100.f), bCollide);
}

void ANagaraMapGenerator::AddCylinder(const FVector& Base, float Radius, float Height, UMaterialInterface* Material, bool bCollide)
{
	AddShape(CylinderMesh, Material,
		FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, Height * 0.5f), FVector(Radius / 50.f, Radius / 50.f, Height / 100.f)), bCollide);
}

void ANagaraMapGenerator::AddModelByHeight(UStaticMesh* Mesh, const FVector& Base, float YawDeg, float Height, bool bShadow, float CullDistance, float WidthScale)
{
	if (!Mesh)
	{
		return;
	}
	const FBox Box = Mesh->GetBoundingBox();
	const float Scale = Height / FMath::Max(float(Box.GetSize().Z), 1.f);
	const FVector Scale3(Scale * WidthScale, Scale * WidthScale, Scale);
	const FQuat Rot = FRotator(0.f, YawDeg, 0.f).Quaternion();
	// stand the model's lowest point on the ground, centred on Base
	const FVector Pivot(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
	AddShape(Mesh, nullptr, FTransform(Rot, Base - Rot.RotateVector(Pivot * Scale3), Scale3), false, true, bShadow, CullDistance);
}

void ANagaraMapGenerator::AddModelInBox(UStaticMesh* Mesh, const FVector& Min, const FVector& Max, float YawDeg)
{
	if (!Mesh)
	{
		return;
	}
	const FBox Box = Mesh->GetBoundingBox();
	const FVector Size = Box.GetSize().ComponentMax(FVector(1.f));
	const FQuat Rot = FRotator(0.f, YawDeg, 0.f).Quaternion();
	// with a quarter turn the model's X and Y swap, so the box it must fill swaps too
	const bool bSwap = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(YawDeg))) > 0.7f;
	const FVector Want = Max - Min;
	const FVector Scale((bSwap ? Want.Y : Want.X) / Size.X, (bSwap ? Want.X : Want.Y) / Size.Y, Want.Z / Size.Z);
	AddShape(Mesh, nullptr, FTransform(Rot, (Min + Max) * 0.5f - Rot.RotateVector(Box.GetCenter() * Scale), Scale), false);
}

void ANagaraMapGenerator::AddCliffFace(const FVector& A, const FVector& B, float ZBottom, float ZTop, const FVector& Outward, FRandomStream& Rng)
{
	// A and B are the ends of the cliff's foot line; the face is clad outward from it
	const FVector Lo(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), ZBottom);
	const FVector Hi(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), ZTop);
	const float FaceLength = float(FVector::Dist2D(A, B));
	if (CliffMeshes.Num() == 0 || FaceLength < 50.f || ZTop - ZBottom < 30.f)
	{
		const FVector Out30 = Outward * 30.f;
		AddBox(FVector(FMath::Min(Lo.X, Lo.X + Out30.X), FMath::Min(Lo.Y, Lo.Y + Out30.Y), ZBottom), FVector(FMath::Max(Hi.X, Hi.X + Out30.X), FMath::Max(Hi.Y, Hi.Y + Out30.Y), ZTop - 2.f), RockMat, false);
		return;
	}
	const bool bAlongX = FMath::Abs(Outward.Y) > 0.5f; // the face runs along X when it looks along Y
	const int32 Pieces = FMath::Max(1, FMath::RoundToInt(FaceLength / 1000.f));
	const float Depth = 170.f;
	for (int32 i = 0; i < Pieces; ++i)
	{
		UStaticMesh* Mesh = CliffMeshes[Rng.RandRange(0, CliffMeshes.Num() - 1)];
		const FVector Size = Mesh->GetBoundingBox().GetSize();
		// the model's thinnest horizontal side is its depth; turn it to face outward
		const bool bThinX = Size.X < Size.Y;
		const float Yaw = (bAlongX == bThinX ? 90.f : 0.f) + (Rng.RandRange(0, 1) ? 180.f : 0.f);
		const float T0 = float(i) / Pieces;
		const float T1 = float(i + 1) / Pieces;
		FVector Min = Lo, Max = Hi;
		if (bAlongX)
		{
			Min.X = FMath::Lerp(Lo.X, Hi.X, T0) - 40.f;
			Max.X = FMath::Lerp(Lo.X, Hi.X, T1) + 40.f;
			Min.Y = Lo.Y - Depth * 0.5f;
			Max.Y = Min.Y + Depth;
		}
		else
		{
			Min.Y = FMath::Lerp(Lo.Y, Hi.Y, T0) - 40.f;
			Max.Y = FMath::Lerp(Lo.Y, Hi.Y, T1) + 40.f;
			Min.X = Lo.X - Depth * 0.5f;
			Max.X = Min.X + Depth;
		}
		Min.Z = ZBottom - 30.f;
		Max.Z = ZTop + Rng.FRandRange(10.f, 60.f);
		AddModelInBox(Mesh, Min, Max, Yaw);
	}
}

void ANagaraMapGenerator::ScatterUndergrowth(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear)
{
	if (UndergrowthMeshes.Num() == 0)
	{
		return;
	}
	const FVector C = ChunkCenter(Layout.Cell(Index));
	const float Range = ChunkSize * 0.5f - 60.f;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector P = C + FVector(Rng.FRandRange(-Range, Range), Rng.FRandRange(-Range, Range), 0.f);
		if (CenterClear > 0.f && FVector::DistSquared2D(C, P) < FMath::Square(CenterClear))
		{
			continue;
		}
		AddPlantCluster(P, Rng, Rng.RandRange(5, 9), Rng.FRandRange(90.f, 220.f));
	}
}

void ANagaraMapGenerator::ScatterDeadwood(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear)
{
	if (DeadwoodMeshes.Num() == 0)
	{
		return;
	}
	const FVector C = ChunkCenter(Layout.Cell(Index));
	const float Range = ChunkSize * 0.5f - 300.f;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector P = C + FVector(Rng.FRandRange(-Range, Range), Rng.FRandRange(-Range, Range), 0.f);
		if (IsKeptOut(Index, P, CenterClear))
		{
			continue;
		}
		UStaticMesh* Mesh = DeadwoodMeshes[Rng.RandRange(0, DeadwoodMeshes.Num() - 1)];
		const float Height = float(Mesh->GetBoundingBox().GetSize().Z) * Rng.FRandRange(1.0f, 1.6f);
		AddModelByHeight(Mesh, P - FVector(0.f, 0.f, 6.f), Rng.FRandRange(0.f, 360.f), Height, true, 12000.f);
		Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 200.f));
	}
}

void ANagaraMapGenerator::BuildUndergrowth()
{
	// ferns, shrubs, grass and flowers over every dry chunk, thinner where something is going on in the middle
	for (int32 Index = 0; Index < Layout.Chunks.Num(); ++Index)
	{
		const ENagaraChunkType Type = Layout.Chunks[Index].Type;
		if (!NagaraMap::IsWalkable(Type) || Type == ENagaraChunkType::Ford)
		{
			continue;
		}
		FRandomStream Rng(Layout.Seed * 53 + Index * 271 + 9);
		const bool bForest = Type == ENagaraChunkType::Forest;
		const bool bOpen = Type == ENagaraChunkType::Clearing;
		ScatterUndergrowth(Index, Rng, bForest ? UndergrowthPerChunk : (bOpen ? UndergrowthPerChunk * 2 / 3 : UndergrowthPerChunk / 2), bForest || bOpen ? 0.f : 420.f);
	}
}

void ANagaraMapGenerator::AddLight(const FVector& Location, float Intensity, const FLinearColor& Color, float Radius)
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

void ANagaraMapGenerator::FlushBatches()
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
		Comp->SetCastShadow(B.bShadow);
		if (B.CullDistance > 0.f)
		{
			Comp->SetCullDistances(int32(B.CullDistance * 0.85f), int32(B.CullDistance));
		}
		if (!B.bVisible)
		{
			// invisible barriers (deep water) must not push the camera around
			Comp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Comp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			Comp->SetVisibility(false);
		}
		Comp->SetupAttachment(RootComponent);
		Comp->RegisterComponent();
		Comp->AddInstances(B.Instances, false, true);
		BatchComponents.Add(Comp);
	}
	Batches.Reset();
}

FVector ANagaraMapGenerator::DirVector(int32 Dir) const
{
	const FIntPoint O = NagaraMap::DirOffset(Dir);
	return FVector(O.X, O.Y, 0.f);
}

float ANagaraMapGenerator::GroundZ(const FNagaraChunk& Chunk) const
{
	return GetActorLocation().Z + Chunk.Tier * TierHeight;
}

float ANagaraMapGenerator::SurfaceZ(const FNagaraChunk& Chunk) const
{
	switch (Chunk.Type)
	{
	case ENagaraChunkType::DeepWater: return GroundZ(Chunk) - 300.f;
	case ENagaraChunkType::Ford: return GroundZ(Chunk) - 30.f;
	case ENagaraChunkType::Blocked: return GroundZ(Chunk) + 700.f;
	default: return GroundZ(Chunk);
	}
}

FVector ANagaraMapGenerator::ChunkCenter(const FIntPoint& Cell) const
{
	if (IsWorldV2())
	{
		// v2: the layout is one row of sites; a "chunk" is a site's flat pad
		return SiteCenters.IsValidIndex(Cell.X) ? SiteCenters[Cell.X] : GetActorLocation();
	}
	const FVector Origin = GetActorLocation();
	const float Z = Layout.IsInside(Cell) ? GroundZ(Layout.At(Cell)) : Origin.Z;
	return FVector(Origin.X + (Cell.X - Layout.Start.X) * ChunkSize, Origin.Y + (Cell.Y - Layout.Start.Y) * ChunkSize, Z);
}

FIntPoint ANagaraMapGenerator::WorldToCell(const FVector& WorldLocation) const
{
	if (IsWorldV2())
	{
		// the nearest site
		int32 Best = 0;
		float BestDist = BIG_NUMBER;
		for (int32 i = 0; i < SiteCenters.Num(); ++i)
		{
			const float D = FVector::DistSquared2D(SiteCenters[i], WorldLocation);
			if (D < BestDist) { BestDist = D; Best = i; }
		}
		return FIntPoint(Best, 0);
	}
	const FVector Local = WorldLocation - GetActorLocation();
	return FIntPoint(FMath::RoundToInt(Local.X / ChunkSize) + Layout.Start.X, FMath::RoundToInt(Local.Y / ChunkSize) + Layout.Start.Y);
}

// ------------------------------------------------------------------ lifecycle

void ANagaraMapGenerator::BeginPlay()
{
	Super::BeginPlay();

	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	bCheck = FParse::Param(FCommandLine::Get(), TEXT("NagaraMapCheck"));
	bShots = FParse::Param(FCommandLine::Get(), TEXT("NagaraShot"));

	const double Start = FPlatformTime::Seconds();
	const int32 Seed = Run->BeginRun(FixedSeed);
	const int32 Level = Run->GetLevel();
	DropRng.Initialize(Seed ^ 0x5F3759DF);
	GRamps.Reset();
	if (bWorldV2)
	{
		BuildWorldV2(Seed, Level);
	}
	else
	{
		Layout = NagaraMap::Generate(Seed, Length + LengthPerLevel * (Level - 1), Width, Level);
		Runtime.SetNum(Layout.Chunks.Num());
	}
	BuildLevel();
	BuildMs = (FPlatformTime::Seconds() - Start) * 1000.0;

	const FString Problem = IsWorldV2() ? NagaraTerrain::Validate(Terrain->GetTerrain()) : NagaraMap::Validate(Layout);
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN built level %d seed %d in %.0f ms: %d instances, %d spawn specs. %s  [%s]"),
		Level, Seed, BuildMs, NumInstances, NumSpecs, IsWorldV2() ? *NagaraTerrain::Describe(Terrain->GetTerrain()) : *NagaraMap::Describe(Layout),
		Problem.IsEmpty() ? TEXT("layout valid") : *Problem);

	// A level this size needs longer path searches than the engine's default 2048 nodes, which gives up after a
	// few hundred metres. The setting is not exposed to editor scripts, so it is raised here for this world only.
	for (TActorIterator<ARecastNavMesh> It(GetWorld()); It; ++It)
	{
		if (const FSharedConstNavQueryFilter Filter = It->GetDefaultQueryFilter())
		{
			const_cast<FNavigationQueryFilter&>(*Filter).SetMaxSearchNodes(65536);
		}
	}

	GetWorldTimerManager().SetTimerForNextTick(this, &ANagaraMapGenerator::SetUpPlayer);
	CheckStageTime = GetWorld()->GetTimeSeconds();
}

void ANagaraMapGenerator::SetUpPlayer()
{
	Player = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	ANagaraCharacter* P = Player.Get();
	if (!P)
	{
		return;
	}
	const FVector Spawn = ChunkCenter(Layout.Start) + FVector(-300.f, 0.f, 100.f);
	P->GetCharacterMovement()->StopMovementImmediately();
	P->SetActorLocationAndRotation(Spawn, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
	{
		PC->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
	}
	const UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	if (UNagaraCombatComponent* Combat = P->GetCombat())
	{
		Combat->bRespawnOnDeath = false; // death ends the loop
		Combat->OnDied.AddUObject(this, &ANagaraMapGenerator::OnPlayerDied);
		const UNagaraRunSubsystem::FCarry& Carry = Run->GetCarry();
		if (Carry.bValid)
		{
			Combat->DamageMultiplier = Carry.DamageMultiplier;
			Combat->DamageTakenMultiplier = Carry.DamageTakenMultiplier;
			Combat->SpeedMultiplier = Carry.SpeedMultiplier;
			Combat->SetHealth(Carry.HP);
		}
	}
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(FText::FromString(FString::Printf(TEXT("LEVEL %d"), Run->GetLevel())),
			FText::FromString(FString::Printf(TEXT("Loop %d   Seed %d"), Run->GetLoop(), Run->GetSeed())), 4.5f);
		Route->SetObjective(NSLOCTEXT("Nagara", "MapObjective", "Cross the forest to the flame on the high ground"));
	}
	UpdateStreaming();
}

void ANagaraMapGenerator::OnPlayerDied()
{
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		Route->ShowBanner(NSLOCTEXT("Nagara", "Fell", "YOU FELL"), NSLOCTEXT("Nagara", "TimeTurns", "Time turns back..."), 10.f);
		Route->SetObjective(FText::GetEmpty());
	}
	GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>()->EndRun(this, false, 4.f);
}

void ANagaraMapGenerator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextStreamTime)
	{
		NextStreamTime = Now + 0.25;
		UpdateStreaming();
	}

	ANagaraCharacter* P = Player.Get();
	if (P && P->GetCombat() && IsWorldV2())
	{
		// wading through any water is slow
		P->GetCombat()->EnvironmentSpeedScale = Terrain->WaterDepthAt(P->GetActorLocation()) > 10.f ? WadeSpeedScale : 1.f;
	}
	else if (P && P->GetCombat() && Layout.IsInside(PlayerCell))
	{
		// wading through a ford is slow
		P->GetCombat()->EnvironmentSpeedScale = Layout.At(PlayerCell).Type == ENagaraChunkType::Ford ? WadeSpeedScale : 1.f;
	}

	if (bCheck)
	{
		TickCheck(DeltaSeconds);
	}
	else if (bShots && P)
	{
		// -NagaraShot: capture the start, a high point looking toward the horizon, and the goal, then quit
		const double T = Now - CheckStageTime;
		auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / Name, true, false); };
		auto Look = [&](float Pitch) { if (APlayerController* PC = Cast<APlayerController>(P->GetController())) { PC->SetControlRotation(FRotator(Pitch, 0.f, 0.f)); } };
		if (CheckStage == 0 && T > 6.0) { Shot(TEXT("NagaraWorld_Start.png")); CheckStage = 1; }
		else if (CheckStage == 1 && T > 7.0)
		{
			if (IsWorldV2())
			{
				// v2 (picture 3's viewpoint): a clear site about half way along, looking on toward the goal's pass
				int32 Best = Layout.Start.X;
				const FVector Want = Terrain->ToWorld(FVector2D(Terrain->GetTerrain().SizeX * 0.5f, 0.f), 0.f);
				for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
				{
					const ENagaraChunkType Type = Layout.Chunks[i].Type;
					if ((Type == ENagaraChunkType::Clearing || Type == ENagaraChunkType::TrapGround) && FVector::Dist2D(SiteCenters[i], Want) < FVector::Dist2D(SiteCenters[Best], Want)) { Best = i; }
				}
				CheckTeleport(SiteCenters[Best] + FVector(-1400.f, 0.f, 110.f));
				Look(2.f);
				CheckStage = 2;
				return;
			}
			// the highest chunk on the hinted route, about two thirds of the way along
			FIntPoint Best = Layout.Start;
			for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
			{
				const FNagaraChunk& C = Layout.Chunks[i];
				// a clearing: its middle is free of trees, so the camera has room
				if (C.Tier == 2 && C.Type == ENagaraChunkType::Clearing && Layout.Cell(i).X > Best.X && Layout.Cell(i).X < Layout.Length * 3 / 4) { Best = Layout.Cell(i); }
			}
			CheckTeleport(ChunkCenter(Best) + FVector(-900.f, 0.f, 110.f));
			Look(4.f);
			CheckStage = 2;
		}
		else if (CheckStage == 2 && T > 11.0) { Shot(TEXT("NagaraWorld_Highland.png")); CheckStage = 3; }
		else if (CheckStage == 3 && T > 12.0) { CheckTeleport(ChunkCenter(Layout.Goal) + FVector(-1400.f, -450.f, 110.f)); Look(12.f); CheckStage = 4; }
		else if (CheckStage == 4 && T > 16.0) { Shot(TEXT("NagaraWorld_Goal.png")); CheckStage = 5; }
		else if (CheckStage >= 5)
		{
			// then one of each kind of place, the nearest to the start, seen from its western side
			static const ENagaraChunkType Tour[] = { ENagaraChunkType::Clearing, ENagaraChunkType::Forest, ENagaraChunkType::Ruin, ENagaraChunkType::Camp, ENagaraChunkType::Elite, ENagaraChunkType::Ford, ENagaraChunkType::Cache, ENagaraChunkType::Clearing };
			static const TCHAR* TourNames[] = { TEXT("NagaraWorld_Clearing.png"), TEXT("NagaraWorld_Forest.png"), TEXT("NagaraWorld_Ruin.png"), TEXT("NagaraWorld_Camp.png"), TEXT("NagaraWorld_Elite.png"), TEXT("NagaraWorld_Ford.png"), TEXT("NagaraWorld_Cache.png"), TEXT("NagaraWorld_House.png") };
			const int32 Stop = (CheckStage - 5) / 2;
			const double Base = 17.0 + Stop * 5.0;
			if (Stop >= int32(UE_ARRAY_COUNT(Tour)))
			{
				if (T > Base + 1.0) { CheckStage = 1000; FPlatformMisc::RequestExit(false, TEXT("NagaraShot")); }
			}
			else if ((CheckStage - 5) % 2 == 0 && T > Base)
			{
				int32 Best = INDEX_NONE;
				for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
				{
					const FNagaraChunk& C = Layout.Chunks[i];
					const bool bWanted = C.Type == Tour[Stop] && (C.Type != ENagaraChunkType::Clearing || (Stop == 0 ? C.Variant % 2 == 0 : C.Variant % 4 == 3));
					if (bWanted && (Best == INDEX_NONE || C.Distance < Layout.Chunks[Best].Distance)) { Best = i; }
				}
				if (Best != INDEX_NONE)
				{
					// stand on the western side where the hero and the camera behind them are furthest from any tree or rock
					const FVector Middle = ChunkCenter(Layout.Cell(Best));
					FVector Stand = Middle + FVector(-1150.f, -150.f, 0.f);
					float BestRoom = -1.f;
					for (float Y = -1100.f; Y <= 1100.f; Y += 100.f)
					{
						for (float X = -1250.f; X <= -750.f; X += 100.f)
						{
							const FVector Try = Middle + FVector(X, Y, 0.f);
							float Room = 100000.f;
							for (const FVector& Circle : Runtime[Best].KeepOut)
							{
								for (float Back : { 0.f, 250.f, 450.f })
								{
									Room = FMath::Min(Room, float(FVector2D(Try.X - Back - Circle.X, Try.Y - Circle.Y).Size()) - float(Circle.Z));
								}
							}
							if (Room > BestRoom)
							{
								BestRoom = Room;
								Stand = Try;
							}
						}
					}
					if (Tour[Stop] == ENagaraChunkType::Ruin)
					{
						// a ruin is seen best from its own floor, looking out at the walls around it
						Stand = Middle + FVector(-200.f, 0.f, 0.f);
					}
					CheckTeleport(Stand + FVector(0.f, 0.f, 110.f));
					Look(-4.f);
				}
				++CheckStage;
			}
			else if ((CheckStage - 5) % 2 == 1 && T > Base + 4.0) { Shot(TourNames[Stop]); ++CheckStage; }
		}
	}
	const UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>();
	if (!bVictoryHandled && Route && Route->IsRouteComplete() && P && P->GetCombat())
	{
		bVictoryHandled = true;
		UNagaraRunSubsystem::FCarry Carry;
		Carry.DamageMultiplier = P->GetCombat()->DamageMultiplier;
		Carry.DamageTakenMultiplier = P->GetCombat()->DamageTakenMultiplier;
		Carry.SpeedMultiplier = P->GetCombat()->SpeedMultiplier;
		Carry.HP = P->GetCombat()->GetHP();
		GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>()->AdvanceLevel(this, Carry, bCheck ? 2.f : 7.f);
	}
}

// ------------------------------------------------------------------ level

void ANagaraMapGenerator::BuildLevel()
{
	if (!IsWorldV2())
	{
		for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
		{
			BuildGround(i);
		}
		for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
		{
			BuildEdges(i); // before content: ramps reserve space that scenery must stay out of
		}
	}
	for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
	{
		BuildContent(i);
	}
	if (IsWorldV2())
	{
		// the ground, water and walls come from the terrain; trees and plants cover the land between sites
		ScatterForestV2();
		BuildBorderV2();
	}
	else
	{
		BuildUndergrowth();
		BuildBorder();
	}
	BuildHorizon();
	FlushBatches();

	// the goal exists for the whole level so its flame can be seen from afar
	// with the temple the relic waits on its forecourt, before the steps
	const FVector GoalAt = ChunkCenter(Layout.Goal) + (GrandTempleMesh ? FVector(-260.f, 0.f, 160.f) : FVector(520.f, 0.f, 160.f));
	if (ANagaraRouteGoal* GoalActor = GetWorld()->SpawnActor<ANagaraRouteGoal>(ANagaraRouteGoal::StaticClass(), GoalAt, FRotator::ZeroRotator))
	{
		if (GoldMat)
		{
			GoalActor->GetRelic()->SetMaterial(0, GoldMat);
		}
		Goal = GoalActor;
	}
}

void ANagaraMapGenerator::BuildGround(int32 Index)
{
	const FNagaraChunk& Chunk = Layout.Chunks[Index];
	const FIntPoint Cell = Layout.Cell(Index);
	const FVector C = ChunkCenter(Cell);
	const float Half = ChunkSize * 0.5f;
	const float Z = C.Z;
	const float Bottom = GetActorLocation().Z - 800.f;
	const float Top = SurfaceZ(Chunk);
	const FVector2D Lo(C.X - Half, C.Y - Half);
	const FVector2D Hi(C.X + Half, C.Y + Half);

	switch (Chunk.Type)
	{
	case ENagaraChunkType::Blocked:
		AddBox(FVector(Lo.X, Lo.Y, Bottom), FVector(Hi.X, Hi.Y, Top), RockMat);
		break;
	case ENagaraChunkType::DeepWater:
		AddBox(FVector(Lo.X, Lo.Y, Bottom), FVector(Hi.X, Hi.Y, Top), GroundMat);
		AddShape(CubeMesh, WaterMat, FTransform(FQuat::Identity, FVector(C.X, C.Y, Z - 16.f), FVector(ChunkSize / 100.f, ChunkSize / 100.f, 0.04f)), false, true, false);
		// too deep to cross: an unseen wall, tall enough that nothing can be walked onto from higher ground
		AddShape(CubeMesh, nullptr, FTransform(FQuat::Identity, FVector(C.X, C.Y, Z + 500.f), FVector(ChunkSize / 100.f, ChunkSize / 100.f, 16.f)), true, false, false);
		break;
	case ENagaraChunkType::Ford:
		AddBox(FVector(Lo.X, Lo.Y, Bottom), FVector(Hi.X, Hi.Y, Top), PathMat);
		AddShape(CubeMesh, WaterMat, FTransform(FQuat::Identity, FVector(C.X, C.Y, Z - 10.f), FVector(ChunkSize / 100.f, ChunkSize / 100.f, 0.04f)), false, true, false);
		break;
	default:
		AddBox(FVector(Lo.X, Lo.Y, Bottom), FVector(Hi.X, Hi.Y, Top), GroundMat);
		break;
	}

	// rock faces wherever this chunk stands above its neighbour
	if (Chunk.Type != ENagaraChunkType::Blocked)
	{
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const FIntPoint Q = Cell + NagaraMap::DirOffset(Dir);
			if (!Layout.IsInside(Q))
			{
				continue;
			}
			const float Below = SurfaceZ(Layout.At(Q));
			if (Below < Top - 20.f)
			{
				const FVector D = DirVector(Dir);
				const FVector S(FMath::Abs(D.Y), FMath::Abs(D.X), 0.f);
				FRandomStream FaceRng(Layout.Seed * 17 + Index * 4 + Dir);
				AddCliffFace(C + D * Half - S * Half, C + D * Half + S * Half, Below, Top, D, FaceRng);
			}
		}
	}
}

void ANagaraMapGenerator::BuildEdges(int32 Index)
{
	const FIntPoint Cell = Layout.Cell(Index);
	const FNagaraChunk& Chunk = Layout.Chunks[Index];
	FRandomStream Rng(Layout.Seed * 31 + Index * 977 + 5);
	const float Half = ChunkSize * 0.5f;

	for (int32 Dir = 0; Dir < 2; ++Dir)
	{
		const FIntPoint Q = Cell + NagaraMap::DirOffset(Dir);
		if (!Layout.IsInside(Q))
		{
			continue;
		}
		const ENagaraEdge Edge = Layout.GetEdge(Cell, Dir);
		const FVector D = DirVector(Dir);
		const FVector S(FMath::Abs(D.Y), FMath::Abs(D.X), 0.f);

		if (Edge == ENagaraEdge::Ridge)
		{
			// a broken line of rock, too tall to jump
			const FVector Mid = ChunkCenter(Cell) + D * Half;
			for (int32 k = 0; k < 6; ++k)
			{
				const float Along = -Half + k * (ChunkSize / 6.f);
				const float Thick = Rng.FRandRange(160.f, 340.f);
				const float Height = Rng.FRandRange(230.f, 430.f);
				const float Off = Rng.FRandRange(-50.f, 50.f);
				const FVector A = Mid + S * (Along - 30.f) + D * (Off - Thick * 0.5f);
				const FVector B = Mid + S * (Along + ChunkSize / 6.f + 30.f) + D * (Off + Thick * 0.5f);
				const FVector RMin(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), Mid.Z - 20.f);
				const FVector RMax(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), Mid.Z + Height);
				if (RockMeshes.Num() > 0)
				{
					// a boulder a little larger than the unseen block that does the blocking
					AddModelInBox(RockMeshes[Rng.RandRange(0, RockMeshes.Num() - 1)], RMin - FVector(60.f, 60.f, 30.f), RMax + FVector(60.f, 60.f, 40.f), Rng.RandRange(0, 1) * 90.f);
					AddShape(CubeMesh, nullptr, FTransform(FQuat::Identity, (RMin + RMax) * 0.5f, (RMax - RMin) / 100.f), true, false, false);
				}
				else
				{
					AddBox(RMin, RMax, RockMat);
				}
			}
		}
		else if (Edge == ENagaraEdge::Ramp)
		{
			// a slope from the lower chunk up to the lip of the higher one
			const bool bUp = Layout.At(Q).Tier > Chunk.Tier;
			const FIntPoint LowCell = bUp ? Cell : Q;
			const FIntPoint HighCell = bUp ? Q : Cell;
			const FVector Up = bUp ? D : -D;
			const float LowZ = GroundZ(Layout.At(LowCell));
			const float HighZ = GroundZ(Layout.At(HighCell));
			// Short enough to stay within 8 m of the edge (chunk contents keep inside 6.5 m of the centre), and
			// near the middle of the edge so ramps on neighbouring edges can never cut through each other.
			const float Run = 800.f;
			const float Rise = HighZ - LowZ;
			const float Lateral = Rng.FRandRange(-300.f, 300.f);
			FVector Lip = ChunkCenter(LowCell) + Up * Half + S * Lateral;
			Lip.Z = HighZ;
			const float Angle = FMath::Atan2(Rise, Run);
			const FVector Slope = Up * FMath::Cos(Angle) + FVector::UpVector * FMath::Sin(Angle);
			const FVector Normal = -Up * FMath::Sin(Angle) + FVector::UpVector * FMath::Cos(Angle);
			const float SlabLength = FMath::Sqrt(Run * Run + Rise * Rise);
			const float Thickness = 320.f;
			const FVector TopMid = Lip - Up * (Run * 0.5f) - FVector(0.f, 0.f, Rise * 0.5f);
			AddShape(CubeMesh, PathMat, FTransform(FRotationMatrix::MakeFromXZ(Slope, Normal).ToQuat(), TopMid - Normal * (Thickness * 0.5f),
				FVector(SlabLength / 100.f, 8.f, Thickness / 100.f)));

			const FVector Foot = Lip - Up * Run;
			Runtime[Layout.Index(LowCell)].KeepOut.Add(FVector(Foot.X + Up.X * 400.f, Foot.Y + Up.Y * 400.f, 680.f));
			Runtime[Layout.Index(LowCell)].KeepOut.Add(FVector(Foot.X - Up.X * 200.f, Foot.Y - Up.Y * 200.f, 480.f));
			Runtime[Layout.Index(HighCell)].KeepOut.Add(FVector(Lip.X + Up.X * 300.f, Lip.Y + Up.Y * 300.f, 560.f));

			FCheckRamp& Ramp = GRamps.AddDefaulted_GetRef();
			Ramp.Base = FVector(Foot.X, Foot.Y, LowZ);
			Ramp.Dir = Up;
			Ramp.TopZ = HighZ;
			Ramp.LowDistance = Layout.At(LowCell).Distance;
		}
	}
}

bool ANagaraMapGenerator::IsKeptOut(int32 Index, const FVector& Location, float CenterClear) const
{
	const FVector C = ChunkCenter(Layout.Cell(Index));
	if (FVector::DistSquared2D(C, Location) < FMath::Square(CenterClear))
	{
		return true;
	}
	for (const FVector& Circle : Runtime[Index].KeepOut)
	{
		if (FMath::Square(Location.X - Circle.X) + FMath::Square(Location.Y - Circle.Y) < FMath::Square(Circle.Z))
		{
			return true;
		}
	}
	return false;
}

void ANagaraMapGenerator::ScatterTrees(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear, bool bCollide)
{
	const FVector C = ChunkCenter(Layout.Cell(Index));
	const float Range = ChunkSize * 0.5f - 220.f;
	for (int32 i = 0; i < Count; ++i)
	{
		FVector P = C;
		bool bOk = false;
		for (int32 Try = 0; Try < 8 && !bOk; ++Try)
		{
			P = C + FVector(Rng.FRandRange(-Range, Range), Rng.FRandRange(-Range, Range), 0.f);
			bOk = !IsKeptOut(Index, P, CenterClear);
		}
		if (!bOk)
		{
			continue;
		}
		// scanned trees are broad for their height: kept lower than the simple shapes so the canopy does not close completely
		const float Height = (TreeMeshes.Num() > 0 ? Rng.FRandRange(800.f, 1350.f) : Rng.FRandRange(1100.f, 1900.f)) * TreeHeightScale;
		const float Trunk = Rng.FRandRange(36.f, 64.f);
		if (TreeMeshes.Num() > 0)
		{
			AddModelByHeight(TreeMeshes[Rng.RandRange(0, TreeMeshes.Num() - 1)], P - FVector(0.f, 0.f, 12.f), Rng.FRandRange(0.f, 360.f), Height);
			if (bCollide)
			{
				// the trunk blocks movement through an unseen post; the canopy does not
				AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 150.f), FVector(Trunk / 50.f, Trunk / 50.f, 3.4f)), true, false, false);
			}
		}
		else
		{
			AddCylinder(P - FVector(0.f, 0.f, 20.f), Trunk, Height + 20.f, BarkMat, bCollide);
			UMaterialInterface* Leaf = Rng.FRand() < 0.6f ? LeafMat : LeafDarkMat;
			for (int32 k = 0; k < 2; ++k)
			{
				const float Size = Rng.FRandRange(5.f, 8.f) * (1.f - 0.3f * k);
				AddShape(SphereMesh, Leaf, FTransform(FQuat::Identity,
					P + FVector(Rng.FRandRange(-80.f, 80.f), Rng.FRandRange(-80.f, 80.f), Height - 100.f + k * 350.f), FVector(Size, Size, Size * 0.7f)), false);
			}
		}
		Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 170.f)); // nothing spawns inside a trunk
	}
}

void ANagaraMapGenerator::ScatterRocks(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear)
{
	const FVector C = ChunkCenter(Layout.Cell(Index));
	const float Range = ChunkSize * 0.5f - 300.f;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector P = C + FVector(Rng.FRandRange(-Range, Range), Rng.FRandRange(-Range, Range), 0.f);
		if (IsKeptOut(Index, P, CenterClear))
		{
			continue;
		}
		const FVector Size(Rng.FRandRange(120.f, 260.f), Rng.FRandRange(110.f, 240.f), Rng.FRandRange(90.f, 220.f));
		if (RockMeshes.Num() > 0)
		{
			AddOutcrop(Index, P, Rng, Rng.FRandRange(0.8f, 1.2f));
			continue;
		}
		else
		{
			AddShape(CubeMesh, RockMat, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 90.f), 0.f).Quaternion(), P + FVector(0.f, 0.f, Size.Z * 0.5f - 15.f), Size / 100.f));
		}
		Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 260.f));
	}
}

ANagaraMapGenerator::FSpawnSpec& ANagaraMapGenerator::AddSpec(int32 Index, ESpawn Kind, const FVector& Location, float Yaw, int32 Param, bool bFlag, float Offset)
{
	FSpawnSpec& Spec = Runtime[Index].Specs.AddDefaulted_GetRef();
	Spec.Kind = Kind;
	Spec.Location = Location;
	Spec.LastLocation = Location;
	Spec.Yaw = Yaw;
	Spec.Param = Param;
	Spec.bFlag = bFlag;
	Spec.Offset = Offset;
	Runtime[Index].NumEnemySpecs += Kind == ESpawn::Enemy ? 1 : 0;
	++NumSpecs;
	return Spec;
}

void ANagaraMapGenerator::BuildCell(int32 Index, const FVector& C, bool bGate)
{
	// a small walled cell, open only on its +X side, where a cracked wall or a gate goes
	const float In = 300.f;
	const float Out = 380.f;
	const float H = 300.f;
	AddBox(C + FVector(-Out, -Out, 0.f), C + FVector(-In, Out, H), RuinMat);
	AddBox(C + FVector(-In, In, 0.f), C + FVector(Out, Out, H), RuinMat);
	AddBox(C + FVector(-In, -Out, 0.f), C + FVector(Out, -In, H), RuinMat);
	Runtime[Index].KeepOut.Add(FVector(C.X, C.Y, 700.f));
	AddSpec(Index, ESpawn::Pickup, C + FVector(0.f, 0.f, 90.f), 0.f, int32(ANagaraPickup::RollType(DropRng, true)), true);
	AddLight(C + FVector(0.f, 0.f, 220.f), 900.f, FLinearColor(1.f, 0.7f, 0.3f), 600.f);
	if (bGate)
	{
		AddBox(C + FVector(In, -In, 0.f), C + FVector(Out, -210.f, H), RuinMat);
		AddBox(C + FVector(In, 210.f, 0.f), C + FVector(Out, In, H), RuinMat);
		AddSpec(Index, ESpawn::Gate, C + FVector(340.f, 0.f, 0.f)).bPersistent = true;
		AddSpec(Index, ESpawn::Plate, C + FVector(180.f, 540.f, 0.f)).bPersistent = true;
		AddSpec(Index, ESpawn::Block, C + FVector(-380.f, 540.f, 76.f)).bPersistent = true;
		Runtime[Index].KeepOut.Add(FVector(C.X - 150.f, C.Y + 560.f, 520.f));
	}
	else
	{
		AddSpec(Index, ESpawn::Breakable, C + FVector(320.f, 0.f, 150.f));
	}
}

void ANagaraMapGenerator::BuildContent(int32 Index)
{
	const FNagaraChunk& Chunk = Layout.Chunks[Index];
	const FIntPoint Cell = Layout.Cell(Index);
	const FVector C = ChunkCenter(Cell);
	const float Half = ChunkSize * 0.5f;
	FRandomStream Rng(Layout.Seed * 7919 + Chunk.Variant * 31 + Index * 131);
	FChunkRuntime& RT = Runtime[Index];

	// worn path along the hinted route, on level ground
	if (Chunk.bOnPath && Chunk.Type != ENagaraChunkType::Ford)
	{
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const FIntPoint Q = Cell + NagaraMap::DirOffset(Dir);
			if (Layout.IsInside(Q) && Layout.GetEdge(Cell, Dir) == ENagaraEdge::Open && Layout.At(Q).bOnPath
				&& FMath::Abs(Layout.At(Q).Distance - Chunk.Distance) == 1)
			{
				const FVector D = DirVector(Dir);
				const FVector S(FMath::Abs(D.Y), FMath::Abs(D.X), 0.f);
				const FVector A = C - S * 130.f - D * 130.f;
				const FVector B = C + D * Half + S * 130.f;
				AddBox(FVector(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), C.Z + 0.5f), FVector(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), C.Z + 2.f), PathMat, false);
				if (Rng.FRand() < 0.5f)
				{
					AddCairn(C + D * Rng.FRandRange(500.f, 1100.f) + S * (Rng.RandRange(0, 1) ? 215.f : -215.f), Rng);
				}
				for (float Along : { 400.f, 900.f, 1400.f })
				{
					RT.KeepOut.Add(FVector(C.X + D.X * Along, C.Y + D.Y * Along, 330.f));
				}
			}
		}
	}

	auto RingPoint = [&](float Radius, float AngleDeg) { return C + FVector(FMath::Cos(FMath::DegreesToRadians(AngleDeg)), FMath::Sin(FMath::DegreesToRadians(AngleDeg)), 0.f) * Radius; };
	auto RandomPickup = [&](bool bRare) { return int32(ANagaraPickup::RollType(Rng, bRare)); };

	switch (Chunk.Type)
	{
	case ENagaraChunkType::Blocked:
	{
		// break up the top of the rock mass
		const float Top = SurfaceZ(Chunk);
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector P = C + FVector(Rng.FRandRange(-900.f, 900.f), Rng.FRandRange(-900.f, 900.f), Top);
			const FVector Size(Rng.FRandRange(500.f, 1100.f), Rng.FRandRange(500.f, 1100.f), Rng.FRandRange(150.f, 450.f));
			if (UStaticMesh* Crag = PickMesh(CliffMeshes, Rng))
			{
				AddModelInBox(Crag, P - FVector(Size.X * 0.6f, Size.Y * 0.6f, 60.f), P + FVector(Size.X * 0.6f, Size.Y * 0.6f, Size.Z * 1.6f), Rng.RandRange(0, 1) * 90.f);
				continue;
			}
			AddBox(P - FVector(Size.X * 0.5f, Size.Y * 0.5f, 10.f), P + FVector(Size.X * 0.5f, Size.Y * 0.5f, Size.Z), RockMat, false);
		}
		break;
	}
	case ENagaraChunkType::DeepWater:
		break;
	case ENagaraChunkType::Ford:
		// stepping stones that mark the crossing
		for (int32 k = 0; k < 5; ++k)
		{
			const FVector P = C + FVector(Rng.FRandRange(-1200.f, 1200.f), Rng.FRandRange(-1200.f, 1200.f), -30.f);
			if (UStaticMesh* Stone = PickMesh(RockMeshes, Rng))
			{
				const FVector StoneSize = Stone->GetBoundingBox().GetSize();
				const float StoneScale = Rng.FRandRange(110.f, 190.f) / FMath::Max(float(FMath::Max(StoneSize.X, StoneSize.Y)), 1.f);
				AddModelScaled(Stone, P - FVector(0.f, 0.f, StoneSize.Z * StoneScale * 0.55f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), StoneScale);
				AddRubble(P + FVector(0.f, 0.f, 4.f), Rng, 3, 160.f);
				continue;
			}
			AddShape(CubeMesh, RockMat, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 90.f), 0.f).Quaternion(), P + FVector(0.f, 0.f, 12.f), FVector(Rng.FRandRange(0.8f, 1.6f), Rng.FRandRange(0.8f, 1.4f), 0.3f)), false);
		}
		break;

	case ENagaraChunkType::Clearing:
	{
		UStaticMesh* House = Chunk.Variant % 4 == 3 ? ((Chunk.Variant / 4) % 2 == 0 && HallMesh ? HallMesh.Get() : (MarketMesh ? MarketMesh.Get() : HallMesh.Get())) : nullptr;
		if (House)
		{
			// a building of the old kingdom in the clearing, its doors toward the start, banners before it
			const FVector At = C + FVector(260.f, 0.f, 0.f);
			AddBuilding(House, At, 0.f, true);
			for (float Side : { -1.f, 1.f })
			{
				if (UStaticMesh* Banner = PickMesh(BannerMeshes, Rng))
				{
					AddBuilding(Banner, C + FVector(-380.f, Side * 330.f, 0.f), 0.f, false);
				}
			}
			AddLight(C + FVector(-360.f, 0.f, 320.f), 2400.f, FLinearColor(1.f, 0.68f, 0.34f), 1500.f);
			RT.KeepOut.Add(FVector(At.X, At.Y, 950.f));
			RT.KeepOut.Add(FVector(C.X - 380.f, C.Y, 420.f));
		}
		else if (Chunk.Variant % 4 == 1 && SacredTreeMesh)
		{
			AddSacredTree(Index, C, Rng);
		}
		else if (Chunk.Variant % 2 == 0 && TreeMeshes.Num() > 0)
		{
			AddElderTree(Index, C + FVector(Rng.FRandRange(-250.f, 250.f), Rng.FRandRange(-250.f, 250.f), 0.f), Rng);
		}
		ScatterTrees(Index, Rng, 4, 800.f);
		if (Rng.FRand() < 0.5f)
		{
			// before the doors of a building, otherwise anywhere around the middle
			AddSpec(Index, ESpawn::Pickup, (House ? C + FVector(-620.f, 0.f, 0.f) : RingPoint(Rng.FRandRange(520.f, 640.f), Rng.FRandRange(0.f, 360.f))) + FVector(0.f, 0.f, 90.f), 0.f, RandomPickup(false));
		}
		break;
	}

	case ENagaraChunkType::Ruin:
	{
		AddBox(C + FVector(-350.f, -350.f, 0.f), C + FVector(350.f, 350.f, 12.f), RuinMat);
		const int32 Walls = Rng.RandRange(3, 5);
		for (int32 k = 0; k < Walls; ++k)
		{
			const float Angle = k * (360.f / Walls) + Rng.FRandRange(-20.f, 20.f);
			const FVector P = RingPoint(Rng.FRandRange(400.f, 520.f), Angle);
			const FVector Size(90.f, Rng.FRandRange(300.f, 580.f), Rng.FRandRange(140.f, 330.f));
			if (!AddRuinPiece(P, Angle, Rng))
			{
				AddShape(CubeMesh, RuinMat, FTransform(FRotator(0.f, Angle, 0.f).Quaternion(), P + FVector(0.f, 0.f, Size.Z * 0.5f), Size / 100.f));
			}
			RT.KeepOut.Add(FVector(P.X, P.Y, 380.f));
			AddRubble(P, Rng, 6, 260.f);
			AddPlantCluster(P + FVector(Rng.FRandRange(-120.f, 120.f), Rng.FRandRange(-120.f, 120.f), 0.f), Rng, 6, 150.f);
			if (k == 0)
			{
				if (UStaticMesh* Root = PickMesh(RootMeshes, Rng))
				{
					// roots have climbed the first wall
					AddModelScaled(Root, P + FVector(0.f, 0.f, Size.Z * 0.45f), FRotator(Rng.FRandRange(-20.f, 20.f), Angle + 90.f, 0.f), 1.3f);
				}
			}
		}
		for (int32 k = 0; k < Rng.RandRange(2, 4); ++k)
		{
			const FVector P = RingPoint(Rng.FRandRange(560.f, 640.f), Rng.FRandRange(0.f, 360.f));
			if (UStaticMesh* Column = PickMesh(RuinColumnMeshes, Rng))
			{
				AddBuilding(Column, P, Rng.FRandRange(0.f, 360.f), false);
				AddPost(P, 34.f, FMath::Min(float(Column->GetBoundingBox().Max.Z), 300.f));
			}
			else
			{
				AddCylinder(P, 35.f, Rng.FRandRange(180.f, 520.f), RuinMat);
			}
			RT.KeepOut.Add(FVector(P.X, P.Y, 150.f));
		}
		ScatterTrees(Index, Rng, 5, 750.f);
		if (Rng.FRand() < 0.35f)
		{
			AddSpec(Index, ESpawn::Pickup, C + FVector(0.f, 0.f, 102.f), 0.f, RandomPickup(false));
		}
		break;
	}

	case ENagaraChunkType::Camp:
	case ENagaraChunkType::Elite:
	{
		const bool bElite = Chunk.Type == ENagaraChunkType::Elite;
		if (bElite)
		{
			for (int32 k = 0; k < 6; ++k)
			{
				const FVector P = RingPoint(640.f, k * 60.f + 30.f);
				AddStandingStone(Index, P, k * 60.f + 30.f, Rng.FRandRange(380.f, 560.f), Rng);
			}
			if (WatchtowerMesh)
			{
				// a lookout over the warden's ground, its door toward the ring
				const FVector At = C + FVector(800.f, 0.f, 0.f);
				AddBuilding(WatchtowerMesh, At, 0.f, true);
				RT.KeepOut.Add(FVector(At.X, At.Y, 430.f));
			}
		}
		else
		{
			// fire ring and bedrolls
			for (int32 k = 0; k < 5; ++k)
			{
				if (UStaticMesh* Stone = PickMesh(PebbleMeshes, Rng))
				{
					AddModelScaled(Stone, RingPoint(58.f, k * 72.f) - FVector(0.f, 0.f, 4.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), 34.f / FMath::Max(float(Stone->GetBoundingBox().GetSize().GetMax()), 1.f), false);
					continue;
				}
				AddCylinder(RingPoint(55.f, k * 72.f), 16.f, 26.f, RockMat, false);
			}
			if (UStaticMesh* Log = PickMesh(LogMeshes, Rng))
			{
				// a fallen trunk dragged up to the fire as a seat
				const float SeatAngle = Rng.FRandRange(0.f, 360.f);
				const FVector SeatSize = Log->GetBoundingBox().GetSize();
				AddModelScaled(Log, RingPoint(210.f, SeatAngle) - FVector(0.f, 0.f, 18.f), FRotator(0.f, SeatAngle + (SeatSize.X >= SeatSize.Y ? 90.f : 0.f), 0.f), 0.8f);
			}
			AddLight(C + FVector(0.f, 0.f, 70.f), 1600.f, FLinearColor(1.f, 0.45f, 0.12f), 900.f);
			for (int32 k = 0; k < 2; ++k)
			{
				const FVector P = RingPoint(260.f, 40.f + k * 150.f);
				AddShape(CubeMesh, RopeMat, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 180.f), 0.f).Quaternion(), P + FVector(0.f, 0.f, 6.f), FVector(1.9f, 0.7f, 0.12f)), false);
			}
		}
		ScatterTrees(Index, Rng, bElite ? 3 : 4, bElite ? 800.f : 800.f);
		const int32 Raiders = bElite ? 1 + (Chunk.Difficulty >= 5 ? 1 : 0) : FMath::Clamp(2 + (Chunk.Difficulty >= 3 ? 1 : 0) + (Chunk.Difficulty >= 6 ? 1 : 0), 2, 4);
		const int32 Total = Raiders + (bElite ? 1 : 0);
		const float StartAngle = Rng.FRandRange(0.f, 360.f);
		for (int32 k = 0; k < Total; ++k)
		{
			const bool bWarden = bElite && k == 0;
			const FVector P = bWarden ? C : RingPoint(Rng.FRandRange(330.f, 470.f), StartAngle + k * (360.f / Total));
			AddSpec(Index, ESpawn::Enemy, P, StartAngle + k * (360.f / Total), Chunk.Difficulty, bWarden);
		}
		break;
	}

	case ENagaraChunkType::TrapGround:
	{
		ScatterTrees(Index, Rng, 4, 800.f);
		TArray<FVector> Plates;
		Plates.Add(C); // the reward sits on a plate
		for (int32 k = 0; k < 60 && Plates.Num() < 7; ++k)
		{
			const FVector P = RingPoint(Rng.FRandRange(340.f, 480.f), Rng.FRandRange(0.f, 360.f));
			bool bFree = true;
			for (const FVector& Other : Plates)
			{
				bFree &= FVector::Dist2D(Other, P) > 320.f;
			}
			if (bFree)
			{
				Plates.Add(P);
			}
		}
		for (const FVector& P : Plates)
		{
			AddSpec(Index, ESpawn::Spikes, P, 0.f, 0, false, Rng.FRandRange(0.f, 3.4f));
		}
		const float SwingAngle = Rng.FRandRange(0.f, 180.f);
		AddSpec(Index, ESpawn::Swing, RingPoint(250.f, SwingAngle), SwingAngle + 90.f, 0, false, Rng.FRand());
		AddSpec(Index, ESpawn::Swing, RingPoint(250.f, SwingAngle + 180.f), SwingAngle + 90.f, 0, false, Rng.FRand());
		AddSpec(Index, ESpawn::Pickup, C + FVector(0.f, 0.f, 90.f), 0.f, RandomPickup(false));
		break;
	}

	case ENagaraChunkType::Cache:
	{
		ScatterTrees(Index, Rng, 5, 900.f);
		if (PavilionMesh)
		{
			// the reward waits under a small pavilion; its four columns block, its arches do not
			AddBuilding(PavilionMesh, C, 0.f, false);
			for (const FVector2D& Corner : { FVector2D(-145.f, -145.f), FVector2D(-145.f, 145.f), FVector2D(145.f, -145.f), FVector2D(145.f, 145.f) })
			{
				AddPost(C + FVector(Corner.X, Corner.Y, 0.f), 30.f, 300.f);
			}
			AddPost(C, 70.f, 95.f);
		}
		else
		{
			AddBox(C + FVector(-80.f, -80.f, 0.f), C + FVector(80.f, 80.f, 55.f), RuinMat);
		}
		AddRubble(C, Rng, 8, 240.f);
		const bool bRare = Rng.FRand() < 0.4f;
		AddSpec(Index, ESpawn::Pickup, C + FVector(0.f, 0.f, 150.f), 0.f, RandomPickup(bRare), bRare);
		for (int32 k = 0; k < 6; ++k)
		{
			AddSpec(Index, ESpawn::Spikes, RingPoint(330.f, k * 60.f), 0.f, 0, false, Rng.FRandRange(0.f, 3.4f));
		}
		break;
	}

	case ENagaraChunkType::Secret:
		BuildCell(Index, C, false);
		ScatterTrees(Index, Rng, 7, 800.f);
		break;

	case ENagaraChunkType::Puzzle:
		BuildCell(Index, C, true);
		ScatterTrees(Index, Rng, 5, 800.f);
		break;

	case ENagaraChunkType::Start:
	{
		const FVector Base = C + FVector(-650.f, 500.f, 0.f);
		AddBox(Base + FVector(-200.f, -200.f, 0.f), Base + FVector(200.f, 200.f, 80.f), RuinMat);
		AddCylinder(Base + FVector(0.f, 0.f, 80.f), 30.f, 360.f, RuinMat);
		AddShape(SphereMesh, GoldMat, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 470.f), FVector(0.45f)), false);
		AddLight(Base + FVector(120.f, 0.f, 480.f), 2500.f, FLinearColor(1.f, 0.62f, 0.25f), 1600.f);
		RT.KeepOut.Add(FVector(Base.X, Base.Y, 420.f));
		if (RockMeshes.Num() > 0)
		{
			AddStandingStone(Index, Base + FVector(-60.f, -330.f, 0.f), 20.f, 300.f, Rng);
			AddStandingStone(Index, Base + FVector(-60.f, 330.f, 0.f), 160.f, 240.f, Rng);
			AddCairn(Base + FVector(330.f, 240.f, 0.f), Rng);
		}
		if (SacredTreeMesh)
		{
			// its terrace is 8.6 m across: take the first corner where it covers no ramp's keep-out circle
			// (on seed 7 the first corner buried the foot of the start ramp)
			for (const FVector& Corner : { FVector(380.f, -640.f, 0.f), FVector(380.f, 640.f, 0.f), FVector(-380.f, 640.f, 0.f), FVector(-380.f, -640.f, 0.f) })
			{
				const FVector At = C + Corner;
				bool bClear = true;
				for (const FVector& Circle : RT.KeepOut)
				{
					bClear &= FVector::Dist2D(At, FVector(Circle.X, Circle.Y, 0.f)) > Circle.Z + 430.f;
				}
				if (bClear)
				{
					AddSacredTree(Index, At, Rng);
					break;
				}
			}
		}
		ScatterTrees(Index, Rng, 5, 850.f);
		break;
	}

	case ENagaraChunkType::Goal:
	{
		if (GrandTempleMesh)
		{
			BuildTempleGoal(Index, C, Rng);
			break;
		}
		AddBox(C + FVector(-600.f, -600.f, 0.f), C + FVector(600.f, 600.f, 40.f), RuinMat);
		for (const FVector2D& Corner : { FVector2D(-500.f, -500.f), FVector2D(-500.f, 500.f), FVector2D(500.f, -500.f), FVector2D(500.f, 500.f) })
		{
			AddStandingStone(Index, C + FVector(Corner.X, Corner.Y, 40.f), Rng.FRandRange(0.f, 360.f), 700.f, Rng);
		}
		AddCylinder(C + FVector(0.f, 0.f, 40.f), 45.f, 600.f, GoldMat);
		AddShape(SphereMesh, GoldMat, FTransform(FQuat::Identity, C + FVector(0.f, 0.f, 720.f), FVector(1.2f)), false);
		// a column of light so the goal can be found from across the level
		AddShape(CylinderMesh, GoldMat, FTransform(FQuat::Identity, C + FVector(0.f, 0.f, 780.f + 6000.f), FVector(0.5f, 0.5f, 120.f)), false, true, false);
		AddLight(C + FVector(0.f, 0.f, 760.f), 6000.f, FLinearColor(1.f, 0.5f, 0.15f), 3500.f);
		ScatterTrees(Index, Rng, 4, 850.f);
		break;
	}

	default: // forest, in three densities
	{
		const int32 Density = Chunk.Variant % 3;
		if (Rng.FRand() < ElderTreeChance && TreeMeshes.Num() > 0)
		{
			const FVector At = C + FVector(Rng.FRandRange(-700.f, 700.f), Rng.FRandRange(-700.f, 700.f), 0.f);
			if (!IsKeptOut(Index, At, 0.f))
			{
				AddElderTree(Index, At, Rng);
			}
		}
		ScatterTrees(Index, Rng, Density == 0 ? Rng.RandRange(6, 9) : (Density == 1 ? Rng.RandRange(10, 13) : Rng.RandRange(14, 18)), 0.f);
		ScatterRocks(Index, Rng, Rng.RandRange(0, 2), 0.f);
		ScatterDeadwood(Index, Rng, Rng.RandRange(0, 2), 0.f);
		if (Rng.FRand() < 0.06f)
		{
			AddSpec(Index, ESpawn::Pickup, C + FVector(Rng.FRandRange(-900.f, 900.f), Rng.FRandRange(-900.f, 900.f), 90.f), 0.f, RandomPickup(false));
		}
		break;
	}
	}
}

void ANagaraMapGenerator::BuildBorder()
{
	// a wall of rock around the level, with tall trees behind it
	FRandomStream Rng(Layout.Seed * 13 + 99);
	const float Half = ChunkSize * 0.5f;
	const float Bottom = GetActorLocation().Z - 800.f;
	auto Side = [&](const FIntPoint& Cell, int32 Dir)
	{
		const FVector C = ChunkCenter(Cell);
		const FVector D = DirVector(Dir);
		const FVector S(FMath::Abs(D.Y), FMath::Abs(D.X), 0.f);
		const FVector A = C + D * Half - S * (Half + 400.f);
		const FVector B = C + D * (Half + 400.f) + S * (Half + 400.f);
		const float Top = FMath::Max(SurfaceZ(Layout.At(Cell)), C.Z) + Rng.FRandRange(900.f, 1300.f);
		AddBox(FVector(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), Bottom), FVector(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), Top), RockMat);
		AddCliffFace(C + D * Half - S * Half, C + D * Half + S * Half, C.Z, Top, -D, Rng);
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector P = C + D * (Half + Rng.FRandRange(150.f, 330.f)) + S * Rng.FRandRange(-Half, Half) + FVector(0.f, 0.f, Top - C.Z);
			const float Height = Rng.FRandRange(900.f, 1600.f) * TreeHeightScale;
			if (TreeMeshes.Num() > 0)
			{
				AddModelByHeight(TreeMeshes[Rng.RandRange(0, TreeMeshes.Num() - 1)], P, Rng.FRandRange(0.f, 360.f), Height);
				continue;
			}
			AddCylinder(P, Rng.FRandRange(40.f, 60.f), Height, BarkMat, false);
			const float Size = Rng.FRandRange(6.f, 9.f);
			AddShape(SphereMesh, Rng.FRand() < 0.5f ? LeafMat : LeafDarkMat, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, Height), FVector(Size, Size, Size * 0.7f)), false);
		}
	};
	for (int32 X = 0; X < Layout.Length; ++X)
	{
		Side(FIntPoint(X, 0), 3);
		Side(FIntPoint(X, Layout.Width - 1), 1);
	}
	for (int32 Y = 0; Y < Layout.Width; ++Y)
	{
		Side(FIntPoint(0, Y), 2);
		Side(FIntPoint(Layout.Length - 1, Y), 0);
	}
}

void ANagaraMapGenerator::BuildHorizon()
{
	// The Great Tree, far beyond the goal and always in the same direction. Scenery only, and kept hazy:
	// what has become of it is open canon, so nothing about its condition may be readable.
	const FVector Origin = GetActorLocation();
	// v2: the Great Tree nears through the journey, 2.3 km past the goal in a Highland down to 1.1 km in a Deepwood
	const FVector Base = IsWorldV2() ? Terrain->ToWorld(FVector2D(Terrain->GetTerrain().SizeX + NagaraBiome::Profile(Terrain->GetTerrain().Biome).HorizonTreeDistance, 0.f), -2000.f)
		: FVector(Origin.X + (Layout.Length - Layout.Start.X) * ChunkSize + 230000.f, Origin.Y + (Layout.Width * 0.5f - Layout.Start.Y) * ChunkSize, Origin.Z - 2000.f);
	AddShape(CylinderMesh, SilhouetteMat, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 42000.f), FVector(160.f, 160.f, 840.f)), false, true, false);
	AddShape(CylinderMesh, SilhouetteMat, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 6000.f), FVector(260.f, 260.f, 120.f)), false, true, false);
	const FVector Crowns[] = { FVector(0.f, 0.f, 96000.f), FVector(-6000.f, 34000.f, 84000.f), FVector(4000.f, -36000.f, 86000.f),
		FVector(0.f, 16000.f, 112000.f), FVector(0.f, -15000.f, 108000.f), FVector(-3000.f, 58000.f, 72000.f), FVector(2000.f, -60000.f, 74000.f) };
	const float Sizes[] = { 560.f, 460.f, 480.f, 420.f, 400.f, 330.f, 340.f };
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(Crowns)); ++i)
	{
		AddShape(SphereMesh, SilhouetteMat, FTransform(FQuat::Identity, Base + Crowns[i], FVector(Sizes[i], Sizes[i], Sizes[i] * 0.55f)), false, true, false);
	}
}

// ------------------------------------------------------------------ streaming

AActor* ANagaraMapGenerator::SpawnSpec(int32 Index, FSpawnSpec& Spec)
{
	UWorld* World = GetWorld();
	const FRotator Rot(0.f, Spec.Yaw, 0.f);
	AActor* Out = nullptr;
	switch (Spec.Kind)
	{
	case ESpawn::Pickup:
	{
		const FTransform T(FRotator::ZeroRotator, Spec.Location);
		if (ANagaraPickup* Pickup = World->SpawnActorDeferred<ANagaraPickup>(ANagaraPickup::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Pickup->Type = ENagaraPickupType(Spec.Param);
			Pickup->bRare = Spec.bFlag;
			Pickup->FinishSpawning(T);
			Out = Pickup;
		}
		break;
	}
	case ESpawn::Spikes:
	{
		const FTransform T(FRotator::ZeroRotator, Spec.Location + FVector(0.f, 0.f, 80.f));
		if (ANagaraSpikeTrap* Trap = World->SpawnActorDeferred<ANagaraSpikeTrap>(ANagaraSpikeTrap::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Trap->CycleOffset = Spec.Offset;
			Trap->FinishSpawning(T);
			Trap->SetTrapMaterials(RuinMat, DangerMat);
			Out = Trap;
		}
		break;
	}
	case ESpawn::Swing:
	{
		const FTransform T(Rot, Spec.Location);
		if (ANagaraSwingTrap* Trap = World->SpawnActorDeferred<ANagaraSwingTrap>(ANagaraSwingTrap::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Trap->PhaseOffset = Spec.Offset;
			Trap->FinishSpawning(T);
			Trap->SetTrapMaterials(BarkMat, RopeMat);
			Out = Trap;
		}
		break;
	}
	case ESpawn::Enemy:
	{
		if (!RaiderClass)
		{
			break;
		}
		const float Scale = Spec.bFlag ? 1.25f : 1.f;
		const FTransform T(Rot, Spec.Location + FVector(0.f, 0.f, 100.f * Scale + 5.f), FVector(Scale));
		if (ANagaraEnemy* E = World->SpawnActorDeferred<ANagaraEnemy>(RaiderClass, T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			E->bPassive = true; // asleep until the hero comes close
			const int32 D = FMath::Max(Spec.Param, 1);
			if (Spec.bFlag)
			{
				E->ConfigureStats(220.f + 20.f * (D - 1), 18.f + D, 28.f + D);
				E->MaxPoise = 60.f;
				E->GuardChance = 0.4f;
			}
			else
			{
				E->ConfigureStats(90.f + 15.f * (D - 1), 12.f + (D - 1), 20.f + 2.f * (D - 1));
			}
			E->FinishSpawning(T);
			Out = E;
		}
		break;
	}
	case ESpawn::Breakable:
		if (BreakableClass)
		{
			Out = World->SpawnActor<ANagaraBreakableActor>(BreakableClass, Spec.Location, Rot);
			DisableNavOn(Out);
		}
		break;
	case ESpawn::Gate:
		if (GateClass)
		{
			Out = World->SpawnActor<ANagaraGate>(GateClass, Spec.Location, Rot);
			DisableNavOn(Out);
		}
		break;
	case ESpawn::Plate:
		if (PlateClass)
		{
			Out = World->SpawnActor<ANagaraPressurePlate>(PlateClass, Spec.Location, Rot);
		}
		break;
	case ESpawn::Block:
		if (BlockClass)
		{
			Out = World->SpawnActor<ANagaraPushableBlock>(BlockClass, Spec.Location, Rot);
			DisableNavOn(Out);
		}
		break;
	}
	Spec.Actor = Out;
	Spec.bSpawned = Out != nullptr;
	return Out;
}

void ANagaraMapGenerator::ActivateChunk(int32 Index)
{
	FChunkRuntime& RT = Runtime[Index];
	RT.bActive = true;
	ANagaraGate* Gate = nullptr;
	ANagaraPressurePlate* Plate = nullptr;
	bool bNewPlate = false;
	for (FSpawnSpec& Spec : RT.Specs)
	{
		if (!Spec.bConsumed && !Spec.Actor.IsValid())
		{
			AActor* A = SpawnSpec(Index, Spec);
			bNewPlate |= Spec.Kind == ESpawn::Plate && A != nullptr;
		}
		if (Spec.Kind == ESpawn::Gate) { Gate = Cast<ANagaraGate>(Spec.Actor.Get()); }
		if (Spec.Kind == ESpawn::Plate) { Plate = Cast<ANagaraPressurePlate>(Spec.Actor.Get()); }
	}
	if (bNewPlate && Plate && Gate)
	{
		Plate->AddTarget(Gate, true);
	}
}

void ANagaraMapGenerator::DeactivateChunk(int32 Index)
{
	FChunkRuntime& RT = Runtime[Index];
	UpdateChunk(Index, FVector(1.0e9f)); // record what was collected or defeated before anything is removed
	for (FSpawnSpec& Spec : RT.Specs)
	{
		if (Spec.bPersistent)
		{
			continue;
		}
		if (AActor* A = Spec.Actor.Get())
		{
			A->Destroy();
		}
		Spec.Actor = nullptr;
		Spec.bSpawned = false;
	}
	if (RT.CampState == 1)
	{
		RT.CampState = 0;
	}
	RT.bActive = false;
}

void ANagaraMapGenerator::UpdateChunk(int32 Index, const FVector& PlayerLocation)
{
	FChunkRuntime& RT = Runtime[Index];
	const FNagaraChunk& Chunk = Layout.Chunks[Index];
	const FVector C = ChunkCenter(Layout.Cell(Index));
	TArray<FVector> Drops;
	int32 Alive = 0;
	bool bHurt = false;

	for (FSpawnSpec& Spec : RT.Specs)
	{
		if (!Spec.bSpawned || Spec.bConsumed)
		{
			continue;
		}
		switch (Spec.Kind)
		{
		case ESpawn::Pickup:
			Spec.bConsumed = !Spec.Actor.IsValid(); // collected
			break;
		case ESpawn::Enemy:
		{
			ANagaraEnemy* E = Cast<ANagaraEnemy>(Spec.Actor.Get());
			if (E && E->IsCombatAlive())
			{
				Spec.LastLocation = E->GetActorLocation();
				bHurt |= E->CurrentHP < E->GetMaxHP() - 0.5f;
				++Alive;
			}
			else
			{
				Spec.bConsumed = true;
				if (DropRng.FRand() < EnemyDropChance)
				{
					Drops.Add(FVector(Spec.LastLocation.X, Spec.LastLocation.Y, C.Z + 90.f));
				}
			}
			break;
		}
		case ESpawn::Breakable:
		{
			const ANagaraBreakableActor* B = Cast<ANagaraBreakableActor>(Spec.Actor.Get());
			Spec.bConsumed = !B || B->IsBroken();
			break;
		}
		default:
			break;
		}
	}
	for (const FVector& At : Drops)
	{
		SpawnSpec(Index, AddSpec(Index, ESpawn::Pickup, At, 0.f, int32(ANagaraPickup::RollType(DropRng, false))));
	}

	if (RT.NumEnemySpecs == 0 || RT.CampState == 2)
	{
		return;
	}
	const bool bElite = Chunk.Type == ENagaraChunkType::Elite;
	UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>();
	bool bAnySpawned = false;
	for (const FSpawnSpec& Spec : RT.Specs)
	{
		bAnySpawned |= Spec.Kind == ESpawn::Enemy && (Spec.bSpawned || Spec.bConsumed);
	}
	if (Alive == 0 && bAnySpawned)
	{
		// camp cleared: its reward appears where the fire was
		RT.CampState = 2;
		SpawnSpec(Index, AddSpec(Index, ESpawn::Pickup, C + FVector(0.f, 0.f, 90.f), 0.f, int32(ANagaraPickup::RollType(DropRng, bElite)), bElite));
		if (Route)
		{
			Route->ShowBanner(bElite ? NSLOCTEXT("Nagara", "EliteDown", "WARDEN DEFEATED") : NSLOCTEXT("Nagara", "CampDown", "CAMP CLEARED"), FText::GetEmpty(), 2.f);
		}
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN %s at chunk %d cleared"), bElite ? TEXT("elite ground") : TEXT("camp"), Index);
		return;
	}
	const float Dist = float(FVector::Dist2D(PlayerLocation, C));
	const bool bWake = RT.CampState == 0 && (Dist < WakeDistance || bHurt);
	const bool bSleep = RT.CampState == 1 && Dist > LeashDistance;
	if (bWake || bSleep)
	{
		RT.CampState = bWake ? 1 : 0;
		for (FSpawnSpec& Spec : RT.Specs)
		{
			if (ANagaraEnemy* E = Spec.Kind == ESpawn::Enemy ? Cast<ANagaraEnemy>(Spec.Actor.Get()) : nullptr)
			{
				E->SetPassive(!bWake);
			}
		}
		if (bWake && Route)
		{
			Route->ShowBanner(bElite ? NSLOCTEXT("Nagara", "EliteWake", "A STRONGER FOE") : NSLOCTEXT("Nagara", "CampWake", "RAIDERS"), FText::GetEmpty(), 1.8f);
		}
	}
}

void ANagaraMapGenerator::UpdateStreaming()
{
	const ANagaraCharacter* P = Player.Get();
	if (!P)
	{
		return;
	}
	const FVector PlayerLocation = P->GetActorLocation();
	PlayerCell = WorldToCell(PlayerLocation);
	if (IsWorldV2())
	{
		UpdateStreamingV2(PlayerLocation);
		return;
	}

	for (int32 DY = -ActiveRadius; DY <= ActiveRadius; ++DY)
	{
		for (int32 DX = -ActiveRadius; DX <= ActiveRadius; ++DX)
		{
			const FIntPoint Q = PlayerCell + FIntPoint(DX, DY);
			if (!Layout.IsInside(Q))
			{
				continue;
			}
			const int32 Index = Layout.Index(Q);
			if (FMath::Abs(DX) <= 1 && FMath::Abs(DY) <= 1)
			{
				Runtime[Index].bRevealed = true;
			}
			if (!Runtime[Index].bActive)
			{
				ActivateChunk(Index);
				ActiveChunks.Add(Index);
			}
		}
	}
	for (auto It = ActiveChunks.CreateIterator(); It; ++It)
	{
		const FIntPoint Q = Layout.Cell(*It);
		if (FMath::Max(FMath::Abs(Q.X - PlayerCell.X), FMath::Abs(Q.Y - PlayerCell.Y)) > ActiveRadius + 1)
		{
			DeactivateChunk(*It);
			It.RemoveCurrent();
		}
		else
		{
			UpdateChunk(*It, PlayerLocation);
		}
	}

	// name a place the first time the hero walks into it
	if (Layout.IsInside(PlayerCell) && !Runtime[Layout.Index(PlayerCell)].bAnnounced)
	{
		Runtime[Layout.Index(PlayerCell)].bAnnounced = true;
		const TCHAR* Name = nullptr;
		const TCHAR* Objective = nullptr;
		switch (Layout.At(PlayerCell).Type) // descriptive placeholders, not lore
		{
		case ENagaraChunkType::Ruin: Name = TEXT("OLD RUIN"); break;
		case ENagaraChunkType::TrapGround: Name = TEXT("OLD TRAPS"); break;
		case ENagaraChunkType::Puzzle: Name = TEXT("SEALED CACHE"); Objective = TEXT("Push the stone onto the plate to open the cache"); break;
		case ENagaraChunkType::Ford: Name = TEXT("RIVER FORD"); break;
		case ENagaraChunkType::Goal: Name = TEXT("THE SHRINE"); Objective = TEXT("Reach the relic beyond the flame"); break;
		default: break;
		}
		if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
		{
			if (Name) { Route->ShowBanner(FText::FromString(Name), FText::GetEmpty(), 2.f); }
			if (Objective) { Route->SetObjective(FText::FromString(Objective)); }
		}
	}
}

int32 ANagaraMapGenerator::CountLiveActors() const
{
	int32 Live = 0;
	for (const FChunkRuntime& RT : Runtime)
	{
		for (const FSpawnSpec& Spec : RT.Specs)
		{
			Live += Spec.Actor.IsValid() ? 1 : 0;
		}
	}
	return Live;
}

// ------------------------------------------------------------------ scripted check

void ANagaraMapGenerator::CheckRecord(const FString& Name, bool bPass, const FString& Detail)
{
	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	(bPass ? Run->CheckPassed : Run->CheckFailed)++;
	Run->CheckRows.Add(FString::Printf(TEXT("%d,%d,%d,%s,%s,\"%s\""), Run->GetLoop(), Run->GetLevel(), Layout.Seed, *Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail.Replace(TEXT("\""), TEXT("'"))));
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CHECK L%d seed %-11d %-10s %s  %s"), Run->GetLevel(), Layout.Seed, *Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);

	// video memory at every stage, so a loop that leaves memory behind shows as growth from loop to loop (C30)
	FRHIMemoryStats Mem;
	RHIGetMemoryStats(Mem);
	FTextureMemoryStats Tex;
	RHIGetTextureMemoryStats(Tex);
	FStreamingManagerCollection& Streaming = IStreamingManager::Get();
	const double MB = 1024.0 * 1024.0;
	// every instanced mesh component alive in the process, not only this world's: an old world left behind shows here
	const float UsedMB = float(Mem.UsedLocal / MB);
	float& Peak = Run->GetLoop() <= 1 ? Run->CheckGpuPeakLoop1MB : Run->CheckGpuPeakLaterMB;
	Peak = FMath::Max(Peak, UsedMB);
	Run->CheckGpuWorstOverMB = FMath::Max(Run->CheckGpuWorstOverMB, float(Mem.DemotedLocal / MB));
	int32 AllInstances = 0, AllComponents = 0;
	for (TObjectIterator<UInstancedStaticMeshComponent> It; It; ++It)
	{
		if (!It->IsTemplate())
		{
			AllInstances += It->GetInstanceCount();
			++AllComponents;
		}
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_MEM loop %d L%d %-10s gpu used %.0f of budget %.0f MB, over budget %.1f MB; textures streamed %.0f + fixed %.0f MB, pool %.0f MB; %d instances in %d components (this world built %d)"),
		Run->GetLoop(), Run->GetLevel(), *Name, Mem.UsedLocal / MB, Mem.BudgetLocal / MB, Mem.DemotedLocal / MB,
		Tex.StreamingMemorySize / MB, Tex.NonStreamingMemorySize / MB, Streaming.IsTextureStreamingEnabled() ? Streaming.GetTextureStreamingManager().GetPoolSize() / MB : 0.0,
		AllInstances, AllComponents, NumInstances);
}

void ANagaraMapGenerator::CheckTeleport(const FVector& Location)
{
	if (ANagaraCharacter* P = Player.Get())
	{
		P->GetCombat()->ResetCombat();
		P->GetCharacterMovement()->StopMovementImmediately();
		FVector At = Location;
		if (IsWorldV2())
		{
			// on rolling ground a spot beside a pad can stand higher than the pad: never put the hero inside a hill
			// (the physics then pushes them out somewhere else, once right into a camp's wake range)
			At.Z = FMath::Max(At.Z, Terrain->GroundZAt(At) + P->GetSimpleCollisionHalfHeight() + 10.f);
		}
		P->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
		NextStreamTime = 0.0; // stream around the new place at once
	}
}

void ANagaraMapGenerator::TickCheck(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	const double Now = World->GetTimeSeconds();
	const double T = Now - CheckStageTime;
	ANagaraCharacter* P = Player.Get();
	UNagaraCombatComponent* Combat = P ? P->GetCombat() : nullptr;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	auto Next = [&](int32 Stage) { CheckStage = Stage; CheckStep = 0; CheckStageTime = Now; };
	auto Shot = [&](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / (TEXT("NagaraMap_") + Name + TEXT(".png")), true, false); };
	auto Finish = [&]()
	{
		FString Csv = TEXT("Loop,Level,Seed,Check,Result,Detail\n");
		for (const FString& Row : Run->CheckRows) { Csv += Row + TEXT("\n"); }
		const FString Path = FPaths::ProjectSavedDir() / TEXT("Profiling") / FString::Printf(TEXT("NagaraMapCheck_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
		FFileHelper::SaveStringToFile(Csv, *Path);
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CHECK SUMMARY %d/%d passed -> %s"), Run->CheckPassed, Run->CheckPassed + Run->CheckFailed, *Path);
		Next(100);
	};
	if (!P || !Combat)
	{
		return;
	}
	const float FeetUp = P->GetSimpleCollisionHalfHeight() + 10.f;

	switch (CheckStage)
	{
	case 0: // wait for the navmesh to settle around the new level
	{
		if (T < 3.0 || (Nav && Nav->IsNavigationBuildInProgress() && T < 240.0))
		{
			return;
		}
		CheckValue = float(T);
		if (Run->CheckExpectLoopAfterDeath != 0)
		{
			CheckRecord(TEXT("DeathLoop"), Run->GetLoop() == Run->CheckExpectLoopAfterDeath && Run->GetLevel() == 1 && FMath::IsNearlyEqual(Combat->DamageMultiplier, 1.f),
				FString::Printf(TEXT("after death: loop %d (expected %d), level %d, damage x%.2f, new seed %d"), Run->GetLoop(), Run->CheckExpectLoopAfterDeath, Run->GetLevel(), Combat->DamageMultiplier, Run->GetSeed()));
			// video memory (C30): never over the budget Windows gives the game, and a new loop leaves nothing behind
			// (loop 2 is read a few seconds after loading, before it streams in fully, so it should be at or below loop 1)
			const float Loop1 = Run->CheckGpuPeakLoop1MB, Later = Run->CheckGpuPeakLaterMB;
			CheckRecord(TEXT("VideoMem"), Run->CheckGpuWorstOverMB <= 0.f && Loop1 > 0.f && Later <= Loop1 * 1.1f,
				FString::Printf(TEXT("peak %.0f MB in loop 1, %.0f MB in loop 2 (limit +10%%); worst over budget %.1f MB (limit 0)"), Loop1, Later, Run->CheckGpuWorstOverMB));
			Finish();
			return;
		}
		if (Run->CheckExpectLevel != 0)
		{
			CheckRecord(TEXT("NextLevel"), Run->GetLevel() == Run->CheckExpectLevel && FMath::IsNearlyEqual(Combat->DamageMultiplier, Run->CheckExpectDamageMultiplier, 0.01f),
				FString::Printf(TEXT("after the goal: level %d (expected %d), %d chunks long, damage x%.2f carried (expected x%.2f), buffs [%s]"),
					Run->GetLevel(), Run->CheckExpectLevel, Layout.Length, Combat->DamageMultiplier, Run->CheckExpectDamageMultiplier, *Run->GetBuffSummary()));
		}
		Next(1);
		return;
	}

	case 1: // the level as built
	{
		if (IsWorldV2())
		{
			// v2: the validator walks the whole world's walking grid (every site reachable, two separate routes,
			// walkable share); local navmesh paths are tested near sites in stage 5, where the navigation box is
			const FNagaraTerrain& TV = Terrain->GetTerrain();
			const FString ProblemV2 = NagaraTerrain::Validate(TV);
			// 5000 ms since erosion (handmade-pieces design, section 4); it was 3000
			CheckRecord(TEXT("Layout"), ProblemV2.IsEmpty() && BuildMs < 5000.0, FString::Printf(TEXT("%s; built in %.0f ms, %d instances, navmesh settled after %.0f s; score %.2f. %s"),
				ProblemV2.IsEmpty() ? TEXT("valid") : *ProblemV2, BuildMs, NumInstances, CheckValue, NagaraTerrain::Score(TV), *NagaraTerrain::Describe(TV)));
			const TArray<FVector2D> Route = NagaraTerrain::FindWalkPath(TV, TV.Sites[TV.StartSite].Local, TV.Sites[TV.GoalSite].Local);
			CheckRecord(TEXT("Paths"), Route.Num() > 0 && NagaraTerrain::CountSeparateRoutes(TV) >= 2,
				FString::Printf(TEXT("start to goal on foot over the walking grid: %.0f m; separate routes %d"), Route.Num() * TV.Spec.WalkCell / 100.f, NagaraTerrain::CountSeparateRoutes(TV)));
		}
		else
		{
		const FString Problem = NagaraMap::Validate(Layout);
		CheckRecord(TEXT("Layout"), Problem.IsEmpty() && BuildMs < 2000.0, FString::Printf(TEXT("%s; built in %.0f ms, %d instances, navmesh settled after %.0f s. %s"),
			Problem.IsEmpty() ? TEXT("valid") : *Problem, BuildMs, NumInstances, CheckValue, *NagaraMap::Describe(Layout)));

		const FVector From = ChunkCenter(Layout.Start) + FVector(-300.f, 0.f, 50.f);
		// test points are snapped onto the navmesh first: a point inside a trunk or a rock is not a broken route
		auto OnNav = [&](const FVector& Point, FVector& Out)
		{
			FNavLocation Loc;
			// a thin search box: only the ground, never the top of a boulder or ruin wall just above it
			// (test points are 50 cm above the ground; boulders are at least 75 cm tall)
			if (Nav && Nav->ProjectPointToNavigation(Point - FVector(0.f, 0.f, 40.f), Loc, FVector(450.f, 450.f, 42.f)))
			{
				Out = Loc.Location;
				return true;
			}
			return false;
		};
		auto PathBetween = [&](const FVector& A, const FVector& B, float* OutLength = nullptr)
		{
			FVector NA, NB;
			if (OutLength) { *OutLength = 0.f; }
			if (!OnNav(A, NA) || !OnNav(B, NB))
			{
				return false;
			}
			UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, NA, NB, P);
			if (OutLength) { *OutLength = Path ? float(Path->GetPathLength()) : 0.f; }
			return Path && Path->IsValid() && !Path->IsPartial();
		};
		auto PathTo = [&](const FVector& To, float* OutLength = nullptr) { return PathBetween(From, To, OutLength); };
		float GoalLength = 0.f;
		const bool bGoal = PathTo(ChunkCenter(Layout.Goal) + FVector(-900.f, 0.f, 50.f), &GoalLength);
		FRandomStream Rng(Layout.Seed + 17);
		int32 Sampled = 0, Reached = 0;
		FString Missed;
		for (int32 Try = 0; Try < 400 && Sampled < 40; ++Try)
		{
			const int32 Index = Rng.RandRange(0, Layout.Chunks.Num() - 1);
			const ENagaraChunkType Type = Layout.Chunks[Index].Type;
			if (!NagaraMap::IsWalkable(Type) || Type == ENagaraChunkType::Secret || Type == ENagaraChunkType::Puzzle)
			{
				continue;
			}
			++Sampled;
			// off-centre: the middle of a chunk can hold a pedestal or a pillar
			if (PathTo(ChunkCenter(Layout.Cell(Index)) + FVector(-1150.f, -1150.f, 50.f))) { ++Reached; }
			else
			{
				const FIntPoint Cell = Layout.Cell(Index);
				Missed += FString::Printf(TEXT("(%d,%d) "), Cell.X, Cell.Y);
				// which parts of the chunk are cut off, and what surrounds it
				FString Info;
				for (const FVector2D& Off : { FVector2D(0, 0), FVector2D(1150, 1150), FVector2D(-1150, 1150), FVector2D(1150, -1150), FVector2D(-1150, -1150), FVector2D(-700, -700) })
				{
					Info += FString::Printf(TEXT("(%.0f,%.0f)=%d "), Off.X, Off.Y, PathTo(ChunkCenter(Cell) + FVector(Off.X, Off.Y, 50.f)));
				}
				for (int32 Dir = 0; Dir < 4; ++Dir)
				{
					const FIntPoint Q = Cell + NagaraMap::DirOffset(Dir);
					Info += FString::Printf(TEXT("| dir%d edge %d type %d tier %d "), Dir, int32(Layout.GetEdge(Cell, Dir)), Layout.IsInside(Q) ? int32(Layout.At(Q).Type) : -1, Layout.IsInside(Q) ? int32(Layout.At(Q).Tier) : -1);
				}
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_TRACE unreachable chunk (%d,%d) type %d tier %d: %s"), Cell.X, Cell.Y, int32(Type), int32(Layout.Chunks[Index].Tier), *Info);
			}
		}
		CheckRecord(TEXT("Paths"), bGoal && Reached == Sampled, FString::Printf(TEXT("start to goal on foot %s (%.0f m); %d/%d sampled chunks reachable %s"),
			bGoal ? TEXT("complete") : TEXT("BROKEN"), GoalLength / 100.f, Reached, Sampled, *Missed));

		// which kind of crossing does the navmesh fail on? (short paths between neighbouring chunks)
		{
			int32 Tried[2] = { 0, 0 }, Ok[2] = { 0, 0 }, FordTried = 0, FordOk = 0;
			for (int32 Try = 0; Try < 4000 && (Tried[0] < 40 || Tried[1] < 40); ++Try)
			{
				const int32 Index = Rng.RandRange(0, Layout.Chunks.Num() - 1);
				const int32 Dir = Rng.RandRange(0, 1);
				const FIntPoint A = Layout.Cell(Index);
				const FIntPoint B = A + NagaraMap::DirOffset(Dir);
				const ENagaraEdge Edge = Layout.GetEdge(A, Dir);
				if (!Layout.IsInside(B) || (Edge != ENagaraEdge::Open && Edge != ENagaraEdge::Ramp))
				{
					continue;
				}
				const int32 Kind = Edge == ENagaraEdge::Ramp ? 1 : 0;
				if (Tried[Kind] >= 40)
				{
					continue;
				}
				const FVector PA = ChunkCenter(A) + FVector(-1150.f, -1150.f, 50.f);
				const FVector PB = ChunkCenter(B) + FVector(-1150.f, -1150.f, 50.f);
				const bool bOk = PathBetween(PA, PB);
				if (!bOk)
				{
					FVector NA, NB;
					UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_TRACE crossing failed (%d,%d) type %d tier %d -> (%d,%d) type %d tier %d, edge %d; on navmesh: %d / %d"),
						A.X, A.Y, int32(Layout.At(A).Type), int32(Layout.At(A).Tier), B.X, B.Y, int32(Layout.At(B).Type), int32(Layout.At(B).Tier), int32(Edge), OnNav(PA, NA), OnNav(PB, NB));
				}
				const bool bFord = Layout.At(A).Type == ENagaraChunkType::Ford || Layout.At(B).Type == ENagaraChunkType::Ford;
				if (bFord) { ++FordTried; FordOk += bOk ? 1 : 0; continue; }
				++Tried[Kind];
				Ok[Kind] += bOk ? 1 : 0;
			}
			CheckRecord(TEXT("Crossings"), Ok[0] == Tried[0] && Ok[1] == Tried[1] && FordOk == FordTried,
				FString::Printf(TEXT("navmesh joins neighbours across: open ground %d/%d, ramps %d/%d, fords %d/%d"), Ok[0], Tried[0], Ok[1], Tried[1], FordOk, FordTried));
		}

		} // chunk-grid layout checks
		const int32 Live = CountLiveActors();
		if (IsWorldV2())
		{
			// v2 sites stand 55 m or more apart, so the start may rightly have nothing near it. Check the promise
			// itself: everything at sites in range exists, nothing at sites out of range does.
			int32 Missing = 0, Stray = 0, InRange = 0;
			for (int32 i = 0; i < Runtime.Num(); ++i)
			{
				const float D = FVector::Dist2D(SiteCenters[i], P->GetActorLocation());
				for (const FSpawnSpec& Spec : Runtime[i].Specs)
				{
					if (Spec.bConsumed) { continue; }
					if (D < SiteActiveDistance) { ++InRange; Missing += Spec.Actor.IsValid() ? 0 : 1; }
					else if (D > SiteActiveDistance + 2000.f && Spec.Actor.IsValid() && !Spec.bPersistent) { ++Stray; }
				}
			}
			CheckRecord(TEXT("Streaming"), Missing == 0 && Stray == 0 && Live < NumSpecs / 4,
				FString::Printf(TEXT("%d of %d enemies, traps and pickups exist (%d sites active): %d expected in range, %d missing, %d out of range"),
					Live, NumSpecs, ActiveChunks.Num(), InRange, Missing, Stray));
		}
		else
		CheckRecord(TEXT("Streaming"), Live > 0 && Live < NumSpecs / 4, FString::Printf(TEXT("%d of %d enemies, traps and pickups exist at the start (%d chunks active)"), Live, NumSpecs, ActiveChunks.Num()));

		if (Run->CheckRunsDone >= 1)
		{
			// second level: layout and paths only, then die on purpose to test the loop
			Run->CheckExpectLevel = 0;
			Run->CheckExpectLoopAfterDeath = Run->GetLoop() + 1;
			FNagaraHit Hit;
			Hit.Damage = 100000.f;
			Hit.bGuardBreak = true;
			Hit.Instigator = this;
			Hit.Origin = P->GetActorLocation() + P->GetActorForwardVector() * 100.f;
			Hit.ImpactPoint = P->GetActorLocation();
			P->ReceiveCombatHit(Hit);
			Next(99);
			return;
		}
		Next(2);
		return;
	}

	case 2: // a look at the whole level from above
	{
		if (CheckStep == 0)
		{
			FActorSpawnParameters Params;
			const FVector Mid = (ChunkCenter(Layout.Start) + ChunkCenter(Layout.Goal)) * 0.5f;
			const FVector CamAt = IsWorldV2() ? Terrain->ToWorld(FVector2D(Terrain->GetTerrain().SizeX * 0.5f, 0.f), 110000.f)
				: FVector(Mid.X, GetActorLocation().Y + (Layout.Width * 0.5f - Layout.Start.Y) * ChunkSize, 62000.f);
			ACameraActor* Cam = World->SpawnActor<ACameraActor>(CamAt, FRotator(-90.f, 0.f, 0.f), Params);
			if (PC && Cam) { PC->SetViewTarget(Cam); }
			CheckStep = 1;
		}
		else if (CheckStep == 1 && T > 2.5) { Shot(TEXT("Overview")); CheckStep = 2; }
		else if (CheckStep == 2 && T > 3.5)
		{
			if (PC) { PC->SetViewTarget(P); }
			// frame-rate spots: the start, halfway along the hinted route, and beside the goal
			CheckSpots.Reset();
			CheckSpots.Add(ChunkCenter(Layout.Start) + FVector(-300.f, 0.f, FeetUp));
			if (IsWorldV2())
			{
				// the site nearest halfway between start and goal
				const FVector Half = (ChunkCenter(Layout.Start) + ChunkCenter(Layout.Goal)) * 0.5f;
				CheckSpots.Add(ChunkCenter(WorldToCell(Half)) + FVector(-1150.f, -1150.f, FeetUp));
			}
			else
			{
				const int32 HalfDist = Layout.At(Layout.Goal).Distance / 2;
				for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
				{
					if (Layout.Chunks[i].bOnPath && Layout.Chunks[i].Distance == HalfDist && Layout.Chunks[i].Type != ENagaraChunkType::Ford)
					{
						CheckSpots.Add(ChunkCenter(Layout.Cell(i)) + FVector(-1150.f, -1150.f, FeetUp));
						break;
					}
				}
			}
			CheckSpots.Add(ChunkCenter(Layout.Goal) + FVector(-1000.f, 0.f, FeetUp));
			CheckIndex = 0;
			CheckText.Reset();
			CheckValue = 1000.f;
			Next(3);
		}
		return;
	}

	case 3: // frame rate
	{
		if (CheckIndex >= CheckSpots.Num())
		{
			const float FpsGoal = NagaraWorld::PerfGoalFps(60.f);
			CheckRecord(TEXT("Perf"), CheckValue >= FpsGoal, CheckText + FString::Printf(TEXT("(need %.0f)"), FpsGoal));
			Next(4);
			return;
		}
		if (CheckStep == 0) { CheckTeleport(CheckSpots[CheckIndex]); if (PC) { PC->SetControlRotation(FRotator(-8.f, 0.f, 0.f)); } CheckStep = 1; CheckStageTime = Now; }
		else if (CheckStep == 1 && T > 3.0) { CheckStep = 2; CheckFrames = 0; CheckClock = FPlatformTime::Seconds(); }
		else if (CheckStep == 2)
		{
			++CheckFrames;
			const double Elapsed = FPlatformTime::Seconds() - CheckClock;
			if (Elapsed >= 2.5)
			{
				const float Fps = float(CheckFrames / Elapsed);
				CheckValue = FMath::Min(CheckValue, Fps);
				static const TCHAR* Names[] = { TEXT("start"), TEXT("middle"), TEXT("goal") };
				CheckText += FString::Printf(TEXT("%s %.0f fps, %d live actors; "), Names[FMath::Min(CheckIndex, 2)], Fps, CountLiveActors());
				Shot(FString::Printf(TEXT("Loop%d_%s"), Run->GetLoop(), Names[FMath::Min(CheckIndex, 2)]));
				++CheckIndex;
				CheckStep = 0;
			}
		}
		return;
	}

	case 4: // a camp, for real: asleep, woken, defeated, rewarded, and remembered after walking away
	{
		if (CheckStep == 0)
		{
			CheckCamp = INDEX_NONE;
			for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
			{
				if (Layout.Chunks[i].Type == ENagaraChunkType::Camp && (CheckCamp == INDEX_NONE || Layout.Chunks[i].Distance < Layout.Chunks[CheckCamp].Distance))
				{
					CheckCamp = i;
				}
			}
			if (CheckCamp == INDEX_NONE) { CheckRecord(TEXT("Camp"), false, TEXT("no camp in this level")); Next(5); return; }
			CheckMark = ChunkCenter(Layout.Cell(CheckCamp));
			{
				const FChunkRuntime& R0 = Runtime[CheckCamp];
				FString Hp;
				for (const FSpawnSpec& Spec : R0.Specs)
				{
					if (const ANagaraEnemy* E = Spec.Kind == ESpawn::Enemy ? Cast<ANagaraEnemy>(Spec.Actor.Get()) : nullptr)
					{
						Hp += FString::Printf(TEXT("%.0f/%.0f at %s; "), E->CurrentHP, E->GetMaxHP(), *E->GetActorLocation().ToCompactString());
					}
				}
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_TRACE camp %d at %s: state %d, active %d, %.0f m from the hero; raiders %s"),
					CheckCamp, *CheckMark.ToCompactString(), R0.CampState, R0.bActive, FVector::Dist2D(CheckMark, P->GetActorLocation()) / 100.f, *Hp);
			}
			CheckTeleport(CheckMark + FVector(-1080.f, -1080.f, FeetUp)); // inside the chunk, outside the wake distance
			CheckStep = 1; CheckStageTime = Now;
			return;
		}
		FChunkRuntime& RT = Runtime[CheckCamp];
		int32 Alive = 0, Awake = 0;
		for (const FSpawnSpec& Spec : RT.Specs)
		{
			if (const ANagaraEnemy* E = Spec.Kind == ESpawn::Enemy ? Cast<ANagaraEnemy>(Spec.Actor.Get()) : nullptr)
			{
				Alive += E->IsCombatAlive() ? 1 : 0;
				Awake += E->IsCombatAlive() && !E->bPassive ? 1 : 0;
			}
		}
		if (CheckStep == 1 && T > 1.5)
		{
			CheckText = FString::Printf(TEXT("%d raiders asleep at 15 m (awake %d)"), Alive, Awake);
			if (Alive < 2 || Awake != 0) { CheckRecord(TEXT("Camp"), false, CheckText); Next(5); return; }
			CheckTeleport(CheckMark + FVector(-750.f, 0.f, FeetUp));
			CheckStep = 2; CheckStageTime = Now;
		}
		else if (CheckStep == 2 && T > 1.5)
		{
			CheckText += FString::Printf(TEXT("; at 7.5 m awake %d/%d"), Awake, Alive);
			if (Awake != Alive || RT.CampState != 1) { CheckRecord(TEXT("Camp"), false, CheckText); Next(5); return; }
			Shot(FString::Printf(TEXT("Loop%d_Camp"), Run->GetLoop()));
			for (FSpawnSpec& Spec : RT.Specs)
			{
				if (ANagaraEnemy* E = Spec.Kind == ESpawn::Enemy ? Cast<ANagaraEnemy>(Spec.Actor.Get()) : nullptr)
				{
					FNagaraHit Hit;
					Hit.Damage = 100000.f;
					Hit.PoiseDamage = 1000.f;
					Hit.bGuardBreak = true;
					Hit.Instigator = P;
					Hit.Origin = P->GetActorLocation();
					Hit.ImpactPoint = E->GetActorLocation();
					E->ReceiveCombatHit(Hit);
				}
			}
			CheckStep = 3; CheckStageTime = Now;
		}
		else if (CheckStep == 3 && (RT.CampState == 2 ? T > 1.5 : T > 6.0))
		{
			AActor* Reward = nullptr;
			for (const FSpawnSpec& Spec : RT.Specs)
			{
				if (Spec.Kind == ESpawn::Pickup && Spec.Actor.IsValid() && FVector::Dist2D(Spec.Location, CheckMark) < 50.f) { Reward = Spec.Actor.Get(); }
			}
			CheckText += FString::Printf(TEXT("; cleared %d, reward %s"), RT.CampState == 2, Reward ? TEXT("spawned") : TEXT("MISSING"));
			if (RT.CampState != 2 || !Reward) { CheckRecord(TEXT("Camp"), false, CheckText); Next(5); return; }
			CheckTeleport(Reward->GetActorLocation() + FVector(0.f, 0.f, 20.f));
			CheckStep = 4; CheckStageTime = Now;
		}
		else if (CheckStep == 4 && T > 1.2)
		{
			bool bLeft = false;
			for (const FSpawnSpec& Spec : RT.Specs)
			{
				bLeft |= Spec.Kind == ESpawn::Pickup && Spec.Actor.IsValid() && FVector::Dist2D(Spec.Location, CheckMark) < 50.f;
			}
			CheckRecord(TEXT("Camp"), !bLeft, CheckText + (bLeft ? TEXT("; reward NOT collected") : TEXT("; reward collected")));
			// walk far away: to the start, or to the goal if the camp is too near the start to go out of range
			const FIntPoint CampCell = Layout.Cell(CheckCamp);
			const bool bStartIsFar = IsWorldV2() ? FVector::Dist2D(CheckMark, ChunkCenter(Layout.Start)) > SiteActiveDistance + 4000.f
				: FMath::Max(FMath::Abs(CampCell.X - Layout.Start.X), FMath::Abs(CampCell.Y - Layout.Start.Y)) > ActiveRadius + 2;
			CheckTeleport(bStartIsFar ? ChunkCenter(Layout.Start) + FVector(-300.f, 0.f, FeetUp) : ChunkCenter(Layout.Goal) + FVector(-1000.f, 0.f, FeetUp));
			CheckStep = 5; CheckStageTime = Now;
		}
		else if (CheckStep == 5 && T > 2.0)
		{
			int32 Left = 0;
			for (const FSpawnSpec& Spec : RT.Specs) { Left += Spec.Actor.IsValid() ? 1 : 0; }
			CheckText = FString::Printf(TEXT("far away: chunk active %d, %d of its actors left"), RT.bActive, Left);
			CheckValue = float(Left);
			CheckTeleport(CheckMark + FVector(-1080.f, -1080.f, FeetUp));
			CheckStep = 6; CheckStageTime = Now;
		}
		else if (CheckStep == 6 && T > 2.0)
		{
			CheckRecord(TEXT("Remember"), CheckValue == 0.f && Alive == 0 && RT.CampState == 2,
				CheckText + FString::Printf(TEXT("; back again: %d raiders, camp still cleared %d"), Alive, RT.CampState == 2));
			Next(5);
		}
		return;
	}

	case 5: // walk up a ramp (v2: navigation near sites, and how fast it follows the hero)
	{
		if (IsWorldV2())
		{
			// six sites spread along the level: stand 30 m short of each on the route from the start, time how long the
			// navigation box takes to settle there, then ask for a navmesh path onto the pad
			const FNagaraTerrain& TV = Terrain->GetTerrain();
			if (CheckStep == 0)
			{
				CheckSpots.Reset();
				TArray<int32> Order;
				for (int32 i = 0; i < TV.Sites.Num(); ++i)
				{
					const ENagaraChunkType Type = TV.Sites[i].Chunk.Type;
					if (Type != ENagaraChunkType::Secret && Type != ENagaraChunkType::Puzzle && i != TV.StartSite) { Order.Add(i); }
				}
				Order.Sort([&](int32 A, int32 B) { return TV.Sites[A].Local.X < TV.Sites[B].Local.X; });
				for (int32 k = 0; k < 6 && Order.Num() > 0; ++k)
				{
					CheckSpots.Add(FVector(float(Order[(Order.Num() - 1) * k / 5]), 0.f, 0.f)); // site index in X
				}
				CheckIndex = 0;
				CheckFrames = 0;   // reached
				CheckValue = 0.f;  // worst lag
				CheckText.Reset();
				CheckStep = 1;
				return;
			}
			if (CheckIndex >= CheckSpots.Num())
			{
				CheckRecord(TEXT("NavReach"), CheckFrames == CheckSpots.Num(), FString::Printf(TEXT("%d of %d sites reached by a local navmesh path from 30 m out. %s"), CheckFrames, CheckSpots.Num(), *CheckText));
				// the box's sure cover ahead of the hero is half its width less its step
				const float Cover = (Terrain->NavBoxSize * 0.5f - Terrain->NavBoxStep) / 100.f;
				CheckRecord(TEXT("NavLag"), CheckValue < 10.f && SiteActiveDistance / 100.f <= Cover && LeashDistance / 100.f <= Terrain->NavBoxSize * 0.5f / 100.f,
					FString::Printf(TEXT("worst %.1f s for navigation to settle after a teleport (limit 10); site activation %.0f m and leash %.0f m against %.0f m of sure cover ahead and %.0f m half box"),
						CheckValue, SiteActiveDistance / 100.f, LeashDistance / 100.f, Cover, Terrain->NavBoxSize * 0.5f / 100.f));
				Next(6);
				return;
			}
			const int32 Site = int32(CheckSpots[CheckIndex].X);
			const FVector Pad = ChunkCenter(FIntPoint(Site, 0));
			if (CheckStep == 1)
			{
				const TArray<FVector2D> Route = NagaraTerrain::FindWalkPath(TV, TV.Sites[TV.StartSite].Local, TV.Sites[Site].Local);
				FVector2D Stand = TV.Sites[Site].Local + FVector2D(-3000.f, 0.f);
				for (int32 i = Route.Num() - 1; i >= 0; --i)
				{
					if (FVector2D::Distance(Route[i], TV.Sites[Site].Local) >= 3000.f) { Stand = Route[i]; break; }
				}
				CheckMark = Terrain->ToWorld(Stand, NagaraTerrain::SampleHeight(TV, Stand));
				CheckTeleport(CheckMark + FVector(0.f, 0.f, FeetUp));
				CheckClock = FPlatformTime::Seconds();
				CheckStep = 2; CheckStageTime = Now;
				return;
			}
			if (CheckStep == 2 && T > 0.6 && (!Nav || !Nav->IsNavigationBuildInProgress() || T > 20.0))
			{
				const float Lag = float(FPlatformTime::Seconds() - CheckClock);
				CheckValue = FMath::Max(CheckValue, Lag);
				FNavLocation A, B;
				const FVector Onto = Pad + (CheckMark - Pad).GetSafeNormal2D() * 900.f; // on the pad, toward the hero, clear of the middle
				bool bOk = false;
				if (Nav && Nav->ProjectPointToNavigation(P->GetActorLocation(), A, FVector(300.f, 300.f, 300.f)) && Nav->ProjectPointToNavigation(Onto, B, FVector(300.f, 300.f, 300.f)))
				{
					UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, A.Location, B.Location, P);
					bOk = Path && Path->IsValid() && !Path->IsPartial();
				}
				CheckFrames += bOk ? 1 : 0;
				CheckText += FString::Printf(TEXT("[site %d type %d: %s, settled %.1f s] "), Site, int32(Layout.Chunks[Site].Type), bOk ? TEXT("ok") : TEXT("NO PATH"), Lag);
				++CheckIndex;
				CheckStep = 1;
			}
			return;
		}
		if (CheckStep == 0)
		{
			CheckIndex = INDEX_NONE;
			for (int32 i = 0; i < GRamps.Num(); ++i)
			{
				if (CheckIndex == INDEX_NONE || GRamps[i].LowDistance < GRamps[CheckIndex].LowDistance) { CheckIndex = i; }
			}
			if (CheckIndex == INDEX_NONE) { CheckRecord(TEXT("Ramp"), false, TEXT("no ramp in this level")); Next(6); return; }
			CheckTeleport(GRamps[CheckIndex].Base - GRamps[CheckIndex].Dir * 150.f + FVector(0.f, 0.f, FeetUp));
			CheckStep = 1; CheckStageTime = Now;
		}
		else if (CheckStep == 1 && T > 0.6)
		{
			CheckValue = float(P->GetActorLocation().Z);
			CheckStep = 2; CheckStageTime = Now;
		}
		else if (CheckStep == 2)
		{
			P->AddMovementInput(GRamps[CheckIndex].Dir, 1.f);
			const float Climbed = float(P->GetActorLocation().Z) - CheckValue;
			if (Climbed > TierHeight - 30.f || T > 7.0)
			{
				CheckRecord(TEXT("Ramp"), Climbed > TierHeight - 30.f, FString::Printf(TEXT("walked up %.0f cm of %.0f in %.1f s"), Climbed, TierHeight, T));
				if (Climbed <= TierHeight - 30.f)
				{
					// name what stopped the hero: trace ahead at knee and chest height, and say what the ramp joins
					const FVector Here = P->GetActorLocation();
					const FVector Dir = GRamps[CheckIndex].Dir;
					for (const float Up : { -40.f, 40.f })
					{
						FHitResult Hit;
						FCollisionQueryParams Params(TEXT("RampTrace"), false, P);
						if (World->LineTraceSingleByChannel(Hit, Here + FVector(0.f, 0.f, Up), Here + FVector(0.f, 0.f, Up) + Dir * 400.f, ECC_Pawn, Params))
						{
							const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(Hit.GetComponent());
							UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_TRACE ramp blocked at height %+.0f by %s (mesh %s, instance %d) %.0f cm ahead at %s"), Up,
								*GetNameSafe(Hit.GetComponent()), SM ? *GetNameSafe(SM->GetStaticMesh()) : TEXT("-"), Hit.Item, Hit.Distance, *Hit.ImpactPoint.ToString());
						}
					}
					const FIntPoint LowCell = WorldToCell(GRamps[CheckIndex].Base);
					const FIntPoint HighCell = WorldToCell(GRamps[CheckIndex].Base + Dir * 900.f);
					for (const FIntPoint& C : { LowCell, HighCell })
					{
						if (Layout.IsInside(C))
						{
							UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_TRACE ramp chunk (%d,%d) type %d variant %d tier %d"), C.X, C.Y, int32(Layout.At(C).Type), Layout.At(C).Variant, Layout.At(C).Tier);
						}
					}
				}
				Shot(FString::Printf(TEXT("Loop%d_Ramp"), Run->GetLoop()));
				Next(6);
			}
		}
		return;
	}

	case 6: // wade through a ford
	{
		if (IsWorldV2())
		{
			const FNagaraTerrain& TV = Terrain->GetTerrain();
			if (CheckStep == 0)
			{
				if (TV.Crossings.Num() == 0) { CheckRecord(TEXT("Ford"), true, TEXT("this level has no river")); Next(7); return; }
				// wade where the water is properly wading depth: some fords on narrow streams are nearly dry, which is
				// fine to walk but tests nothing. Search the rivers' courses, fords first, for 15-55 cm of water.
				FVector2D Wade = TV.Crossings[0];
				bool bFound = false;
				for (const FVector2D& C : TV.Crossings)
				{
					const float D = NagaraTerrain::SampleWaterDepth(TV, C);
					if (D > 15.f && D < 55.f) { Wade = C; bFound = true; break; }
				}
				for (int32 w = 0; w < TV.Water.Num() && !bFound; ++w)
				{
					for (const FVector2D& C : TV.Water[w].Course)
					{
						const float D = NagaraTerrain::SampleWaterDepth(TV, C);
						if (!TV.Water[w].bLake && D > 15.f && D < 55.f) { Wade = C; bFound = true; break; }
					}
				}
				CheckMark = Terrain->ToWorld(Wade, NagaraTerrain::SampleHeight(TV, Wade));
				CheckTeleport(CheckMark + FVector(0.f, 0.f, FeetUp));
				CheckStep = 1; CheckStageTime = Now;
			}
			else if (CheckStep == 1 && T > 1.2)
			{
				const float Depth = Terrain->WaterDepthAt(P->GetActorLocation());
				const float Feet = float(P->GetActorLocation().Z - P->GetSimpleCollisionHalfHeight() - Terrain->GroundZAt(P->GetActorLocation()));
				if (FParse::Param(FCommandLine::Get(), TEXT("NagaraMemReport")))
				{
					// -NagaraMemReport: every texture and GPU resource, at the moment memory peaks in the check (C30)
					GEngine->Exec(World, TEXT("ListTextures"));
					GEngine->Exec(World, TEXT("rhi.DumpResourceMemory 40"));
				}
				CheckRecord(TEXT("Ford"), Combat->EnvironmentSpeedScale < 1.f && Depth > 10.f && Depth <= TV.Spec.WadeDepth && FMath::Abs(Feet) < 60.f,
					FString::Printf(TEXT("standing in %.0f cm of water, feet %.0f cm from the bed, speed x%.2f"), Depth, Feet, Combat->EnvironmentSpeedScale));
				Shot(FString::Printf(TEXT("Loop%d_Ford"), Run->GetLoop()));
				Next(7);
			}
			return;
		}
		if (CheckStep == 0)
		{
			CheckIndex = INDEX_NONE;
			for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
			{
				if (Layout.Chunks[i].Type == ENagaraChunkType::Ford) { CheckIndex = i; break; }
			}
			if (CheckIndex == INDEX_NONE) { CheckRecord(TEXT("Ford"), true, TEXT("this level has no river")); Next(7); return; }
			CheckTeleport(ChunkCenter(Layout.Cell(CheckIndex)) + FVector(0.f, 0.f, FeetUp));
			CheckStep = 1; CheckStageTime = Now;
		}
		else if (CheckStep == 1 && T > 1.2)
		{
			const float Depth = float(ChunkCenter(Layout.Cell(CheckIndex)).Z + P->GetSimpleCollisionHalfHeight() - P->GetActorLocation().Z);
			CheckRecord(TEXT("Ford"), Combat->EnvironmentSpeedScale < 1.f && Depth > 10.f && Depth < 60.f,
				FString::Printf(TEXT("standing %.0f cm below the bank, speed x%.2f"), Depth, Combat->EnvironmentSpeedScale));
			Shot(FString::Printf(TEXT("Loop%d_Ford"), Run->GetLoop()));
			Next(7);
		}
		return;
	}

	case 7: // reach the goal with a power-up: the next level must be harder and keep it
	{
		if (CheckStep == 0)
		{
			CheckTeleport(ChunkCenter(Layout.Goal) + FVector(-1000.f, 0.f, FeetUp));
			CheckStep = 1; CheckStageTime = Now;
		}
		else if (CheckStep == 1 && T > 1.5)
		{
			Combat->DamageMultiplier = 1.3f;
			Run->AddBuff(TEXT("Might"));
			Run->AddBuff(TEXT("Might"));
			Run->CheckRunsDone = 1;
			Run->CheckExpectLevel = Run->GetLevel() + 1;
			Run->CheckExpectDamageMultiplier = 1.3f;
			if (Goal.IsValid()) { CheckTeleport(Goal->GetActorLocation()); Combat->DamageMultiplier = 1.3f; }
			CheckStep = 2; CheckStageTime = Now;
		}
		else if (CheckStep == 2 && T > 6.0)
		{
			CheckRecord(TEXT("Goal"), false, TEXT("touching the goal did not start the next level"));
			Finish();
		}
		return;
	}

	case 100:
		if (T > 2.0)
		{
			CheckStage = 101;
			FPlatformMisc::RequestExit(false, TEXT("NagaraMapCheck"));
		}
		return;

	default:
		return;
	}
}

// ------------------------------------------------------------------ set pieces composed from scanned models

UStaticMesh* ANagaraMapGenerator::PickMesh(const TArray<TObjectPtr<UStaticMesh>>& List, FRandomStream& Rng) const
{
	return List.Num() > 0 ? List[Rng.RandRange(0, List.Num() - 1)].Get() : nullptr;
}

void ANagaraMapGenerator::AddModelScaled(UStaticMesh* Mesh, const FVector& Base, const FRotator& Rot, float Scale, bool bShadow, float CullDistance)
{
	if (!Mesh)
	{
		return;
	}
	// however the model is turned, its lowest point rests on Base and it is centred there
	const FBox Box = Mesh->GetBoundingBox();
	const FQuat Q = Rot.Quaternion();
	FBox Turned(ForceInit);
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Corner((i & 1) ? Box.Max.X : Box.Min.X, (i & 2) ? Box.Max.Y : Box.Min.Y, (i & 4) ? Box.Max.Z : Box.Min.Z);
		Turned += Q.RotateVector(Corner * Scale);
	}
	const FVector Pivot(Turned.GetCenter().X, Turned.GetCenter().Y, Turned.Min.Z);
	AddShape(Mesh, nullptr, FTransform(Q, Base - Pivot, FVector(Scale)), false, true, bShadow, CullDistance);
}

void ANagaraMapGenerator::AddPlantCluster(const FVector& P, FRandomStream& Rng, int32 Count, float Radius)
{
	// one species per clump, as plants grow
	UStaticMesh* Mesh = PickMesh(UndergrowthMeshes, Rng);
	if (!Mesh)
	{
		return;
	}
	const float Tall = float(Mesh->GetBoundingBox().GetSize().Z);
	if (Tall > 100.f)
	{
		// bushes: fewer, further apart
		Count = FMath::Max(1, Count / 3);
		Radius *= 1.6f;
	}
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const float Dist = Radius * FMath::Sqrt(Rng.FRand());
		// the smallest scans read as lawn at their real size, so they are grown into knee-high tufts
		const float Scale = Rng.FRandRange(0.9f, 1.5f) * (Tall < 45.f ? SmallPlantScale : 1.f);
		AddModelScaled(Mesh, P + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, -2.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Scale, false, UndergrowthCullDistance);
	}
}

void ANagaraMapGenerator::AddRubble(const FVector& P, FRandomStream& Rng, int32 Count, float Radius)
{
	for (int32 i = 0; i < Count; ++i)
	{
		const bool bPebble = PebbleMeshes.Num() > 0 && Rng.FRand() < 0.6f;
		UStaticMesh* Mesh = bPebble ? PickMesh(PebbleMeshes, Rng) : PickMesh(RockMeshes, Rng);
		if (!Mesh)
		{
			return;
		}
		const float Widest = float(Mesh->GetBoundingBox().GetSize().GetMax());
		const float Scale = Rng.FRandRange(35.f, 95.f) / FMath::Max(Widest, 1.f);
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const float Dist = Radius * FMath::Sqrt(Rng.FRand());
		AddModelScaled(Mesh, P + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, -6.f),
			FRotator(Rng.FRandRange(-25.f, 25.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-25.f, 25.f)), Scale, false, 9000.f);
	}
}

void ANagaraMapGenerator::AddOutcrop(int32 Index, const FVector& P, FRandomStream& Rng, float Size)
{
	UStaticMesh* Main = PickMesh(RockMeshes, Rng);
	if (!Main)
	{
		return;
	}
	// one large mossy rock half sunk in the ground, smaller ones leaning against it, plants in its lee
	const FVector MainSize = Main->GetBoundingBox().GetSize();
	const float Scale = Rng.FRandRange(300.f, 470.f) * Size / FMath::Max(float(FMath::Max(MainSize.X, MainSize.Y)), 1.f);
	const float Yaw = Rng.FRandRange(0.f, 360.f);
	const float Tall = float(MainSize.Z) * Scale;
	AddModelScaled(Main, P - FVector(0.f, 0.f, Tall * 0.2f), FRotator(Rng.FRandRange(-8.f, 8.f), Yaw, Rng.FRandRange(-8.f, 8.f)), Scale);
	const float Reach = 0.5f * Scale * float(FMath::Min(MainSize.X, MainSize.Y));
	// the unseen blocker is never lower than a step: a flat rock must not grow a walkable island of navmesh on top
	const float Block = FMath::Max(Tall * 0.7f, 130.f);
	AddShape(CubeMesh, nullptr, FTransform(FRotator(0.f, Yaw, 0.f).Quaternion(), P + FVector(0.f, 0.f, Block * 0.5f - 10.f),
		FVector(MainSize.X * Scale * 0.7f, MainSize.Y * Scale * 0.7f, Block) / 100.f), true, false, false);
	const int32 Others = Rng.RandRange(2, 4);
	for (int32 k = 0; k < Others; ++k)
	{
		UStaticMesh* Mesh = PickMesh(RockMeshes, Rng);
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const float Dist = Reach * Rng.FRandRange(0.9f, 1.4f);
		const float Small = Rng.FRandRange(90.f, 190.f) * Size / FMath::Max(float(Mesh->GetBoundingBox().GetSize().GetMax()), 1.f);
		AddModelScaled(Mesh, P + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, -14.f),
			FRotator(Rng.FRandRange(-15.f, 15.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-15.f, 15.f)), Small);
	}
	AddRubble(P, Rng, 4, Reach * 1.9f);
	for (int32 k = 0; k < 3; ++k)
	{
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		AddPlantCluster(P + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Reach * 1.5f, Rng, 6, 110.f);
	}
	Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, Reach * 1.5f + 150.f));
}

void ANagaraMapGenerator::AddCairn(const FVector& P, FRandomStream& Rng)
{
	// a stack of stones beside the path: someone marked this way once
	if (RockMeshes.Num() == 0)
	{
		return;
	}
	float Z = -8.f;
	const int32 Stones = Rng.RandRange(3, 5);
	for (int32 k = 0; k < Stones; ++k)
	{
		UStaticMesh* Mesh = PickMesh(RockMeshes, Rng);
		const FVector Size = Mesh->GetBoundingBox().GetSize();
		const float StoneWidth = FMath::Lerp(95.f, 30.f, float(k) / FMath::Max(Stones - 1, 1));
		const float Scale = StoneWidth / FMath::Max(float(FMath::Max(Size.X, Size.Y)), 1.f);
		AddModelScaled(Mesh, P + FVector(Rng.FRandRange(-6.f, 6.f), Rng.FRandRange(-6.f, 6.f), Z), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Scale, true, 9000.f);
		Z += float(Size.Z) * Scale * 0.7f;
	}
	AddPlantCluster(P, Rng, 5, 90.f);
}

void ANagaraMapGenerator::AddStandingStone(int32 Index, const FVector& P, float Yaw, float Height, FRandomStream& Rng)
{
	UStaticMesh* Mesh = PickMesh(RockMeshes, Rng);
	if (!Mesh)
	{
		AddCylinder(P, 40.f, Height, RuinMat);
		Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 160.f));
		return;
	}
	// a long rock stood on end, leaning a little with age
	const FVector Size = Mesh->GetBoundingBox().GetSize();
	const bool bLongX = Size.X >= Size.Y;
	const float Scale = (Height + 40.f) / FMath::Max(float(FMath::Max(Size.X, Size.Y)), 1.f);
	const float Lean = Rng.FRandRange(-6.f, 6.f);
	AddModelScaled(Mesh, P - FVector(0.f, 0.f, 40.f), FRotator(bLongX ? 90.f + Lean : Lean, Yaw, bLongX ? Lean : 90.f + Lean), Scale);
	AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, Height * 0.5f), FVector(1.1f, 1.1f, Height / 100.f)), true, false, false);
	AddRubble(P, Rng, 3, 120.f);
	Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 170.f));
}

void ANagaraMapGenerator::AddElderTree(int32 Index, const FVector& P, FRandomStream& Rng)
{
	UStaticMesh* Tree = PickMesh(TreeMeshes, Rng);
	if (!Tree)
	{
		return;
	}
	// an old giant: twice the height of the forest around it, roots breaking the ground, undergrowth in its shade
	const float Height = Rng.FRandRange(ElderTreeHeight * 0.85f, ElderTreeHeight * 1.15f) * TreeHeightScale;
	AddModelByHeight(Tree, P - FVector(0.f, 0.f, 25.f), Rng.FRandRange(0.f, 360.f), Height);
	const float Trunk = Height * 0.035f;
	AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 200.f), FVector(Trunk / 50.f, Trunk / 50.f, 4.4f)), true, false, false);
	const int32 Roots = RootMeshes.Num() > 0 ? Rng.RandRange(4, 6) : 0;
	const float Turn = Rng.FRandRange(0.f, 360.f);
	for (int32 k = 0; k < Roots; ++k)
	{
		UStaticMesh* Root = PickMesh(RootMeshes, Rng);
		const float Angle = Turn + k * (360.f / Roots) + Rng.FRandRange(-18.f, 18.f);
		const float Scale = Rng.FRandRange(1.1f, 1.7f);
		const FVector Dir(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle)), 0.f);
		AddModelScaled(Root, P + Dir * (Trunk + 150.f * Scale) - FVector(0.f, 0.f, 22.f), FRotator(0.f, Angle, 0.f), Scale);
	}
	for (int32 k = 0; k < 6; ++k)
	{
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		AddPlantCluster(P + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Rng.FRandRange(Trunk + 220.f, Trunk + 520.f), Rng, 8, 150.f);
	}
	AddRubble(P, Rng, 5, Trunk + 380.f);
	Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, Trunk + 330.f));
}

// ------------------------------------------------------------------ models built in Blender

void ANagaraMapGenerator::AddSacredTree(int32 Index, const FVector& P, FRandomStream& Rng)
{
	// the terrace steps face a different way each time
	AddShape(SacredTreeMesh, nullptr, FTransform(FRotator(0.f, Rng.RandRange(0, 3) * 90.f, 0.f).Quaternion(), P, FVector(1.f)), false);
	// the terrace and the trunk block movement; the crown does not
	AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 60.f), FVector(8.6f, 8.6f, 1.4f)), true, false, false);
	AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 260.f), FVector(2.2f, 2.2f, 4.f)), true, false, false);
	AddLight(P + FVector(0.f, 0.f, 330.f), 2200.f, FLinearColor(1.f, 0.72f, 0.42f), 1500.f);
	Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 600.f));
}

void ANagaraMapGenerator::BuildTempleGoal(int32 Index, const FVector& C, FRandomStream& Rng)
{
	// the temple fills the eastern half of the chunk, doors toward the start; the relic waits on the forecourt
	const FVector At = C + FVector(TempleOffset, 0.f, 0.f);
	AddShape(GrandTempleMesh, nullptr, FTransform(FQuat::Identity, At, FVector(1.f)), false);
	// one unseen block for the whole building, from the top of the steps back
	AddShape(CubeMesh, nullptr, FTransform(FQuat::Identity, At + FVector(0.f, 0.f, 450.f), FVector(9.1f, 13.2f, 9.2f)), true, false, false);
	AddBox(C + FVector(-640.f, -470.f, 0.f), C + FVector(TempleOffset - 455.f, 470.f, 40.f), RuinMat);
	for (float Side : { -1.f, 1.f })
	{
		AddLight(At + FVector(-560.f, Side * 205.f, 340.f), 1500.f, FLinearColor(1.f, 0.66f, 0.3f), 900.f);
		AddStandingStone(Index, C + FVector(-600.f, Side * 560.f, 0.f), Side * 30.f, 320.f, Rng);
	}
	for (float Side : { -1.f, 1.f })
	{
		if (UStaticMesh* Banner = PickMesh(BannerMeshes, Rng))
		{
			AddBuilding(Banner, C + FVector(-120.f, Side * 430.f, 40.f), 0.f, false);
		}
	}
	// a column of light above the spire so the goal can be found from across the level
	AddShape(CylinderMesh, GoldMat, FTransform(FQuat::Identity, At + FVector(0.f, 0.f, 2150.f + 6000.f), FVector(0.5f, 0.5f, 120.f)), false, true, false);
	AddLight(C + FVector(-300.f, 0.f, 520.f), 5000.f, FLinearColor(1.f, 0.55f, 0.2f), 3000.f);
	Runtime[Index].KeepOut.Add(FVector(At.X, At.Y, 950.f));
	Runtime[Index].KeepOut.Add(FVector(C.X - 300.f, C.Y, 560.f));
	ScatterTrees(Index, Rng, 4, 850.f);
}

void ANagaraMapGenerator::AddBuilding(UStaticMesh* Mesh, const FVector& P, float YawDeg, bool bBlock)
{
	if (!Mesh)
	{
		return;
	}
	const FQuat Rot = FRotator(0.f, YawDeg, 0.f).Quaternion();
	AddShape(Mesh, nullptr, FTransform(Rot, P, FVector(1.f)), false);
	if (bBlock)
	{
		// steps and eaves reach past the walls: the block is a little smaller than the model, and not so tall
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Size = Box.GetSize();
		const float Tall = FMath::Min(float(Size.Z), 900.f);
		AddShape(CubeMesh, nullptr, FTransform(Rot, P + Rot.RotateVector(FVector(Box.GetCenter().X, Box.GetCenter().Y, Tall * 0.5f)), FVector(Size.X * 0.86f, Size.Y * 0.9f, Tall) / 100.f), true, false, false);
	}
}

void ANagaraMapGenerator::AddPost(const FVector& P, float Radius, float Height)
{
	AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, Height * 0.5f), FVector(Radius / 50.f, Radius / 50.f, Height / 100.f)), true, false, false);
}

bool ANagaraMapGenerator::AddRuinPiece(const FVector& P, float YawDeg, FRandomStream& Rng)
{
	const bool bArch = RuinArchMeshes.Num() > 0 && (RuinWallMeshes.Num() == 0 || Rng.FRand() < 0.4f);
	UStaticMesh* Mesh = bArch ? PickMesh(RuinArchMeshes, Rng) : PickMesh(RuinWallMeshes, Rng);
	if (!Mesh)
	{
		return false;
	}
	// kit pieces run along their Y axis: turned so they stand across the line from the middle of the ruin
	if (bArch)
	{
		AddBuilding(Mesh, P, YawDeg, false);
		const FQuat Rot = FRotator(0.f, YawDeg, 0.f).Quaternion();
		for (float Side : { -150.f, 150.f })
		{
			AddPost(P + Rot.RotateVector(FVector(0.f, Side, 0.f)), 34.f, 300.f);
		}
	}
	else
	{
		AddBuilding(Mesh, P, YawDeg, true);
	}
	return true;
}

// ------------------------------------------------------------------ map generation v2

UMaterialInterface* ANagaraMapGenerator::PickBiomeMaterial(const TArray<TObjectPtr<UMaterialInterface>>& Mats, int32 BiomeIndex, UMaterialInterface* Fallback)
{
	return Mats.IsValidIndex(BiomeIndex) && Mats[BiomeIndex] ? Mats[BiomeIndex].Get() : Fallback;
}

void ANagaraMapGenerator::BuildWorldV2(int32 Seed, int32 Level)
{
	const FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level);
	// the world is placed so the start pad sits where the generator stands, as the start chunk did
	const FNagaraSite& StartSite = T.Sites[T.StartSite];
	const FVector Origin = GetActorLocation() - FVector(StartSite.Local.X, StartSite.Local.Y, StartSite.Height);
	FActorSpawnParameters Params;
	Params.Owner = this;
	Terrain = GetWorld()->SpawnActor<ANagaraTerrain>(ANagaraTerrain::StaticClass(), Origin, FRotator::ZeroRotator, Params);
	// the biome's ground tint and water colour
	const FNagaraBiomeProfile& Profile = NagaraBiome::Profile(T.Biome);
	UMaterialInterface* Ground = TerrainMat ? TerrainMat.Get() : GroundMat.Get();
	if (TerrainMat)
	{
		UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(TerrainMat, this);
		Tinted->SetVectorParameterValue(TEXT("GrassTintA"), Profile.GrassTintA);
		Tinted->SetVectorParameterValue(TEXT("GrassTintB"), Profile.GrassTintB);
		Ground = Tinted;
	}
	const int32 BiomeIndex = int32(T.Biome);
	// the biome's own ground material wins; the tinted single material is the fallback
	// -NagaraOldGround keeps the old single tinted material, to compare frame rate and look against the biome's own
	const bool bOldGround = FParse::Param(FCommandLine::Get(), TEXT("NagaraOldGround"));
	Terrain->GroundMat = bOldGround ? Ground : PickBiomeMaterial(BiomeGroundMats, BiomeIndex, Ground);
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN v2 ground material: %s"), *GetNameSafe(Terrain->GroundMat));
	Terrain->WaterMat = PickBiomeMaterial(BiomeWaterMats, BiomeIndex, WaterMat.Get());
	Terrain->Build(T);
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN v2 level %d is %s (PLACEHOLDER name)%s%s"), Level, Profile.Name,
		T.NextBiome.IsSet() ? *FString::Printf(TEXT(", blending into %s at its far end"), NagaraBiome::Profile(T.NextBiome.GetValue()).Name) : TEXT(", ending at the forest's edge"),
		T.PrevBiome.IsSet() ? *FString::Printf(TEXT(", carrying %s in at its start"), NagaraBiome::Profile(T.PrevBiome.GetValue()).Name) : TEXT(""));

	// the layout becomes one row of sites, so all of today's content code builds on them unchanged
	Layout = FNagaraMapLayout();
	Layout.Seed = Seed;
	Layout.Level = Level;
	Layout.Length = T.Sites.Num();
	Layout.Width = 1;
	SiteCenters.Reset();
	for (int32 i = 0; i < T.Sites.Num(); ++i)
	{
		Layout.Chunks.Add(T.Sites[i].Chunk);
		SiteCenters.Add(Terrain->SiteLocation(i));
	}
	Layout.Start = FIntPoint(T.StartSite, 0);
	Layout.Goal = FIntPoint(T.GoalSite, 0);
	Runtime.Reset();
	Runtime.SetNum(Layout.Chunks.Num());
	SeenNX = FMath::CeilToInt(T.SizeX / SeenCell) + 1;
	SeenNY = FMath::CeilToInt(T.SizeY / SeenCell) + 1;
	SeenHalfY = T.SizeY * 0.5f;
	SeenV2.Init(0, SeenNX * SeenNY);
}

void ANagaraMapGenerator::ScatterForestV2()
{
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const FNagaraTerrainSpec& S = T.Spec;
	FRandomStream Rng(T.Seed * 977 + T.Level * 31 + 3);
	// how wooded a kind of region is (1 deep forest .. 0 open)
	auto Woodedness = [](ENagaraChunkType Type)
	{
		switch (Type)
		{
		case ENagaraChunkType::Forest: return 1.f;
		case ENagaraChunkType::Camp:
		case ENagaraChunkType::TrapGround:
		case ENagaraChunkType::Elite: return 0.55f;
		case ENagaraChunkType::Ruin: return 0.4f;
		default: return 0.12f;
		}
	};
	auto Wooded = [&](const FVector2D& L)
	{
		// sampled around the point, so density blends across region borders over about 40 m
		float Sum = 0.f;
		for (const FVector2D& O : { FVector2D(0, 0), FVector2D(2000, 0), FVector2D(-2000, 0), FVector2D(0, 2000), FVector2D(0, -2000) })
		{
			const int32 R = NagaraTerrain::RegionAt(T, L + O);
			Sum += T.Regions.IsValidIndex(R) ? Woodedness(T.Regions[R].Type) : 0.f;
		}
		return Sum / 5.f;
	};
	auto Clear = [&](const FVector2D& L, float FromPads, float FromWater, bool bMayStandInWater = false)
	{
		if (NagaraTerrain::SlopeDegAt(T, L) > 30.f)
		{
			return false;
		}
		if (bMayStandInWater)
		{
			// Wetlands (picture 5): big trees stand in the shallow pools, never in the deep channels
			if (NagaraTerrain::SampleWaterDepth(T, L) > 40.f)
			{
				return false;
			}
		}
		else
		{
			for (const FVector2D& O : { FVector2D(0, 0), FVector2D(FromWater, 0), FVector2D(-FromWater, 0), FVector2D(0, FromWater), FVector2D(0, -FromWater) })
			{
				if (NagaraTerrain::SampleWaterDepth(T, L + O) > 0.f)
				{
					return false;
				}
			}
		}
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::DistSquared(Site.Local, L) < FMath::Square(FromPads))
			{
				return false;
			}
		}
		return true;
	};
	auto EdgeBand = [&](const FVector2D& L)
	{
		// the last 45 m before the edge is dense forest, so the edge of the world is never seen across open ground
		const float ToEdge = FMath::Min(FMath::Min(L.X, T.SizeX - L.X), T.SizeY * 0.5f - FMath::Abs(L.Y));
		return 1.f - FMath::Clamp((ToEdge - BorderInset) / 1500.f, 0.f, 1.f);
	};

	// densities come from the biome, blended toward the next or previous biome in the bands
	const FNagaraBiomeProfile& Here = NagaraBiome::Profile(T.Biome);
	const FNagaraBiomeProfile& Next = NagaraBiome::Profile(T.NextBiome.Get(T.Biome));
	const FNagaraBiomeProfile& Prev = NagaraBiome::Profile(T.PrevBiome.Get(T.Biome));
	auto MixRaw = [&](const FVector2D& L, float FNagaraBiomeProfile::* Field)
	{
		const float B = NagaraTerrain::SampleBiomeBlend(T, L);
		return B >= 0.f ? FMath::Lerp(Here.*Field, Next.*Field, B) : FMath::Lerp(Here.*Field, Prev.*Field, -B);
	};
	auto Mix = [&](const FVector2D& L, float FNagaraBiomeProfile::* Field) { return DensityScale * MixRaw(L, Field); };
	float ForestTreesPerHectare = 0.f, OpenTreesPerHectare = 0.f, ForestUndergrowthPerHectare = 0.f, OpenUndergrowthPerHectare = 0.f;
	for (const FNagaraBiomeProfile* P : { &Here, &Next, &Prev })
	{
		ForestTreesPerHectare = FMath::Max(ForestTreesPerHectare, P->ForestTrees * DensityScale);
		OpenTreesPerHectare = FMath::Max(OpenTreesPerHectare, P->OpenTrees * DensityScale);
		ForestUndergrowthPerHectare = FMath::Max(ForestUndergrowthPerHectare, P->ForestPlants * DensityScale);
		OpenUndergrowthPerHectare = FMath::Max(OpenUndergrowthPerHectare, P->OpenPlants * DensityScale);
	}

	// Highland (picture 3): pines in clumps, thinning up the slopes and gone from the high mountainsides. The valley's
	// middle height is the reference for "up".
	const bool bHighland = T.Biome == ENagaraBiome::Highland;
	float ValleyHeight = 0.f;
	if (bHighland)
	{
		TArray<float> Mid;
		for (int32 Y = 0; Y < T.NumY; Y += 8)
		{
			for (int32 X = 0; X < T.NumX; X += 8)
			{
				if (FMath::Abs(T.SampleLocal(X, Y).Y) < T.SizeY * 0.2f) { Mid.Add(T.Height[T.Index(X, Y)]); }
			}
		}
		Mid.Sort();
		ValleyHeight = Mid.Num() > 0 ? Mid[Mid.Num() / 2] : 0.f;
	}
	const FVector2D ClumpOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	auto HighlandShare = [&](const FVector2D& L)
	{
		// how much of a Highland tree stands here: clumped by noise, fading above the valley (gone 45 m up)
		const float B = NagaraTerrain::SampleBiomeBlend(T, L);
		if (!bHighland || B >= 0.5f)
		{
			return 1.f;
		}
		const float Clump = FMath::Clamp(0.35f + 1.6f * FMath::PerlinNoise2D(L / 6000.f + ClumpOff), 0.f, 1.6f);
		const float Up = NagaraTerrain::SampleHeight(T, L) - ValleyHeight;
		return Clump * (1.f - FMath::Clamp((Up - 1500.f) / 3000.f, 0.f, 1.f));
	};

	// trees: a jittered grid at the densest spacing, thinned to the local density
	int32 Trees = 0;
	const float MaxTrees = FMath::Max(FMath::Max(ForestTreesPerHectare, OpenTreesPerHectare) * 1.4f, 1.f);
	const float TreeCell = 10000.f / FMath::Sqrt(MaxTrees);
	if (TreeMeshes.Num() > 0)
	{
		for (float GX = 0.f; GX < T.SizeX; GX += TreeCell)
		{
			for (float GY = -T.SizeY * 0.5f; GY < T.SizeY * 0.5f; GY += TreeCell)
			{
				const FVector2D L(GX + Rng.FRandRange(0.f, TreeCell), GY + Rng.FRandRange(0.f, TreeCell));
				const float Band = EdgeBand(L);
				const float LocalForest = Mix(L, &FNagaraBiomeProfile::ForestTrees);
				const float Share = HighlandShare(L);
				const float Density = FMath::Lerp(FMath::Lerp(Mix(L, &FNagaraBiomeProfile::OpenTrees), LocalForest, Wooded(L)), LocalForest * 1.4f, Band) * Share;
				const bool bWetlandTree = T.Biome == ENagaraBiome::Wetlands && FMath::Abs(NagaraTerrain::SampleBiomeBlend(T, L)) < 0.5f;
				if (Rng.FRand() * MaxTrees > Density || !Clear(L, S.PadRadius + 400.f, 400.f, bWetlandTree))
				{
					continue;
				}
				const FVector P = Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L));
				float Height = Rng.FRandRange(800.f, 1350.f) * TreeHeightScale * MixRaw(L, &FNagaraBiomeProfile::TreeHeightScale);
				// PLACEHOLDER pine: there are no conifer assets yet (asset phase), so Highland trees are the scanned
				// broadleaf trees drawn narrow and tall
				const bool bPine = bHighland && NagaraTerrain::SampleBiomeBlend(T, L) < 0.5f;
				Height *= bPine ? 1.4f : 1.f;
				AddModelByHeight(TreeMeshes[Rng.RandRange(0, TreeMeshes.Num() - 1)], P - FVector(0.f, 0.f, 12.f), Rng.FRandRange(0.f, 360.f), Height, true, TreeCullDistance, bPine ? 0.55f : 1.f);
				if (bWetlandTree && RootMeshes.Num() > 0 && Rng.FRand() < WetlandRootChance)
				{
					// PLACEHOLDER big-root tree (picture 5): the scanned root cluster, enlarged, at the trunk's foot.
					// Few and short-ranged: 45% drawn out to 300 m pushed seed 7's middle spot below 60 FPS (C20)
					AddModelScaled(PickMesh(RootMeshes, Rng), P - FVector(0.f, 0.f, 20.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(1.6f, 2.2f), true, WetlandRootCullDistance);
				}
				// the trunk blocks movement through an unseen post; the canopy does not
				const float Trunk = Rng.FRandRange(36.f, 64.f);
				AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 150.f), FVector(Trunk / 50.f, Trunk / 50.f, 3.4f)), true, false, false);
				++Trees;
			}
		}
	}

	// plants: the same way, thinner, and not drawn far off
	int32 Clumps = 0;
	const float MaxPlants = FMath::Max(FMath::Max(ForestUndergrowthPerHectare, OpenUndergrowthPerHectare) * PlantRichness, 1.f);
	const float PlantCell = 10000.f / FMath::Sqrt(MaxPlants);
	if (UndergrowthMeshes.Num() > 0)
	{
		for (float GX = 0.f; GX < T.SizeX; GX += PlantCell)
		{
			for (float GY = -T.SizeY * 0.5f; GY < T.SizeY * 0.5f; GY += PlantCell)
			{
				const FVector2D L(GX + Rng.FRandRange(0.f, PlantCell), GY + Rng.FRandRange(0.f, PlantCell));
				const float Density = PlantRichness * FMath::Lerp(Mix(L, &FNagaraBiomeProfile::OpenPlants), Mix(L, &FNagaraBiomeProfile::ForestPlants), Wooded(L));
				if (Rng.FRand() * MaxPlants > Density || !Clear(L, S.PadRadius - 200.f, 200.f))
				{
					continue;
				}
				AddPlantCluster(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Rng, Rng.RandRange(3, 6), Rng.FRandRange(80.f, 180.f));
				++Clumps;
			}
		}
	}

	// meadows: open ground breaks into patches thick with flowers and grass, so the plains are not an even lawn
	const float Hectares = T.SizeX * T.SizeY / 1e8f;
	const int32 WantMeadows = FMath::RoundToInt(Hectares * MeadowsPerHectare);
	int32 Meadows = 0;
	for (int32 Try = 0; Try < WantMeadows * 6 && Meadows < WantMeadows && UndergrowthMeshes.Num() > 0; ++Try)
	{
		const FVector2D C(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-T.SizeY * 0.5f, T.SizeY * 0.5f));
		if (Wooded(C) > 0.45f || EdgeBand(C) > 0.f || !Clear(C, S.PadRadius + 300.f, 300.f))
		{
			continue;
		}
		const float Radius = Rng.FRandRange(350.f, 600.f);
		const int32 Patches = Rng.RandRange(4, 7);
		for (int32 k = 0; k < Patches; ++k)
		{
			const float Angle = Rng.FRandRange(0.f, 2.f * PI);
			const FVector2D L = C + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius * FMath::Sqrt(Rng.FRand());
			if (Clear(L, S.PadRadius, 150.f))
			{
				AddPlantCluster(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Rng, Rng.RandRange(5, 8), Rng.FRandRange(120.f, 200.f));
			}
		}
		++Meadows;
	}

	// loose stones, a few together, on any flat dry ground
	const int32 WantStones = FMath::RoundToInt(Hectares * StonesPerHectare);
	int32 Stones = 0;
	for (int32 Try = 0; Try < WantStones * 4 && Stones < WantStones && (RockMeshes.Num() > 0 || PebbleMeshes.Num() > 0); ++Try)
	{
		const FVector2D L(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-T.SizeY * 0.5f, T.SizeY * 0.5f));
		if (EdgeBand(L) > 0.f || !Clear(L, S.PadRadius, 150.f))
		{
			continue;
		}
		AddRubble(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Rng, Rng.RandRange(2, 5), Rng.FRandRange(80.f, 220.f));
		++Stones;
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN v2 forest: %d trees, %d plant clumps, %d meadows, %d stone groups over %.0f ha"), Trees, Clumps, Meadows, Stones, Hectares);
}

void ANagaraMapGenerator::BuildBorderV2()
{
	// an unseen wall around the world, inside the band of dense forest along its edge
	const FNagaraTerrain& T = Terrain->GetTerrain();
	float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
	for (const float H : T.Height)
	{
		Lo = FMath::Min(Lo, H);
		Hi = FMath::Max(Hi, H);
	}
	const float Bottom = Lo - 2000.f, Top = Hi + 6000.f;
	const float In = BorderInset, Thick = 1000.f;
	const float HalfY = T.SizeY * 0.5f;
	const FVector2D Boxes[4][2] = {
		{ FVector2D(In - Thick, -HalfY), FVector2D(In, HalfY) },
		{ FVector2D(T.SizeX - In, -HalfY), FVector2D(T.SizeX - In + Thick, HalfY) },
		{ FVector2D(0.f, -HalfY + In - Thick), FVector2D(T.SizeX, -HalfY + In) },
		{ FVector2D(0.f, HalfY - In), FVector2D(T.SizeX, HalfY - In + Thick) } };
	for (const auto& B : Boxes)
	{
		const FVector Min = Terrain->ToWorld(B[0], Bottom);
		const FVector Max = Terrain->ToWorld(B[1], Top);
		AddShape(CubeMesh, nullptr, FTransform(FQuat::Identity, (Min + Max) * 0.5f, (Max - Min) / 100.f), true, false, false);
	}
}

void ANagaraMapGenerator::ApplyAtmosphere(const FVector& At)
{
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const FNagaraBiomeProfile& Here = NagaraBiome::Profile(T.Biome);
	const float B = NagaraTerrain::SampleBiomeBlend(T, Terrain->ToLocal(At));
	const FNagaraBiomeProfile& Other = NagaraBiome::Profile(B >= 0.f ? T.NextBiome.Get(T.Biome) : T.PrevBiome.Get(T.Biome));
	const float A = FMath::Abs(B);
	static int32 Logged = 0;
	if (Logged++ == 0)
	{
		int32 Fogs = 0, Suns = 0, Grades = 0;
		for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It) { ++Grades; }
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_ATMOS post-process volumes: %d"), Grades);
		for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It) { ++Fogs; }
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) { ++Suns; }
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_ATMOS %s: fog density %.3f falloff %.2f on %d fog actor(s), sun %.1f on %d light(s)"),
			Here.Name, FMath::Lerp(Here.FogDensity, Other.FogDensity, A), FMath::Lerp(Here.FogFalloff, Other.FogFalloff, A), Fogs, FMath::Lerp(Here.SunIntensity, Other.SunIntensity, A), Suns);
	}
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		// height fog thins with height above its actor: keep it at the ground under the hero, so low mist lies on the
		// land wherever it rises or falls (a fixed actor height left the fog under the generated ground)
		It->SetActorLocation(FVector(At.X, At.Y, Terrain->GroundZAt(At) - 100.f));
		UExponentialHeightFogComponent* Fog = It->GetComponent();
		Fog->SetFogDensity(FMath::Lerp(Here.FogDensity, Other.FogDensity, A));
		Fog->SetFogHeightFalloff(FMath::Lerp(Here.FogFalloff, Other.FogFalloff, A));
		Fog->SetFogInscatteringColor(FMath::Lerp(Here.FogColor, Other.FogColor, A));
	}

	// the rest of the mood changes only when the biome blend moves: setting render state every update is not free
	const float SignedBlend = B >= 0.f ? A : -A;
	if (FMath::Abs(SignedBlend - AppliedMoodBlend) < 0.02f)
	{
		return;
	}
	AppliedMoodBlend = SignedBlend;
	auto Mix = [&](float FNagaraBiomeProfile::* Field) { return FMath::Lerp(Here.*Field, Other.*Field, A); };
	auto MixColor = [&](FLinearColor FNagaraBiomeProfile::* Field) { return FMath::Lerp(Here.*Field, Other.*Field, A); };
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		UExponentialHeightFogComponent* Fog = It->GetComponent();
		Fog->SetVolumetricFog(true);
		Fog->SetVolumetricFogExtinctionScale(Mix(&FNagaraBiomeProfile::VolumetricThickness));
		Fog->SetVolumetricFogDistance(Mix(&FNagaraBiomeProfile::VolumetricDistance));
		// the mist scatters light in the biome's fog hue, brightened so its strongest channel is 0.9
		const FLinearColor Hue = MixColor(&FNagaraBiomeProfile::FogColor);
		const float Peak = FMath::Max3(Hue.R, Hue.G, Hue.B);
		Fog->SetVolumetricFogAlbedo(Peak > 0.f ? (Hue * (0.9f / Peak)).GetClamped().ToFColor(true) : FColor::White);
	}
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		if (ULightComponent* Sun = It->GetLightComponent())
		{
			Sun->SetLightColor(MixColor(&FNagaraBiomeProfile::SunColor));
			Sun->SetIntensity(Mix(&FNagaraBiomeProfile::SunIntensity));
			Sun->SetVolumetricScatteringIntensity(Mix(&FNagaraBiomeProfile::SunShafts));
			// a low sun from the side: long shadows and raking shafts through the canopy
			FRotator R = It->GetActorRotation();
			R.Pitch = -Mix(&FNagaraBiomeProfile::SunElevation);
			It->SetActorRotation(R);
		}
	}
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
	{
		if (USkyLightComponent* Sky = It->GetLightComponent())
		{
			Sky->SetIntensity(Mix(&FNagaraBiomeProfile::SkyLightIntensity));
		}
	}
	for (TObjectIterator<USkyAtmosphereComponent> It; It; ++It)
	{
		if (It->GetWorld() == GetWorld())
		{
			const USkyAtmosphereComponent* Default = GetDefault<USkyAtmosphereComponent>();
			It->SetRayleighScatteringScale(Default->RayleighScatteringScale * Mix(&FNagaraBiomeProfile::SkyBlue));
			It->SetMieScatteringScale(Default->MieScatteringScale * Mix(&FNagaraBiomeProfile::SkyHaze));
		}
	}
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		FPostProcessSettings& S = It->Settings;
		const float Sat = Mix(&FNagaraBiomeProfile::Saturation);
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(Sat, Sat, Sat, 1.f);
		const FLinearColor Shadow = MixColor(&FNagaraBiomeProfile::ShadowTint);
		S.bOverride_ColorGainShadows = true;
		S.ColorGainShadows = FVector4(Shadow.R, Shadow.G, Shadow.B, 1.f);
		const FLinearColor High = MixColor(&FNagaraBiomeProfile::HighlightTint);
		S.bOverride_ColorGainHighlights = true;
		S.ColorGainHighlights = FVector4(High.R, High.G, High.B, 1.f);
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = Mix(&FNagaraBiomeProfile::Vignette);
		S.bOverride_AutoExposureBias = true;
		S.AutoExposureBias = Mix(&FNagaraBiomeProfile::ExposureBias);
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_ATMOS mood %s (blend %+.2f): sun %.0f deg, shafts %.1f, saturation %.2f, sky blue x%.2f haze x%.1f"),
		Here.Name, SignedBlend, Mix(&FNagaraBiomeProfile::SunElevation), Mix(&FNagaraBiomeProfile::SunShafts), Mix(&FNagaraBiomeProfile::Saturation),
		Mix(&FNagaraBiomeProfile::SkyBlue), Mix(&FNagaraBiomeProfile::SkyHaze));
}

void ANagaraMapGenerator::UpdateStreamingV2(const FVector& PlayerLocation)
{
	Terrain->UpdateAround(PlayerLocation);
	ApplyAtmosphere(PlayerLocation);
	// the ground within 60 m is now known to the map
	{
		const FVector2D L = Terrain->ToLocal(PlayerLocation);
		const int32 R = FMath::CeilToInt(6000.f / SeenCell);
		const int32 CX = FMath::FloorToInt(L.X / SeenCell), CY = FMath::FloorToInt((L.Y + SeenHalfY) / SeenCell);
		const float MaxDistSq = FMath::Square(6000.f + SeenCell);
		const float CellSq = SeenCell * SeenCell;
		for (int32 DY = -R; DY <= R; ++DY)
		{
			for (int32 DX = -R; DX <= R; ++DX)
			{
				const int32 X = CX + DX, Y = CY + DY;
				if (X >= 0 && Y >= 0 && X < SeenNX && Y < SeenNY && (float)(DX * DX + DY * DY) * CellSq <= MaxDistSq)
				{
					SeenV2[Y * SeenNX + X] = 1;
				}
			}
		}
	}
	const float RevealDistSq = 4500.f * 4500.f;
	const float ActiveDistSq = SiteActiveDistance * SiteActiveDistance;
	for (int32 Index = 0; Index < SiteCenters.Num(); ++Index)
	{
		const float DSq = FVector::DistSquared2D(SiteCenters[Index], PlayerLocation);
		if (DSq < RevealDistSq)
		{
			Runtime[Index].bRevealed = true;
		}
		if (DSq < ActiveDistSq && !Runtime[Index].bActive)
		{
			ActivateChunk(Index);
			ActiveChunks.Add(Index);
		}
	}
	const float DeactiveDistSq = FMath::Square(SiteActiveDistance + 2000.f);
	for (auto It = ActiveChunks.CreateIterator(); It; ++It)
	{
		if (FVector::DistSquared2D(SiteCenters[*It], PlayerLocation) > DeactiveDistSq)
		{
			DeactivateChunk(*It);
			It.RemoveCurrent();
		}
		else
		{
			UpdateChunk(*It, PlayerLocation);
		}
	}

	// name a place the first time the hero walks onto its pad
	const int32 Here = PlayerCell.X;
	if (SiteCenters.IsValidIndex(Here) && !Runtime[Here].bAnnounced && FVector::DistSquared2D(SiteCenters[Here], PlayerLocation) < FMath::Square(Terrain->GetTerrain().Spec.PadRadius))
	{
		Runtime[Here].bAnnounced = true;
		const TCHAR* Name = nullptr;
		const TCHAR* Objective = nullptr;
		switch (Layout.Chunks[Here].Type) // descriptive placeholders, not lore
		{
		case ENagaraChunkType::Ruin: Name = TEXT("OLD RUIN"); break;
		case ENagaraChunkType::TrapGround: Name = TEXT("OLD TRAPS"); break;
		case ENagaraChunkType::Puzzle: Name = TEXT("SEALED CACHE"); Objective = TEXT("Push the stone onto the plate to open the cache"); break;
		case ENagaraChunkType::Goal: Name = TEXT("THE SHRINE"); Objective = TEXT("Reach the relic beyond the flame"); break;
		default: break;
		}
		if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
		{
			if (Name) { Route->ShowBanner(FText::FromString(Name), FText::GetEmpty(), 2.f); }
			if (Objective) { Route->SetObjective(FText::FromString(Objective)); }
		}
	}
}
