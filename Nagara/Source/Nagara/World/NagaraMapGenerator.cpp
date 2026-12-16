// NAGARA - open level generator.

#include "NagaraMapGenerator.h"
#include "NagaraAudioSubsystem.h"
#include "NagaraWorlds.h"
#include "NagaraWindSubsystem.h"
#include "NagaraBreakableActor.h"
#include "NagaraCharacter.h"
#include "NagaraCheckpoint.h"
#include "NagaraCombatComponent.h"
#include "NagaraEncounter.h"
#include "NagaraEnemy.h"
#include "NagaraGate.h"
#include "NagaraBoonOffer.h"
#include "NagaraInteractable.h"
#include "NagaraPickup.h"
#include "NagaraLootDrop.h"
#include "NagaraProfileSave.h"
#include "NagaraGearScreen.h"   // the loot check drives the gear screen as a player would
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRouteGoal.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraPlayerController.h"
#include "NagaraStorySubsystem.h"
#include "NagaraTraits.h"
#include "NagaraSideMission.h"
#include "NagaraStoryCheck.h"
#include "NagaraStoryTrigger.h"
#include "NagaraPerfGoal.h"
#include "NagaraTerrainActor.h"
#include "NagaraCityLayout.h"
#include "NagaraTempleDoor.h"
#include "NagaraBoss.h"
#include "NagaraBossRules.h"
#include "HAL/IConsoleManager.h"
#include "ContentStreaming.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "UObject/UObjectIterator.h"
#include "NagaraTraps.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/Texture.h"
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

/** How far a tree's shade reaches over the ground (cm): the forest-floor layer and the shade ferns follow it. Round 6: 800 left forest floor only in pockets at the trunks (debug tint shot), while the canopy above covers the ground between */
static constexpr float CanopyReachCm = 1300.f;

/** Where screenshots go: -NagaraShotDir=<folder>, else Saved/Screenshots */
static FString ShotPath(const FString& Name)
{
	FString Dir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("NagaraShotDir="), Dir))
	{
		Dir = FPaths::ProjectSavedDir() / TEXT("Screenshots");
	}
	return Dir / Name;
}

/** -NagaraMemReport: every texture, GPU resource and render target at the stage that calls it (VRAM audit, 2026-12-07) */
static void NagaraDumpMemReport(UWorld* World, const TCHAR* Stage)
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("NagaraMemReport")) || !GEngine)
	{
		return;
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_MEMREPORT begin %s"), Stage);
	GEngine->Exec(World, TEXT("rhi.DumpResourceMemory 700"));
	GEngine->Exec(World, TEXT("rhi.DumpResourceMemory 60 summary"));
	GEngine->Exec(World, TEXT("r.DumpRenderTargetPoolMemory"));
	GEngine->Exec(World, TEXT("ListTextures"));
	GEngine->Exec(World, TEXT("memreport -full"));
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_MEMREPORT end %s"), Stage);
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
	CityLayout = TSoftObjectPtr<UNagaraCityLayout>(FSoftObjectPath(TEXT("/Game/World/City/DA_World1City.DA_World1City")));

	// the rock-formation kit (fab_import_kit.py); soft paths, loaded only when a closed layout is built
	auto Kit = [](const TCHAR* Name) { return TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/World/Kit/Models/%s.%s"), Name, Name))); };
	KitFormationCliffs = { Kit(TEXT("SM_Kit_Cliff_Nordic")), Kit(TEXT("SM_Kit_Cliff_Sharp")) };
	KitFormationBoulders = { Kit(TEXT("SM_Kit_Rock_02")), Kit(TEXT("SM_Kit_Rock_03")), Kit(TEXT("SM_Kit_Rock_04")), Kit(TEXT("SM_Kit_Rock_11")) };
	KitScree = { Kit(TEXT("SM_Kit_Rock_01")), Kit(TEXT("SM_Kit_Rock_05")), Kit(TEXT("SM_Kit_Rock_06")), Kit(TEXT("SM_Kit_Rock_07")),
		Kit(TEXT("SM_Kit_Rock_08")), Kit(TEXT("SM_Kit_Rock_09")), Kit(TEXT("SM_Kit_Rock_10")), Kit(TEXT("SM_Kit_Rock_12")) };
	KitGroundPatches = { Kit(TEXT("SM_Kit_GroundRocks")), Kit(TEXT("SM_Kit_Roots_Mossy")), Kit(TEXT("SM_Kit_Roots_Temple")) };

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
	FVector Pivot(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
	FVector Foot = Base;
	if (CurrentWorld == 1 && TreeMeshes.Contains(Mesh) && OnTerrainGround(Base))
	{
		// Imported hornbeams have a trunk origin. The canopy bounds can be several metres off that axis.
		Pivot.X = 0.0;
		Pivot.Y = 0.0;
		const float RootWidth = FMath::Clamp(Height * 0.10f, 70.f, 230.f);
		Foot.Z = FMath::Min(Foot.Z, GroundRestZ(Base, RootWidth) - 35.f);
	}
	AddShape(Mesh, nullptr, FTransform(Rot, Foot - Rot.RotateVector(Pivot * Scale3), Scale3), false, true, bShadow, CullDistance);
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
	TMap<UMaterialInterface*, UMaterialInterface*> WindMaterials;
	for (const FBatch& B : Batches)
	{
		if (B.Instances.IsEmpty())
		{
			continue;
		}
		UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		Comp->SetMobility(EComponentMobility::Static);
		Comp->SetStaticMesh(B.Mesh);
		if (B.Material)
		{
			Comp->SetMaterial(0, B.Material);
		}
		if (CurrentWorld == 1 && TreeMeshes.Contains(B.Mesh))
		{
			Comp->SetWorldPositionOffsetDisableDistance(5200);
			Comp->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
			for (int32 Slot = 0; Slot < Comp->GetNumMaterials(); ++Slot)
			{
				UMaterialInterface* Original = Comp->GetMaterial(Slot);
				if (!Original)
				{
					continue;
				}
				if (!WindMaterials.Contains(Original))
				{
					const FString Name = TEXT("MI_World1Wind_") + Original->GetName();
					WindMaterials.Add(Original, LoadObject<UMaterialInterface>(nullptr,
						*FString::Printf(TEXT("/Game/World/Materials/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn));
				}
				if (UMaterialInterface* Wind = WindMaterials.FindRef(Original))
				{
					Comp->SetMaterial(Slot, Wind);
				}
			}
		}
		Comp->SetCollisionProfileName(B.bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Comp->SetCanEverAffectNavigation(B.bCollide);
		Comp->SetCastShadow(B.bShadow);
		if (!B.bShadow)
		{
			// small plants (no shadow): out of the mesh and global distance fields. They are most of the instances, and every
			// object in those fields costs video memory (VRAM audit 2026-12-07); a fern does not occlude Lumen's far field
			Comp->bAffectDistanceFieldLighting = false;
		}
		if (B.CullDistance > 0.f)
		{
			if (CurrentWorld == 1 && B.Mesh->GetName().StartsWith(TEXT("SM_Card_")))
			{
				Comp->SetCullDistances(2200, 3600);
				Comp->SetWorldPositionOffsetDisableDistance(2900);
				UMaterialInterface* BaseMaterial = Comp->GetMaterial(0);
				const TCHAR* VariantPath = B.Mesh->GetName().Contains(TEXT("LadyFern"))
					? TEXT("/Game/World/Materials/MI_AAA_Card_Fern.MI_AAA_Card_Fern")
					: TEXT("/Game/World/Materials/MI_AAA_Card_Grass.MI_AAA_Card_Grass");
				if (UMaterialInterface* Variant = LoadObject<UMaterialInterface>(nullptr, VariantPath, nullptr, LOAD_NoWarn))
				{
					BaseMaterial = Variant;
				}
				if (BaseMaterial)
				{
					UMaterialInstanceDynamic* Card = Comp->CreateDynamicMaterialInstance(0, BaseMaterial);
					if (Card)
					{
						Card->SetScalarParameterValue(TEXT("FadeStart"), 2200.f);
						Card->SetScalarParameterValue(TEXT("FadeLen"), 1400.f);
					}
				}
			}
			else
			{
				Comp->SetCullDistances(int32(B.CullDistance * 0.85f), int32(B.CullDistance));
			}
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
		Comp->AddInstances(B.Instances, false, true, B.bCollide);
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
	bClosedShots = FParse::Param(FCommandLine::Get(), TEXT("NagaraClosedShot"));
	bTrailTour = FParse::Param(FCommandLine::Get(), TEXT("NagaraTrailTour"));

	const double Start = FPlatformTime::Seconds();
	const int32 Seed = Run->BeginRun(FixedSeed);
	const int32 Level = Run->GetLevel();
	DropRng.Initialize(Seed ^ 0x5F3759DF);
	ItemDropRng.Initialize(Seed ^ 0x1B873593);
	GearDropRng.Initialize(Seed ^ 0x2545F491);
	GRamps.Reset();
	if (bWorldV2)
	{
		// the open world is one of five hand-picked layouts (NagaraWorlds); story mode and old raw-seed checks are not
		int32 TerrainSeed = Seed;
		int32 TerrainLevel = Level;
		const int32 WorldIdx = (bStoryMode || bFixedRoute) ? 0 : Run->BeginWorld();
		CurrentWorld = FMath::Max(WorldIdx, 0);
		if (WorldIdx > 0)
		{
			TerrainSeed = NagaraWorlds::Get(WorldIdx).TerrainSeed;
			TerrainLevel = NagaraWorlds::Get(WorldIdx).TerrainLevel;
		}
		// one fixed map per world (owner 2026-12-12): the trails come from the world's own TrailSeed, not the run's seed,
		// so every visit is the same map; the run seed still drives loot. -NagaraNoTrails builds it without trails.
		const bool bTrails = WorldIdx > 0 && !FParse::Param(FCommandLine::Get(), TEXT("NagaraNoTrails"));
		BuildWorldV2(TerrainSeed, TerrainLevel, WorldIdx > 0, bTrails ? NagaraWorlds::Get(WorldIdx).TrailSeed : 0);
		Layout.Level = Level;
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

	// Finish the opening view while loading, before handing control to the player. Don't pin far-away mips.
	if (CurrentWorld == 1 && GetWorld()->WorldType == EWorldType::Game && !IsRunningDedicatedServer()
		&& !FParse::Param(FCommandLine::Get(), TEXT("NagaraSkipWarmup")))
	{
		const double WarmStart = FPlatformTime::Seconds();
#if WITH_EDITOR
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
		const bool bAtBridge = !TrailBridgeStart.IsNearlyZero() && (FParse::Param(FCommandLine::Get(), TEXT("NagaraPreviewBridge"))
			|| FParse::Param(FCommandLine::Get(), TEXT("NagaraBridgeCheck")));
		const FVector FirstView = bAtBridge ? TrailBridgeStart : ChunkCenter(Layout.Start);
		FStreamingManagerCollection& Stream = IStreamingManager::Get();
		Stream.AddViewInformation(FirstView, 1920.f, 1920.f, 1.f, false, 0.f, nullptr, GetWorld());
		const int32 Pending = Stream.StreamAllResources(8.f);
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_WARMUP %.0f ms, %d streaming requests remaining"),
			(FPlatformTime::Seconds() - WarmStart) * 1000.0, Pending);
	}
	GetWorldTimerManager().SetTimerForNextTick(this, &ANagaraMapGenerator::SetUpPlayer);
	CheckStageTime = GetWorld()->GetTimeSeconds();
	if (bStoryMode && FParse::Param(FCommandLine::Get(), TEXT("NagaraStoryCheck")) && GetWorld())
	{
		GetWorld()->SpawnActor<ANagaraStoryCheck>();
	}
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
	UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (bStoryMode && !FParse::Param(FCommandLine::Get(), TEXT("NagaraTutorialCheck")) && Story && !Story->IsStoryActive())
	{
		Story->StartStorySession(1);
	}
	// the stash chest (loot core task 5): open world, a few steps ahead and to the right of where the hero starts; PLACEHOLDER chest
	if (!bStoryMode && !StashChest.IsValid() && GetWorld())
	{
		const FVector At = Spawn + FVector(420.f, 280.f, 0.f);
		const float Z = Terrain ? Terrain->GroundZAt(At) : Spawn.Z - 100.f;
		const FTransform Xf(FRotator(0.f, 200.f, 0.f), FVector(At.X, At.Y, Z));
		if (ANagaraInteractable* Chest = GetWorld()->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), Xf, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Chest->InteractId = TEXT("StashChest");
			Chest->Kind = ENagaraInteractKind::OpenStash;
			Chest->PromptLabel = NSLOCTEXT("NagaraLoot", "StashPrompt", "Open the stash");
			Chest->bReusable = true;
			Chest->SetVisualMeshAndColor(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), FLinearColor(1.f, 0.78f, 0.36f), 0.6f);
			Chest->FinishSpawning(Xf);
			StashChest = Chest;
		}
		const FVector ShrineStep = OpeningShrineStep.IsNearlyZero() ? FVector(At.X - 250.f, At.Y + 300.f, Z) : OpeningShrineStep;
		NagaraBoonOffer::SpawnShrine(GetWorld(), ShrineStep);
	}
	const UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	if (UNagaraCombatComponent* Combat = P->GetCombat())
	{
		Combat->bRespawnOnDeath = false; // death ends the loop in Open World or opens quiet retry in Story Mode
		Combat->OnDied.AddUObject(this, &ANagaraMapGenerator::OnPlayerDied);
		const UNagaraRunSubsystem::FCarry& Carry = Run->GetCarry();
		if (!bStoryMode && Carry.bValid)
		{
			for (const TPair<FName, int32>& Boon : Carry.Boons) { for (int32 r = 0; r < Boon.Value; ++r) { Combat->ApplyBoon(Boon.Key); } } // before the saved multipliers, which already include them
			Combat->DamageMultiplier = Carry.DamageMultiplier;
			Combat->DamageTakenMultiplier = Carry.DamageTakenMultiplier;
			Combat->SpeedMultiplier = Carry.SpeedMultiplier;
			Combat->SetHealth(Carry.HP);
		}
	}
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>())
	{
		if (bStoryMode)
		{
			if (Story)
			{
				Story->TrySetCheckpoint(TEXT("M1_Trailhead"), 1, 0, FTransform(FRotator::ZeroRotator, Spawn), false, false);
			}
			if (StoryRouteLocal.Num() > 1 && Terrain)
			{
				const FVector2D L1 = StoryRouteLocal[1];
				Route->SetGuideTarget(Terrain->ToWorld(L1, NagaraTerrain::SampleHeight(Terrain->GetTerrain(), L1)), true);
			}
		}
		else
		{
			const int32 WorldIdx = Run->GetWorldIndex();
			Route->ShowBanner(FText::FromString(FString::Printf(TEXT("LEVEL %d"), Run->GetLevel())),
				WorldIdx > 0
					? FText::FromString(FString::Printf(TEXT("Loop %d   World %d: %s"), Run->GetLoop(), WorldIdx, NagaraWorlds::Get(WorldIdx).Name))
					: FText::FromString(FString::Printf(TEXT("Loop %d   Seed %d"), Run->GetLoop(), Run->GetSeed())), 4.5f);
			Route->SetObjective(NSLOCTEXT("Nagara", "MapObjective", "Cross the forest to the flame on the high ground"));
			if (CurrentWorld == 1 && IsWorldV2()) { Route->BeginForestDraft(); }
		}
	}
	if (!TrailBridgeStart.IsNearlyZero() && (FParse::Param(FCommandLine::Get(), TEXT("NagaraPreviewBridge"))
		|| FParse::Param(FCommandLine::Get(), TEXT("NagaraBridgeCheck"))))
	{
		const FVector Forward = (TrailBridgeEnd - TrailBridgeStart).GetSafeNormal2D();
		const FVector Approach = TrailBridgeStart - Forward * 180.f;
		const float SpawnZ = Terrain->GroundZAt(Approach) + P->GetSimpleCollisionHalfHeight() + 15.f;
		const FRotator Look(-8.f, Forward.Rotation().Yaw, 0.f);
		P->SetActorLocationAndRotation(FVector(Approach.X, Approach.Y, SpawnZ),
			FRotator(0.f, Look.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
		{
			PC->SetControlRotation(Look);
		}
	}
	UpdateStreaming();
}

void ANagaraMapGenerator::OnPlayerDied()
{
	// second wind (owner, 2026-12-09): the first death in the boss fight of a visit returns the hero to the forecourt, nothing lost,
	// and the boss starts over with the hero's potions refilled. The second death takes the normal path below.
	if (bBossFightStarted && HallBoss && HallBoss->IsCombatAlive() && FrontSeal && CityStreet.Num() > 0 && NagaraBossRules::SecondWindAvailable(BossSecondWindsUsed))
	{
		ANagaraCharacter* P = Player.Get();
		if (UNagaraCombatComponent* Combat = P ? P->GetCombat() : nullptr)
		{
			++BossSecondWindsUsed;
			FrontSeal->Open();
			bBossFightStarted = false;
			HallBoss->ResetForSecondWind(HallBoss->GetActorTransform());
			Combat->SetRespawnTransform(FTransform(CityHallFrame.GetRotation(), CityStreet.Last() + FVector(0.f, 0.f, P->GetSimpleCollisionHalfHeight() + 10.f)));
			Combat->Respawn();
			if (UNagaraRunSubsystem* RunSub = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>())   // the wind also refills the potions
			{
				RunSub->AddItem(ENagaraItem::HealthPotion, Combat->ItemTuning.MaxCarry, Combat->ItemTuning.MaxCarry);
			}
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS second wind: the hero is back at the forecourt, the boss starts over"));
			return;
		}
	}
	const UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (bStoryMode || (Story && Story->IsStoryActive()))
	{
		// Story Mode uses quiet retry via UNagaraDeathScreen â€” never show loop resets or EndRun
		return;
	}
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

	TickBossHall();

	ANagaraCharacter* P = Player.Get();
	if (P && P->GetCombat() && IsWorldV2())
	{
		const FVector At = P->GetActorLocation();
		static const bool bTraceFrames = FParse::Param(FCommandLine::Get(), TEXT("NagaraTraceFrames"));
		if (bTraceFrames && CurrentWorld == 1)
		{
			const double FrameTime = FPlatformTime::Seconds();
			const double FrameMs = (FrameTime - LastProfileFrameTime) * 1000.0;
			if (LastProfileFrameTime > 0.0 && FrameMs >= 50.0)
			{
				UE_LOG(LogNagaraMap, Display,
					TEXT("NAGARA_FRAME %llu %.2f ms (%.1f fps) at %.1f s, map stage %d, world XY=(%.1f, %.1f) m"),
					static_cast<unsigned long long>(GFrameCounter), FrameMs, 1000.0 / FrameMs, Now,
					bCheck ? CheckStage : -1, At.X / 100.0, At.Y / 100.0);
			}
			LastProfileFrameTime = FrameTime;
		}
		const float Depth = Terrain->WaterDepthAt(At);
		const float Feet = At.Z - P->GetSimpleCollisionHalfHeight();
		const bool bOverBridge = !TrailBridgeStart.IsNearlyZero() && Feet >= TrailBridgeDeckZ - 18.f
			&& FVector::DistSquared2D(At, FMath::ClosestPointOnSegment(At, TrailBridgeStart, TrailBridgeEnd)) <= FMath::Square(220.f);
		P->GetCombat()->EnvironmentSpeedScale = Depth > 10.f && !bOverBridge ? WadeSpeedScale : 1.f;
		if (CurrentWorld == 1 && !bStoryMode)
		{
			if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>(); Route && Route->IsForestDraft())
			{
				Route->TickForestDraft(bOverBridge && Depth > 10.f && P->GetCharacterMovement()->IsMovingOnGround());
			}
		}

		static const bool bBridgeCheck = FParse::Param(FCommandLine::Get(), TEXT("NagaraBridgeCheck"));
		if (bBridgeCheck && Now - CheckStageTime > 4.0)
		{
			bBridgeCheckSawDeck |= bOverBridge && Depth > 10.f && P->GetCharacterMovement()->IsMovingOnGround()
				&& P->GetCombat()->EnvironmentSpeedScale == 1.f;
			const FVector Forward = (TrailBridgeEnd - TrailBridgeStart).GetSafeNormal2D();
			const bool bCrossed = !TrailBridgeStart.IsNearlyZero()
				&& FVector::DotProduct(At - TrailBridgeEnd, Forward) > 90.f && Depth <= 10.f;
			if (TrailBridgeStart.IsNearlyZero() || bCrossed || Now - CheckStageTime > 30.0)
			{
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BRIDGE_CHECK %s crossed=%d dry_deck=%d"),
					bCrossed && bBridgeCheckSawDeck ? TEXT("PASS") : TEXT("FAIL"), bCrossed, bBridgeCheckSawDeck);
				FPlatformMisc::RequestExit(false, TEXT("NagaraBridgeCheck"));
			}
			else
			{
				P->AddMovementInput(Forward, 1.f);
			}
		}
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
	else if (bClosedShots && P && Terrain)
	{
		// -NagaraClosedShot: how closed a layout reads from the ground. Stop 0 the start looking down the valley; stops
		// 1-3 the valley floor 70 m before a ridge spur looking past it; stop 4 up on a spur's ridge looking along the
		// valley. 5 s per stop so the ground and trees stream in before each shot.
		const FNagaraTerrain& TT = Terrain->GetTerrain();
		const double T = Now - CheckStageTime;
		auto Look = [&](float Pitch, float Yaw) { if (APlayerController* PC = Cast<APlayerController>(P->GetController())) { PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); } };
		// the middle of the land across the level at X (the playable sample furthest from the outline)
		auto ValleyMid = [&](float X)
		{
			float BestY = 0.f, BestE = -BIG_NUMBER;
			for (float Y = -TT.SizeY * 0.5f; Y <= TT.SizeY * 0.5f; Y += 500.f)
			{
				const float E = NagaraTerrain::SampleEdgeDistance(TT, FVector2D(X, Y));
				if (E > BestE) { BestE = E; BestY = Y; }
			}
			return FVector2D(X, BestY);
		};
		// two close-ups of formations (a spur tip's and one along the rim), 30 m in front of each, after the valley views
		const int32 SpurStops = FMath::Min(2, TT.SpurTips.Num());
		const int32 Stops = 2 + SpurStops + FMath::Min(2, RimFeet.Num());
		const int32 Stop = CheckStage / 2;
		const double Base = 4.0 + Stop * 6.0;
		if (Stop >= Stops)
		{
			if (T > Base) { CheckStage = 1000; FPlatformMisc::RequestExit(false, TEXT("NagaraClosedShot")); }
		}
		else if (CheckStage % 2 == 0 && T > Base)
		{
			const float YawDown = TT.Sites[TT.GoalSite].Local.X >= TT.Sites[TT.StartSite].Local.X ? 0.f : 180.f;
			const float Dir = YawDown == 0.f ? 1.f : -1.f;
			FVector2D At;
			float Pitch = -3.f, Yaw = YawDown;
			if (Stop == 0)
			{
				At = TT.Sites[TT.StartSite].Local + FVector2D(-Dir * 1200.f, 0.f);
			}
			else if (Stop > SpurStops && Stop < Stops - 1)
			{
				const int32 F = Stop == SpurStops + 1 ? 0 : RimFeet.Num() / 2;
				const FVector2D Foot2 = Terrain->ToLocal(RimFeet[F]);
				At = Foot2 + RimInward[F] * 3000.f;
				Yaw = float(FVector(-RimInward[F].X, -RimInward[F].Y, 0.f).Rotation().Yaw);
				Pitch = 6.f;
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHOT formation %d foot world (%.0f, %.0f, %.0f) ground there %.0f"), F, RimFeet[F].X, RimFeet[F].Y, RimFeet[F].Z, Terrain->GroundZAt(RimFeet[F]));
			}
			else if (Stop < Stops - 1)
			{
				At = ValleyMid(TT.SpurTips[Stop - 1].X - Dir * 7000.f);
				const FVector2D To = TT.SpurTips[Stop - 1] + FVector2D(Dir * 3000.f, 0.f);
				Yaw = float(FVector(To.X - At.X, To.Y - At.Y, 0.f).Rotation().Yaw);
			}
			else
			{
				// up on the first spur, a third of the way from its tip back to the wall, looking down the valley
				At = TT.SpurTips[0] - TT.SpurDirs[0] * 9000.f;
				Pitch = -12.f;
			}
			CheckTeleport(Terrain->ToWorld(At, NagaraTerrain::SampleHeight(TT, At) + 110.f));
			P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
			Look(Pitch, Yaw);
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHOT closed stop %d at (%.0f, %.0f) yaw %.0f"), Stop, At.X, At.Y, Yaw);
			++CheckStage;
		}
		else if (CheckStage % 2 == 1 && T > Base + 4.5)
		{
			FScreenshotRequest::RequestScreenshot(ShotPath(FString::Printf(TEXT("NagaraClosed_%d.png"), Stop)), true, false);
			++CheckStage;
		}
	}
	else if (bTrailTour && P && Terrain)
	{
		// -NagaraTrailTour (trails step 2 look review): the sharpest bend's rocks, the first fork's, the six mission sites
		// and a cache's clue stone. The hero stands 12 m back along the trail facing the target, the camera tipped down
		// so it rides about 4 m up. 6 s per stop so the ground and trees stream in before each shot.
		const FNagaraTerrain& TT = Terrain->GetTerrain();
		const double T = Now - CheckStageTime;
		if (CheckStage == 0 && TrailTourTo.Num() == 0)
		{
			PlanTrailTour(TT);
			if (TrailTourTo.Num() == 0)
			{
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHOT trail tour skipped: this world has no mission sites"));
				CheckStage = 1000;
				FPlatformMisc::RequestExit(false, TEXT("NagaraTrailTour"));
			}
		}
		const int32 Stop = CheckStage / 2;
		const double Base = 4.0 + Stop * 6.0;
		if (CheckStage < 1000 && Stop >= TrailTourTo.Num())
		{
			if (T > Base) { CheckStage = 1000; FPlatformMisc::RequestExit(false, TEXT("NagaraTrailTour")); }
		}
		else if (CheckStage < 1000 && CheckStage % 2 == 0 && T > Base)
		{
			const FVector2D From = TrailTourFrom[Stop], To = TrailTourTo[Stop];
			const float Yaw = float(FVector(To.X - From.X, To.Y - From.Y, 0.f).Rotation().Yaw);
			CheckTeleport(Terrain->ToWorld(From, NagaraTerrain::SampleHeight(TT, From) + 110.f));
			P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
			if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
			{
				PC->SetControlRotation(FRotator(-15.f, Yaw, 0.f));
			}
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHOT trail stop %d %s: hero at (%.0f, %.0f), looking at (%.0f, %.0f)"), Stop, *TrailTourNames[Stop], From.X, From.Y, To.X, To.Y);
			++CheckStage;
		}
		else if (CheckStage < 1000 && CheckStage % 2 == 1 && T > Base + 4.5)
		{
			FScreenshotRequest::RequestScreenshot(ShotPath(FString::Printf(TEXT("NagaraTrail_%d_%s.png"), Stop, *TrailTourNames[Stop])), true, false);
			++CheckStage;
		}
	}
	else if (bShots && P)
	{
		// -NagaraShot: capture key world / Story beats and quit
		const double T = Now - CheckStageTime;
		auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(ShotPath(Name), true, false); };
		auto Look = [&](float Pitch, float Yaw = 0.f) { if (APlayerController* PC = Cast<APlayerController>(P->GetController())) { PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); } };
		auto StoryView = [&](int32 Beat, float BackDist, float Pitch, float SideOffset = 0.f)
		{
			if (StoryRouteLocal.IsValidIndex(Beat) && Terrain)
			{
				const int32 Next = FMath::Min(Beat + 1, StoryRouteLocal.Num() - 1);
				const int32 Prev = FMath::Max(Beat - 1, 0);
				FVector2D Dir = StoryRouteLocal[Next] - StoryRouteLocal[Prev];
				if (Dir.IsNearlyZero()) { Dir = FVector2D(1.f, 0.f); }
				Dir.Normalize();
				const FVector2D Side(-Dir.Y, Dir.X);
				const FVector2D Pt = StoryRouteLocal[Beat] - Dir * BackDist + Side * SideOffset;
				const float Yaw = float(FVector(Dir.X, Dir.Y, 0.f).Rotation().Yaw);
				CheckTeleport(Terrain->ToWorld(Pt, NagaraTerrain::SampleHeight(Terrain->GetTerrain(), Pt) + 110.f));
				P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
				Look(Pitch, Yaw);
			}
		};
		if (CheckStage == 0 && T > 5.0 && IsWorldV2() && !bStoryMode)
		{
			// shot run only: a few items, so the HUD's quick slots show counts (one left empty, to show the dimmed look)
			if (UNagaraRunSubsystem* RunSys = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
				RunSys && RunSys->GetItemCount(ENagaraItem::HealthPotion) == 0)
			{
				RunSys->AddItem(ENagaraItem::HealthPotion, 3, 9);
				RunSys->AddItem(ENagaraItem::AstraElixir, 1, 9);
				RunSys->AddItem(ENagaraItem::Ration, 2, 9);
			}
		}
		if (CheckStage == 0 && T > 6.0) { Look(-4.f, float(P->GetActorRotation().Yaw)); Shot(TEXT("NagaraWorld_Start.png")); CheckStage = 1; }
		if (CheckStage == 1 && T > 7.0)
		{
			if (FString At; FParse::Value(FCommandLine::Get(), TEXT("NagaraShotAt="), At, false))
			{
				// -NagaraShotAt=px,py,yaw: the second shot (NagaraWorld_Highland.png) from this plan-space spot (fractions of the plan) looking along yaw degrees
				TArray<FString> Parts;
				At.ParseIntoArray(Parts, TEXT(","));
				if (Parts.Num() == 3 && Terrain)
				{
					const FVector2D Pt = NagaraTerrain::PlanToLocal(Terrain->GetTerrain(), FVector2D(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1])));
					const float Yaw = FCString::Atof(*Parts[2]);
					CheckTeleport(Terrain->ToWorld(Pt, NagaraTerrain::SampleHeight(Terrain->GetTerrain(), Pt) + 110.f));
					P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
					Look(2.f, Yaw);
					CheckStage = 2;
					return;
				}
			}
			if (bStoryMode && StoryRouteLocal.Num() >= 6)
			{
				StoryView(4, 480.f, -2.f, -120.f);
				CheckStage = 2;
				return;
			}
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
				if (FParse::Param(FCommandLine::Get(), TEXT("NagaraShotShrine")))
				{
					// -NagaraShotShrine: stand 23 m in front of the first trap-ground site's shrine (its door looks at the start), facing it
					for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
					{
						if (Layout.Chunks[i].Type == ENagaraChunkType::TrapGround && FVector::Dist2D(SiteCenters[i], SiteCenters[Layout.Start.X]) > 100.f) { Best = i; break; }
					}
					const FVector ToStart = (SiteCenters[Layout.Start.X] - SiteCenters[Best]).GetSafeNormal2D();
					CheckTeleport(SiteCenters[Best] + ToStart * 2300.f + FVector(0.f, 0.f, 110.f));
					P->SetActorRotation(FRotator(0.f, float((-ToStart).Rotation().Yaw), 0.f));
					Look(6.f, float((-ToStart).Rotation().Yaw));
					CheckStage = 2;
					return;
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
		else if (CheckStage == 3 && T > 12.0)
		{
			if (bStoryMode && StoryRouteLocal.Num() >= 6) { StoryView(5, 530.f, -6.f, 165.f); }
			else { CheckTeleport(ChunkCenter(Layout.Goal) + FVector(-1400.f, -450.f, 110.f)); Look(12.f); }
			CheckStage = 4;
		}
		else if (CheckStage == 4 && T > 16.0) { Shot(TEXT("NagaraWorld_Goal.png")); CheckStage = 5; }
		else if (CheckStage >= 5)
		{
			if (bStoryMode && StoryRouteLocal.Num() >= 6)
			{
				static const int32 StoryBeats[] = { 1, 2, 3, -12 };
				static const TCHAR* StoryNames[] = { TEXT("NagaraWorld_Clearing.png"), TEXT("NagaraWorld_Ruin.png"), TEXT("NagaraWorld_Cache.png"), TEXT("NagaraWorld_CanyonPass.png") };
				const int32 Stop = (CheckStage - 5) / 2;
				const double Base = 17.0 + Stop * 5.0;
				if (Stop >= int32(UE_ARRAY_COUNT(StoryBeats)))
				{
					if (T > Base + 1.0) { CheckStage = 1000; FPlatformMisc::RequestExit(false, TEXT("NagaraShot")); }
				}
				else if ((CheckStage - 5) % 2 == 0 && T > Base)
				{
					const int32 BeatIdx = StoryBeats[Stop];
					if (BeatIdx == -12)
					{
						// Carved mountain gorge stretch right after Torvan's Forge heading east toward the bridge
						const FVector2D PassDir = (StoryRouteLocal[2] - StoryRouteLocal[1]).GetSafeNormal();
						const FVector2D PassPt = FMath::Lerp(StoryRouteLocal[1], StoryRouteLocal[2], 0.28f);
						const float Yaw = float(FVector(PassDir.X, PassDir.Y, 0.f).Rotation().Yaw);
						CheckTeleport(Terrain->ToWorld(PassPt, NagaraTerrain::SampleHeight(Terrain->GetTerrain(), PassPt) + 110.f));
						P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
						Look(-4.f, Yaw);
					}
					else if (BeatIdx == 2) { StoryView(2, 540.f, -3.f, 155.f); }
					else { StoryView(BeatIdx, 440.f, -5.f); }
					++CheckStage;
				}
				else if ((CheckStage - 5) % 2 == 1 && T > Base + 4.0)
				{
					Shot(StoryNames[Stop]);
					++CheckStage;
				}
				return;
			}
			// then one of each kind of place, the nearest to the start, seen from its western side
			static const ENagaraChunkType Tour[] = { ENagaraChunkType::Clearing, ENagaraChunkType::Forest, ENagaraChunkType::Ruin, ENagaraChunkType::Camp, ENagaraChunkType::Elite, ENagaraChunkType::Ford, ENagaraChunkType::Cache, ENagaraChunkType::Clearing };
			static const TCHAR* TourNames[] = { TEXT("NagaraWorld_Clearing.png"), TEXT("NagaraWorld_Forest.png"), TEXT("NagaraWorld_Ruin.png"), TEXT("NagaraWorld_Camp.png"), TEXT("NagaraWorld_Elite.png"), TEXT("NagaraWorld_Ford.png"), TEXT("NagaraWorld_Cache.png"), TEXT("NagaraWorld_House.png") };
			const int32 Stop = (CheckStage - 5) / 2;
			const double Base = 17.0 + Stop * 5.0;
			if (Stop >= int32(UE_ARRAY_COUNT(Tour)))
			{
				// last, the Tab map open (open worlds), then quit
				ANagaraPlayerController* MapPC = Cast<ANagaraPlayerController>(P->GetController());
				if (IsWorldV2() && MapPC && !MapPC->IsFullMapOpen() && T > Base + 0.5 && T < Base + 1.0)
				{
					MapPC->ToggleFullMap();
				}
				else if (IsWorldV2() && MapPC && MapPC->IsFullMapOpen() && T > Base + 2.5 && !bMapShotTaken)
				{
					Shot(TEXT("NagaraWorld_Map.png")); // the map stays open until the run quits, so the shot frame has it
					bMapShotTaken = true;
				}
				if (T > Base + 4.0) { CheckStage = 1000; FPlatformMisc::RequestExit(false, TEXT("NagaraShot")); }
			}
			else if ((CheckStage - 5) % 2 == 0 && T > Base)
			{
				if (IsWorldV2() && Tour[Stop] == ENagaraChunkType::Ford && Terrain && Terrain->GetTerrain().Crossings.Num() > 0)
				{
					const FNagaraTerrain& VT = Terrain->GetTerrain();
					const FVector2D FordPt = VT.Crossings[0];
					FVector2D Bank = FordPt + FVector2D(-2200.f, 0.f);
					for (int32 k = 0; k < 16; ++k)
					{
						const FVector2D Try = FordPt + FVector2D(FMath::Cos(k * PI / 8.f), FMath::Sin(k * PI / 8.f)) * 2200.f;
						if (NagaraTerrain::SampleWaterDepth(VT, Try) <= 0.f && NagaraTerrain::SlopeDegAt(VT, Try) < 20.f) { Bank = Try; break; }
					}
					const FVector2D ToFord = FordPt - Bank;
					const float BankYaw = FMath::RadiansToDegrees(FMath::Atan2(ToFord.Y, ToFord.X));
					CheckTeleport(Terrain->ToWorld(Bank, NagaraTerrain::SampleHeight(VT, Bank) + 120.f));
					P->SetActorRotation(FRotator(0.f, BankYaw, 0.f));
					Look(-10.f, BankYaw);
					++CheckStage;
					return;
				}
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
		Carry.Boons = P->GetCombat()->GetActiveBoons();
		GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>()->AdvanceLevel(this, Carry, bCheck ? 2.f : 7.f);
	}
}

// ------------------------------------------------------------------ level

void ANagaraMapGenerator::BuildLevel()
{
	// the chosen world's own trees, plants and rock (WorldAssets) replace the shared lists while the level is built
	auto LoadSet = [](const TArray<TSoftObjectPtr<UStaticMesh>>& From, const TArray<TObjectPtr<UStaticMesh>>& Default)
	{
		TArray<TObjectPtr<UStaticMesh>> Loaded;
		for (const TSoftObjectPtr<UStaticMesh>& Soft : From)
		{
			if (UStaticMesh* Mesh = Soft.LoadSynchronous())
			{
				Loaded.Add(Mesh);
			}
		}
		return Loaded.Num() > 0 ? Loaded : Default;
	};
	const FNagaraWorldAssets* Look = CurrentWorldAssets();
	static const TArray<TSoftObjectPtr<UStaticMesh>> NoSet;
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepTrees(TreeMeshes, LoadSet(Look ? Look->Trees : NoSet, TreeMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepTrunks(CathedralTrunkMeshes, LoadSet(Look ? Look->Trees : NoSet, CathedralTrunkMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepPlants(UndergrowthMeshes, LoadSet(Look ? Look->Plants : NoSet, UndergrowthMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepRocks(RockMeshes, LoadSet(Look ? Look->Rocks : NoSet, RockMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepArches(RuinArchMeshes, LoadSet(Look ? Look->RuinArches : NoSet, RuinArchMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepColumns(RuinColumnMeshes, LoadSet(Look ? Look->RuinColumns : NoSet, RuinColumnMeshes));
	TGuardValue<TArray<TSoftObjectPtr<UStaticMesh>>> KeepKitCliffs(KitFormationCliffs,
		Look && Look->FormationCliffs.Num() > 0 ? Look->FormationCliffs : KitFormationCliffs);
	TGuardValue<TArray<TSoftObjectPtr<UStaticMesh>>> KeepKitBoulders(KitFormationBoulders,
		Look && Look->FormationBoulders.Num() > 0 ? Look->FormationBoulders : KitFormationBoulders);
	if (Look)
	{
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN world look %d (%s): %d trees, %d plants, %d rocks, %d formation cliffs, arch %s, ground %s"),
			CurrentWorld, NagaraWorlds::Look(CurrentWorld).Mood, TreeMeshes.Num(), UndergrowthMeshes.Num(), RockMeshes.Num(),
			KitFormationCliffs.Num(), RuinArchMeshes.Num() > 0 && RuinArchMeshes[0] ? *RuinArchMeshes[0]->GetName() : TEXT("none"), Terrain && Terrain->GroundMat ? *Terrain->GroundMat->GetName() : TEXT("none"));
	}
	if (Look && CurrentWorld == 1)
	{
		FString Names;
		for (const TObjectPtr<UStaticMesh>& M : UndergrowthMeshes) { Names += (M ? M->GetName() : FString(TEXT("null"))) + TEXT(" "); }
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN world 1 plants: %s"), *Names);
	}
	// the five layouts use scanned rock only: the Blender-made stratified blocks read low-poly, with smeared tops
	// (owner 2026-11-28). Lists are restored when the level is built, so story mode is unchanged.
	auto ScannedOnly = [this](const TArray<TObjectPtr<UStaticMesh>>& From)
	{
		if (!bClosedWorld || !bClosedScannedRockOnly)
		{
			return From;
		}
		TArray<TObjectPtr<UStaticMesh>> Kept;
		for (const TObjectPtr<UStaticMesh>& M : From)
		{
			if (M && !M->GetName().StartsWith(TEXT("SM_Nagara_Cliff_Stratified")))
			{
				Kept.Add(M);
			}
		}
		return Kept.Num() > 0 ? Kept : From;
	};
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepStratified(StratifiedCliffMeshes, ScannedOnly(StratifiedCliffMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepSpires(KarstSpireMeshes, ScannedOnly(KarstSpireMeshes));
	TGuardValue<TArray<TObjectPtr<UStaticMesh>>> KeepCliffs(CliffMeshes, ScannedOnly(CliffMeshes));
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
	ShrineLocations.Reset();
	OpeningShrineStep = FVector::ZeroVector;
	for (int32 i = 0; i < Layout.Chunks.Num(); ++i)
	{
		BuildContent(i);
	}
	if (CurrentWorld == 1)
	{
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHRINE forest buildings=%d opening=%d"), ShrineLocations.Num(), !OpeningShrineStep.IsNearlyZero());
	}
	if (IsWorldV2())
	{
		// the ground, water and walls come from the terrain; trees and plants cover the land between sites
		// a closed layout plans its rim formations first, so the trees keep clear of them
		if (bClosedWorld)
		{
			PlanRimFormationsV2();
		}
		ScatterForestV2();
		BuildBorderV2();
		BuildScenicLandmarksV2();
		if (CurrentWorld == 1)
		{
			BuildWorld1TrailBridge();
			if (UNagaraWindSubsystem* Wind = GetWorld()->GetSubsystem<UNagaraWindSubsystem>())
			{
				Wind->ConfigureWorldOne();
			}
		}
		if (bClosedWorld)
		{
			BuildRimFormationsV2();
		}
		BuildHillCity();
		BuildWorldPlaces();
		if (CurrentWorld == 1)
		{
			// Keep the dense trail edges. The forest interior uses wider, broken patches of cards.
			const FNagaraTerrain& Land = Terrain->GetTerrain();
			int32 Trimmed = 0;
			for (FBatch& Batch : Batches)
			{
				if (Batch.bCollide || Batch.bShadow || !UndergrowthMeshes.Contains(Batch.Mesh))
				{
					continue;
				}
				Trimmed += Batch.Instances.RemoveAll([&](const FTransform& Instance)
				{
					const FVector2D Point = Terrain->ToLocal(Instance.GetLocation());
					const float TrailDistance = NagaraTerrain::SampleTrailEdgeDistance(Land, Point);
					const float NearTrail = 1.f - FMath::Clamp((TrailDistance - 350.f) / 1300.f, 0.f, 1.f);
					const float Patch = FMath::Clamp(0.5f + FMath::PerlinNoise2D(Point / 560.f), 0.f, 1.f);
					const float Density = FMath::Lerp(0.35f + 0.28f * Patch, 0.94f, NearTrail);
					const uint32 Roll = HashCombineFast(GetTypeHash(FMath::RoundToInt(Point.X)), GetTypeHash(FMath::RoundToInt(Point.Y)));
					return float(Roll & 0xFFFF) / 65535.f > Density;
				});
			}
			NumInstances -= Trimmed;
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_GRASS World 1 trimmed %d background plants"), Trimmed);
			ScatterWorld1TrailGrass();
			// the ground under the trees becomes forest floor (texture pass phase 5): canopy density from the trees that stayed
			TArray<FVector> TreeSpots;
			for (const FBatch& B : Batches)
			{
				if (B.Mesh && TreeMeshes.Contains(B.Mesh))
				{
					for (const FTransform& X : B.Instances) { TreeSpots.Add(X.GetLocation()); }
				}
			}
			Terrain->SetCanopy(TreeSpots, CanopyReachCm);
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CANOPY %d trees carried to the ground (vertex alpha)"), TreeSpots.Num());
		}
	}
	else
	{
		BuildUndergrowth();
		BuildBorder();
	}
	// Root the tufts in the soil beside the stairs. The temple mesh already carries ivy on its stonework.
	if (CurrentWorld == 1 && IsWorldV2() && CityStreet.Num() >= 12)
	{
		TArray<UStaticMesh*> Tufts;
		for (const TObjectPtr<UStaticMesh>& M : UndergrowthMeshes) { if (M && M->GetName().Contains(TEXT("WildGrass"))) { Tufts.Add(M); } }
		int32 StairWeeds = 0;
		FRandomStream WeedRng(Layout.Seed * 31 + 7);
		for (int32 i = FMath::Max(0, CityStreet.Num() - 9); i < CityStreet.Num() - 1 && Tufts.Num() > 0; ++i)
		{
			const FVector Dir = (CityStreet[i + 1] - CityStreet[i]).GetSafeNormal2D();
			const FVector Across(-Dir.Y, Dir.X, 0.f);
			for (int32 n = 0; n < 5; ++n)
			{
				const float Off = (WeedRng.FRand() < 0.5f ? -1.f : 1.f) * WeedRng.FRandRange(490.f, 780.f);
				FVector At = FMath::Lerp(CityStreet[i], CityStreet[i + 1], WeedRng.FRand()) + Across * Off;
				At.Z = GroundRestZ(At, 45.f) - 4.f;
				UStaticMesh* Tuft = Tufts[WeedRng.RandRange(0, Tufts.Num() - 1)];
				const float Tall = FMath::Max(float(Tuft->GetBoundingBox().GetSize().Z), 8.f);
				AddModelScaled(Tuft, At, FRotator(0.f, WeedRng.FRandRange(0.f, 360.f), 0.f), WeedRng.FRandRange(18.f, 34.f) / Tall, false, 2400.f);
				++StairWeeds;
			}
		}
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY stair weeds: %d tufts"), StairWeeds);
	}
	BuildHorizon();
	FlushBatches();
	if (bStoryMode)
	{
		BuildStoryAct1Route();
		return;
	}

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

	if (bStoryMode && Chunk.Type != ENagaraChunkType::Start)
	{
		if (Chunk.Type == ENagaraChunkType::Goal)
		{
			// Keep the Goal clearing unobstructed in Story Mode for Act I Beat 5 (Ember Camp, Maren, East Arch)
			ScatterTrees(Index, Rng, 2, 1300.f);
			return;
		}
		ScatterTrees(Index, Rng, 3, 900.f);
		return;
	}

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
			NagaraAudio::AddFire(this, C + FVector(0.f, 0.f, 40.f));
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
		ScatterTrees(Index, Rng, 4, CurrentWorld == 1 ? 1650.f : 800.f);
		if (CurrentWorld == 1)
		{
			// world 1: a ruined skeleton shrine (PLACEHOLDER name) instead of the traps. No mesh: a plain clearing.
			static const TCHAR* ShrinePath = TEXT("/Game/World/POI/SM_POI_SkeletonShrine/SM_POI_SkeletonShrine.SM_POI_SkeletonShrine");
			static const TCHAR* FungiPath = TEXT("/Game/World/POI/SM_Shrine_Prop_FungiCluster/SM_Shrine_Prop_FungiCluster.SM_Shrine_Prop_FungiCluster");
			UStaticMesh* Shrine = LoadObject<UStaticMesh>(nullptr, ShrinePath);
			UStaticMesh* Fungi = LoadObject<UStaticMesh>(nullptr, FungiPath);
			if (!Shrine)
			{
				static bool bLogged = false;
				if (!bLogged)
				{
					bLogged = true;
					UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_MAP skeleton shrine mesh missing (shrine %d, fungi %d): world 1 trap sites stay plain clearings"), Shrine != nullptr, Fungi != nullptr);
				}
				break;
			}
			const float ShrineKeepOut = 1300.f; // cm, footprint radius 1259 from the model origin (Blender report 2026-12-10, round 2)
			const float StairFoot = 1250.f;     // cm in front of the origin along the entrance (stairs start at 1100)
			auto Ground = [&](const FVector& P) { return Terrain ? float(Terrain->GroundZAt(P)) : float(C.Z); };
			// the entrance faces the start site, where the hero arrives from; random if this site is the start
			const FVector From = SiteCenters.IsValidIndex(Layout.Start.X) ? SiteCenters[Layout.Start.X] : C;
			const bool bToStart = FVector::Dist2D(From, C) > 100.f;
			const float Yaw = bToStart ? FMath::RadiansToDegrees(FMath::Atan2(From.Y - C.Y, From.X - C.X)) + 180.f : Rng.FRandRange(0.f, 360.f);
			const FVector Out = FRotator(0.f, Yaw + 180.f, 0.f).Vector(); // the way the door looks
			// level with the mean ground under the footprint, sunk 50 cm so the plinth grows out of a slope
			float Sum = Ground(C);
			for (const FVector2D& O : { FVector2D(600, 0), FVector2D(-600, 0), FVector2D(0, 600), FVector2D(0, -600) })
			{
				Sum += Ground(C + FVector(O.X, O.Y, 0.f));
			}
			const FVector Base(C.X, C.Y, Sum / 5.f - 50.f);
			// the mesh's own hulls collide (poi_kit), so the stairs and plinth stay walkable; AddBuilding's block box would not
			AddShape(Shrine, nullptr, FTransform(FRotator(0.f, Yaw, 0.f).Quaternion(), Base), true);
			ShrineLocations.Add(C);
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHRINE #%d %s at %s"), ShrineLocations.Num(), *Shrine->GetName(), *Base.ToCompactString());
			RT.KeepOut.Add(FVector(C.X, C.Y, ShrineKeepOut));
			// a few loose glowing clusters round the stair foot (the mesh has its own baked ones), and one small cyan light at the door
			const FVector Side(-Out.Y, Out.X, 0.f);
			const int32 NumFungi = Rng.RandRange(4, 6);
			for (int32 k = 0; k < NumFungi; ++k)
			{
				const FVector P = C + Out * Rng.FRandRange(950.f, 1300.f) + Side * Rng.FRandRange(-520.f, 520.f);
				AddShape(Fungi, nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(), FVector(P.X, P.Y, Ground(P) - 5.f), FVector(Rng.FRandRange(1.0f, 1.8f))), false, true, false, Rng.FRandRange(1500.f, 2500.f));
			}
			// door at model x -425, deck 280 cm above the stair foot; light 120 cm above the deck, no shadows (AddLight)
			AddLight(Base + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-500.f, 0.f, 400.f)), 800.f, FLinearColor(0.42f, 0.9f, 0.92f), 450.f);
			const FVector Reward = C + Out * StairFoot;
			AddSpec(Index, ESpawn::Pickup, FVector(Reward.X, Reward.Y, Ground(Reward) + 90.f), 0.f, RandomPickup(false));
			break;
		}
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
		const float SwingYaw = SwingAngle + 90.f;
		const FVector SwingFwd(FMath::Cos(FMath::DegreesToRadians(SwingYaw)), FMath::Sin(FMath::DegreesToRadians(SwingYaw)), 0.f);
		for (float OffsetAng : { 0.f, 180.f })
		{
			const FVector SwingBase = RingPoint(250.f, SwingAngle + OffsetAng);
			AddSpec(Index, ESpawn::Swing, SwingBase, SwingYaw, 0, false, Rng.FRand());
			// Timber A-frame uprights & crossbeam ground the swinging pendulum trap visibly so nothing floats in open sky
			AddCylinder(SwingBase + SwingFwd * 165.f, 20.f, 675.f, BarkMat, false);
			AddCylinder(SwingBase - SwingFwd * 165.f, 20.f, 675.f, BarkMat, false);
			AddShape(CylinderMesh, BarkMat, FTransform(FRotator(90.f, SwingYaw, 0.f).Quaternion(), SwingBase + FVector(0.f, 0.f, 655.f), FVector(0.36f, 0.36f, 3.8f)), true, true, false);
		}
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
		if (CurrentWorld == 1 && Terrain && !bStoryMode)
		{
			// Keep the approach open between the stash and the right edge of the clearing.
			if (UStaticMesh* Tower = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/World/City/SM_City_Shrine_A/SM_City_Shrine_A.SM_City_Shrine_A")))
			{
				const FVector Approach(940.f, 480.f, 0.f);
				FVector Plinth = C + FVector(-300.f, 0.f, 0.f) + Approach;
				Plinth.Z = Terrain->GroundZAt(Plinth) - 10.f;
				AddShape(Tower, nullptr, FTransform(Approach.Rotation(), Plinth, FVector(0.65f)), true, true, true, 16000.f);
				RT.KeepOut.Add(FVector(Plinth.X, Plinth.Y, 390.f));
				OpeningShrineStep = Plinth - Approach.GetSafeNormal() * 220.f;
				OpeningShrineStep.Z = Terrain->GroundZAt(OpeningShrineStep);
				AddLight(Plinth - Approach.GetSafeNormal() * 85.f + FVector(0,0,120), 780.f, FLinearColor(1.f,0.63f,0.24f), 290.f);
			}
		}
		const FVector Base = C + FVector(-650.f, 500.f, 0.f);
		AddBox(Base + FVector(-200.f, -200.f, 0.f), Base + FVector(200.f, 200.f, 80.f), RuinMat);
		AddCylinder(Base + FVector(0.f, 0.f, 80.f), 30.f, 360.f, RuinMat);
		AddShape(SphereMesh, GoldMat, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 470.f), FVector(0.45f)), false);
		AddLight(Base + FVector(120.f, 0.f, 480.f), 1350.f, FLinearColor(1.f, 0.62f, 0.25f), 1150.f);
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
	// The Great Tree, far beyond the goal and always in the same direction.
	const FVector Origin = GetActorLocation();
	// v2: the Great Tree nears through the journey, 2.3 km past the goal in a Highland down to 1.1 km in a Deepwood
	const FVector Base = IsWorldV2() ? Terrain->ToWorld(FVector2D(Terrain->GetTerrain().SizeX + NagaraBiome::Profile(Terrain->GetTerrain().Biome).HorizonTreeDistance, 0.f), -2000.f)
		: FVector(Origin.X + (Layout.Length - Layout.Start.X) * ChunkSize + 230000.f, Origin.Y + (Layout.Width * 0.5f - Layout.Start.Y) * ChunkSize, Origin.Z - 2000.f);
	if (CathedralTrunkMeshes.Num() > 0)
	{
		// Place misty distant ancient tree silhouettes in Fog instead of huge 62x SacredTree blossom polygons
		UStaticMesh* HorizonTrunk = CathedralTrunkMeshes.Num() > 1 ? CathedralTrunkMeshes[1].Get() : CathedralTrunkMeshes[0].Get();
		for (int32 h = -2; h <= 2; ++h)
		{
			const FVector HPos = Base + FVector(h * 1800.f, h * 3600.f, -240.f);
			AddShape(HorizonTrunk, nullptr, FTransform(FRotator(0.f, h * 47.f - 35.f, 0.f).Quaternion(), HPos, FVector(16.f, 16.f, 18.f)), false, true, false);
		}
		return;
	}
	if (SacredTreeMesh)
	{
		return;
	}
	AddShape(CylinderMesh, BarkMat, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 44000.f), FVector(190.f, 190.f, 880.f)), false, true, false);
	AddShape(CylinderMesh, BarkMat, FTransform(FQuat::Identity, Base + FVector(0.f, 0.f, 7000.f), FVector(280.f, 280.f, 140.f)), false, true, false);
	AddShape(CylinderMesh, BarkMat, FTransform(FRotator(0.f, 0.f, 34.f).Quaternion(), Base + FVector(0.f, 13000.f, 70000.f), FVector(110.f, 110.f, 420.f)), false, true, false);
	AddShape(CylinderMesh, BarkMat, FTransform(FRotator(0.f, 0.f, -34.f).Quaternion(), Base + FVector(0.f, -13000.f, 70000.f), FVector(110.f, 110.f, 420.f)), false, true, false);
	const FVector Crowns[] = { FVector(0.f, 0.f, 92000.f), FVector(-5000.f, 21000.f, 84000.f), FVector(4000.f, -22000.f, 85000.f),
		FVector(0.f, 11000.f, 108000.f), FVector(0.f, -11000.f, 105000.f), FVector(-3000.f, 26000.f, 77000.f), FVector(2000.f, -26000.f, 78000.f) };
	const float Sizes[] = { 620.f, 520.f, 530.f, 460.f, 450.f, 400.f, 410.f };
	UMaterialInterface* CanopyMat = LeafDarkMat ? LeafDarkMat.Get() : SilhouetteMat.Get();
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(Crowns)); ++i)
	{
		AddShape(SphereMesh, CanopyMat, FTransform(FQuat::Identity, Base + Crowns[i], FVector(Sizes[i], Sizes[i], Sizes[i] * 0.55f)), false, true, false);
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
				E->ApplyEliteTuning();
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

const FNagaraItemTuning& ANagaraMapGenerator::HeroItemTuning() const
{
	static const FNagaraItemTuning Defaults;
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const UNagaraCombatComponent* Combat = Pawn ? Pawn->FindComponentByClass<UNagaraCombatComponent>() : nullptr;
	return Combat ? Combat->ItemTuning : Defaults;
}

void ANagaraMapGenerator::SpawnGearDrops(const FVector& At, ENagaraDropSource Source)
{
	UNagaraProfileSubsystem* Profiles = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>() : nullptr;
	UNagaraProfileSave* Profile = Profiles ? Profiles->GetProfile() : nullptr;
	if (!Profile || !GetWorld())
	{
		return;
	}
	FNagaraLootTuning Tune = LootTuning;
	if (bForceLootDrops)
	{
		Tune.NormalDropChance = 1.f;
	}
	const UNagaraRunSubsystem* RunSys = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
	const int32 ItemLevel = RunSys ? FMath::Max(RunSys->GetLevel(), 1) : 1;
	const TArray<FNagaraGearItem> Items = NagaraLoot::RollDrops(Source, ItemLevel, uint32(Profile->OwnedSetMask), Profile->NextItemId,
		GearDropRng, Tune);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		// spread a little round where the enemy fell, on the ground
		const FVector P = At + FVector(FMath::Cos(i * 2.1f) * 90.f, FMath::Sin(i * 2.1f) * 90.f, 0.f);
		const float Z = Terrain ? Terrain->GroundZAt(P) : At.Z - 90.f;
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ANagaraLootDrop* D = GetWorld()->SpawnActor<ANagaraLootDrop>(ANagaraLootDrop::StaticClass(), FVector(P.X, P.Y, Z + 10.f),
			FRotator::ZeroRotator, SP))
		{
			D->InitItem(Items[i]);
			LootDrops.Add(D);
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_LOOT drop %s (id %d, item level %d) at %s"), *ANagaraLootDrop::DisplayName(Items[i]),
				Items[i].Id, Items[i].ItemLevel, *D->GetActorLocation().ToCompactString());
		}
	}
}

void ANagaraMapGenerator::UpdateChunk(int32 Index, const FVector& PlayerLocation)
{
	FChunkRuntime& RT = Runtime[Index];
	const FNagaraChunk& Chunk = Layout.Chunks[Index];
	const FVector C = ChunkCenter(Layout.Cell(Index));
	TArray<FVector> Drops;
	TArray<FVector> ItemDrops;
	TArray<TPair<FVector, ENagaraDropSource>> GearDrops;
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
				// quick-slot items have their own stream, so the old drops stay as they were
				if (ItemDropRng.FRand() < HeroItemTuning().EnemyDropChance)
				{
					ItemDrops.Add(FVector(Spec.LastLocation.X + 70.f, Spec.LastLocation.Y, C.Z + 90.f));
				}
				// gear (loot core, world 1 only for now): warden-ground enemies roll as elites
				if (CurrentWorld == 1)
				{
					GearDrops.Add({ FVector(Spec.LastLocation.X - 60.f, Spec.LastLocation.Y, Spec.LastLocation.Z),
						Chunk.Type == ENagaraChunkType::Elite ? ENagaraDropSource::Elite : ENagaraDropSource::Normal });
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
	for (const FVector& At : ItemDrops)
	{
		SpawnSpec(Index, AddSpec(Index, ESpawn::Pickup, At, 0.f, int32(ANagaraPickup::PickupFor(NagaraItems::RollDrop(ItemDropRng)))));
	}
	for (const TPair<FVector, ENagaraDropSource>& G : GearDrops)
	{
		SpawnGearDrops(G.Key, G.Value);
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
		// and its cache of quick-slot items, in a ring round the reward
		const FNagaraItemTuning& Tune = HeroItemTuning();
		const int32 NumItems = ItemDropRng.RandRange(Tune.CampItemsMin, FMath::Max(Tune.CampItemsMin, Tune.CampItemsMax));
		for (int32 k = 0; k < NumItems; ++k)
		{
			const float Ang = 2.f * PI * (k + 0.5f) / FMath::Max(NumItems, 1);
			const FVector At = C + FVector(FMath::Cos(Ang) * 160.f, FMath::Sin(Ang) * 160.f, 90.f);
			SpawnSpec(Index, AddSpec(Index, ESpawn::Pickup, At, 0.f, int32(ANagaraPickup::PickupFor(NagaraItems::RollDrop(ItemDropRng)))));
		}
		if (Route)
		{
			Route->ShowBanner(bElite ? NSLOCTEXT("Nagara", "EliteDown", "WARDEN DEFEATED") : NSLOCTEXT("Nagara", "CampDown", "CAMP CLEARED"), FText::GetEmpty(), 2.f);
		}
		if (bElite && !bStoryMode) { NagaraBoonOffer::OfferElite(Player.Get()); }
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
		case ENagaraChunkType::TrapGround: Name = CurrentWorld == 1 ? TEXT("SHRINE") : TEXT("OLD TRAPS"); break; // SHRINE is a PLACEHOLDER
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

void ANagaraMapGenerator::CheckCampGoFar(float FeetUp)
{
	// walk far away: to the start, or to the goal if the camp is too near the start to go out of range
	const FIntPoint CampCell = Layout.Cell(CheckCamp);
	const bool bStartIsFar = IsWorldV2() ? FVector::Dist2D(CheckMark, ChunkCenter(Layout.Start)) > SiteActiveDistance + 4000.f
		: FMath::Max(FMath::Abs(CampCell.X - Layout.Start.X), FMath::Abs(CampCell.Y - Layout.Start.Y)) > ActiveRadius + 2;
	CheckTeleport(bStartIsFar ? ChunkCenter(Layout.Start) + FVector(-300.f, 0.f, FeetUp) : ChunkCenter(Layout.Goal) + FVector(-1000.f, 0.f, FeetUp));
	CheckStep = 5;
	CheckStageTime = GetWorld()->GetTimeSeconds();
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
	auto Shot = [&](const FString& Name) { FScreenshotRequest::RequestScreenshot(ShotPath(TEXT("NagaraMap_") + Name + TEXT(".png")), true, false); };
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

	// -NagaraViewMode=<name>: every shot of the run in that view mode (shadercomplexity, requiredtextureresolution ...), set once
	static bool bViewModeSet = false;
	FString ViewMode;
	if (!bViewModeSet && FParse::Value(FCommandLine::Get(), TEXT("-NagaraViewMode="), ViewMode))
	{
		bViewModeSet = true;
		GEngine->Exec(World, *(FString(TEXT("viewmode ")) + ViewMode));
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CHECK view mode %s"), *ViewMode);
	}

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
			{ FString D; const bool bOk = NagaraBoonOffer::CheckReset(World, P, D); CheckRecord(TEXT("BoonReset"), bOk, D); }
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
		if (Run->CheckExpectLevel != 0)
		{
			FString D; const bool bOk = NagaraBoonOffer::CheckCarried(World, P, D); CheckRecord(TEXT("BoonCarried"), bOk, D);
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
			CheckRecord(TEXT("Layout"), ProblemV2.IsEmpty() && BuildMs < NagaraWorld::LayoutWatchdogMs, FString::Printf(TEXT("%s; built in %.0f ms, %d instances, navmesh settled after %.0f s; score %.2f. %s"),
				ProblemV2.IsEmpty() ? TEXT("valid") : *ProblemV2, BuildMs, NumInstances, CheckValue, NagaraTerrain::Score(TV), *NagaraTerrain::Describe(TV)));
			const TArray<FVector2D> Route = NagaraTerrain::FindWalkPath(TV, TV.Sites[TV.StartSite].Local, TV.Sites[TV.GoalSite].Local);
			CheckRecord(TEXT("Paths"), Route.Num() > 0 && NagaraTerrain::CountSeparateRoutes(TV) >= 2,
				FString::Printf(TEXT("start to goal on foot over the walking grid: %.0f m; separate routes %d"), Route.Num() * TV.Spec.WalkCell / 100.f, NagaraTerrain::CountSeparateRoutes(TV)));
			// sightlines (lively-land plan task 3): 40 trunk points x 16 ground rays, terrain only; main number = share of rays past 100 m
			if (TV.Spec.Plan.IsSet())
			{
				const NagaraTerrain::FNagaraSightlines Sight = NagaraTerrain::SurveySightlines(TV);
				FString WorstText;
				for (const NagaraTerrain::FNagaraSightRay& R : Sight.Worst)
				{
					WorstText += FString::Printf(TEXT("[%.0f m from (%.0f,%.0f) at %.0f deg] "), R.LengthCm / 100.f, R.From.X / 100.f, R.From.Y / 100.f, R.AngleDeg);
				}
				CheckRecord(TEXT("Sightlines"), Sight.Passes(), FString::Printf(TEXT("%.1f%% of %d rays run past 100 m (limit 20%%); longest %.0f m (limit 400 m); %d points skipped near named vistas. Worst 5: %s"),
					Sight.ShareOver100m() * 100.f, Sight.Rays, Sight.LongestCm / 100.f, Sight.PointsSkipped, *WorstText));
			}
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

		if (Run->CheckBoonId.IsNone())
		{
			FString D; const bool bOk = NagaraBoonOffer::CheckOffered(World, P, D); CheckRecord(TEXT("BoonOffered"), bOk, D);
		}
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
				if (CheckIndex == 1 && Run->GetLoop() <= 1) { NagaraDumpMemReport(World, TEXT("Loop1_middle")); }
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
			bForceLootDrops = CurrentWorld == 1;      // the loot check: every raider of this camp drops gear
			LootDrops.Reset();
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
			bForceLootDrops = false;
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
			if (CurrentWorld == 1)
			{
				CheckStep = 20; CheckStageTime = Now;  // world 1: the gear the raiders dropped, before walking away
			}
			else
			{
				CheckCampGoFar(FeetUp);
			}
		}
		else if (CheckStep == 20 && T > 0.5)
		{
			// loot core task 3: every raider dropped gear (forced); each drop shines in its tier colour
			int32 Live = 0;
			bool bColours = true;
			ANagaraLootDrop* First = nullptr;
			for (const TWeakObjectPtr<ANagaraLootDrop>& W : LootDrops)
			{
				if (ANagaraLootDrop* D = W.Get())
				{
					++Live;
					First = First ? First : D;
					bColours &= D->GetBeamColour().Equals(NagaraLoot::TierColour(D->GetItem().Tier));
				}
			}
			// count every drop spawned: the hero may already have walked over one while collecting the camp reward
			const int32 Spawned = LootDrops.Num();
			const bool bSounds = ANagaraLootDrop::AreSoundsReady();
			CheckText = FString::Printf(TEXT("%d gear drops from the camp (%d still lying there), tier colours %s, sounds %s"), Spawned, Live,
				bColours ? TEXT("right") : TEXT("WRONG"), bSounds ? TEXT("loaded") : TEXT("MISSING"));
			bColours &= bSounds;   // a missing sound fails the row like a wrong colour
			const UNagaraProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>();
			if (!First || !Profiles || !Profiles->GetProfile())
			{
				CheckRecord(TEXT("LootDrop"), false, CheckText + TEXT("; nothing to pick up"));
				CheckCampGoFar(FeetUp);
				return;
			}
			LootTarget = First;
			LootBagBefore = Profiles->GetProfile()->Bag.Num();
			CheckValue = float(Spawned) + (bColours ? 0.f : 1000.f);
			// one drop of each tier in a row beyond the real ones, so the beam shot shows the hierarchy (not counted)
			{
				FRandomStream ShowRng(4242);
				int32 ShowId = 900000;
				for (int32 t = 0; t < int32(ENagaraGearTier::Count); ++t)
				{
					const FVector SP = First->GetActorLocation() + FVector(320.f, -700.f + 350.f * t, 0.f);
					const float Z = Terrain ? Terrain->GroundZAt(SP) : SP.Z;
					FActorSpawnParameters Params;
					Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					if (ANagaraLootDrop* D = GetWorld()->SpawnActor<ANagaraLootDrop>(ANagaraLootDrop::StaticClass(), FVector(SP.X, SP.Y, Z + 10.f),
						FRotator::ZeroRotator, Params))
					{
						D->InitItem(NagaraLoot::RollItem(ENagaraGearTier(t), 1, 0u, ShowId, ShowRng, LootTuning),
							t == int32(ENagaraGearTier::Legendary));   // the legendary announces itself: the beam shot shows the banner
						ShowcaseDrops.Add(D);
					}
				}
			}
			CheckTeleport(First->GetActorLocation() + FVector(-520.f, 0.f, FeetUp));   // step back to see the beams
			P->SetActorRotation(FRotator(0.f, 0.f, 0.f));
			if (AController* Ctrl = P->GetController()) { Ctrl->SetControlRotation(FRotator(-8.f, 0.f, 0.f)); }
			CheckStep = 21; CheckStageTime = Now;
		}
		else if (CheckStep == 21 && T > 1.2)
		{
			// a screenshot is taken at the end of the frame: nothing may change in this step (walking onto a drop here once
			// replaced the legendary banner with a pickup banner at alpha 0 before the shot was taken)
			Shot(TEXT("Loot_Beam"));
			CheckStep = 40; CheckStageTime = Now;
		}
		else if (CheckStep == 40 && T > 0.3)
		{
			if (const ANagaraLootDrop* D = LootTarget.Get())
			{
				CheckTeleport(D->GetActorLocation() + FVector(0.f, 0.f, FeetUp));   // walk over it
			}
			CheckStep = 22; CheckStageTime = Now;
		}
		else if (CheckStep == 22 && T > 1.2)
		{
			const UNagaraProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>();
			const int32 Bag = Profiles && Profiles->GetProfile() ? Profiles->GetProfile()->Bag.Num() : -1;
			const bool bPicked = !LootTarget.IsValid();
			const int32 Spawned = int32(CheckValue) % 1000;
			const bool bColours = CheckValue < 1000.f;
			Shot(TEXT("Loot_Pickup"));
			CheckRecord(TEXT("LootDrop"), Spawned >= 2 && bColours && bPicked && Bag == LootBagBefore + 1,
				CheckText + FString::Printf(TEXT("; walked over one: %s, bag %d -> %d"), bPicked ? TEXT("picked up") : TEXT("STILL THERE"), LootBagBefore, Bag));
			CheckStep = 41; CheckStageTime = Now;   // the pickup shot is taken at the end of this frame: open nothing yet
		}
		else if (CheckStep == 41 && T > 0.3)
		{
			const UNagaraProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>();
			// the showcase pieces go into the check's own (empty, never saved) bag after the picked one, so the gear screen
			// shot shows a list of every tier; the bag counts below are taken after this
			UNagaraProfileSubsystem* ShowProfiles = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>();
			for (const TWeakObjectPtr<ANagaraLootDrop>& W : ShowcaseDrops)
			{
				if (ANagaraLootDrop* D = W.Get())
				{
					if (ShowProfiles && ShowProfiles->GetProfile()) { NagaraProfile::AddToBag(*ShowProfiles->GetProfile(), D->GetItem()); }
					D->Destroy();
				}
			}
			ShowcaseDrops.Reset();
			// loot task 5: open the gear screen (the game keeps running for the check) and wear the first bag piece through it
			const UNagaraProfileSave* Profile = Profiles ? Profiles->GetProfile() : nullptr;
			CheckGear = Profile && Profile->Bag.Num() > 0 ? UNagaraGearScreen::Open(GetWorld()->GetFirstPlayerController(), false) : nullptr;
			if (!CheckGear.IsValid())
			{
				CheckRecord(TEXT("LootGear"), false, TEXT("the gear screen did not open (or the bag is empty)"));
				CheckCampGoFar(FeetUp);
				return;
			}
			CheckGear->ShowPage(ENagaraGearPage::Bag);
			GearItemId = Profile->Bag[0].Id;
			GearSlot = int32(Profile->Bag[0].Slot);
			LootBagBefore = Profile->Bag.Num();
			CheckStep = 23; CheckStageTime = Now;
		}
		else if (CheckStep == 23 && T > 1.0)
		{
			// a screenshot is taken at the end of the frame: shoot, and change nothing until the next step
			Shot(TEXT("Loot_Gear"));
			CheckValue = float(CheckGear.IsValid() ? CheckGear->NumBagRows() : -1);
			CheckStep = 24; CheckStageTime = Now;
		}
		else if (CheckStep == 24 && T > 0.3)
		{
			const int32 Rows = int32(CheckValue);
			if (!CheckGear.IsValid() || !CheckGear->EquipBagItem(0))
			{
				CheckRecord(TEXT("LootGear"), false, FString::Printf(TEXT("could not wear the piece (screen rows %d)"), Rows));
				if (CheckGear.IsValid()) { CheckGear->CloseScreen(); }
				CheckCampGoFar(FeetUp);
				return;
			}
			CheckStep = 25; CheckStageTime = Now;
		}
		else if (CheckStep == 25 && T > 0.8)
		{
			Shot(TEXT("Loot_GearWorn"));
			CheckStep = 26; CheckStageTime = Now;
		}
		else if (CheckStep == 26 && T > 0.3)
		{
			const UNagaraProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>();
			const UNagaraProfileSave* Profile = Profiles ? Profiles->GetProfile() : nullptr;
			const bool bWorn = Profile && Profile->Worn.IsValidIndex(GearSlot) && Profile->Worn[GearSlot].Id == GearItemId;
			const int32 Bag = Profile ? Profile->Bag.Num() : -1;
			const int32 Rows = CheckGear.IsValid() ? CheckGear->NumBagRows() : -1;
			const int32 RowsBefore = int32(CheckValue);
			if (CheckGear.IsValid()) { CheckGear->CloseScreen(); }
			CheckRecord(TEXT("LootGear"), bWorn && Bag == LootBagBefore - 1 && RowsBefore == LootBagBefore && Rows == Bag,
				FString::Printf(TEXT("gear screen: %d bag rows; wore piece %d: %s; bag %d -> %d, rows now %d"), RowsBefore, GearItemId,
					bWorn ? TEXT("in its slot") : TEXT("NOT WORN"), LootBagBefore, Bag, Rows));
			CheckStep = 27; CheckStageTime = Now;
		}
		else if (CheckStep == 27 && T > 0.5)
		{
			// the stash chest stands by the start on the ground; using it opens the stash screen (the chest's own path)
			ANagaraInteractable* Chest = StashChest.Get();
			const UNagaraProfileSave* Profile = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>()->GetProfile();
			if (!Chest || !Profile || Profile->Bag.Num() == 0)
			{
				CheckRecord(TEXT("LootStash"), false, Chest ? TEXT("the bag is empty: nothing to stash") : TEXT("no stash chest"));
				CheckCampGoFar(FeetUp);
				return;
			}
			const FVector C = Chest->GetActorLocation();
			const float FromStart = FVector::Dist2D(C, ChunkCenter(Layout.Start) + FVector(-300.f, 0.f, 0.f));
			const float OffGround = Terrain ? FMath::Abs(C.Z - Terrain->GroundZAt(C)) : 0.f;
			CheckText = FString::Printf(TEXT("chest %.1f m from the start, %.0f cm off the ground"), FromStart / 100.f, OffGround);
			CheckValue = FromStart < 1200.f && OffGround < 40.f ? 1.f : 0.f;
			Chest->Interact(P);
			CheckGear = UNagaraGearScreen::GetOpen();
			LootBagBefore = Profile->Bag.Num();
			StashBefore = Profile->Stash.Num();
			GearItemId = Profile->Bag[0].Id;
			CheckStep = 28; CheckStageTime = Now;
		}
		else if (CheckStep == 28 && T > 1.0)
		{
			Shot(TEXT("Loot_Stash"));
			CheckStep = 29; CheckStageTime = Now;
		}
		else if (CheckStep == 29 && T > 0.3)
		{
			const bool bScreen = CheckGear.IsValid() && CheckGear->GetMode() == ENagaraGearMode::Stash;
			const bool bMoved = bScreen && CheckGear->StashBagItem(0);
			const UNagaraProfileSave* Profile = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>()->GetProfile();
			const bool bInStash = Profile && Profile->Stash.Num() == StashBefore + 1 && Profile->Stash.Last().Id == GearItemId
				&& Profile->Bag.Num() == LootBagBefore - 1;
			if (CheckGear.IsValid()) { CheckGear->CloseScreen(); }
			CheckRecord(TEXT("LootStash"), CheckValue > 0.5f && bScreen && bMoved && bInStash,
				CheckText + FString::Printf(TEXT("; stash screen %s; piece %d %s; stash %d -> %d, bag %d -> %d"), bScreen ? TEXT("open") : TEXT("NOT OPEN"),
					GearItemId, bInStash ? TEXT("moved to the stash") : TEXT("NOT MOVED"), StashBefore, Profile ? Profile->Stash.Num() : -1,
					LootBagBefore, Profile ? Profile->Bag.Num() : -1));
			CheckStep = 30; CheckStageTime = Now;
		}
		else if (CheckStep == 30 && T > 0.5)
		{
			// the death pick (the death screen itself is skipped in checks; this is the screen it opens on top)
			const UNagaraProfileSave* Profile = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>()->GetProfile();
			const TArray<FNagaraGearItem> Pick = Profile ? NagaraProfile::DeathPickList(*Profile) : TArray<FNagaraGearItem>();
			CheckGear = Pick.Num() > 0 ? UNagaraGearScreen::OpenDeathPick(GetWorld()->GetFirstPlayerController()) : nullptr;
			if (!CheckGear.IsValid())
			{
				CheckRecord(TEXT("LootDeath"), false, FString::Printf(TEXT("death pick did not open (%d pieces worn and carried)"), Pick.Num()));
				CheckCampGoFar(FeetUp);
				return;
			}
			LootBagBefore = Pick.Num();
			StashBefore = Profile->Stash.Num();
			GearItemId = Pick.Last().Id;   // keep the last one (a bag piece), so worn and bag must both empty
			CheckStep = 31; CheckStageTime = Now;
		}
		else if (CheckStep == 31 && T > 1.0)
		{
			Shot(TEXT("Loot_DeathPick"));
			CheckStep = 32; CheckStageTime = Now;
		}
		else if (CheckStep == 32 && T > 0.3)
		{
			const int32 Rows = CheckGear.IsValid() ? CheckGear->NumBagRows() : -1;
			const bool bKept = CheckGear.IsValid() && CheckGear->KeepDeathPick(LootBagBefore - 1);
			const UNagaraProfileSave* Profile = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>()->GetProfile();
			const bool bLost = Profile && Profile->Bag.Num() == 0 && NagaraProfile::WornList(*Profile).Num() == 0;
			const bool bStashed = Profile && Profile->Stash.Num() == StashBefore + 1 && Profile->Stash.Last().Id == GearItemId;
			const bool bClosed = UNagaraGearScreen::GetOpen() == nullptr;
			if (!bClosed && UNagaraGearScreen::GetOpen()) { UNagaraGearScreen::GetOpen()->CloseScreen(); }
			CheckRecord(TEXT("LootDeath"), Rows == LootBagBefore && bKept && bLost && bStashed && bClosed,
				FString::Printf(TEXT("death pick: %d rows for %d pieces; kept piece %d %s; worn and bag %s; stash %d -> %d; screen %s"), Rows,
					LootBagBefore, GearItemId, bStashed ? TEXT("in the stash") : TEXT("NOT STASHED"), bLost ? TEXT("emptied") : TEXT("NOT EMPTIED"),
					StashBefore, Profile ? Profile->Stash.Num() : -1, bClosed ? TEXT("closed") : TEXT("STILL OPEN")));
			CheckCampGoFar(FeetUp);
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
				// planned landmarks (PLACEHOLDER names) are reached the same way: a negative X marks trail index -(X + 1)
				for (int32 i = 0; i < TV.Trails.Num(); ++i)
				{
					if (TV.Trails[i].End == ENagaraTrailEnd::Landmark && TV.Trails[i].Points.Num() > 0) { CheckSpots.Add(FVector(float(-1 - i), 0.f, 0.f)); }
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
				// every planned landmark (PLACEHOLDER names) must have a Landmark trail with points: a missing one fails the stage
				// (only when the trail network is on: under -NagaraNoTrails there are no trails to find them in)
				FString MissingLandmarks;
				for (int32 L = 0; TV.Spec.Trails.Seed != 0 && L < TV.Spec.Plan.Landmarks.Num(); ++L)
				{
					bool bHasTrail = false;
					for (const FNagaraTrail& Tr : TV.Trails)
					{
						bHasTrail |= Tr.End == ENagaraTrailEnd::Landmark && Tr.Landmark == L && Tr.Points.Num() > 0;
					}
					if (!bHasTrail) { MissingLandmarks += FString::Printf(TEXT("[planned landmark %d (id %d) has NO trail end to reach] "), L, int32(TV.Spec.Plan.Landmarks[L].Id)); }
				}
				CheckRecord(TEXT("NavReach"), CheckFrames == CheckSpots.Num() && MissingLandmarks.IsEmpty(), FString::Printf(TEXT("%d of %d sites and landmarks reached by a local navmesh path from 30 m out. %s%s"), CheckFrames, CheckSpots.Num(), *CheckText, *MissingLandmarks));
				// the box's sure cover ahead of the hero is half its width less its step
				const float Cover = (Terrain->NavBoxSize * 0.5f - Terrain->NavBoxStep) / 100.f;
				CheckRecord(TEXT("NavLag"), CheckValue < 10.f && SiteActiveDistance / 100.f <= Cover && LeashDistance / 100.f <= Terrain->NavBoxSize * 0.5f / 100.f,
					FString::Printf(TEXT("worst %.1f s for navigation to settle after a teleport (limit 10); site activation %.0f m and leash %.0f m against %.0f m of sure cover ahead and %.0f m half box"),
						CheckValue, SiteActiveDistance / 100.f, LeashDistance / 100.f, Cover, Terrain->NavBoxSize * 0.5f / 100.f));
				Next(6);
				return;
			}
			const int32 Site = int32(CheckSpots[CheckIndex].X);
			const bool bLandmark = Site < 0;
			// a site's target is its pad; a landmark's is the last point of its trail
			const FVector2D Goal2D = bLandmark ? TV.Trails[-1 - Site].Points.Last() : TV.Sites[Site].Local;
			const FVector Pad = bLandmark ? Terrain->ToWorld(Goal2D, NagaraTerrain::SampleHeight(TV, Goal2D)) : ChunkCenter(FIntPoint(Site, 0));
			if (CheckStep == 1)
			{
				const TArray<FVector2D> Route = NagaraTerrain::FindWalkPath(TV, TV.Sites[TV.StartSite].Local, Goal2D);
				FVector2D Stand = Goal2D + FVector2D(-3000.f, 0.f);
				for (int32 i = Route.Num() - 1; i >= 0; --i)
				{
					if (FVector2D::Distance(Route[i], Goal2D) >= 3000.f) { Stand = Route[i]; break; }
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
				const FVector Onto = bLandmark ? Pad : Pad + (CheckMark - Pad).GetSafeNormal2D() * 900.f; // on the pad, toward the hero, clear of the middle (a landmark: its spot)
				bool bOk = false;
				if (Nav && Nav->ProjectPointToNavigation(P->GetActorLocation(), A, FVector(300.f, 300.f, 300.f)) && Nav->ProjectPointToNavigation(Onto, B, FVector(300.f, 300.f, 300.f)))
				{
					UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, A.Location, B.Location, P);
					bOk = Path && Path->IsValid() && !Path->IsPartial();
				}
				CheckFrames += bOk ? 1 : 0;
				if (bLandmark) { CheckText += FString::Printf(TEXT("[landmark trail %d: %s, settled %.1f s] "), -1 - Site, bOk ? TEXT("ok") : TEXT("NO PATH"), Lag); }
				else { CheckText += FString::Printf(TEXT("[site %d type %d: %s, settled %.1f s] "), Site, int32(Layout.Chunks[Site].Type), bOk ? TEXT("ok") : TEXT("NO PATH"), Lag); }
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
				if (TV.Crossings.Num() == 0) { CheckRecord(TEXT("Ford"), true, TEXT("this level has no river")); Next(20); return; }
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
				Next(20);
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

	case 20: // the hill city: walk the street from the main gate to the temple, then try every 2 m of the wall from outside
	{
		if (!IsWorldV2() || CityStreet.Num() < 2)
		{
			CheckRecord(TEXT("City"), true, TEXT("this level has no hill city"));
			Next(7);
			return;
		}
		if (CheckStep == 0) // to the main gate, once the navmesh has settled
		{
			bCityEnemiesSpawned = true;   // the walk is timed: the climb enemies are checked on their own in step 4
			FString StatCmd;   // -NagaraStatCmd=stat_NaniteStreaming: a console command (underscores become spaces) run here, so its overlay is in the city shots
			if (GEngine && FParse::Value(FCommandLine::Get(), TEXT("NagaraStatCmd="), StatCmd)) { GEngine->Exec(GetWorld(), *StatCmd.Replace(TEXT("_"), TEXT(" "))); }
			// first the owner's target framing (2026-12-07): the main gate seen from the street outside it, 6.5 m back
			const FVector Uphill = (CityStreet[1] - CityStreet[0]).GetSafeNormal2D();
			FVector Back = CityStreet[0] - Uphill * 650.f;
			Back.Z = Terrain->GroundZAt(Back);
			CheckTeleport(Back + FVector(0.f, 0.f, FeetUp));
			if (PC) { PC->SetControlRotation(FRotator(-6.f, Uphill.Rotation().Yaw, 0.f)); }
			CheckStep = 30; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 30 && T > 1.5)
		{
			Shot(TEXT("City_TargetGate"));
			CheckStep = 31; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 31 && T > 0.5)
		{
			CheckTeleport(CityStreet[0] + FVector(0.f, 0.f, FeetUp));
			if (PC) { PC->SetControlRotation(FRotator(-8.f, (CityStreet[1] - CityStreet[0]).Rotation().Yaw, 0.f)); }
			CheckStep = 1; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 1 && T > 0.6 && (!Nav || !Nav->IsNavigationBuildInProgress() || T > 40.0))
		{
			Shot(TEXT("City_Gate"));
			NagaraDumpMemReport(World, TEXT("City_Gate"));
			CheckIndex = 1; CheckValue = 0.f; CheckMark = P->GetActorLocation(); CheckFrames = 0;
			CheckClock = Now;   // last time the hero was 50 cm or more from CheckMark
			CheckStep = 2; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 2) // walk the centreline at full input
		{
			// frame time over the walk (uncapped with -NagaraFrameCap=0): average and worst, logged with the City result
			static double WalkSecs = 0.0, WalkWorst = 0.0, WalkWorstPlay = 0.0; static int32 WalkFrames = 0; static bool bWalkShotFrame = false;
			if (T < 0.1) { WalkSecs = 0.0; WalkWorst = 0.0; WalkWorstPlay = 0.0; WalkFrames = 0; bWalkShotFrame = false; }
			WalkSecs += DeltaSeconds; WalkWorst = FMath::Max(WalkWorst, double(DeltaSeconds)); ++WalkFrames;
			// round 9b: the 130-140 ms frames of the walk are the check's own screenshot captures (and the frame after the teleport), not play; 'play' leaves them out
			if (WalkFrames > 1 && !bWalkShotFrame) { WalkWorstPlay = FMath::Max(WalkWorstPlay, double(DeltaSeconds)); }
			bWalkShotFrame = false;
			if (DeltaSeconds > 0.1f)
			{
				// round 9b hitch hunt: when in the walk (seconds, street point reached, frame number) each frame over 100 ms happened
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_HITCH city walk frame %d at %.1f s, street point %d of %d: %.0f ms"), WalkFrames, T, CheckIndex, CityStreet.Num(), DeltaSeconds * 1000.f);
			}
			const FVector Here = P->GetActorLocation();
			if (FVector::Dist2D(Here, CheckMark) > 50.f) { CheckMark = Here; CheckClock = Now; }
			CheckValue = FMath::Max(CheckValue, float(Now - CheckClock));
			while (CheckIndex < CityStreet.Num() - 1 && FVector::Dist2D(Here, CityStreet[CheckIndex]) < 200.f) { ++CheckIndex; }
			const bool bThere = CheckIndex >= CityStreet.Num() - 1 && FVector::Dist2D(Here, CityStreet.Last()) < 400.f;
			if (bThere || T > 70.0)
			{
				const bool bOnTime = T >= 25.0 && T <= 35.0;
				CheckRecord(TEXT("City"), bThere && bOnTime && CheckValue <= 2.f,
					FString::Printf(TEXT("%s the temple door end of the street (%.0f m of %d points) in %.1f s (want 25-35), worst stall %.1f s (limit 2)"),
						bThere ? TEXT("reached") : TEXT("did NOT reach"), FVector::Dist2D(CityStreet[0], Here) / 100.f, CityStreet.Num(), T, CheckValue));
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITYWALK frame time: average %.1f ms (%.0f fps) over %d frames, worst %.1f ms, worst without the screenshot and teleport frames %.1f ms"),
					WalkSecs / FMath::Max(WalkFrames, 1) * 1000.0, WalkFrames / FMath::Max(WalkSecs, 0.001), WalkFrames, WalkWorst * 1000.0, WalkWorstPlay * 1000.0);
				Shot(TEXT("City_TempleDoor"));
				CheckStep = 3; CheckStageTime = Now;
				return;
			}
			const FVector To = (CityStreet[CheckIndex] - Here).GetSafeNormal2D();
			if (CheckIndex == CityStreet.Num() / 2 && !(CheckFrames & 1)) { CheckFrames |= 1; Shot(TEXT("City_Midclimb")); bWalkShotFrame = true; }
			if (CheckIndex == CityStreet.Num() - 4 && !(CheckFrames & 2)) { CheckFrames |= 2; Shot(TEXT("City_Summit")); bWalkShotFrame = true; }
			if (CheckIndex == 19 && !(CheckFrames & 4)) { CheckFrames |= 4; Shot(TEXT("City_TargetTemple")); bWalkShotFrame = true; UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY stairheight hero feet %.0f cm, ground %.0f cm, street point %.0f cm, door %.0f cm, street points %d"), P->GetActorLocation().Z - P->GetSimpleCollisionHalfHeight(), Terrain->GroundZAt(P->GetActorLocation()), CityStreet[19].Z, TempleDoor ? TempleDoor->GetActorLocation().Z : -1.f, CityStreet.Num()); }   // the temple seen from below its stair
			P->AddMovementInput(To, 1.f);
			P->SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
			return;
		}
		if (CheckStep == 3 && T > 1.0 && (!Nav || !Nav->IsNavigationBuildInProgress() || T > 40.0)) // the hall centre, on the navmesh
		{
			FNavLocation A, B;
			bool bOk = false;
			if (Nav && Nav->ProjectPointToNavigation(P->GetActorLocation(), A, FVector(300.f, 300.f, 300.f)) && Nav->ProjectPointToNavigation(CityHallCentre, B, FVector(300.f, 300.f, 500.f)))
			{
				UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, A.Location, B.Location, P);
				bOk = Path && Path->IsValid() && !Path->IsPartial();
			}
			CheckRecord(TEXT("CityHall"), bOk, FString::Printf(TEXT("the hall centre is %s from the temple door end of the street by navmesh (hall centre %s)"), bOk ? TEXT("reachable") : TEXT("NOT reachable"), *CityHallCentre.ToCompactString()));
			CheckStep = 4; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 4) // the climb enemies: 2-4 awake raiders, then removed so they do not meet the wall walk
		{
			bCityEnemiesSpawned = false;
			UpdateCityEnemies(CityStreet[0], true);
			int32 Alive = 0;
			for (const TWeakObjectPtr<AActor>& E : CityEnemies) { Alive += E.IsValid() ? 1 : 0; }
			for (const TWeakObjectPtr<AActor>& E : CityEnemies) { if (E.IsValid()) { E->Destroy(); } }
			CheckRecord(TEXT("CityEnemies"), Alive >= 2 && Alive <= 4, FString::Printf(TEXT("%d climb enemies spawned (want 2-4) from %d candidates"), Alive, CityClimbSpawns.Num()));
			CheckStep = 5; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 5) // the wall: a ray in from outside every 2 m of its 600 m; open only at the gates and breaches
		{
			TArray<FVector> Open;
			int32 Samples = 0;
			const FBox2D R = CityWallRect;
			const FVector2D Size = R.GetSize();
			const float Perimeter = 2.f * (Size.X + Size.Y);
			for (float D = 0.f; D < Perimeter; D += 200.f)
			{
				FVector2D On, Out;
				if (D < Size.X) { On = FVector2D(R.Min.X + D, R.Min.Y); Out = FVector2D(0.f, -1.f); }
				else if (D < Size.X + Size.Y) { On = FVector2D(R.Max.X, R.Min.Y + D - Size.X); Out = FVector2D(1.f, 0.f); }
				else if (D < 2.f * Size.X + Size.Y) { On = FVector2D(R.Max.X - (D - Size.X - Size.Y), R.Max.Y); Out = FVector2D(0.f, 1.f); }
				else { On = FVector2D(R.Min.X, R.Max.Y - (D - 2.f * Size.X - Size.Y)); Out = FVector2D(-1.f, 0.f); }
				const FVector Outside = CityWorldFrame.TransformPosition(FVector(On + Out * 600.f, 0.f));
				const FVector Inside = CityWorldFrame.TransformPosition(FVector(On - Out * 400.f, 0.f));
				const float Z = FMath::Max(Terrain->GroundZAt(Outside), Terrain->GroundZAt(Inside)) + 130.f;
				++Samples;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(CityWall), false);
				// a hero-wide sphere (capsule radius 34 cm): a gap narrower than the hero is no way in
				if (!World->SweepTestByChannel(FVector(Outside.X, Outside.Y, Z), FVector(Inside.X, Inside.Y, Z), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(35.f), Q))
				{
					Open.Add(CityWorldFrame.TransformPosition(FVector(On, 0.f)));
				}
			}
			int32 Stray = 0;
			FString Where;
			for (const FVector& O : Open)
			{
				bool bAllowed = false;
				for (const FVector& E : CityEntries) { bAllowed |= FVector::Dist2D(O, E) < 800.f; }
				if (!bAllowed) { ++Stray; Where += FString::Printf(TEXT("[open at city x %.0f y %.0f] "), CityWorldFrame.InverseTransformPosition(O).X, CityWorldFrame.InverseTransformPosition(O).Y); }
			}
			CheckRecord(TEXT("CityWall"), Stray == 0 && Open.Num() > 0, FString::Printf(TEXT("%d sphere sweeps in from outside, %d open, %d of them away from a gate or breach (of %d). %s"), Samples, Open.Num(), Stray, CityEntries.Num(), *Where.Left(600)));
			Shot(TEXT("City_Wall"));
			CheckStep = 6; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 6) // inside the hall, facing the front doors
		{
			CheckTeleport(CityHallCentre + FVector(0.f, 0.f, FeetUp));
			if (PC) { PC->SetControlRotation(FRotator(-5.f, (CityStreet.Last() - CityHallCentre).Rotation().Yaw + 180.f, 0.f)); }
			CheckStep = 7; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 7 && T > 9.0)   // the eye adapts to the dark hall
		{
			Shot(TEXT("City_Hall"));   // the frame is taken after this tick: move on only after the next
			CheckStep = FParse::Param(FCommandLine::Get(), TEXT("NagaraHallShots")) ? 70 : 8; CheckStageTime = Now;
			return;
		}
		if (CheckStep >= 70 && CheckStep < 78)   // -NagaraHallShots: four more views of the boss hall (hall-local cm: stand, look at)
		{
			struct FHallView { FVector Stand, Target; const TCHAR* Name; };
			static const FHallView Views[4] = {
				{ FVector(1500.f, -700.f, 0.f), FVector(3650.f, 0.f, 250.f), TEXT("City_Hall_Throne") },   // from the front door end, the dais and throne
				{ FVector(3200.f, 700.f, 0.f), FVector(900.f, 0.f, 300.f), TEXT("City_Hall_ToDoor") },     // from the throne's foot back to the great door
				{ FVector(2700.f, -850.f, 0.f), FVector(3350.f, 1500.f, 300.f), TEXT("City_Hall_Wall") },
				{ FVector(3000.f, 150.f, 0.f), FVector(3600.f, -520.f, 150.f), TEXT("City_Hall_Brazier") } };   // a brazier close up, flame and light   // one side wall with torches and banners
			const int32 View = (CheckStep - 70) / 2;
			if ((CheckStep & 1) == 0)
			{
				const FVector At = CityHallFrame.TransformPosition(Views[View].Stand);
				CheckTeleport(At + FVector(0.f, 0.f, FeetUp));
				if (PC)
				{
					const FVector Dir = CityHallFrame.TransformPosition(Views[View].Target) - (At + FVector(0.f, 0.f, 160.f));
					PC->SetControlRotation(FRotator(FMath::RadiansToDegrees(FMath::Atan2(Dir.Z, Dir.Size2D())), Dir.Rotation().Yaw, 0.f));
				}
				CheckStep++; CheckStageTime = Now;
			}
			else if (T > 3.0)
			{
				Shot(Views[View].Name);
				CheckStep = View == 3 ? 8 : CheckStep + 1; CheckStageTime = Now;
			}
			return;
		}
		if (CheckStep == 8 && T > 1.0) // the city from 300 m down the axis and 50 m up
		{
			const FVector Axis = CityWorldFrame.GetUnitAxis(EAxis::X);
			CheckTeleport(CityStreet[0] - Axis * 30000.f + FVector(0.f, 0.f, FeetUp + 5000.f));
			if (PC) { PC->SetControlRotation(FRotator(-10.f, Axis.Rotation().Yaw, 0.f)); }
			CheckStep = 10; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 10 && T > 1.2)
		{
			Shot(TEXT("City_From300m"));
			CheckStep = 9; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 9 && T > 1.5)
		{
			CheckStep = 40; CheckStageTime = Now;
			return;
		}
		// 2026-12-08 CityFight: climb enemies awake on the street; one must reach the hero, land a hit, and the hero must kill one
		if (CheckStep == 40) // the hero on the street point nearest the climb spawns
		{
			FVector Centre = FVector::ZeroVector;
			for (const FVector& S : CityClimbSpawns) { Centre += S / FMath::Max(CityClimbSpawns.Num(), 1); }
			int32 Best = 0;
			for (int32 i = 0; i < CityStreet.Num(); ++i) { if (FVector::Dist2D(CityStreet[i], Centre) < FVector::Dist2D(CityStreet[Best], Centre)) { Best = i; } }
			CheckTeleport(CityStreet[Best] + FVector(0.f, 0.f, FeetUp));
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY fight: hero at street point %d of %d, %d climb candidates, centre %.0f m from the hero"), Best, CityStreet.Num(), CityClimbSpawns.Num(), FVector::Dist2D(CityStreet[Best], Centre) / 100.f);
			CheckStep = 41; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 41 && T > 1.0 && (!Nav || !Nav->IsNavigationBuildInProgress() || T > 40.0)) // spawn them awake
		{
			bCityEnemiesSpawned = false;
			UpdateCityEnemies(P->GetActorLocation(), true);
			CheckFight = FVector(1.0e9, 0.f, 0.f);   // x: closest approach, y: hero damage taken, z: enemy damage taken
			CheckContactAt = 0.0;
			CheckStep = 42; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 42)
		{
			UNagaraCombatComponent* HeroCombat = P->GetCombat();
			// the hero may not die here (death ends the loop): top the health up and count what was lost
			const float Lost = HeroCombat->GetMaxHP() - HeroCombat->GetHP();
			if (Lost > 0.5f) { CheckFight.Y += Lost; HeroCombat->SetHealth(HeroCombat->GetMaxHP()); }
			ANagaraEnemy* Nearest = nullptr;
			int32 Alive = 0;
			float NearestD = BIG_NUMBER, Taken = 0.f;
			for (const TWeakObjectPtr<AActor>& W : CityEnemies)
			{
				ANagaraEnemy* E = Cast<ANagaraEnemy>(W.Get());
				if (!E || !E->IsCombatAlive()) { continue; }
				++Alive;
				Taken += E->GetMaxHP() - E->CurrentHP;
				const float D = FVector::Dist2D(E->GetActorLocation(), P->GetActorLocation());
				if (D < NearestD) { NearestD = D; Nearest = E; }
			}
			CheckFight.Z = FMath::Max(CheckFight.Z, Taken);
			if (Nearest) { CheckFight.X = FMath::Min(double(CheckFight.X), double(NearestD)); if (NearestD < 300.f && CheckContactAt <= 0.0) { CheckContactAt = Now; } }
			const int32 Spawned = CityEnemies.Num();
			const bool bContact = CheckFight.X <= 300.f;
			// the hero swings once an enemy has hit him, or after 8 s of contact, so the enemy's own swing is not pre-empted
			const bool bSwing = Nearest && NearestD < 230.f && bContact && (CheckFight.Y > 0.f || (CheckContactAt > 0.0 && Now - CheckContactAt > 8.0));
			static double LastSwing = 0.0;
			if (Nearest && NearestD < 700.f) { P->SetActorRotation(FRotator(0.f, (Nearest->GetActorLocation() - P->GetActorLocation()).Rotation().Yaw, 0.f)); }
			if (bSwing && Now - LastSwing > 0.5) { LastSwing = Now; P->DoLightAttack(); }
			const bool bKilled = Spawned > 0 && Alive < Spawned;
			if (bKilled || T > 50.0)
			{
				for (const TWeakObjectPtr<AActor>& W : CityEnemies) { if (W.IsValid()) { W->Destroy(); } }
				const bool bHit = CheckFight.Y > 0.f;
				CheckRecord(TEXT("CityFight"), Spawned >= 2 && bContact && bHit && bKilled && CheckFight.Z > 0.f,
					FString::Printf(TEXT("%d climb enemies awake: closest approach %.1f m (%s), hero took %.0f damage (%s), enemies took %.0f (%s), %d killed, after %.1f s"),
						Spawned, CheckFight.X / 100.f, bContact ? TEXT("reached the hero") : TEXT("did NOT reach the hero"), CheckFight.Y, bHit ? TEXT("an enemy landed a hit") : TEXT("no enemy hit"),
						CheckFight.Z, CheckFight.Z > 0.f ? TEXT("the hero landed hits") : TEXT("no hero hit"), Spawned - Alive, T));
				CityEnemies.Reset();
				CheckStep = 50; CheckStageTime = Now;
			}
			return;
		}
		// 2026-12-08 CityBackDoor: closed it blocks the doorway; nagara.OpenBackDoor (PLACEHOLDER) opens it and a hero-wide sweep passes
		if (CheckStep == 50)
		{
			if (!TempleDoor || CityHallCentre.IsZero())
			{
				CheckRecord(TEXT("CityBackDoor"), false, TEXT("no back door actor"));
				Next(7);
				return;
			}
			const FVector DoorAt = TempleDoor->GetActorLocation();
			const FVector Into = (CityHallCentre - DoorAt).GetSafeNormal2D();
			const FVector In = FVector(DoorAt.X, DoorAt.Y, DoorAt.Z + 130.f) + Into * 350.f, Out = FVector(DoorAt.X, DoorAt.Y, DoorAt.Z + 130.f) - Into * 150.f;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(CityBackDoor), false);
			const FCollisionShape Hero = FCollisionShape::MakeSphere(35.f);
			const bool bClosedBlocked = World->SweepTestByChannel(In, Out, FQuat::Identity, ECC_WorldStatic, Hero, Q);
			const bool bClosedAtStart = !TempleDoor->IsOpen();
			if (GEngine) { GEngine->Exec(World, TEXT("nagara.OpenBackDoor")); }
			const bool bOpenBlocked = World->SweepTestByChannel(In, Out, FQuat::Identity, ECC_WorldStatic, Hero, Q);
			CheckRecord(TEXT("CityBackDoor"), bClosedAtStart && bClosedBlocked && TempleDoor->IsOpen() && !bOpenBlocked,
				FString::Printf(TEXT("closed at start %s, doorway sweep %s when closed (want blocked) and %s after nagara.OpenBackDoor (want clear), door open %s"),
					bClosedAtStart ? TEXT("yes") : TEXT("NO"), bClosedBlocked ? TEXT("blocked") : TEXT("CLEAR"), bOpenBlocked ? TEXT("BLOCKED") : TEXT("clear"), TempleDoor->IsOpen() ? TEXT("yes") : TEXT("NO")));
			CheckStep = 60; CheckStageTime = Now;
			return;
		}
		// 2026-12-10 BossFight (M2 step 2, last in world 1): walk into the hall -> the front seal closes (real sweep), the boss wakes and lands
		// a hit within 20 s; then the boss dies (past its 55% clamp) -> both doors open (real sweeps). The back door is shut again first
		// (CityBackDoor opened it), and the trigger stays blocked until this stage arms it.
		if (CheckStep == 60)
		{
			if (!HallBoss || !FrontSeal || !TempleDoor || CityStreet.Num() == 0)
			{
				CheckRecord(TEXT("BossFight"), false, TEXT("no boss or front seal (RaiderClass unset, or built with -NagaraNoBossHall / -NagaraNoBoss)"));
				Next(7);
				return;
			}
			TempleDoor->Close();
			// the street end is 3.7 m below the hall floor and the climb into the hall is not walked here (OpenChecks): start on the hall floor just
			// short of the trigger plane (the plane is only 0.9 m past the wall slab, so 'outside' is the slab's inner face) and walk across it
			CheckTeleport(CityHallFrame.TransformPosition(FVector(BossDoorLocalX + 130.f, BossDoorLocalY, 0.f)) + FVector(0.f, 0.f, FeetUp));
			Combat->SetHealth(Combat->GetMaxHP());
			bBossFightArmed = true;
			CheckValue = 0.f; CheckClock = 0.0;   // CheckValue: health the hero lost to the boss, CheckClock: when the first of it was lost
			CheckStep = 61; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 61) // outside the plane for a moment: nothing may start
		{
			if (T < 1.5) { return; }
			bBossCheckOutsideOk = !bBossFightStarted && HallBoss->GetBossState() == ENagaraBossState::Asleep && FrontSeal->IsOpen();
			CheckStep = 62; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 62) // walk in until the seal closes
		{
			if (bBossFightStarted || T > 30.0)
			{
				FCollisionQueryParams Q(SCENE_QUERY_STAT(BossSeal), false, P);
				const FVector A = CityHallFrame.TransformPosition(FVector(BossDoorLocalX + 260.f, BossDoorLocalY, 130.f));
				const FVector B = CityHallFrame.TransformPosition(FVector(BossDoorLocalX - 260.f, BossDoorLocalY, 130.f));
				const bool bBlocked = World->SweepTestByChannel(A, B, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(35.f), Q);
				CheckRecord(TEXT("BossSeal"), bBossCheckOutsideOk && bBossFightStarted && bBlocked && !FrontSeal->IsOpen(),
					FString::Printf(TEXT("quiet outside the plane %s; walked in: seal %s after %.1f s, boss %s, a hero-wide sweep through the doorway is %s (want blocked)"),
						bBossCheckOutsideOk ? TEXT("yes") : TEXT("NO"), bBossFightStarted ? TEXT("closed") : TEXT("did NOT close"), T,
						HallBoss->IsAwake() ? TEXT("awake") : TEXT("ASLEEP"), bBlocked ? TEXT("blocked") : TEXT("CLEAR")));
				Shot(TEXT("BossFight_Sealed"));
				CheckStep = 63; CheckStageTime = Now;
				return;
			}
			const FVector Inside = CityHallFrame.TransformPosition(FVector(BossDoorLocalX + 450.f, BossDoorLocalY, 0.f));
			const FVector Aim = Inside;
			const FVector To = (Aim - P->GetActorLocation()).GetSafeNormal2D();
			if (int32(T) % 5 == 0 && int32(T * 10.0) % 10 == 0)
			{
				const FVector HL = CityHallFrame.InverseTransformPosition(P->GetActorLocation());
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS walk-in: t %.1f s hero hall-local (%.0f, %.0f, %.0f), door at (%.0f, %.0f), trigger x %.0f"), T, HL.X, HL.Y, HL.Z, BossDoorLocalX, BossDoorLocalY, BossDoorLocalX + 200.f);
			}
			P->AddMovementInput(To, 1.f);
			P->SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
			return;
		}
		if (CheckStep == 63 || CheckStep == 65) // the hero may not die: top the health up and count what was lost
		{
			const float Lost = Combat->GetMaxHP() - Combat->GetHP();
			if (Lost > 0.5f)
			{
				if (CheckValue <= 0.f) { CheckClock = Now; }
				CheckValue += Lost;
				Combat->SetHealth(Combat->GetMaxHP());
			}
		}
		if (CheckStep == 63) // the hero walks at the boss until it hits him
		{
			const FVector B = HallBoss->GetActorLocation();
			const FVector To = (B - P->GetActorLocation()).GetSafeNormal2D();
			if (FVector::Dist2D(B, P->GetActorLocation()) > 380.f) { P->AddMovementInput(To, 1.f); }
			P->SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
			if (CheckValue > 0.f || T > 25.0)
			{
				const double Took = CheckClock - BossFightWokeAt;
				CheckRecord(TEXT("BossFightHit"), CheckValue > 0.f && Took <= 20.0,
					FString::Printf(TEXT("the boss landed a hit on the hero %.1f s after it woke (limit 20), %.0f damage"), CheckValue > 0.f ? Took : -1.0, CheckValue));
				CheckStep = 64; CheckStageTime = Now;
			}
			return;
		}
		if (CheckStep == 64) // the 55% clamp first (a 5000 hit stops at 55% and starts the transition), then a kill in phase 2
		{
			FNagaraHit Big;
			Big.Damage = 5000.f; Big.Instigator = P; Big.Origin = P->GetActorLocation(); Big.ImpactPoint = HallBoss->GetActorLocation();
			HallBoss->ReceiveCombatHit(Big);
			CheckStep = 65; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 65 && T > 5.0)
		{
			HallBoss->DebugSetHPShare(0.02f);
			FNagaraHit Kill;
			Kill.Damage = 9999.f; Kill.Instigator = P; Kill.Origin = P->GetActorLocation(); Kill.ImpactPoint = HallBoss->GetActorLocation();
			HallBoss->ReceiveCombatHit(Kill);
			CheckStep = 66; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 66 && T > 1.0)
		{
			const bool bKneeling = HallBoss->GetBossState() == ENagaraBossState::Kneeling && HallBoss->IsCombatAlive();
			CheckRecord(TEXT("BossKneel"), bKneeling && !FrontSeal->IsOpen() && !TempleDoor->IsOpen(),
				TEXT("lethal damage should leave the boss kneeling with both doors shut"));
			if (bKneeling)
			{
				FNagaraHit Last;
				Last.Damage = 10.f; Last.Instigator = P; Last.Origin = P->GetActorLocation(); Last.ImpactPoint = HallBoss->GetActorLocation();
				HallBoss->ReceiveCombatHit(Last);
			}
			CheckStep = 67; CheckStageTime = Now;
			return;
		}
		if (CheckStep == 67 && T > 1.0)
		{
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BossOpen), false, P);
			const FCollisionShape Hero = FCollisionShape::MakeSphere(35.f);
			const FVector FA = CityHallFrame.TransformPosition(FVector(BossDoorLocalX + 260.f, BossDoorLocalY, 130.f));
			const FVector FB = CityHallFrame.TransformPosition(FVector(BossDoorLocalX - 260.f, BossDoorLocalY, 130.f));
			const bool bFrontBlocked = World->SweepTestByChannel(FA, FB, FQuat::Identity, ECC_WorldStatic, Hero, Q);
			const FVector DoorAt = TempleDoor->GetActorLocation();
			const FVector Into = (CityHallCentre - DoorAt).GetSafeNormal2D();
			const FVector BA = FVector(DoorAt.X, DoorAt.Y, DoorAt.Z + 130.f) + Into * 350.f, BB = FVector(DoorAt.X, DoorAt.Y, DoorAt.Z + 130.f) - Into * 150.f;
			const bool bBackBlocked = World->SweepTestByChannel(BA, BB, FQuat::Identity, ECC_WorldStatic, Hero, Q);
			CheckRecord(TEXT("BossFightOpen"), !HallBoss->IsCombatAlive() && FrontSeal->IsOpen() && TempleDoor->IsOpen() && !bFrontBlocked && !bBackBlocked,
				FString::Printf(TEXT("boss %s; front doorway sweep %s, back doorway sweep %s (want both clear), front open %s, back open %s"),
					HallBoss->IsCombatAlive() ? TEXT("ALIVE") : TEXT("dead"), bFrontBlocked ? TEXT("BLOCKED") : TEXT("clear"), bBackBlocked ? TEXT("BLOCKED") : TEXT("clear"),
					FrontSeal->IsOpen() ? TEXT("yes") : TEXT("NO"), TempleDoor->IsOpen() ? TEXT("yes") : TEXT("NO")));
			bBossFightArmed = false;
			Next(7);
			return;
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

void ANagaraMapGenerator::AddModelScaled(UStaticMesh* Mesh, const FVector& Base, const FRotator& Rot, float Scale, bool bShadow, float CullDistance, bool bCollide)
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
	AddShape(Mesh, nullptr, FTransform(Q, Base - Pivot, FVector(Scale)), bCollide, true, bShadow, CullDistance);
}

void ANagaraMapGenerator::AddPlantCluster(const FVector& P, FRandomStream& Rng, int32 Count, float Radius, bool bFernsOnly)
{
	// round 10b: nothing grows on the city street (a grass clump 30 cm from the lens read as giant yellow blades in the Midclimb shot): 3.2 m clear of its centre line
	for (int32 i = 0; i + 1 < CityStreet.Num(); ++i)
	{
		const FVector2D A(CityStreet[i]), B(CityStreet[i + 1]), Pt(P);
		const FVector2D AB = B - A;
		const float Along = FMath::Clamp(float(FVector2D::DotProduct(Pt - A, AB) / FMath::Max(AB.SizeSquared(), 1.0)), 0.f, 1.f);
		if (FVector2D::DistSquared(Pt, A + AB * Along) < FMath::Square(320.f)) { return; }
	}
	// one species per clump, as plants grow
	UStaticMesh* Mesh = PickMesh(UndergrowthMeshes, Rng);
	if (!Mesh)
	{
		return;
	}
	// world 1 (round 7): a fern carpet in the shade, grass tufts in the light. Shade takes only the true ferns (a broad-leaf plant read as lettuce),
	// fewer but larger and overlapping plants (area grows with the square of the size, instances cost video memory); sun takes grass and a few flowers
	bool bShadeFerns = false;
	float FernSize = 1.f;
	if (CurrentWorld == 1 && Terrain && Terrain->HasCanopy())
	{
		const float Shade = Terrain->CanopyAt(Terrain->ToLocal(P));
		// round 8: the carpet reaches further into the light (it was (Shade - 0.1) / 0.5 x 0.85)
		bShadeFerns = bFernsOnly || Rng.FRand() < FMath::Clamp((Shade - 0.04f) / 0.35f, 0.f, 1.f);
		TArray<UStaticMesh*> Pool;
		for (const TObjectPtr<UStaticMesh>& M : UndergrowthMeshes)
		{
			const FString N = M ? M->GetName() : FString();
			const bool bTrueFern = N.Contains(TEXT("LadyFern"));   // round 8: BeechFern_A/B read as banana leaves and lettuce
			const bool bTuft = N.Contains(TEXT("WildGrass")) || N.Contains(TEXT("GrassClump"));   // round 8: poppy rosettes read as lettuce
			if (M && (bShadeFerns ? bTrueFern : bTuft)) { Pool.Add(M); }
		}
		if (Pool.Num() > 0) { Mesh = Pool[Rng.RandRange(0, Pool.Num() - 1)]; }
		if (bShadeFerns && Pool.Num() > 0)
		{
			Count = FMath::Max(4, Count);   // round 8: more, smaller and overlapping (round 7 had x5/6 at 1.5x size)
			Radius *= 0.75f;
			if (Mesh->GetName().StartsWith(TEXT("SM_Card_"))) { Count = FMath::Max(9, Count * 2); }   // round 10: a card is 38 triangles: carpet density
		}
		else if (Pool.Num() > 0)
		{
			const bool bCardPick = Mesh->GetName().StartsWith(TEXT("SM_Card_"));
			Count = FMath::Max(bCardPick ? 3 : 2, Count / (bCardPick ? 2 : 3));   // round 8: instance budget goes to the fern carpet (round 10: cards keep more tufts)
		}
	}
	const FString MeshName = Mesh->GetName();
	const bool bCarpetGrass = MeshName.Contains(TEXT("GrassClump")) || MeshName.Contains(TEXT("WildGrass")) || MeshName.Contains(TEXT("KikuyuGrass"));
	const bool bFlower = MeshName.Contains(TEXT("Poppy")) || MeshName.Contains(TEXT("Lupin")) || MeshName.Contains(TEXT("YellowArchangel")) || MeshName.Contains(TEXT("RedLachenalia"));
	const bool bFern = MeshName.Contains(TEXT("Fern"));
	// world 1's ferns (texture pass phase 4) fade out by 38 m (aligned with the cards, lively look pass); other plants keep the old distances
	const bool bCard = MeshName.StartsWith(TEXT("SM_Card_"));   // round 10: crossed cards fade out 25-38 m (M_CardFoliage dither, lively look pass 2026-12-10) and cull at 38 m
	const float CullDist = bCard ? 3800.f : (CurrentWorld == 1 && (bFern || bCarpetGrass || bFlower)) ? FMath::Min(UndergrowthCullDistance, 3800.f)
		: (bCarpetGrass || bFlower) ? FMath::Max(UndergrowthCullDistance * 0.78f, 5200.f) : UndergrowthCullDistance;
	const float Tall = float(Mesh->GetBoundingBox().GetSize().Z);
	if (Tall > 110.f)
	{
		Count = FMath::Max(1, Count / 2);
		Radius *= 1.3f;
	}
	const float ClampSmall = FMath::Clamp(SmallPlantScale, 0.85f, 1.15f);
	const float Wide = float(FMath::Max(Mesh->GetBoundingBox().GetSize().X, Mesh->GetBoundingBox().GetSize().Y));
	const bool bSnap = OnTerrainGround(P);
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const float Dist = Radius * FMath::Sqrt(Rng.FRand());
		// Rich lush 32-48 cm grasses & visible 32-48 cm blooms sweeping valleys while keeping shrubs compact
		const float TargetH = bFlower ? Rng.FRandRange(32.f, 48.f)
			: (bCarpetGrass ? Rng.FRandRange(32.f, 48.f)
			: (bFern ? Rng.FRandRange(38.f, 56.f) * FernSize * (CurrentWorld == 1 ? Rng.FRandRange(0.7f, 1.6f) : Rng.FRandRange(0.8f, 1.25f)) : Rng.FRandRange(56.f, 86.f)));
		const float Scale = FMath::Clamp(TargetH / FMath::Max(Tall, 8.f), 0.30f, CurrentWorld == 1 ? 2.6f : 1.95f) * ClampSmall;
		// each plant rests on the ground under it, not at the clump centre's height (2026-11-28: plants floated on slopes)
		FVector At = P + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, -3.f);
		if (bSnap)
		{
			At.Z = GroundRestZ(At, Wide * Scale) - 3.f;
		}
		AddModelScaled(Mesh, At, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Scale, false, CullDist);
	}
}

const FNagaraWorldAssets* ANagaraMapGenerator::CurrentWorldAssets() const
{
	return CurrentWorld > 0 && WorldAssets.IsValidIndex(CurrentWorld - 1) ? &WorldAssets[CurrentWorld - 1] : nullptr;
}

bool ANagaraMapGenerator::OnTerrainGround(const FVector& P) const
{
	if (!Terrain)
	{
		return false;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const FVector2D L = Terrain->ToLocal(P);
	// a clump set on a ledge, bridge or rock (well above the height field) keeps the height it was given
	return NagaraTerrain::OnMap(T, L) && FMath::Abs(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)).Z - P.Z) <= SnapToGroundTolerance;
}

float ANagaraMapGenerator::GroundRestZ(const FVector& P, float Footprint) const
{
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const FVector2D L = Terrain->ToLocal(P);
	return Terrain->ToWorld(L, NagaraTerrain::RestingHeight(T, L, Footprint)).Z;
}

void ANagaraMapGenerator::AddRubble(const FVector& P, FRandomStream& Rng, int32 Count, float Radius)
{
	const bool bSnap = OnTerrainGround(P);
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
		FVector At = P + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, -6.f);
		if (bSnap)
		{
			At.Z = GroundRestZ(At, Widest * Scale) - 6.f;
		}
		AddModelScaled(Mesh, At,
			FRotator(Rng.FRandRange(-25.f, 25.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-25.f, 25.f)), Scale, false, 5500.f);   // lively look pass: rubble < 1 m hides at 55 m (small tier 45-60 m)
	}
}

void ANagaraMapGenerator::AddOutcrop(int32 Index, const FVector& P, FRandomStream& Rng, float Size)
{
	if (StratifiedCliffMeshes.Num() > 0 && Rng.FRand() < 0.55f)
	{
		const float CliffScale = FMath::Clamp(Size * Rng.FRandRange(0.62f, 0.92f), 0.58f, 1.15f);
		AddStratifiedCliffWall(P, Rng.FRandRange(0.f, 360.f), CliffScale, Rng);
		AddRubble(P, Rng, 4, 340.f * CliffScale);
		AddPlantCluster(P + FVector(220.f * CliffScale, 0.f, 0.f), Rng, 5, 130.f);
		Runtime[Index].KeepOut.Add(FVector(P.X, P.Y, 360.f * CliffScale));
		return;
	}
	UStaticMesh* Main = PickMesh(RockMeshes, Rng);
	if (!Main)
	{
		return;
	}
	// Grounded mossy boulders (capped to natural boulder heights so outcrops never look like giant boxy cubes)
	const FVector MainSize = Main->GetBoundingBox().GetSize();
	const float Scale = Rng.FRandRange(220.f, 330.f) * Size / FMath::Max(float(FMath::Max(MainSize.X, MainSize.Y)), 1.f);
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
			FRotator(Rng.FRandRange(-15.f, 15.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-15.f, 15.f)), Small, true, 10000.f);   // medium tier (1-2 m rocks) 100 m; the main boulder, cliff walls, trees and buildings are landmarks and stay uncapped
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
		AddModelScaled(Mesh, P + FVector(Rng.FRandRange(-6.f, 6.f), Rng.FRandRange(-6.f, 6.f), Z), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Scale, true, 5500.f);
		Z += float(Size.Z) * Scale * 0.7f;
	}
	AddPlantCluster(P, Rng, 5, 90.f);
}

void ANagaraMapGenerator::AddTrailRockClusters(const FNagaraTerrain& T)
{
	// trails step 2 (Docs/Plans/2026-11-28-highland-step1-trails-mission-sites.md, task 3): rocks that make the bends
	// and forks read from a distance; RockMeshes is the current world's rock list while the world is built
	if (!Terrain || RockMeshes.Num() == 0)
	{
		return;
	}
	FRandomStream Rng(T.Spec.Trails.Seed * 613 + 71);
	const TArray<FNagaraRockClusterSpot> Spots = NagaraTerrain::TrailRockClusterSpots(T);
	int32 Placed = 0;
	for (const FNagaraRockClusterSpot& S : Spots)
	{
		const int32 Count = Rng.RandRange(3, 7);
		for (int32 k = 0; k < Count; ++k)
		{
			UStaticMesh* Mesh = PickMesh(RockMeshes, Rng);
			if (!Mesh)
			{
				continue;
			}
			// the first is the large one, set back from the tread; the rest scatter around the centre
			const bool bLarge = k == 0;
			const float Angle = Rng.FRandRange(0.f, 2.f * PI);
			const FVector2D L = bLarge ? S.Local + S.Outward * (S.Radius * 0.3f)
				: S.Local + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * S.Radius * FMath::Sqrt(Rng.FRand());
			const float Want = bLarge ? Rng.FRandRange(150.f, 260.f) : Rng.FRandRange(40.f, 120.f);
			const float Yaw = Rng.FRandRange(0.f, 360.f);
			if (!bLarge && NagaraTerrain::SampleTrailEdgeDistance(T, L) < 30.f)
			{
				continue; // a small stone never lands on a tread
			}
			// scaled to the wanted height, but never wider than the cluster (a flat slab must not become a wall)
			const FVector Size = Mesh->GetBoundingBox().GetSize();
			const float MaxWide = bLarge ? 2.f * S.Radius : 1.6f * Want;
			const float Scale = FMath::Min(Want / FMath::Max(float(Size.Z), 1.f), MaxWide / FMath::Max(float(FMath::Max(Size.X, Size.Y)), 1.f));
			const float Tall = float(Size.Z) * Scale;
			AddModelScaled(Mesh, Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)) - FVector(0.f, 0.f, Tall * 0.15f), FRotator(0.f, Yaw, 0.f), Scale,
				bLarge, bLarge ? 0.f : 9000.f, bLarge);
			++Placed;
		}
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN trail rock clusters: %d spots, %d rocks"), Spots.Num(), Placed);
}

void ANagaraMapGenerator::PlanTrailTour(const FNagaraTerrain& T)
{
	TrailTourFrom.Reset();
	TrailTourTo.Reset();
	TrailTourNames.Reset();
	if (MissionSites.Num() == 0)
	{
		return;
	}
	// the hero's spot: 12 m back along the trail (towards its start) from the trail point nearest the target, or
	// 12 m on when the target is near the trail's start. Trail INDEX_NONE: the nearest trail.
	auto Add = [&](const FString& Name, const FVector2D& Target, int32 Trail)
	{
		float BestD = BIG_NUMBER, BestS = 0.f, Run = 0.f;
		int32 BestT = INDEX_NONE;
		for (int32 t = 0; t < T.Trails.Num(); ++t)
		{
			if (Trail != INDEX_NONE && t != Trail)
			{
				continue;
			}
			const TArray<FVector2D>& L = T.Trails[t].Points;
			Run = 0.f;
			for (int32 i = 0; i + 1 < L.Num(); ++i)
			{
				const FVector2D AB = L[i + 1] - L[i];
				const float Len = AB.Size();
				const float U = Len > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(Target - L[i], AB) / (Len * Len), 0.f, 1.f) : 0.f;
				const float D = FVector2D::Distance(Target, L[i] + AB * U);
				if (D < BestD)
				{
					BestD = D;
					BestT = t;
					BestS = Run + Len * U;
				}
				Run += Len;
			}
		}
		if (BestT == INDEX_NONE)
		{
			return;
		}
		const TArray<FVector2D>& L = T.Trails[BestT].Points;
		float Total = 0.f;
		for (int32 i = 0; i + 1 < L.Num(); ++i)
		{
			Total += FVector2D::Distance(L[i], L[i + 1]);
		}
		const float Want = BestS >= 1200.f ? BestS - 1200.f : FMath::Min(BestS + 1200.f, Total);
		FVector2D From = L[0];
		Run = 0.f;
		for (int32 i = 0; i + 1 < L.Num(); ++i)
		{
			const float Len = FVector2D::Distance(L[i], L[i + 1]);
			if (Run + Len >= Want)
			{
				From = FMath::Lerp(L[i], L[i + 1], Len > KINDA_SMALL_NUMBER ? (Want - Run) / Len : 0.f);
				break;
			}
			Run += Len;
			From = L[i + 1];
		}
		TrailTourFrom.Add(From);
		TrailTourTo.Add(Target);
		TrailTourNames.Add(Name);
	};
	const TArray<FNagaraRockClusterSpot> Spots = NagaraTerrain::TrailRockClusterSpots(T);
	// bends come after forks in the list, sharpest first, so the first bend is the sharpest that has rocks
	if (const FNagaraRockClusterSpot* Bend = Spots.FindByPredicate([](const FNagaraRockClusterSpot& S) { return S.Kind == ENagaraRockSpotKind::Bend; }))
	{
		Add(TEXT("Bend"), Bend->Local, INDEX_NONE);
	}
	if (const FNagaraRockClusterSpot* Fork = Spots.FindByPredicate([](const FNagaraRockClusterSpot& S) { return S.Kind == ENagaraRockSpotKind::Fork; }))
	{
		Add(TEXT("Fork"), Fork->Local, INDEX_NONE);
	}
	bool bClue = false;
	for (const FNagaraMissionSite& S : MissionSites)
	{
		if (S.Kind != ENagaraMissionKind::CacheHunt)
		{
			Add(NagaraMissions::KindName(S.Kind), S.Local, S.TrailIndex);
			continue;
		}
		// a cache lies 40-120 m off the trail: the hero stands 12 m short of it, on the way from its clue stone
		TrailTourFrom.Add(S.Local + (S.ClueLocal - S.Local).GetSafeNormal() * 1200.f);
		TrailTourTo.Add(S.Local);
		TrailTourNames.Add(NagaraMissions::KindName(S.Kind));
		if (!bClue)
		{
			Add(TEXT("Clue"), S.ClueLocal, S.TrailIndex);
			bClue = true;
		}
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHOT trail tour: %d stops"), TrailTourTo.Num());
}

void ANagaraMapGenerator::AddMissionSiteMarkers(const FNagaraTerrain& T)
{
	// PLACEHOLDER markers: step 3 replaces them with the mission actors
	if (!Terrain)
	{
		return;
	}
	LoadFormationKit();
	const TArray<TObjectPtr<UStaticMesh>>& Uprights = FormBoulders.Num() > 0 ? FormBoulders : RockMeshes;
	FRandomStream Rng(T.Spec.Trails.Seed * 389 + 29);
	auto World = [&](const FVector2D& L) { return Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)); };
	int32 Markers = 0, Clues = 0;
	for (const FNagaraMissionSite& S : MissionSites)
	{
		if (!T.Trails.IsValidIndex(S.TrailIndex))
		{
			continue;
		}
		const FNagaraTrail& Tr = T.Trails[S.TrailIndex];
		if (S.Kind == ENagaraMissionKind::CacheHunt)
		{
			// the clue stone stands at the trail's edge on the cache's side; the cache is a low pile of stones
			const FVector2D ToCache = (S.Local - S.ClueLocal).GetSafeNormal();
			AddCairn(World(S.ClueLocal + ToCache * (Tr.HalfWidth + 120.f)), Rng);
			// one stone a player can spot over the grass (a pile of pebbles alone was lost in it, look review 2026-11-28)
			if (UStaticMesh* Cap = PickMesh(RockMeshes, Rng))
			{
				const FVector CapSize = Cap->GetBoundingBox().GetSize();
				const float Want = Rng.FRandRange(110.f, 140.f);
				const float CapScale = FMath::Min(Want / FMath::Max(float(CapSize.Z), 1.f), 1.6f * Want / FMath::Max(float(FMath::Max(CapSize.X, CapSize.Y)), 1.f));
				AddModelScaled(Cap, World(S.Local) - FVector(0.f, 0.f, float(CapSize.Z) * CapScale * 0.15f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), CapScale, true, 0.f, true);
			}
			AddRubble(World(S.Local), Rng, 6, 160.f);
			++Clues;
			continue;
		}
		// the trail's last stretch into the site: the marker stands at the clearing's rim beside where the trail comes in
		FVector2D Back = Tr.Points.Num() > 0 ? Tr.Points[0] : S.Local;
		for (int32 i = Tr.Points.Num() - 1; i >= 0; --i)
		{
			if (FVector2D::Distance(Tr.Points[i], S.Local) >= 800.f)
			{
				Back = Tr.Points[i];
				break;
			}
		}
		const FVector2D In = (Back - S.Local).GetSafeNormal();
		const FVector2D Side(-In.Y, In.X);
		if (CurrentWorld == 1 && S.Kind == ENagaraMissionKind::ShrineTrial && !In.IsNearlyZero())
		{
			if (UStaticMesh* Trial = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/World/City/SM_City_Shrine_B/SM_City_Shrine_B.SM_City_Shrine_B")))
			{
				// Face the arriving player. Even the projecting stair is outside the 14 m defence ring.
				const FVector Facing(In.X, In.Y, 0.f);
				const FVector Base = World(S.Local - In * 1750.f) - FVector(0,0,16);
				AddShape(Trial, nullptr, FTransform((-Facing).Rotation(), Base, FVector(0.82f)), true, true, true, 22000.f);
				AddLight(Base + Facing * 100.f + FVector(0,0,145), 900.f, FLinearColor(0.45f,0.95f,0.85f), 370.f);
				UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHRINE trial %s at %s"), *Trial->GetName(), *Base.ToCompactString());
				++Markers;
				continue;
			}
		}
		const FVector2D At = S.Local + In * T.Spec.Trails.EndClearingRadius + Side * (Tr.HalfWidth + 200.f);
		UStaticMesh* Mesh = PickMesh(Uprights, Rng);
		if (!Mesh)
		{
			continue;
		}
		// a long rock stood on end, 300 cm tall, turned to face the trail
		const FVector Size = Mesh->GetBoundingBox().GetSize();
		const float Long = float(FMath::Max(Size.X, Size.Y));
		const bool bStands = float(Size.Z) >= Long;   // already tallest upright: leave it standing
		const bool bLongX = Size.X >= Size.Y;
		const float Scale = 300.f / FMath::Max(bStands ? float(Size.Z) : Long, 1.f);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(In.Y, In.X));
		const FRotator Rot = bStands ? FRotator(0.f, Yaw, 0.f) : FRotator(bLongX ? 90.f : 0.f, Yaw, bLongX ? 0.f : 90.f);
		AddModelScaled(Mesh, World(At) - FVector(0.f, 0.f, 30.f), Rot, Scale, true, 0.f, true);
		++Markers;
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN mission markers (PLACEHOLDER): %d sites, %d caches with clue stones"), Markers, Clues);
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

void ANagaraMapGenerator::AddHandcraftedWalkway(const TArray<FVector2D>& Route, float SampleSpacing, int32 SeedOffset, bool bMainTrail)
{
	if (!Terrain || Route.Num() < 2 || WalkwayPaverMeshes.Num() == 0)
	{
		return;
	}
	FRandomStream Rng(Layout.Seed * 71 + SeedOffset * 13);
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const float StepSpacing = FMath::Clamp(SampleSpacing, 380.f, 700.f);

	for (int32 s = 0; s + 1 < Route.Num(); ++s)
	{
		const FVector2D A = Route[s];
		const FVector2D B = Route[s + 1];
		const FVector2D Delta = B - A;
		const float SegLen = float(Delta.Size());
		if (SegLen < 220.f)
		{
			continue;
		}
		const FVector2D Dir = Delta / SegLen;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
		const int32 Steps = FMath::Max(1, FMath::FloorToInt(SegLen / StepSpacing));
		const float HalfPaver = 210.f;
		for (int32 i = 0; i < Steps; ++i)
		{
			const float Dist0 = (i + 0.5f) * (SegLen / Steps);
			const FVector2D P = A + Dir * Dist0;
			if (NagaraTerrain::SampleWaterDepth(T, P) > 6.f)
			{
				continue;
			}
			const float ZBack = NagaraTerrain::SampleHeight(T, P - Dir * HalfPaver);
			const float ZFwd = NagaraTerrain::SampleHeight(T, P + Dir * HalfPaver);
			const float ZCenter = 0.5f * (ZBack + ZFwd);
			const float SlopeAngle = FMath::RadiansToDegrees(FMath::Atan2(ZFwd - ZBack, HalfPaver * 2.f));

			const bool bUseSteps = FMath::Abs(SlopeAngle) >= 9.5f && FMath::Abs(SlopeAngle) <= 23.f && WalkwayStepMeshes.Num() > 0;
			UStaticMesh* Mesh = bUseSteps ? PickMesh(WalkwayStepMeshes, Rng) : PickMesh(WalkwayPaverMeshes, Rng);
			if (!Mesh)
			{
				continue;
			}

			const float Scale = bMainTrail ? Rng.FRandRange(0.92f, 1.06f) : Rng.FRandRange(0.76f, 0.90f);
			const float LatJitter = Rng.FRandRange(-28.f, 28.f);
			const FVector2D Lat(-Dir.Y, Dir.X);
			const FVector2D PlacedLocal = P + Lat * LatJitter;
			const FVector WorldPos(PlacedLocal.X, PlacedLocal.Y, ZCenter + (bUseSteps ? -46.f : -2.f));

			// Steps rise along +X in local mesh space, so flip 180 deg when climbing in -Dir
			float UseYaw = Yaw + Rng.FRandRange(-5.f, 5.f);
			float UsePitch = -FMath::Clamp(SlopeAngle, -14.f, 14.f);
			if (bUseSteps)
			{
				if (ZFwd < ZBack)
				{
					UseYaw += 180.f;
				}
				UsePitch = 0.f; // stepped risers already encode a ~13 deg climb cleanly
			}
			// Always non-colliding or gentle terrain-flush pavers so feet & navmesh stay velvety smooth
			AddShape(Mesh, nullptr, FTransform(FRotator(UsePitch, UseYaw, 0.f).Quaternion(), WorldPos, FVector(Scale, Scale, Scale)),
				false, true, true, bMainTrail ? 16000.f : 12000.f);
		}
	}
}

void ANagaraMapGenerator::AddHandcraftedCaveSegment(const FVector2D& A, const FVector2D& B, float YawDeg, bool bTempleMouth, FRandomStream& Rng)
{
	if (!Terrain || CaveMeshes.Num() == 0)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const FVector2D Mid = (A + B) * 0.5f;
	const float MidZ = NagaraTerrain::SampleHeight(T, Mid);
	const float ZA = NagaraTerrain::SampleHeight(T, A);
	const float ZB = NagaraTerrain::SampleHeight(T, B);
	const float Grade = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(ZB - ZA, FMath::Max(float(FVector2D::Distance(A, B)), 300.f))), -10.f, 10.f);

	UStaticMesh* Cave = nullptr;
	for (UStaticMesh* M : CaveMeshes)
	{
		if (M && M->GetName().Contains(bTempleMouth ? TEXT("Cave_Temple") : TEXT("Cave_Grotto")))
		{
			Cave = M;
			break;
		}
	}
	if (!Cave)
	{
		Cave = PickMesh(CaveMeshes, Rng);
	}
	if (!Cave)
	{
		return;
	}

	const float Scale = 1.12f;
	const FRotator Rot(-Grade, YawDeg, 0.f);
	AddShape(Cave, nullptr, FTransform(Rot.Quaternion(), FVector(Mid.X, Mid.Y, MidZ - 26.f), FVector(Scale)),
		true, true, true, 20000.f);

	// Anchor massive stratified rock shelves wide enough to avoid crowding narrow trail viewpoints
	if (StratifiedCliffMeshes.Num() > 0)
	{
		const float Rad = FMath::DegreesToRadians(YawDeg);
		const FVector2D Side(-FMath::Sin(Rad), FMath::Cos(Rad));
		for (float S : { -1.f, 1.f })
		{
			const FVector2D Flank = Mid + Side * (S * 920.f);
			const float FlankZ = NagaraTerrain::SampleHeight(T, Flank) - 90.f;
			AddStratifiedCliffWall(FVector(Flank.X, Flank.Y, FlankZ), YawDeg + (S > 0.f ? 85.f : -95.f), Rng.FRandRange(1.02f, 1.28f), Rng);
		}
	}

	// Subtle amber cave lantern light inside the vault so silhouettes shine against the emerald mist
	AddLight(FVector(Mid.X, Mid.Y, MidZ + 290.f), 3200.f, FLinearColor(1.0f, 0.72f, 0.36f), 850.f);
}

void ANagaraMapGenerator::AddStratifiedCliffWall(const FVector& Base, float YawDeg, float Scale, FRandomStream& Rng)
{
	if (StratifiedCliffMeshes.Num() == 0)
	{
		return;
	}
	UStaticMesh* Mesh = PickMesh(StratifiedCliffMeshes, Rng);
	if (!Mesh)
	{
		return;
	}
	// Sink deep into earth so sculpted cliff bases never overhang or hover above trails
	const FVector GroundedBase = Base - FVector(0.f, 0.f, 110.f * Scale);
	AddModelScaled(Mesh, GroundedBase, FRotator(Rng.FRandRange(-4.f, 4.f), YawDeg, Rng.FRandRange(-4.f, 4.f)), Scale, true, 22000.f);
}

void ANagaraMapGenerator::AddCathedralColonnade(const TArray<FVector2D>& Route, int32 SeedOffset)
{
	if (!Terrain || Route.Num() < 2 || CathedralTrunkMeshes.Num() == 0)
	{
		return;
	}
	FRandomStream Rng(Layout.Seed * 97 + SeedOffset * 29);
	const FNagaraTerrain& T = Terrain->GetTerrain();

	for (int32 s = 0; s + 1 < Route.Num(); ++s)
	{
		const FVector2D A = Route[s];
		const FVector2D B = Route[s + 1];
		const float SegLen = float(FVector2D::Distance(A, B));
		if (SegLen < 500.f)
		{
			continue;
		}
		const FVector2D Dir = (B - A) / SegLen;
		const FVector2D Lat(-Dir.Y, Dir.X);
		const float SegYaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
		const int32 Pairs = FMath::Max(1, FMath::FloorToInt(SegLen / 1350.f));

		for (int32 i = 0; i < Pairs; ++i)
		{
			const float Along = (i + 0.5f) * (SegLen / Pairs) + Rng.FRandRange(-280.f, 280.f);
			const FVector2D Mid = A + Dir * Along;
			if (NagaraTerrain::SampleWaterDepth(T, Mid) > 6.f)
			{
				continue;
			}
			for (float Side : { -1.f, 1.f })
			{
				if (Rng.FRand() < 0.18f) { continue; }
				const float WallRise = NagaraTerrain::SampleHeight(T, Mid + Lat * (Side * 450.f)) - NagaraTerrain::SampleHeight(T, Mid);
				// Push canyon rim trees up onto upper ridge shoulders so gorges open skyward between rock walls
				const float Offset = (WallRise > 95.f) ? Rng.FRandRange(1020.f, 1380.f) : Rng.FRandRange(680.f, 1080.f);
				const FVector2D Pos2D = Mid + Lat * (Side * Offset);
				if (NagaraTerrain::SampleEdgeDistance(T, Pos2D) <= 0.f || NagaraTerrain::SampleWaterDepth(T, Pos2D) > 8.f)
				{
					continue;
				}
				const float Z = NagaraTerrain::SampleHeight(T, Pos2D);
				UStaticMesh* Trunk = PickMesh(CathedralTrunkMeshes, Rng);
				const float Scale = Rng.FRandRange(1.05f, 1.42f);
				AddShape(Trunk, nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(),
					FVector(Pos2D.X, Pos2D.Y, Z - 24.f), FVector(Scale)), false, true, true, 24000.f);
				AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, FVector(Pos2D.X, Pos2D.Y, Z + 260.f),
					FVector(0.9f * Scale, 0.9f * Scale, 5.2f)), true, false, false);
			}

			// Exposed mossy roots sprawling beside trail bends
			if (RootArchMeshes.Num() > 0 && Rng.FRand() < 0.28f)
			{
				UStaticMesh* RootM = PickMesh(RootArchMeshes, Rng);
				const FVector2D RootPt = Mid + Lat * ((Rng.FRand() < 0.5f ? -1.f : 1.f) * Rng.FRandRange(440.f, 640.f));
				const float Z = NagaraTerrain::SampleHeight(T, RootPt);
				AddShape(RootM, nullptr, FTransform(FRotator(0.f, SegYaw + Rng.FRandRange(-45.f, 45.f), 0.f).Quaternion(),
					FVector(RootPt.X, RootPt.Y, Z - 28.f), FVector(Rng.FRandRange(0.95f, 1.25f))), false, true, true, 16000.f);
			}
		}
	}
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
	Runtime[Index].KeepOut.Add(FVector(C.X - 950.f, C.Y, 750.f));
	Runtime[Index].KeepOut.Add(FVector(C.X - 180.f, C.Y - 520.f, 520.f));
	Runtime[Index].KeepOut.Add(FVector(C.X - 180.f, C.Y + 520.f, 520.f));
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

void ANagaraMapGenerator::BuildWorldV2(int32 Seed, int32 Level, bool bClosedLayout, int32 TrailSeed)
{
	// the open-world layouts are closed in by ridge spurs, or by a hand-made outline where the layout has a land plan;
	// story mode and raw-seed checks keep the open band
	bClosedWorld = bClosedLayout && (OpenWorldSpurSpacing > 0.f || NagaraWorlds::LandPlan(CurrentWorld).IsSet());
	FNagaraTerrainSpec Spec = bClosedWorld ? NagaraWorlds::WorldSpec(CurrentWorld, OpenWorldSpurSpacing) : FNagaraTerrainSpec();
	// the branching trail network: open worlds only (story mode and raw-seed checks pass 0)
	Spec.Trails.Seed = bClosedLayout ? TrailSeed : 0;
	FNagaraTerrain T = NagaraTerrain::Generate(Seed, Level, Spec);
	if (CurrentWorld == 1 && !T.Trails.IsEmpty() && !Spec.Plan.OffTrailRelief.IsEmpty())
	{
		// Sculpt between the routed corridors so the authored paths and water crossings keep their grades.
		TArray<float> OriginalHeight = T.Height;
		int32 ChangedSamples = 0;
		for (const FNagaraPlannedLandform& Form : Spec.Plan.OffTrailRelief)
		{
			TArray<FVector2D> Points;
			FBox2D Bounds(ForceInit);
			for (const FVector2D& Point : Form.Line)
			{
				Points.Add(NagaraTerrain::PlanToLocal(T, Point));
				Bounds += Points.Last();
			}
			if (Points.IsEmpty())
			{
				continue;
			}
			Bounds = Bounds.ExpandBy(Form.Radius);
			const float CellSize = T.Spec.CellSize;
			const int32 MinX = FMath::Clamp(FMath::FloorToInt(Bounds.Min.X / CellSize), 0, T.NumX - 1);
			const int32 MaxX = FMath::Clamp(FMath::CeilToInt(Bounds.Max.X / CellSize), 0, T.NumX - 1);
			const int32 MinY = FMath::Clamp(FMath::FloorToInt((Bounds.Min.Y + T.SizeY * 0.5f) / CellSize), 0, T.NumY - 1);
			const int32 MaxY = FMath::Clamp(FMath::CeilToInt((Bounds.Max.Y + T.SizeY * 0.5f) / CellSize), 0, T.NumY - 1);
			const float SignedHeight = Form.Kind == ENagaraLandformKind::Hollow ? -Form.Height : Form.Height;
			for (int32 Y = MinY; Y <= MaxY; ++Y)
			{
				for (int32 X = MinX; X <= MaxX; ++X)
				{
					const int32 Index = T.Index(X, Y);
					const FVector2D Point = T.SampleLocal(X, Y);
					if (T.EdgeDistance[Index] < 1800.f || T.WaterSurface[Index] > -BIG_NUMBER * 0.5f ||
						NagaraTerrain::IsInsideCity(T, Point, 2600.f))
					{
						continue;
					}
					double Distance = FVector2D::Distance(Point, Points[0]);
					for (int32 I = 1; I < Points.Num(); ++I)
					{
						Distance = FMath::Min(Distance, FVector2D::Distance(Point, FMath::ClosestPointOnSegment2D(Point, Points[I - 1], Points[I])));
					}
					const float ProfileWeight = 1.f - FMath::SmoothStep(0.f, Form.Radius, float(Distance));
					if (ProfileWeight <= 0.f)
					{
						continue;
					}
					float Clear = FMath::SmoothStep(1800.f, 3700.f, NagaraTerrain::SampleTrailEdgeDistance(T, Point));
					for (const FNagaraSite& Site : T.Sites)
					{
						const float PadDistance = float(FVector2D::Distance(Point, Site.Local)) - T.Spec.PadRadius;
						Clear = FMath::Min(Clear, FMath::SmoothStep(1200.f, 3200.f, PadDistance));
					}
					if (Clear <= 0.f)
					{
						continue;
					}
					for (const FVector2D& Offset : { FVector2D(600.f, 0.f), FVector2D(-600.f, 0.f), FVector2D(0.f, 600.f), FVector2D(0.f, -600.f) })
					{
						Clear *= NagaraTerrain::SampleWaterDepth(T, Point + Offset) <= 0.f ? 1.f : 0.f;
					}
					if (Clear > 0.f)
					{
						T.Height[Index] += SignedHeight * ProfileWeight * Clear;
						++ChangedSamples;
					}
				}
			}
		}
		const FString GeometryProblem = NagaraTerrain::Validate(T);
		const FString TrailProblem = NagaraTerrain::ValidateTrails(T);
		if (!GeometryProblem.IsEmpty() || !TrailProblem.IsEmpty())
		{
			T.Height = MoveTemp(OriginalHeight);
			UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_RELIEF skipped: %s %s"), *GeometryProblem, *TrailProblem);
		}
		else
		{
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RELIEF sculpted %d off-trail samples"), ChangedSamples);
		}
	}
	if (T.Trails.Num() > 0 || Spec.Trails.Seed != 0)
	{
		const FString TrailProblem = NagaraTerrain::ValidateTrails(T);
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_TRAILS %s [%s]"), *NagaraTerrain::DescribeTrails(T), TrailProblem.IsEmpty() ? TEXT("trails valid") : *TrailProblem);
	}
	// world 1's side missions at the trail ends (CurrentWorld 0 is story mode or a raw seed: Get would clamp it to 1)
	MissionSites.Reset();
	if (bClosedLayout && CurrentWorld > 0 && NagaraWorlds::Get(CurrentWorld).bMissions && T.Trails.Num() > 0)
	{
		MissionSites = NagaraMissions::AssignSites(T, TrailSeed);
		const FString MissionProblem = NagaraMissions::Validate(T, MissionSites);
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_MISSIONS %s [%s]"), *NagaraMissions::Describe(MissionSites), MissionProblem.IsEmpty() ? TEXT("missions valid") : *MissionProblem);
	}
	StoryRouteLocal.Reset();
	if (bFixedRoute || bStoryMode)
	{
		StoryRouteLocal = NagaraTerrain::Mission1Route(T);
		// Story mode opens a comfortable 7 m corridor with smooth 4.5 m shoulders
		NagaraTerrain::CarvePath(T, StoryRouteLocal, bStoryMode ? 350.f : 200.f, bStoryMode ? 450.f : 400.f);
	}
	// the world is placed so the start pad sits where the generator stands, as the start chunk did
	const FNagaraSite& StartSite = T.Sites[T.StartSite];
	const FVector Origin = GetActorLocation() - FVector(StartSite.Local.X, StartSite.Local.Y, StartSite.Height);
	FActorSpawnParameters Params;
	Params.Owner = this;
	Terrain = GetWorld()->SpawnActor<ANagaraTerrain>(ANagaraTerrain::StaticClass(), Origin, FRotator::ZeroRotator, Params);
	// the biome's ground tint and water colour
	const FNagaraBiomeProfile Profile = NagaraWorlds::ApplyLook(NagaraBiome::Profile(T.Biome), CurrentWorld);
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
	if (const FNagaraWorldAssets* Look = CurrentWorldAssets(); Look && !bOldGround && !Look->Ground.IsNull())
	{
		if (UMaterialInterface* WorldGround = Look->Ground.LoadSynchronous())
		{
			Terrain->GroundMat = WorldGround;
		}
	}
	if (CurrentWorld == 1 && !bOldGround && GetNameSafe(Terrain->GroundMat) == TEXT("MI_Ground_World1"))
	{
		auto* ForestFloor = UMaterialInstanceDynamic::Create(Terrain->GroundMat, this, TEXT("World1_MossAndPackedEarth"));
		const auto UseSurface = [&](const TCHAR* Surface, FName ColourHeight, FName NormalRoughnessAO)
		{
			const FString Base = FString::Printf(TEXT("/Game/World/Fab/Textures/Ground/%s/T_%s"), Surface, Surface);
			UTexture* Colour = LoadObject<UTexture>(nullptr, *(Base + TEXT("_DH")));
			UTexture* Detail = LoadObject<UTexture>(nullptr, *(Base + TEXT("_NRA")));
			if (Colour && Detail)
			{
				ForestFloor->SetTextureParameterValue(ColourHeight, Colour);
				ForestFloor->SetTextureParameterValue(NormalRoughnessAO, Detail);
			}
		};
		UseSurface(TEXT("ac_moss"), TEXT("A_DH"), TEXT("A_NRA"));
		UseSurface(TEXT("ac_packed_earth"), TEXT("E_DH"), TEXT("E_NRA"));
		ForestFloor->SetScalarParameterValue(TEXT("A_Tile"), 210.f);
		ForestFloor->SetScalarParameterValue(TEXT("E_Tile"), 245.f);
		ForestFloor->SetScalarParameterValue(TEXT("MacroTile1"), 1350.f);
		ForestFloor->SetScalarParameterValue(TEXT("MacroTile2"), 4800.f);
		ForestFloor->SetScalarParameterValue(TEXT("DetailCull"), 8000.f);
		ForestFloor->SetScalarParameterValue(TEXT("B_Threshold"), 0.46f);
		ForestFloor->SetScalarParameterValue(TEXT("B_Softness"), 0.15f);
		ForestFloor->SetScalarParameterValue(TEXT("CanopyStrength"), 0.62f);
		ForestFloor->SetScalarParameterValue(TEXT("FarTintAmount"), 0.84f);
		ForestFloor->SetScalarParameterValue(TEXT("FarTintStart"), 2200.f);
		ForestFloor->SetScalarParameterValue(TEXT("FarTintEnd"), 3600.f);
		ForestFloor->SetVectorParameterValue(TEXT("A_Tint"), FLinearColor(0.75f, 0.91f, 0.73f));
		ForestFloor->SetVectorParameterValue(TEXT("B_Tint"), FLinearColor(1.02f, 0.86f, 0.71f));
		ForestFloor->SetVectorParameterValue(TEXT("E_Tint"), FLinearColor(0.64f, 0.57f, 0.49f));
		ForestFloor->SetVectorParameterValue(TEXT("FarTintColour"), FLinearColor(0.055f, 0.080f, 0.034f));
		ForestFloor->SetVectorParameterValue(TEXT("MacroTintLow"), FLinearColor(0.55f, 0.64f, 0.48f));
		ForestFloor->SetVectorParameterValue(TEXT("MacroTintHigh"), FLinearColor(1.04f, 1.02f, 0.86f));
		Terrain->GroundMat = ForestFloor;
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN v2 ground material: %s"), *GetNameSafe(Terrain->GroundMat));
	if (CurrentWorld == 1)
	{
		Terrain->HighDetailRadius = 15500.f;
	}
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
	auto Clear = [&](const FVector2D& L, float FromPads, float FromWater, bool bMayStandInWater = false, float MaxSlopeDeg = 30.f)
	{
		if (NagaraTerrain::SlopeDegAt(T, L) > MaxSlopeDeg)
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
			const float Clearance = CurrentWorld == 1 && Site.Chunk.Type == ENagaraChunkType::TrapGround ? FMath::Max(FromPads, 1600.f) : FromPads;
			if (FVector2D::DistSquared(Site.Local, L) < FMath::Square(Clearance))
			{
				return false;
			}
		}
		// the trial's shrine stands 17.5 m behind its ring (AddMissionSiteMarkers): no tree in it or between it and the trail
		if (CurrentWorld == 1 && FromPads >= S.PadRadius && MissionSites.ContainsByPredicate([&L](const FNagaraMissionSite& M)
			{ return M.Kind == ENagaraMissionKind::ShrineTrial && FVector2D::DistSquared(M.Local, L) < FMath::Square(2600.f); }))
		{
			return false;
		}
		if (FromPads >= S.PadRadius && T.Sites.IsValidIndex(T.GoalSite))
		{
			const FVector2D GoalApproach = T.Sites[T.GoalSite].Local - FVector2D(1100.f, 0.f);
			if (FVector2D::DistSquared(GoalApproach, L) < FMath::Square(750.f))
			{
				return false;
			}
		}
		if (StoryRouteLocal.Num() >= 2)
		{
			const float RouteClear = (FromPads >= S.PadRadius) ? 1080.f : 260.f;
			const float RouteClearSq = FMath::Square(RouteClear);
			for (int32 k = 0; k + 1 < StoryRouteLocal.Num(); ++k)
			{
				const FVector2D A = StoryRouteLocal[k], B = StoryRouteLocal[k + 1];
				const FVector2D AB = B - A;
				const float Len2 = FVector2D::DotProduct(AB, AB);
				const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(L - A, AB) / Len2, 0.f, 1.f) : 0.f;
				if (FVector2D::DistSquared(L, A + AB * U) < RouteClearSq)
				{
					return false;
				}
			}
		}
		// the open worlds' trail network and its PLACEHOLDER clearings: trees well back, plants and stones off the tread
		if (NagaraTerrain::SampleTrailEdgeDistance(T, L) < ((FromPads >= S.PadRadius) ? 440.f : 120.f))
		{
			return false;
		}
		if (T.ScenicLandmarks.Num() > 0)
		{
			const float BranchClear = (FromPads >= S.PadRadius) ? 440.f : 220.f;
			const float BranchClearSq = FMath::Square(BranchClear);
			for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
			{
				for (int32 k = 0; k + 1 < Lm.Trail.Num(); ++k)
				{
					const FVector2D A = Lm.Trail[k], B = Lm.Trail[k + 1];
					const FVector2D AB = B - A;
					const float Len2 = FVector2D::DotProduct(AB, AB);
					const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(L - A, AB) / Len2, 0.f, 1.f) : 0.f;
					if (FVector2D::DistSquared(L, A + AB * U) < BranchClearSq)
					{
						return false;
					}
				}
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
	// a world look (NagaraWorlds) lies over the whole layout, its blend bands included, so a world reads as one place
	const FNagaraBiomeProfile Here = NagaraWorlds::ApplyLook(NagaraBiome::Profile(T.Biome), CurrentWorld);
	const FNagaraBiomeProfile Next = NagaraWorlds::ApplyLook(NagaraBiome::Profile(T.NextBiome.Get(T.Biome)), CurrentWorld);
	const FNagaraBiomeProfile Prev = NagaraWorlds::ApplyLook(NagaraBiome::Profile(T.PrevBiome.Get(T.Biome)), CurrentWorld);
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
		// Richly forest valley slopes and upper mountain ridges to skyline (dense even on upper peaks)
		const float B = NagaraTerrain::SampleBiomeBlend(T, L);
		if (!bHighland || B >= 0.5f)
		{
			return 1.f;
		}
		const float Clump = FMath::Clamp(0.58f + 1.45f * FMath::PerlinNoise2D(L / 6500.f + ClumpOff), 0.38f, 1.55f);
		const float Up = NagaraTerrain::SampleHeight(T, L) - ValleyHeight;
		return Clump * FMath::Lerp(1.0f, 0.78f, FMath::Clamp((Up - 2500.f) / 6000.f, 0.f, 1.f));
	};

	// trees: a jittered grid sweeping across valleys and mountain ridges up to the horizon
	int32 Trees = 0;
	const float MaxTrees = FMath::Max(FMath::Max(ForestTreesPerHectare, OpenTreesPerHectare) * 1.4f, 1.f);
	const float TreeCell = 10000.f / FMath::Sqrt(MaxTrees);
	// a closed layout's walls hide the far land, so its trees stop at ClosedTreeCullDistance instead of the horizon
	const float EffTreeCull = bClosedWorld ? ClosedTreeCullDistance : FMath::Max(TreeCullDistance, 95000.f);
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
				const float Density = FMath::Lerp(FMath::Lerp(Mix(L, &FNagaraBiomeProfile::OpenTrees), LocalForest, Wooded(L)), LocalForest * 1.35f, Band) * Share;
				const bool bWetlandTree = T.Biome == ENagaraBiome::Wetlands && FMath::Abs(NagaraTerrain::SampleBiomeBlend(T, L)) < 0.5f;
				if (Rng.FRand() * MaxTrees > Density || !Clear(L, S.PadRadius + 240.f, 380.f, bWetlandTree, 56.f) || (bClosedWorld && NearRimFormation(L)))
				{
					continue;
				}
				const FVector P = Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L));
				const float Height = Rng.FRandRange(840.f, 1340.f) * TreeHeightScale * MixRaw(L, &FNagaraBiomeProfile::TreeHeightScale);
				const float WidthScale = Rng.FRandRange(0.92f, 1.14f);
				AddModelByHeight(TreeMeshes[Rng.RandRange(0, TreeMeshes.Num() - 1)], P - FVector(0.f, 0.f, 45.f), Rng.FRandRange(0.f, 360.f), Height, true, EffTreeCull, WidthScale);
				if (bWetlandTree && RootMeshes.Num() > 0 && Rng.FRand() < WetlandRootChance)
				{
					AddModelScaled(PickMesh(RootMeshes, Rng), P - FVector(0.f, 0.f, 20.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(1.6f, 2.2f), true, WetlandRootCullDistance);
				}
				// the trunk blocks movement through an unseen post; the canopy does not
				const float Trunk = Rng.FRandRange(36.f, 64.f);
				AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 150.f), FVector(Trunk / 50.f, Trunk / 50.f, 3.4f)), true, false, false);
				++Trees;
			}
		}
	}

	// world 1 (texture pass phase 5): the tree canopy goes to the ground now, so the undergrowth below can follow the shade
	if (CurrentWorld == 1)
	{
		TArray<FVector> TreeSpots;
		for (const FBatch& B : Batches)
		{
			if (B.Mesh && TreeMeshes.Contains(B.Mesh))
			{
				for (const FTransform& X : B.Instances) { TreeSpots.Add(X.GetLocation()); }
			}
		}
		Terrain->SetCanopy(TreeSpots, CanopyReachCm);
	}

	// Keep Beat 2 Stone Bridge stone deck free of encroaching grass/plants across all scatter passes
	const FVector2D BridgeFwd2D = (StoryRouteLocal.Num() >= 3) ? (StoryRouteLocal[2] - StoryRouteLocal[1]).GetSafeNormal() : FVector2D(1.f, 0.f);
	const FVector2D BridgeSide2D(-BridgeFwd2D.Y, BridgeFwd2D.X);
	auto OnBridgeDeck = [&](const FVector2D& L)
	{
		if (StoryRouteLocal.Num() < 3) { return false; }
		const FVector2D Delta = L - StoryRouteLocal[2];
		return FMath::Abs(FVector2D::DotProduct(Delta, BridgeFwd2D)) < 1220.f
			&& FMath::Abs(FVector2D::DotProduct(Delta, BridgeSide2D)) < 480.f;
	};

	// Keep third-person gameplay / screenshot cameras unobstructed (clearing entrance & behind Start / Story beats)
	auto NearShotCamera = [&](const FVector2D& L)
	{
		if (T.Sites.IsValidIndex(T.StartSite) && FVector2D::DistSquared(L, T.Sites[T.StartSite].Local - FVector2D(360.f, 0.f)) < FMath::Square(300.f))
		{
			return true;
		}
		for (const FNagaraSite& Site : T.Sites)
		{
			if ((Site.Chunk.Type == ENagaraChunkType::Clearing || Site.Chunk.Type == ENagaraChunkType::TrapGround)
				&& FVector2D::DistSquared(L, Site.Local - FVector2D(1680.f, 0.f)) < FMath::Square(360.f))
			{
				return true;
			}
		}
		for (int32 b = 0; b < StoryRouteLocal.Num(); ++b)
		{
			const int32 Next = FMath::Min(b + 1, StoryRouteLocal.Num() - 1);
			const int32 Prev = FMath::Max(b - 1, 0);
			FVector2D Dir = (StoryRouteLocal[Next] - StoryRouteLocal[Prev]).GetSafeNormal();
			if (Dir.IsNearlyZero()) { Dir = FVector2D(1.f, 0.f); }
			if (FVector2D::DistSquared(L, StoryRouteLocal[b] - Dir * 480.f) < FMath::Square(320.f))
			{
				return true;
			}
		}
		return false;
	};

	// Low turf & wildflower subset (<50 cm bushes/flowers, excluding tall Elderberry shrubs near shrines/HUD/cameras)
	TArray<TObjectPtr<UStaticMesh>> LowMeadowMeshes;
	for (const TObjectPtr<UStaticMesh>& M : UndergrowthMeshes)
	{
		const FString N = M ? M->GetName() : FString();
		// round 8: world 1 drops every broad-leaf plant (Fern_01, Taro, Elderberry, lupin, archangel read as banana leaves); ferns, grass tufts and poppies stay
		const bool bWorld1Ok = N.Contains(TEXT("LadyFern")) || N.Contains(TEXT("WildGrass")) || N.Contains(TEXT("GrassClump"));
		if (M && !N.Contains(TEXT("Elderberry")) && !N.Contains(TEXT("Taro")) && (CurrentWorld != 1 || bWorld1Ok))
		{
			LowMeadowMeshes.Add(M);
		}
	}
	auto AddLowMeadowCluster = [&](const FVector& Pos, int32 Count, float Radius)
	{
		const TArray<TObjectPtr<UStaticMesh>>& Pool = LowMeadowMeshes.Num() > 0 ? LowMeadowMeshes : UndergrowthMeshes;
		UStaticMesh* Mesh = PickMesh(Pool, Rng);
		if (!Mesh) { return; }
		const FString MeshName = Mesh->GetName();
		const bool bFlower = MeshName.Contains(TEXT("Poppy")) || MeshName.Contains(TEXT("Lupin")) || MeshName.Contains(TEXT("YellowArchangel")) || MeshName.Contains(TEXT("RedLachenalia"));
		const bool bFern = MeshName.Contains(TEXT("Fern"));
		const float Tall = FMath::Max(float(Mesh->GetBoundingBox().GetSize().Z), 8.f);
		const float ClampSmall = FMath::Clamp(SmallPlantScale, 0.85f, 1.15f);
		const float CullDist = MeshName.StartsWith(TEXT("SM_Card_")) ? 3800.f : FMath::Max(UndergrowthCullDistance * 0.78f, 5200.f);
		const float Wide = float(FMath::Max(Mesh->GetBoundingBox().GetSize().X, Mesh->GetBoundingBox().GetSize().Y));
		const bool bSnap = OnTerrainGround(Pos);
		for (int32 i = 0; i < Count; ++i)
		{
			const float Ang = Rng.FRandRange(0.f, 2.f * PI);
			const float Dist = Radius * FMath::Sqrt(Rng.FRand());
			const float TargetH = bFlower ? Rng.FRandRange(30.f, 44.f) : (bFern ? Rng.FRandRange(34.f, 50.f) : Rng.FRandRange(30.f, 44.f));
			const float Scale = FMath::Clamp(TargetH / Tall, 0.30f, 1.95f) * ClampSmall;
			FVector At = Pos + FVector(FMath::Cos(Ang) * Dist, FMath::Sin(Ang) * Dist, -3.f);
			if (bSnap)
			{
				At.Z = GroundRestZ(At, Wide * Scale) - 3.f;
			}
			AddModelScaled(Mesh, At, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Scale, false, CullDist);
		}
	};

	// plants: dense grass carpets, shrubs & wildflowers growing right into clearings while trimming outer unused map border for <4s builds
	int32 Clumps = 0;
	const float EffPlantRichness = PlantRichness * FMath::Clamp(GrassDensityBoost * 0.48f, 1.1f, 1.9f);
	const float MaxPlants = FMath::Min(MaxPlantClumpsPerHectare, FMath::Max(FMath::Max(ForestUndergrowthPerHectare, OpenUndergrowthPerHectare) * EffPlantRichness, 1.f));
	const float PlantCell = 10000.f / FMath::Sqrt(MaxPlants);
	if (UndergrowthMeshes.Num() > 0)
	{
		for (float GX = 0.f; GX < T.SizeX; GX += PlantCell)
		{
			for (float GY = -T.SizeY * 0.42f; GY < T.SizeY * 0.42f; GY += PlantCell)
			{
				const FVector2D L(GX + Rng.FRandRange(0.f, PlantCell), GY + Rng.FRandRange(0.f, PlantCell));
				if (EdgeBand(L) > 0.25f || OnBridgeDeck(L) || NearShotCamera(L))
				{
					continue;
				}
				const float Density = EffPlantRichness * FMath::Lerp(Mix(L, &FNagaraBiomeProfile::OpenPlants), Mix(L, &FNagaraBiomeProfile::ForestPlants), Wooded(L));
				if (Rng.FRand() * MaxPlants > Density || NagaraTerrain::SampleWaterDepth(T, L) > 0.f || !Clear(L, 380.f, 90.f, false, 45.f))
				{
					continue;
				}
				AddPlantCluster(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Rng, Rng.RandRange(6, 9), Rng.FRandRange(165.f, 290.f));
				++Clumps;
			}
		}
	}

	// meadows: thick emerald flower and lush grass sweeps directly around valleys, hills, and clearings
	const float Hectares = T.SizeX * T.SizeY / 1e8f;
	const int32 WantMeadows = FMath::Clamp(FMath::RoundToInt(Hectares * MeadowsPerHectare * 1.15f), 22, 72);
	int32 Meadows = 0;
	for (int32 Try = 0; Try < WantMeadows * 6 && Meadows < WantMeadows && UndergrowthMeshes.Num() > 0; ++Try)
	{
		const FVector2D C(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-T.SizeY * 0.44f, T.SizeY * 0.44f));
		if (Wooded(C) > 0.72f || EdgeBand(C) > 0.25f || OnBridgeDeck(C) || NearShotCamera(C) || !Clear(C, 540.f, 150.f, false, 42.f))
		{
			continue;
		}
		const float Radius = Rng.FRandRange(620.f, 1080.f);
		const int32 Patches = Rng.RandRange(10, 14);
		for (int32 k = 0; k < Patches; ++k)
		{
			const float Angle = Rng.FRandRange(0.f, 2.f * PI);
			const FVector2D L = C + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius * FMath::Sqrt(Rng.FRand());
			if (!OnBridgeDeck(L) && !NearShotCamera(L) && Clear(L, 340.f, 90.f, false, 45.f))
			{
				AddPlantCluster(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Rng, Rng.RandRange(7, 11), Rng.FRandRange(175.f, 305.f));
			}
		}
		++Meadows;
	}
	// Guarantee thick low grass & multi-color wildflower carpets right into clearings & Start while keeping camera/HUD clear
	if (UndergrowthMeshes.Num() > 0)
	{
		for (const FNagaraSite& Site : T.Sites)
		{
			const ENagaraChunkType SType = Site.Chunk.Type;
			if (SType != ENagaraChunkType::Start && SType != ENagaraChunkType::Clearing && SType != ENagaraChunkType::TrapGround && SType != ENagaraChunkType::Camp)
			{
				continue;
			}
			const int32 RingClusters = (SType == ENagaraChunkType::Start) ? 56 : 52;
			for (int32 k = 0; k < RingClusters; ++k)
			{
				const float Ang = (2.f * PI * k) / RingClusters + Rng.FRandRange(-0.22f, 0.22f);
				const float Rad = (k % 3 == 0) ? Rng.FRandRange(180.f, 520.f) : Rng.FRandRange(520.f, 2150.f);
				const FVector2D L = Site.Local + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * Rad;
				if (!OnBridgeDeck(L) && !NearShotCamera(L) && NagaraTerrain::SampleWaterDepth(T, L) <= 0.f && NagaraTerrain::SlopeDegAt(T, L) <= 44.f)
				{
					AddLowMeadowCluster(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Rng.RandRange(8, 12), Rng.FRandRange(165.f, 285.f));
				}
			}
		}
	}

	// path-verge grass & flower borders + rocky canyon pass cliff/scree lining along carved routes and scenic trails
	if (T.CarvedRoute.Num() >= 2)
	{
		AddHandcraftedWalkway(T.CarvedRoute, 470.f, 101, true);
		AddCathedralColonnade(T.CarvedRoute, 201);
		AddPathVergeFoliage(T.CarvedRoute, T.CarvedHalfWidth > 0.f ? T.CarvedHalfWidth : 260.f, 101);
		AddMountainPassDressing(T.CarvedRoute, T.CarvedHalfWidth > 0.f ? T.CarvedHalfWidth : 260.f, 199);
	}
	for (int32 li = 0; li < T.ScenicLandmarks.Num(); ++li)
	{
		AddHandcraftedWalkway(T.ScenicLandmarks[li].Trail, 510.f, 401 + li * 37, false);
		if (T.CarvedRoute.Num() == 0)
		{
			AddCathedralColonnade(T.ScenicLandmarks[li].Trail, 501 + li * 41);
		}
		AddPathVergeFoliage(T.ScenicLandmarks[li].Trail, 190.f, 307 + li * 73);
		// a world with missions marks its trails with rock clusters at bends and forks instead of this lining
		if (MissionSites.Num() == 0)
		{
			AddMountainPassDressing(T.ScenicLandmarks[li].Trail, 190.f, 419 + li * 53);
		}
	}
	if (MissionSites.Num() > 0)
	{
		AddTrailRockClusters(T);
		AddMissionSiteMarkers(T);
		ANagaraSideMission::SpawnAll(this);   // the playable side missions (NagaraSideMission.cpp)
	}
	// Clothe steep mountain slopes across BOTH Story mode and Open World in sculpted cliffs & scree boulders
	ScatterSlopeCliffsAndBoulders(T, Rng);

	// Handcrafted stratified mossy cliff faces along steep hills & ancient cathedral tree pillars across Open World valleys
	if (T.CarvedRoute.Num() == 0)
	{
		// Precompute landmark bounds quickly instead of nested polyline loops inside try-loops
		auto FarFromScenicTrails = [&](const FVector2D& Pt, float MinDist) -> bool
		{
			const float MinSq = MinDist * MinDist;
			if (NagaraTerrain::SampleTrailEdgeDistance(T, Pt) < MinDist)
			{
				return false;
			}
			for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
			{
				if (FVector2D::DistSquared(Pt, Lm.Point) < MinSq)
				{
					return false;
				}
				const int32 Step = FMath::Max(1, Lm.Trail.Num() / 8);
				for (int32 ti = 0; ti < Lm.Trail.Num(); ti += Step)
				{
					if (FVector2D::DistSquared(Pt, Lm.Trail[ti]) < MinSq)
					{
						return false;
					}
				}
			}
			return true;
		};

		if (StratifiedCliffMeshes.Num() > 0)
		{
			const int32 WantCliffs = FMath::Clamp(FMath::RoundToInt(Hectares * 0.45f), 14, 24);
			int32 Cliffs = 0;
			for (int32 Try = 0; Try < WantCliffs * 8 && Cliffs < WantCliffs; ++Try)
			{
				const FVector2D L(Rng.FRandRange(1200.f, T.SizeX - 1200.f), Rng.FRandRange(-T.SizeY * 0.45f, T.SizeY * 0.45f));
				const float Slope = NagaraTerrain::SlopeDegAt(T, L);
				if (Slope < 19.f || Slope > 43.f || EdgeBand(L) > 0.f || !Clear(L, S.PadRadius + 620.f, 520.f) || !FarFromScenicTrails(L, 620.f))
				{
					continue;
				}
				const float Zx = NagaraTerrain::SampleHeight(T, L + FVector2D(150.f, 0.f)) - NagaraTerrain::SampleHeight(T, L - FVector2D(150.f, 0.f));
				const float Zy = NagaraTerrain::SampleHeight(T, L + FVector2D(0.f, 150.f)) - NagaraTerrain::SampleHeight(T, L - FVector2D(0.f, 150.f));
				const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Zy, -Zx)) + 90.f + Rng.FRandRange(-18.f, 18.f);
				AddStratifiedCliffWall(Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)), Yaw, Rng.FRandRange(1.05f, 1.48f), Rng);
				++Cliffs;
			}
		}

		// Populate Open World valleys heavily with buttressed cathedral trunks + lacy Fab foliage canopies blocking open sky
		if (CathedralTrunkMeshes.Num() > 0)
		{
			const int32 WantTrunks = FMath::Clamp(FMath::RoundToInt(Hectares * 1.15f), 75, 145);
			int32 Trunks = 0;
			for (int32 Try = 0; Try < WantTrunks * 5 && Trunks < WantTrunks; ++Try)
			{
				const FVector2D L(Rng.FRandRange(1100.f, T.SizeX - 1100.f), Rng.FRandRange(-T.SizeY * 0.46f, T.SizeY * 0.46f));
				if (EdgeBand(L) > 0.f || !Clear(L, S.PadRadius + 420.f, 380.f) || !FarFromScenicTrails(L, 480.f))
				{
					continue;
				}
				const FVector W = Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L));
				UStaticMesh* Trunk = PickMesh(CathedralTrunkMeshes, Rng);
				const float Scale = Rng.FRandRange(1.05f, 1.52f);
				AddShape(Trunk, nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(), W - FVector(0.f, 0.f, 22.f), FVector(Scale)), false, true, true, 24000.f);
				AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, W + FVector(0.f, 0.f, 260.f), FVector(1.55f * Scale, 1.55f * Scale, 5.2f)), true, false, false);
				++Trunks;
			}
		}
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
	AddKarstSpiresAndLogs(T, Rng);
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN v2 forest: %d trees, %d plant clumps, %d meadows, %d stone groups over %.0f ha"), Trees, Clumps, Meadows, Stones, Hectares);
}

void ANagaraMapGenerator::AddKarstSpiresAndLogs(const FNagaraTerrain& T, FRandomStream& Rng)
{
	const float PadBlockSq = FMath::Square(T.Spec.PadRadius + 850.f);
	auto AwayFromSitesAndRoutes = [&](const FVector2D& L, float RouteDist)
	{
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::DistSquared(Site.Local, L) < PadBlockSq)
			{
				return false;
			}
		}
		if (NagaraTerrain::SampleTrailEdgeDistance(T, L) < RouteDist)
		{
			return false;
		}
		const float RouteSq = RouteDist * RouteDist;
		for (int32 k = 0; k + 1 < StoryRouteLocal.Num(); ++k)
		{
			const FVector2D A = StoryRouteLocal[k], B = StoryRouteLocal[k + 1];
			const FVector2D AB = B - A;
			const float Len2 = FVector2D::DotProduct(AB, AB);
			const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(L - A, AB) / Len2, 0.f, 1.f) : 0.f;
			if (FVector2D::DistSquared(L, A + AB * U) < RouteSq)
			{
				return false;
			}
		}
		for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
		{
			for (int32 k = 0; k + 1 < Lm.Trail.Num(); ++k)
			{
				const FVector2D A = Lm.Trail[k], B = Lm.Trail[k + 1];
				const FVector2D AB = B - A;
				const float Len2 = FVector2D::DotProduct(AB, AB);
				const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(L - A, AB) / Len2, 0.f, 1.f) : 0.f;
				if (FVector2D::DistSquared(L, A + AB * U) < RouteSq)
				{
					return false;
				}
			}
		}
		return true;
	};

	// Electric Dreams karst spires jutting out above valley canopy & outer gorge rims
	if (KarstSpireMeshes.Num() > 0)
	{
		int32 Placed = 0;
		for (int32 Try = 0; Try < 70 && Placed < 12; ++Try)
		{
			const FVector2D L(Rng.FRandRange(2200.f, T.SizeX - 2200.f), Rng.FRandRange(-T.SizeY * 0.44f, T.SizeY * 0.44f));
			if (NagaraTerrain::SlopeDegAt(T, L) < 16.f || NagaraTerrain::SampleWaterDepth(T, L) > 0.f || !AwayFromSitesAndRoutes(L, 950.f))
			{
				continue;
			}
			const FVector W = Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L));
			AddModelScaled(PickMesh(KarstSpireMeshes, Rng), W - FVector(0, 0, 260.f),
				FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(1.0f, 1.55f), true, 55000.f);
			++Placed;
		}
	}
	// Undercut cliff overhangs with hanging vines on steep canyon walls
	if (OverhangMeshes.Num() > 0)
	{
		int32 Placed = 0;
		for (int32 Try = 0; Try < 50 && Placed < 6; ++Try)
		{
			const FVector2D L(Rng.FRandRange(2000.f, T.SizeX - 2000.f), Rng.FRandRange(-T.SizeY * 0.42f, T.SizeY * 0.42f));
			const float Slope = NagaraTerrain::SlopeDegAt(T, L);
			if (Slope < 22.f || Slope > 43.f || NagaraTerrain::SampleWaterDepth(T, L) > 0.f || !AwayFromSitesAndRoutes(L, 750.f))
			{
				continue;
			}
			const float Zx = NagaraTerrain::SampleHeight(T, L + FVector2D(150.f, 0.f)) - NagaraTerrain::SampleHeight(T, L - FVector2D(150.f, 0.f));
			const float Zy = NagaraTerrain::SampleHeight(T, L + FVector2D(0.f, 150.f)) - NagaraTerrain::SampleHeight(T, L - FVector2D(0.f, 150.f));
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Zy, -Zx)) + 90.f;
			const FVector OverW = Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)) - FVector(0, 0, 120.f);
			AddModelScaled(PickMesh(OverhangMeshes, Rng), OverW, FRotator(0.f, Yaw, 0.f), Rng.FRandRange(1.0f, 1.35f), true, 26000.f);
			if (HangingVineMeshes.Num() > 0)
			{
				const FVector FwdV = FRotator(0.f, Yaw - 90.f, 0.f).Vector();
				const FVector RightV(-FwdV.Y, FwdV.X, 0.f);
				for (int32 v = 0; v < 2; ++v)
				{
					AddShape(PickMesh(HangingVineMeshes, Rng), nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(),
						OverW + FVector(0, 0, 360.f) + FwdV * Rng.FRandRange(120.f, 260.f) + RightV * Rng.FRandRange(-220.f, 220.f),
						FVector(Rng.FRandRange(0.95f, 1.45f))), false, true, false, 24000.f);
				}
			}
			++Placed;
		}
	}
	// Remove floating standalone air vines; vines belong anchored directly below solid OverhangMeshes only (line 3497)
	// Mossy fallen logs near stream banks & forest trail edges
	if (FallenLogMeshes.Num() > 0)
	{
		int32 Placed = 0;
		for (int32 Try = 0; Try < 80 && Placed < 14; ++Try)
		{
			const FVector2D L(Rng.FRandRange(1200.f, T.SizeX - 1200.f), Rng.FRandRange(-T.SizeY * 0.42f, T.SizeY * 0.42f));
			const float Depth = NagaraTerrain::SampleWaterDepth(T, L);
			if (Depth > 28.f || NagaraTerrain::SlopeDegAt(T, L) > 22.f || !AwayFromSitesAndRoutes(L, 420.f))
			{
				continue;
			}
			const bool NearWater = NagaraTerrain::SampleWaterDepth(T, L + FVector2D(280.f, 0.f)) > 5.f
				|| NagaraTerrain::SampleWaterDepth(T, L - FVector2D(280.f, 0.f)) > 5.f
				|| NagaraTerrain::SampleWaterDepth(T, L + FVector2D(0.f, 280.f)) > 5.f;
			if (!NearWater && Rng.FRand() > 0.35f)
			{
				continue;
			}
			AddModelScaled(PickMesh(FallenLogMeshes, Rng), Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)) - FVector(0, 0, 10.f),
				FRotator(Rng.FRandRange(-5.f, 5.f), Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(0.85f, 1.25f), true, 16000.f);
			++Placed;
		}
	}
	// round 10: rocks and ferns along the river banks (the Loop1_Ford camera): walk each river course, find the bank on both sides and
	// set two or three half-buried rocks and a fern clump there, so the waterline is not a bare edge
	FRandomStream BankRng(Layout.Seed * 19 + 11);   // round 10b: its own stream, so the bank dressing does not move the later scatter
	if (RockMeshes.Num() > 0 && CurrentWorld == 1)
	{
		int32 BankRocks = 0;
		for (const FNagaraWaterBody& Body : T.Water)
		{
			if (Body.bLake) { continue; }
			for (int32 c = 2; c + 2 < Body.Course.Num() && BankRocks < 150; c += 4)
			{
				const FVector2D Tangent = (Body.Course[c + 1] - Body.Course[c - 1]).GetSafeNormal();
				const FVector2D Normal(-Tangent.Y, Tangent.X);
				for (float Sgn : { -1.f, 1.f })
				{
					if (BankRng.FRand() > 0.6f) { continue; }
					for (float D = 80.f; D < 1500.f; D += 50.f)
					{
						const FVector2D Bank = Body.Course[c] + Normal * (Sgn * D);
						if (NagaraTerrain::SampleWaterDepth(T, Bank) > 0.f) { continue; }
						if (NagaraTerrain::SlopeDegAt(T, Bank) > 35.f || !AwayFromSitesAndRoutes(Bank, 300.f)) { break; }
						for (int32 r = 0, N = BankRng.RandRange(2, 3); r < N; ++r)
						{
							const FVector2D At = Bank + FVector2D(BankRng.FRandRange(-130.f, 130.f), BankRng.FRandRange(-130.f, 130.f));
							UStaticMesh* Rock = PickMesh(RockMeshes, Rng);
							const float Big = FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f);
							AddModelScaled(Rock, Terrain->ToWorld(At, NagaraTerrain::SampleHeight(T, At)) - FVector(0.f, 0.f, 12.f), FRotator(0.f, BankRng.FRandRange(0.f, 360.f), 0.f), BankRng.FRandRange(45.f, 120.f) / Big, true, 6500.f);
							++BankRocks;
						}
						if (UndergrowthMeshes.Num() > 0) { AddPlantCluster(Terrain->ToWorld(Bank, NagaraTerrain::SampleHeight(T, Bank)), BankRng, BankRng.RandRange(5, 8), 140.f, true); }
						break;
					}
				}
			}
		}
		// round 10b: the Loop1_Ford camera stands where the check wades (the first crossing with 15-55 cm of water, else a river course point);
		// ring that spot with shore rocks and fern clumps 2.5-9 m out, so the frame has a bank and boulders
		{
			FVector2D Wade(0.f, 0.f);
			bool bWade = false;
			for (const FVector2D& C : T.Crossings) { const float D = NagaraTerrain::SampleWaterDepth(T, C); if (D > 15.f && D < 55.f) { Wade = C; bWade = true; break; } }
			for (int32 w = 0; w < T.Water.Num() && !bWade; ++w)
			{
				for (const FVector2D& C : T.Water[w].Course) { const float D = NagaraTerrain::SampleWaterDepth(T, C); if (!T.Water[w].bLake && D > 15.f && D < 55.f) { Wade = C; bWade = true; break; } }
			}
			int32 FordRocks = 0;
			for (int32 k = 0; bWade && k < 160 && FordRocks < 22; ++k)
			{
				const float Ang = BankRng.FRandRange(0.f, 2.f * PI), Dist = BankRng.FRandRange(250.f, 900.f);
				const FVector2D P2 = Wade + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * Dist;
				// shore: dry here, water within 1.5 m toward the wade point
				if (NagaraTerrain::SampleWaterDepth(T, P2) > 0.f || NagaraTerrain::SampleWaterDepth(T, P2 + (Wade - P2).GetSafeNormal() * 150.f) <= 0.f || NagaraTerrain::SlopeDegAt(T, P2) > 40.f) { continue; }
				UStaticMesh* Rock = PickMesh(RockMeshes, Rng);
				const float Big = FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f);
				AddModelScaled(Rock, Terrain->ToWorld(P2, NagaraTerrain::SampleHeight(T, P2)) - FVector(0.f, 0.f, 15.f), FRotator(0.f, BankRng.FRandRange(0.f, 360.f), 0.f), BankRng.FRandRange(70.f, 190.f) / Big, true, 6500.f);
				if (UndergrowthMeshes.Num() > 0) { AddPlantCluster(Terrain->ToWorld(P2, NagaraTerrain::SampleHeight(T, P2)), BankRng, BankRng.RandRange(5, 8), 110.f, true); }
				++FordRocks;
			}
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BANK ford ring: %d rocks round the wade point (found %d)"), FordRocks, bWade ? 1 : 0);
		}
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BANK %d bank rocks"), BankRocks);
	}
	// Mid-story broad-leafed jungle canopy clusters filling space between cathedral trunks and ground ferns
	if (JungleCanopyMeshes.Num() > 0)
	{
		int32 Placed = 0;
		for (int32 Try = 0; Try < 120 && Placed < 32; ++Try)
		{
			const FVector2D L(Rng.FRandRange(1000.f, T.SizeX - 1000.f), Rng.FRandRange(-T.SizeY * 0.43f, T.SizeY * 0.43f));
			if (NagaraTerrain::SlopeDegAt(T, L) > 28.f || NagaraTerrain::SampleWaterDepth(T, L) > 0.f || !AwayFromSitesAndRoutes(L, 440.f))
			{
				continue;
			}
			AddShape(PickMesh(JungleCanopyMeshes, Rng), nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(),
				Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)) - FVector(0, 0, 16.f), FVector(Rng.FRandRange(0.85f, 1.3f))),
				false, true, true, 14000.f);
			++Placed;
		}
	}
}

void ANagaraMapGenerator::AddWaterfallFeature(const FVector& LipWorld, const FVector& PoolWorld, const FVector2D& FlowDir2D, float FallWidth, float DropHeight, FRandomStream& Rng)
{
	FVector2D Dir = FlowDir2D.IsNearlyZero() ? FVector2D(1.f, 0.f) : FlowDir2D.GetSafeNormal();
	const float OutYaw = FRotator(FVector(Dir.X, Dir.Y, 0.f).Rotation()).Yaw;
	const FVector Side(-Dir.Y, Dir.X, 0.f);
	const FVector Fwd(Dir.X, Dir.Y, 0.f);
	const bool bTallCascade = DropHeight > 1500.f && Terrain && Terrain->GetTerrain().Spec.Plan.IsSet();

	// 1. Sculpt tiered stratified mossy cliff shelves & solid boulders framing the cascade gorge
	if (StratifiedCliffMeshes.Num() > 0)
	{
		const float CliffWallYaw = OutYaw + 90.f;
		AddStratifiedCliffWall(FVector(LipWorld.X, LipWorld.Y, PoolWorld.Z - 40.f) - Fwd * 220.f, CliffWallYaw, FMath::Clamp(DropHeight / 520.f, 1.05f, 1.75f), Rng);
		for (float Sgn : { -1.f, 1.f })
		{
			const FVector SideBase = FVector(LipWorld.X, LipWorld.Y, PoolWorld.Z - 50.f)
				+ Side * (Sgn * (FallWidth * 0.62f + 260.f)) - Fwd * 60.f;
			AddStratifiedCliffWall(SideBase, CliffWallYaw + Sgn * 32.f, FMath::Clamp(DropHeight / 580.f, 0.95f, 1.55f), Rng);
		}
	}
	const TArray<TObjectPtr<UStaticMesh>>& CliffSrc = StratifiedCliffMeshes.Num() > 0 ? StratifiedCliffMeshes : CliffMeshes;
	if (CliffSrc.Num() > 0)
	{
		const float HalfWall = FMath::Max(FallWidth * 0.65f, 440.f);
		for (int32 r = 0; r < 5; ++r)
		{
			UStaticMesh* Massif = PickMesh(CliffSrc, Rng);
			const FBox Box = Massif->GetBoundingBox();
			const FVector Size = Box.GetSize();
			const float TSpan = (float(r) - 2.f) / 2.f; // -1..+1 across fall width + flanks
			const float NeedH = DropHeight + (FMath::Abs(TSpan) < 0.6f ? 420.f : 280.f);
			const float NeedW = FallWidth * (bTallCascade ? 0.70f : 1.10f);
			const FVector MassifScale(
				FMath::Clamp(NeedW / FMath::Max(float(Size.X), 100.f), 1.4f, 8.5f),
				FMath::Clamp(NeedW / FMath::Max(float(Size.Y), 100.f), 1.4f, 8.5f),
				FMath::Clamp(NeedH / FMath::Max(float(Size.Z), 100.f), 1.6f, 9.5f));
			const FVector MassifPos = FVector(LipWorld.X, LipWorld.Y, PoolWorld.Z - 220.f)
				- Fwd * (Rng.FRandRange(140.f, 300.f) + (bTallCascade ? 240.f : 0.f)) + Side * (TSpan * HalfWall);
			AddShape(Massif, nullptr, FTransform(FRotator(0.f, OutYaw + Rng.FRandRange(-28.f, 28.f), 0.f).Quaternion(), MassifPos, MassifScale), true, true, true);
		}
		// Overhanging rocky crest stone + side wing cliffs so waterfall edges never show open sky behind water sheet
		UStaticMesh* Cap = PickMesh(CliffSrc, Rng);
		const FBox CapBox = Cap->GetBoundingBox();
		const FVector CapSize = CapBox.GetSize();
		const FVector CapScale(
			FMath::Clamp((FallWidth * 1.35f) / FMath::Max(float(CapSize.X), 100.f), 1.6f, 8.0f),
			FMath::Clamp((FallWidth * 0.85f) / FMath::Max(float(CapSize.Y), 100.f), 1.4f, 6.5f),
			FMath::Clamp(310.f / FMath::Max(float(CapSize.Z), 100.f), 1.2f, 4.0f));
		AddShape(Cap, nullptr, FTransform(FRotator(0.f, OutYaw + 10.f, 0.f).Quaternion(), LipWorld - Fwd * 100.f - FVector(0.f, 0.f, 45.f), CapScale), true, true, true);
	}

	// 2. Boulders framing waterfall crest & splash bank, embedded firmly (no FLOAT)
	for (int32 b = 0; b < 6 && RockMeshes.Num() > 0; ++b)
	{
		UStaticMesh* Rock = PickMesh(RockMeshes, Rng);
		const float Sgn = (b % 2 == 0) ? 1.f : -1.f;
		const float Tier = b / 2;
		const float Along = (Tier < 1.f) ? -40.f : (Tier < 2.f ? 220.f : 480.f);
		const float Lat = Sgn * (FallWidth * 0.46f + Rng.FRandRange(40.f, 240.f));
		const FVector RockBase = FVector(LipWorld.X, LipWorld.Y, PoolWorld.Z - 45.f) + Fwd * Along + Side * Lat;
		AddModelScaled(Rock, RockBase, FRotator(Rng.FRandRange(-8.f, 8.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-8.f, 8.f)),
			Rng.FRandRange(1.25f, 2.2f), true, 18000.f);
	}

	// 3. Animated cascading water sheet (plus parallel twin side stream on tall falls like reference gorge)
	const FVector ChuteBase(LipWorld.X, LipWorld.Y, PoolWorld.Z - 18.f);
	if (WaterfallChuteMesh)
	{
		// Chute mesh overhang flows along local +Y; rotating by (OutYaw - 90) aims local +Y along FlowDir
		const FRotator ChuteRot(0.f, OutYaw - 90.f, 0.f);
		const float PlungeRun = FMath::Max(FVector2D::Distance(FVector2D(LipWorld.X, LipWorld.Y), FVector2D(PoolWorld.X, PoolWorld.Y)), 360.f);
		const float WaterOffset = bTallCascade ? 300.f : 20.f;
		// The mesh's bottom is 45 cm forward of its top. Size the tall chute from the shelf to the plunge pool.
		const float ChuteRun = bTallCascade ? (PlungeRun - WaterOffset) / 45.f : PlungeRun / 45.f;
		const FVector ChuteScale(FallWidth / 100.f, FMath::Clamp(ChuteRun, 3.8f, bTallCascade ? 30.f : 12.f),
			(DropHeight + 65.f) / 100.f);
		UMaterialInstanceDynamic* CascadeMaterial = nullptr;
		if (bTallCascade && WaterfallChuteMesh->GetMaterial(0))
		{
			CascadeMaterial = UMaterialInstanceDynamic::Create(WaterfallChuteMesh->GetMaterial(0), this);
			CascadeMaterial->SetVectorParameterValue(TEXT("WaterColor"), FLinearColor(0.03f, 0.15f, 0.19f));
			CascadeMaterial->SetVectorParameterValue(TEXT("FoamColor"), FLinearColor(0.36f, 0.53f, 0.57f));
		}
		AddShape(WaterfallChuteMesh, CascadeMaterial, FTransform(ChuteRot.Quaternion(), ChuteBase + Fwd * WaterOffset, ChuteScale), false, true, false, bTallCascade ? 46000.f : 32000.f);
		if (DropHeight >= 550.f)
		{
			const FVector TwinScale(ChuteScale.X * 0.42f, ChuteScale.Y * 0.92f, ChuteScale.Z * 0.92f);
			AddShape(WaterfallChuteMesh, CascadeMaterial, FTransform(ChuteRot.Quaternion(), ChuteBase + Fwd * (WaterOffset - 10.f) + Side * (FallWidth * 0.60f), TwinScale), false, true, false, bTallCascade ? 42000.f : 28000.f);
		}
	}
	else if (WaterMat)
	{
		AddShape(CubeMesh, WaterMat, FTransform(FRotator(72.f, OutYaw, 0.f).Quaternion(),
			FVector((LipWorld.X + PoolWorld.X) * 0.5f, (LipWorld.Y + PoolWorld.Y) * 0.5f, PoolWorld.Z + DropHeight * 0.45f),
			FVector(DropHeight / 100.f, FallWidth / 100.f, 0.25f)), false, true, false, 32000.f);
	}

	// 4. Turbulent swirling splash foam rings at plunge base
	const FVector PlungeAt = PoolWorld + FVector(0.f, 0.f, 5.f);
	if (WaterfallFoamMesh)
	{
		const float RingRad = FMath::Max(FallWidth * 0.48f, 320.f) / 100.f;
		AddShape(WaterfallFoamMesh, nullptr, FTransform(FRotator(0.f, OutYaw, 0.f).Quaternion(), PlungeAt + Fwd * 80.f, FVector(RingRad, RingRad, 1.f)), false, true, false, 24000.f);
		AddShape(WaterfallFoamMesh, nullptr, FTransform(FRotator(0.f, OutYaw + 115.f, 0.f).Quaternion(), PlungeAt + Fwd * 180.f + FVector(0.f, 0.f, -1.5f), FVector(RingRad * 1.38f, RingRad * 1.38f, 1.f)), false, true, false, 24000.f);
	}
	AddLight(PlungeAt + Fwd * 160.f + FVector(0.f, 0.f, 180.f), 1100.f, FLinearColor(0.58f, 0.90f, 1.0f), 1300.f);
	if (bTallCascade)
	{
		ULocalFogVolumeComponent* Spray = NewObject<ULocalFogVolumeComponent>(this);
		Spray->SetupAttachment(RootComponent);
		Spray->RadialFogExtinction = 0.60f;
		Spray->HeightFogExtinction = 0.12f;
		Spray->FogAlbedo = FLinearColor(0.68f, 0.82f, 0.86f);
		Spray->SetWorldLocation(PlungeAt - Fwd * 220.f + FVector(0.f, 0.f, 150.f));
		Spray->SetWorldScale3D(FVector(1.65f));
		Spray->RegisterComponent();
	}

	// 5. Lush riverbank ferns, tall grass & blue lupin framing the plunge shore
	if (UndergrowthMeshes.Num() > 0)
	{
		for (int32 f = 0; f < 10; ++f)
		{
			const float SideSign = (f % 2 == 0) ? 1.f : -1.f;
			const float BankDist = FallWidth * 0.58f + Rng.FRandRange(60.f, 420.f);
			const float Ahead = Rng.FRandRange(180.f, 920.f);
			const FVector BankPos = FVector(PoolWorld.X, PoolWorld.Y, PoolWorld.Z + 12.f) + Fwd * Ahead + Side * (SideSign * BankDist);
			AddPlantCluster(BankPos, Rng, Rng.RandRange(4, 7), Rng.FRandRange(90.f, 170.f));
		}
	}
}

void ANagaraMapGenerator::AddPathVergeFoliage(const TArray<FVector2D>& Route, float HalfWidth, int32 SeedOffset)
{
	if (!Terrain || Route.Num() < 2 || UndergrowthMeshes.Num() == 0)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	FRandomStream Rng(T.Seed * 353 + T.Level * 67 + SeedOffset);
	for (int32 i = 0; i + 1 < Route.Num(); ++i)
	{
		const FVector2D A = Route[i], B = Route[i + 1];
		const FVector2D Seg = B - A;
		const float SegLen = Seg.Size();
		if (SegLen < 50.f)
		{
			continue;
		}
		const FVector2D Dir = Seg / SegLen;
		const FVector2D Perp(-Dir.Y, Dir.X);
		const float Step = 220.f;
		for (float D = 0.f; D < SegLen; D += Step)
		{
			const FVector2D Center = A + Dir * (D + Rng.FRandRange(0.f, Step * 0.55f));
			for (float SideSign : { -1.f, 1.f })
			{
				if (Rng.FRand() < 0.14f)
				{
					continue;
				}
				const FVector2D P2 = Center + Perp * (SideSign * (HalfWidth + Rng.FRandRange(22.f, 240.f)));
				if (NagaraTerrain::SampleWaterDepth(T, P2) > 0.f || NagaraTerrain::SlopeDegAt(T, P2) > 52.f)
				{
					continue;
				}
				if (bStoryMode && StoryRouteLocal.Num() >= 3)
				{
					const FVector2D B2 = StoryRouteLocal[2];
					const FVector2D BFwd = (B2 - StoryRouteLocal[1]).GetSafeNormal();
					const FVector2D BSide(-BFwd.Y, BFwd.X);
					const FVector2D DeltaB = P2 - B2;
					if (FMath::Abs(FVector2D::DotProduct(DeltaB, BFwd)) < 1220.f && FMath::Abs(FVector2D::DotProduct(DeltaB, BSide)) < 480.f)
					{
						continue;
					}
				}
				const FVector WorldP = Terrain->ToWorld(P2, NagaraTerrain::SampleHeight(T, P2));
				AddPlantCluster(WorldP, Rng, Rng.RandRange(5, 8), Rng.FRandRange(85.f, 175.f));
			}
		}
	}
}

void ANagaraMapGenerator::AddMountainPassDressing(const TArray<FVector2D>& Route, float HalfWidth, int32 SeedOffset)
{
	if (!Terrain || Route.Num() < 2)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	FRandomStream Rng(T.Seed * 613 + T.Level * 89 + SeedOffset);
	const bool bIsStoryRoute = bStoryMode && StoryRouteLocal.Num() >= 6 && Route.Num() == StoryRouteLocal.Num();
	const FVector2D GorgeMid2D = bIsStoryRoute ? FMath::Lerp(StoryRouteLocal[1], StoryRouteLocal[2], 0.44f) : FVector2D::ZeroVector;
	const TArray<TObjectPtr<UStaticMesh>>& WallMeshes = StratifiedCliffMeshes.Num() > 0 ? StratifiedCliffMeshes : CliffMeshes;
	const TArray<TObjectPtr<UStaticMesh>>& ScreeMeshes = RockMeshes.Num() > 0 ? RockMeshes : PebbleMeshes;

	const FVector2D GateMouth2D = bIsStoryRoute ? (StoryRouteLocal[0] + (StoryRouteLocal[1] - StoryRouteLocal[0]).GetSafeNormal() * 750.f) : FVector2D::ZeroVector;
	const FVector2D OverlookCam2D = bIsStoryRoute ? (StoryRouteLocal[4] - (StoryRouteLocal[5] - StoryRouteLocal[3]).GetSafeNormal() * 480.f) : FVector2D::ZeroVector;

	auto NearProtectedHubOrBridge = [&](const FVector2D& Pt)
	{
		if (bIsStoryRoute)
		{
			for (int32 b = 0; b < StoryRouteLocal.Num(); ++b)
			{
				const float ClearR = (b == 4) ? 1850.f : ((b == 2) ? 1450.f : 1350.f); // Open Beat 4 overlook valley vista + keep hubs/bridge clear
				if (FVector2D::DistSquared(Pt, StoryRouteLocal[b]) < ClearR * ClearR)
				{
					return true;
				}
			}
			if (FVector2D::DistSquared(Pt, GorgeMid2D) < 540.f * 540.f
				|| FVector2D::DistSquared(Pt, GateMouth2D) < 980.f * 980.f
				|| FVector2D::DistSquared(Pt, OverlookCam2D) < 1150.f * 1150.f)
			{
				return true;
			}
		}
		else
		{
			for (const FNagaraSite& Site : T.Sites)
			{
				if (FVector2D::DistSquared(Pt, Site.Local) < FMath::Square(T.Spec.PadRadius * 0.85f))
				{
					return true;
				}
			}
		}
		return false;
	};

	auto PlaceSizedRockWall = [&](UStaticMesh* Mesh, const FVector& FootPoint, const FVector2D& Inward2D, float TargetW, float TargetD, float TargetH, FRandomStream& LRng)
	{
		if (!Mesh)
		{
			return;
		}
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Size = Box.GetSize().ComponentMax(FVector(10.f));
		const bool bAlignXAlongWall = Size.X >= Size.Y;
		const float ModelW = bAlignXAlongWall ? Size.X : Size.Y;
		const float ModelD = bAlignXAlongWall ? Size.Y : Size.X;
		const float SAlong = FMath::Clamp(TargetW / ModelW, 0.35f, 4.2f);
		const float SDepth = FMath::Clamp(TargetD / ModelD, 0.35f, 3.2f);
		const float SZ = FMath::Clamp(TargetH / Size.Z, 0.35f, 4.5f);
		const FVector Scale = bAlignXAlongWall ? FVector(SAlong, SDepth, SZ) : FVector(SDepth, SAlong, SZ);
		const float BaseYaw = FVector(Inward2D.X, Inward2D.Y, 0.f).Rotation().Yaw + (bAlignXAlongWall ? 90.f : 0.f);
		const FRotator Rot(0.f, BaseYaw + LRng.FRandRange(-12.f, 12.f), 0.f);
		const FVector OutDir(-Inward2D.X, -Inward2D.Y, 0.f);
		const FVector CenterPos = FootPoint + OutDir * (TargetD * 0.50f) - FVector(0.f, 0.f, TargetH * 0.36f);
		const FVector Pivot(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
		const FQuat Q = Rot.Quaternion();
		AddShape(Mesh, nullptr, FTransform(Q, CenterPos - Q.RotateVector(Pivot * Scale), Scale), false, true, true, 32000.f);
	};

	for (int32 i = 0; i + 1 < Route.Num(); ++i)
	{
		const FVector2D A = Route[i], B = Route[i + 1];
		const FVector2D Seg = B - A;
		const float SegLen = Seg.Size();
		if (SegLen < 250.f)
		{
			continue;
		}
		const FVector2D Dir = Seg / SegLen;
		const FVector2D Perp(-Dir.Y, Dir.X);
		const float Step = 280.f;
		const int32 NumSteps = FMath::Max(1, FMath::FloorToInt(SegLen / Step));

		for (int32 s = 0; s < NumSteps; ++s)
		{
			const FVector2D Center = A + Dir * ((s + 0.5f) * (SegLen / NumSteps) + Rng.FRandRange(-45.f, 45.f));
			if (NagaraTerrain::SampleWaterDepth(T, Center) > 2.f || NearProtectedHubOrBridge(Center))
			{
				continue;
			}
			const float PathZ = NagaraTerrain::SampleHeight(T, Center);

			for (float SideSign : { -1.f, 1.f })
			{
				const FVector2D Out2D = Perp * SideSign;
				const FVector2D In2D = -Out2D;
				const FVector2D Shoulder2D = Center + Out2D * (HalfWidth + Rng.FRandRange(85.f, 175.f));
				const FVector2D Upper2D = Center + Out2D * (HalfWidth + Rng.FRandRange(340.f, 520.f));
				if (NagaraTerrain::SampleWaterDepth(T, Shoulder2D) > 2.f)
				{
					continue;
				}
				const float ShZ = NagaraTerrain::SampleHeight(T, Shoulder2D);
				const float UpZ = NagaraTerrain::SampleHeight(T, Upper2D);
				const float RiseSh = ShZ - PathZ;
				const float RiseUp = UpZ - PathZ;
				const float ShSlope = NagaraTerrain::SlopeDegAt(T, Shoulder2D);

				// 1. Trail-edge scree boulders, rocky gravel & cobbles hugging shoulders (always leaves >= 5 m center clear)
				if (ScreeMeshes.Num() > 0 && (RiseSh > 25.f || ShSlope > 10.f || Rng.FRand() < 0.85f))
				{
					const FVector2D Curb2D = Center + Out2D * (HalfWidth + Rng.FRandRange(12.f, 105.f));
					const FVector CurbW = Terrain->ToWorld(Curb2D, NagaraTerrain::SampleHeight(T, Curb2D));
					AddRubble(CurbW, Rng, Rng.RandRange(4, 7), Rng.FRandRange(65.f, 145.f));

					UStaticMesh* BankRock = PickMesh(ScreeMeshes, Rng);
					const FVector BankSize = BankRock->GetBoundingBox().GetSize().ComponentMax(FVector(20.f));
					const float BankScale = FMath::Clamp(Rng.FRandRange(155.f, 280.f) / FMath::Max(float(BankSize.Z), 60.f), 0.48f, 1.85f);
					AddModelScaled(BankRock, Terrain->ToWorld(Shoulder2D, ShZ) - FVector(0.f, 0.f, 34.f),
						FRotator(Rng.FRandRange(-10.f, 10.f), FVector(In2D.X, In2D.Y, 0.f).Rotation().Yaw + Rng.FRandRange(-35.f, 35.f), Rng.FRandRange(-8.f, 8.f)),
						BankScale, true, 18000.f);
				}

				// 2. Grounded upright sculpted mountain canyon cliff walls (always anchored cleanly to actual terrain Z so zero bottom corners float)
				if (WallMeshes.Num() > 0 && (RiseSh >= 45.f || RiseUp >= 130.f || (bIsStoryRoute && ShSlope >= 10.f)))
				{
					const FVector2D WallFoot2D = Center + Out2D * (HalfWidth + Rng.FRandRange(175.f, 260.f));
					if (!NearProtectedHubOrBridge(WallFoot2D))
					{
						const float FootZ = NagaraTerrain::SampleHeight(T, WallFoot2D);
						const FVector WallFootW = Terrain->ToWorld(WallFoot2D, FootZ);
						const float WallH = FMath::Clamp(FMath::Max(RiseUp * 0.90f, FMath::Max(RiseSh + 460.f, 780.f)), 760.f, 1280.f);
						PlaceSizedRockWall(PickMesh(WallMeshes, Rng), WallFootW, In2D,
							Rng.FRandRange(620.f, 820.f), Rng.FRandRange(340.f, 480.f), WallH, Rng);

						const FVector2D Tier2D = Center + Out2D * (HalfWidth + Rng.FRandRange(380.f, 550.f));
						if (RiseSh >= 85.f && RiseUp >= 150.f && !NearProtectedHubOrBridge(Tier2D))
						{
							const float Tier2Z = NagaraTerrain::SampleHeight(T, Tier2D);
							PlaceSizedRockWall(PickMesh(WallMeshes, Rng), Terrain->ToWorld(Tier2D, Tier2Z), In2D,
								Rng.FRandRange(760.f, 980.f), Rng.FRandRange(420.f, 580.f), FMath::Clamp(RiseUp + 560.f, 1050.f, 1750.f), Rng);

							const FVector2D Tier3D = Center + Out2D * (HalfWidth + Rng.FRandRange(610.f, 820.f));
							if (RiseUp >= 210.f && !NearProtectedHubOrBridge(Tier3D))
							{
								const float Tier3Z = NagaraTerrain::SampleHeight(T, Tier3D);
								PlaceSizedRockWall(PickMesh(WallMeshes, Rng), Terrain->ToWorld(Tier3D, Tier3Z), In2D,
									Rng.FRandRange(840.f, 1100.f), Rng.FRandRange(460.f, 640.f), FMath::Clamp(RiseUp + 780.f, 1300.f, 2050.f), Rng);
							}

							// Ridge rim trees pushed well back onto high canyon crest so sky channel stays bright and dramatic
							if (TreeMeshes.Num() > 0 && (s % 2 == 0) && Rng.FRand() < 0.78f)
							{
								const FVector2D RimTree2D = Center + Out2D * (HalfWidth + Rng.FRandRange(940.f, 1300.f));
								const float RimZ = NagaraTerrain::SampleHeight(T, RimTree2D);
								if (NagaraTerrain::SampleEdgeDistance(T, RimTree2D) > 0.f && NagaraTerrain::SampleWaterDepth(T, RimTree2D) <= 0.f)
								{
									AddModelByHeight(PickMesh(TreeMeshes, Rng), Terrain->ToWorld(RimTree2D, RimZ) - FVector(0.f, 0.f, 35.f),
										Rng.FRandRange(0.f, 360.f), Rng.FRandRange(1050.f, 1650.f), true, 95000.f, Rng.FRandRange(0.95f, 1.15f));
								}
							}
						}
					}
				}

				// 3. Hardy bushes, ferns & mountain grass tucked directly onto cliff ledges and trail scree rims (ignores normal 30-deg cutoff)
				if (UndergrowthMeshes.Num() > 0 && Rng.FRand() < 0.85f)
				{
					const FVector2D LedgePt = Center + Out2D * (HalfWidth + Rng.FRandRange(45.f, 260.f));
					if (NagaraTerrain::SampleWaterDepth(T, LedgePt) <= 0.f && NagaraTerrain::SlopeDegAt(T, LedgePt) <= 64.f)
					{
						AddPlantCluster(Terrain->ToWorld(LedgePt, NagaraTerrain::SampleHeight(T, LedgePt)), Rng, Rng.RandRange(4, 7), Rng.FRandRange(85.f, 160.f));
					}
				}
			}
		}
	}
}

void ANagaraMapGenerator::ScatterSlopeCliffsAndBoulders(const FNagaraTerrain& T, FRandomStream& Rng)
{
	const TArray<TObjectPtr<UStaticMesh>>& CliffSrc = StratifiedCliffMeshes.Num() > 0 ? StratifiedCliffMeshes : CliffMeshes;
	if (CliffSrc.Num() == 0 && RockMeshes.Num() == 0)
	{
		return;
	}
	const float Hectares = T.SizeX * T.SizeY / 1e8f;
	const float SRadiusSq = FMath::Square(T.Spec.PadRadius + 520.f);

	auto ClearSlopeSpot = [&](const FVector2D& L, float MinRouteDist)
	{
		if (NagaraTerrain::SampleEdgeDistance(T, L) <= 450.f || NagaraTerrain::SampleWaterDepth(T, L) > 0.f
			|| NagaraTerrain::SampleTrailEdgeDistance(T, L) < MinRouteDist)
		{
			return false;
		}
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::DistSquared(Site.Local, L) < SRadiusSq)
			{
				return false;
			}
		}
		const float RouteSq = MinRouteDist * MinRouteDist;
		for (int32 b = 0; b < StoryRouteLocal.Num(); ++b)
		{
			if (FVector2D::DistSquared(StoryRouteLocal[b], L) < FMath::Square(1500.f))
			{
				return false;
			}
		}
		for (int32 k = 0; k + 1 < StoryRouteLocal.Num(); ++k)
		{
			const FVector2D A = StoryRouteLocal[k], B = StoryRouteLocal[k + 1];
			const FVector2D AB = B - A;
			const float Len2 = FVector2D::DotProduct(AB, AB);
			const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(L - A, AB) / Len2, 0.f, 1.f) : 0.f;
			if (FVector2D::DistSquared(L, A + AB * U) < RouteSq)
			{
				return false;
			}
		}
		for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
		{
			for (int32 k = 0; k + 1 < Lm.Trail.Num(); ++k)
			{
				const FVector2D A = Lm.Trail[k], B = Lm.Trail[k + 1];
				const FVector2D AB = B - A;
				const float Len2 = FVector2D::DotProduct(AB, AB);
				const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(L - A, AB) / Len2, 0.f, 1.f) : 0.f;
				if (FVector2D::DistSquared(L, A + AB * U) < RouteSq)
				{
					return false;
				}
			}
		}
		return true;
	};

	// World 1's authored valley gets more exposed shelves. The same clearance check keeps rock meshes off the trails.
	const int32 WantSlopeCliffs = FMath::Clamp(FMath::RoundToInt(Hectares * 1.4f), 42, T.Spec.Plan.IsSet() ? 138 : 110);
	int32 PlacedCliffs = 0;
	for (int32 Try = 0; Try < WantSlopeCliffs * 9 && PlacedCliffs < WantSlopeCliffs && CliffSrc.Num() > 0; ++Try)
	{
		const FVector2D L(Rng.FRandRange(1000.f, T.SizeX - 1000.f), Rng.FRandRange(-T.SizeY * 0.46f, T.SizeY * 0.46f));
		const float Slope = NagaraTerrain::SlopeDegAt(T, L);
		if (Slope < 19.f || Slope > 62.f || !ClearSlopeSpot(L, 1450.f))
		{
			continue;
		}
		const float Zx = NagaraTerrain::SampleHeight(T, L + FVector2D(150.f, 0.f)) - NagaraTerrain::SampleHeight(T, L - FVector2D(150.f, 0.f));
		const float Zy = NagaraTerrain::SampleHeight(T, L + FVector2D(0.f, 150.f)) - NagaraTerrain::SampleHeight(T, L - FVector2D(0.f, 150.f));
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Zy, -Zx)) + 90.f + Rng.FRandRange(-18.f, 18.f);
		UStaticMesh* Mesh = PickMesh(CliffSrc, Rng);
		const FVector Size = Mesh->GetBoundingBox().GetSize().ComponentMax(FVector(20.f));
		const float Scale = Rng.FRandRange(560.f, 960.f) / FMath::Max(float(FMath::Max(Size.X, Size.Z)), 100.f);
		AddModelScaled(Mesh, Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L)) - FVector(0.f, 0.f, 140.f * Scale),
			FRotator(0.f, Yaw, 0.f), FMath::Clamp(Scale, 0.45f, 1.85f), true, 65000.f);
		++PlacedCliffs;
	}

	const int32 WantSlopeBoulders = FMath::Clamp(FMath::RoundToInt(Hectares * 1.4f), 36, 90);
	int32 PlacedRocks = 0;
	for (int32 Try = 0; Try < WantSlopeBoulders * 8 && PlacedRocks < WantSlopeBoulders && RockMeshes.Num() > 0; ++Try)
	{
		const FVector2D L(Rng.FRandRange(900.f, T.SizeX - 900.f), Rng.FRandRange(-T.SizeY * 0.45f, T.SizeY * 0.45f));
		const float Slope = NagaraTerrain::SlopeDegAt(T, L);
		if (Slope < 12.f || Slope > 46.f || !ClearSlopeSpot(L, 1150.f))
		{
			continue;
		}
		const FVector W = Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L));
		UStaticMesh* RockMesh = PickMesh(RockMeshes, Rng);
		const float MaxDim = float(RockMesh->GetBoundingBox().GetSize().GetMax());
		const float RockScale = FMath::Clamp(Rng.FRandRange(220.f, 440.f) / FMath::Max(MaxDim, 80.f), 0.45f, 1.55f);
		AddModelScaled(RockMesh, W - FVector(0.f, 0.f, 24.f),
			FRotator(Rng.FRandRange(-10.f, 10.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-10.f, 10.f)), RockScale, true, 20000.f);
		if (UndergrowthMeshes.Num() > 0 && Rng.FRand() < 0.7f)
		{
			AddPlantCluster(W, Rng, Rng.RandRange(3, 6), Rng.FRandRange(110.f, 200.f));
		}
		++PlacedRocks;
	}

	// Distant broad craggy mountain massifs (width ~2x height, zero chimney spires) + foothill tree clusters (closed-3D Nanite).
	// A closed layout's walls hide them, so it builds none (168 far trees drawn to 2.6 km).
	if (CliffSrc.Num() > 0 && !bClosedWorld)
	{
		TArray<TObjectPtr<UStaticMesh>> MountainMeshes;
		for (const TObjectPtr<UStaticMesh>& M : CliffSrc)
		{
			if (M && !M->GetName().Contains(TEXT("Quarry")))
			{
				MountainMeshes.Add(M);
			}
		}
		const TArray<TObjectPtr<UStaticMesh>>& PeakPool = MountainMeshes.Num() > 0 ? MountainMeshes : CliffSrc;
		const int32 Peaks = 56;
		for (int32 p = 0; p < Peaks; ++p)
		{
			const bool bEastVista = (p < 26);
			const float Px = bEastVista ? Rng.FRandRange(T.SizeX + 200.f, T.SizeX + 5400.f) : Rng.FRandRange(1000.f, T.SizeX + 3200.f);
			const float SignY = (p % 2 == 0) ? 1.f : -1.f;
			const float Py = bEastVista ? Rng.FRandRange(-T.SizeY * 0.50f, T.SizeY * 0.50f) : SignY * Rng.FRandRange(T.SizeY * 0.45f, T.SizeY * 0.55f);
			const FVector2D Peak2D(Px, Py);
			const FVector2D Sample2D(FMath::Clamp(Px, 500.f, T.SizeX - 500.f), FMath::Clamp(Py, -T.SizeY * 0.46f, T.SizeY * 0.46f));
			const float BaseZ = NagaraTerrain::SampleHeight(T, Sample2D);
			UStaticMesh* Mesh = PickMesh(PeakPool, Rng);
			const FVector MSize = Mesh->GetBoundingBox().GetSize().ComponentMax(FVector(50.f));
			const float TargetW = Rng.FRandRange(9500.f, 16500.f);
			const float TargetH = Rng.FRandRange(4800.f, 8200.f);
			const float WS = FMath::Clamp(TargetW / FMath::Max(float(FMath::Max(MSize.X, MSize.Y)), 150.f), 3.0f, 12.0f);
			const float HS = FMath::Clamp(TargetH / FMath::Max(float(MSize.Z), 150.f), 2.4f, 6.8f);
			const FVector PeakW = Terrain->ToWorld(Peak2D, BaseZ - 750.f);
			AddShape(Mesh, nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(), PeakW, FVector(WS, WS * 0.85f, HS)), false, false, false, 260000.f);
			if (TreeMeshes.Num() > 0)
			{
				for (int32 t = 0; t < 3; ++t)
				{
					const FVector2D TreePt = Sample2D + FVector2D(Rng.FRandRange(-650.f, 650.f), Rng.FRandRange(-650.f, 650.f));
					AddModelByHeight(PickMesh(TreeMeshes, Rng), Terrain->ToWorld(TreePt, NagaraTerrain::SampleHeight(T, TreePt) - 45.f),
						Rng.FRandRange(0.f, 360.f), Rng.FRandRange(1400.f, 2200.f), false, 260000.f, Rng.FRandRange(0.95f, 1.2f));
				}
			}
		}
	}
}

void ANagaraMapGenerator::BuildWorld1TrailBridge()
{
	const FNagaraTerrain& T = Terrain->GetTerrain();
	// The owner's photographed aim point was 34.4 m from pin V2:471,-34,8 at yaw 291.
	const FVector Pin(47110.f, -3370.f, 770.f);
	const FVector Aim = Pin + FRotator(0.f, 291.f, 0.f).Vector() * 3440.f;
	const FVector2D Target = Terrain->ToLocal(Aim);
	FVector2D BankA = FVector2D::ZeroVector, BankB = FVector2D::ZeroVector;
	double BestDistanceSq = FMath::Square(6500.0);
	bool bFound = false;

	for (const FNagaraTrail& Trail : T.Trails)
	{
		TOptional<FVector2D> LastDry;
		bool bWasWet = false;
		for (int32 Segment = 1; Segment < Trail.Points.Num(); ++Segment)
		{
			const FVector2D A = Trail.Points[Segment - 1], B = Trail.Points[Segment];
			const int32 Samples = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(A, B) / 60.0));
			for (int32 Index = Segment == 1 ? 0 : 1; Index <= Samples; ++Index)
			{
				const FVector2D Point = FMath::Lerp(A, B, double(Index) / Samples);
				if (NagaraTerrain::SampleWaterDepth(T, Point) > 10.f)
				{
					bWasWet = true;
					continue;
				}
				if (bWasWet && LastDry.IsSet())
				{
					const FVector2D& Entry = LastDry.GetValue();
					const double Span = FVector2D::Distance(Entry, Point);
					const double DistanceSq = FVector2D::DistSquared((Entry + Point) * 0.5, Target);
					if (Span >= 220.0 && Span <= 3500.0 && DistanceSq < BestDistanceSq)
					{
						BestDistanceSq = DistanceSq;
						BankA = Entry;
						BankB = Point;
						bFound = true;
					}
				}
				bWasWet = false;
				LastDry = Point;
			}
		}
	}
	if (!bFound)
	{
		// Here the trail stops on the bank. Survey the water in front of it and favour a dry landing close to the trail.
		BestDistanceSq = BIG_NUMBER;
		for (int32 Y = -4000; Y <= 4000; Y += 250)
		{
			for (int32 X = -4000; X <= 4000; X += 250)
			{
				const FVector2D Wet = Target + FVector2D(X, Y);
				if (NagaraTerrain::SampleWaterDepth(T, Wet) <= 15.f)
				{
					continue;
				}
				for (const float Turn : { -65.f, -40.f, -20.f, 0.f, 20.f, 40.f, 65.f })
				{
					const float Yaw = FMath::DegreesToRadians(291.f + Turn);
					const FVector2D Direction(FMath::Cos(Yaw), FMath::Sin(Yaw));
					float Near = 0.f, Far = 0.f;
					while (Near < 2600.f && NagaraTerrain::SampleWaterDepth(T, Wet - Direction * Near) > 10.f) { Near += 75.f; }
					while (Far < 2600.f && NagaraTerrain::SampleWaterDepth(T, Wet + Direction * Far) > 10.f) { Far += 75.f; }
					const float Span = Near + Far;
					if (Near >= 2600.f || Far >= 2600.f || Span < 220.f || Span > 4300.f)
					{
						continue;
					}
					const FVector2D Entry = Wet - Direction * Near, Exit = Wet + Direction * Far;
					const double FromTrail = NagaraTerrain::SampleTrailEdgeDistance(T, Entry);
					const double DistanceSq = FVector2D::DistSquared((Entry + Exit) * 0.5, Target)
						+ FMath::Square(FromTrail) + 0.25 * FMath::Square(double(Span));
					if (DistanceSq < BestDistanceSq
						&& NagaraTerrain::SampleEdgeDistance(T, Entry) > 0.f && NagaraTerrain::SampleEdgeDistance(T, Exit) > 0.f)
					{
						BestDistanceSq = DistanceSq;
						BankA = Entry;
						BankB = Exit;
						bFound = true;
					}
				}
			}
		}
		if (!bFound)
		{
			UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_BRIDGE no banks found near World 1 pin %s"), *Target.ToString());
			return;
		}
	}

	if (FVector2D::DistSquared(BankB, Terrain->ToLocal(Pin)) < FVector2D::DistSquared(BankA, Terrain->ToLocal(Pin)))
	{
		Swap(BankA, BankB);
	}
	const FVector2D Cross = (BankB - BankA).GetSafeNormal();
	BankA -= Cross * 95.f;
	BankB += Cross * 95.f;
	const FVector2D Side(-Cross.Y, Cross.X);
	const float BridgeLength = FVector2D::Distance(BankA, BankB);
	constexpr float DeckWidth = 340.f;
	float DeckHeight = -BIG_NUMBER;
	float MaxDepth = 0.f;
	float SurfaceHeight = -BIG_NUMBER;
	const int32 DeckSamples = FMath::CeilToInt(BridgeLength / 75.f);
	for (int32 I = 0; I <= DeckSamples; ++I)
	{
		const FVector2D Line = FMath::Lerp(BankA, BankB, float(I) / DeckSamples);
		for (const float Offset : { -DeckWidth * 0.5f, 0.f, DeckWidth * 0.5f })
		{
			const FVector2D Point = Line + Side * Offset;
			const float Ground = NagaraTerrain::SampleHeight(T, Point);
			const float Depth = NagaraTerrain::SampleWaterDepth(T, Point);
			DeckHeight = FMath::Max(DeckHeight, Ground + 15.f);
			MaxDepth = FMath::Max(MaxDepth, Depth);
			if (Depth > 10.f)
			{
				SurfaceHeight = FMath::Max(SurfaceHeight, Ground + Depth);
			}
		}
	}
	// Deep water has a blocker 4 m above the surface. A raised span clears its top if the ford has deeper edges.
	DeckHeight = FMath::Max(DeckHeight, SurfaceHeight + (MaxDepth > T.Spec.WadeDepth ? 430.f : 50.f));
	const FVector TopA = Terrain->ToWorld(BankA, DeckHeight);
	const FVector TopB = Terrain->ToWorld(BankB, DeckHeight);
	TrailBridgeDeckZ = TopA.Z;
	const FVector Forward(Cross.X, Cross.Y, 0.f);
	const FVector Lateral(Side.X, Side.Y, 0.f);
	UMaterialInterface* Timber = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/World/City/Materials/MI_City_Wood.MI_City_Wood"));
	if (!Timber)
	{
		Timber = BarkMat;
	}
	auto Beam = [&](const FVector& A, const FVector& B, float Width, float Height, UMaterialInterface* Mat, bool bCollide, bool bVisible)
	{
		const FQuat Rotation = FRotationMatrix::MakeFromXZ(B - A, FVector::UpVector).ToQuat();
		AddShape(CubeMesh, Mat, FTransform(Rotation, (A + B) * 0.5,
			FVector(FVector::Distance(A, B) / 100.f, Width / 100.f, Height / 100.f)), bCollide, bVisible, bVisible);
	};
	Beam(TopA - FVector(0, 0, 10), TopB - FVector(0, 0, 10), DeckWidth, 20.f, nullptr, true, false);
	const int32 Planks = FMath::CeilToInt(BridgeLength / 80.f);
	const float Pitch = BridgeLength / Planks;
	for (int32 I = 0; I < Planks; ++I)
	{
		const FVector At = TopA + Forward * ((I + 0.5f) * Pitch) - FVector(0, 0, 10);
		Beam(At - Forward * (Pitch * 0.5f - 1.f), At + Forward * (Pitch * 0.5f - 1.f), DeckWidth, 20.f, Timber, false, true);
	}
	const int32 Bays = FMath::Max(2, FMath::CeilToInt(BridgeLength / 300.f));
	for (const float RailSide : { -1.f, 1.f })
	{
		const FVector Offset = Lateral * (RailSide * (DeckWidth * 0.5f - 12.f));
		for (int32 I = 0; I <= Bays; ++I)
		{
			const FVector Cap = FMath::Lerp(TopA, TopB, float(I) / Bays) + Offset;
			const FVector Foot(Cap.X, Cap.Y, Terrain->GroundZAt(Cap) - 12.f);
			AddBox(Foot - FVector(13, 13, 0), Cap + FVector(13, 13, 110), Timber, false);
		}
		Beam(TopA + Offset + FVector(0, 0, 100), TopB + Offset + FVector(0, 0, 100), 18.f, 18.f, Timber, false, true);
		Beam(TopA + Offset + FVector(0, 0, 52), TopB + Offset + FVector(0, 0, 52), 11.f, 14.f, Timber, false, true);
		Beam(TopA + Offset + FVector(0, 0, 60), TopB + Offset + FVector(0, 0, 60), 20.f, 120.f, nullptr, true, false);
	}
	auto Ramp = [&](const FVector& Edge, const FVector& Out)
	{
		const float RampLength = MaxDepth > T.Spec.WadeDepth ? 1450.f : 360.f;
		FVector Base = Edge + Out * RampLength;
		Base.Z = Terrain->GroundZAt(Base) + 2.f;
		const FVector Normal = FRotationMatrix::MakeFromXZ(Edge - Base, FVector::UpVector).GetUnitAxis(EAxis::Z);
		Beam(Base - Normal * 10.f, Edge - Normal * 10.f, DeckWidth, 20.f, Timber, true, true);
		return Base;
	};
	TrailBridgeStart = Ramp(TopA, -Forward);
	TrailBridgeEnd = Ramp(TopB, Forward);
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BRIDGE built at %s across %.1f m, max water %.0f cm; banks %s and %s"),
		*((TopA + TopB) * 0.5).ToCompactString(), BridgeLength / 100.f, MaxDepth, *TrailBridgeStart.ToCompactString(), *TrailBridgeEnd.ToCompactString());
}

void ANagaraMapGenerator::ScatterWorld1TrailGrass()
{
	TArray<UStaticMesh*> GrassCards;
	for (UStaticMesh* Mesh : UndergrowthMeshes)
	{
		if (Mesh && Mesh->GetName().StartsWith(TEXT("SM_Card_WildGrass")))
		{
			GrassCards.AddUnique(Mesh);
		}
	}
	if (GrassCards.IsEmpty())
	{
		UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_GRASS World 1 trail pass has no grass cards"));
		return;
	}

	const FNagaraTerrain& T = Terrain->GetTerrain();
	FRandomStream GrassRng(HashCombineFast(GetTypeHash(T.Seed), GetTypeHash(T.Level)));
	const bool bHasBridge = !TrailBridgeStart.IsNearlyZero();
	const FVector2D BridgeStart = Terrain->ToLocal(TrailBridgeStart);
	const FVector2D BridgeEnd = Terrain->ToLocal(TrailBridgeEnd);
	constexpr int32 MaxCards = 16000;
	TSet<FIntPoint> Occupied;
	int32 Cards = 0;
	auto PlaceGrass = [&](const FVector2D& P, float Height)
	{
		if (Cards >= MaxCards || NagaraTerrain::SampleEdgeDistance(T, P) < 100.f
			|| NagaraTerrain::SampleTrailEdgeDistance(T, P) < 40.f
			|| NagaraTerrain::SampleWaterDepth(T, P) > 0.f || NagaraTerrain::SlopeDegAt(T, P) > 38.f)
		{
			return;
		}
		if (bHasBridge && FVector2D::DistSquared(P, FMath::ClosestPointOnSegment2D(P, BridgeStart, BridgeEnd)) < FMath::Square(325.f))
		{
			return;
		}
		const FIntPoint Cell(FMath::FloorToInt(P.X / 62.f), FMath::FloorToInt(P.Y / 62.f));
		if (Occupied.Contains(Cell))
		{
			return;
		}
		FVector At = Terrain->ToWorld(P, NagaraTerrain::SampleHeight(T, P));
		for (int32 Index = 1; Index < CityStreet.Num(); ++Index)
		{
			if (FVector::DistSquared2D(At, FMath::ClosestPointOnSegment(At, CityStreet[Index - 1], CityStreet[Index])) < FMath::Square(360.f))
			{
				return;
			}
		}
		UStaticMesh* Mesh = GrassCards[GrassRng.RandRange(0, GrassCards.Num() - 1)];
		const FVector Size = Mesh->GetBoundingBox().GetSize();
		const float Scale = Height / FMath::Max(float(Size.Z), 8.f);
		At.Z = GroundRestZ(At, FMath::Max(Size.X, Size.Y) * Scale) - 2.f;
		AddModelScaled(Mesh, At, FRotator(0.f, GrassRng.FRandRange(0.f, 360.f), 0.f), Scale, false, 3600.f);
		Occupied.Add(Cell);
		++Cards;
	};

	// Keep the walking line clear and bring overlapping turf and tufts up to both bridge approaches.
	if (bHasBridge)
	{
		const FVector2D Along = (BridgeEnd - BridgeStart).GetSafeNormal();
		const FVector2D Across(-Along.Y, Along.X);
		for (const float Bank : { -1.f, 1.f })
		{
			const FVector2D End = Bank < 0.f ? BridgeStart : BridgeEnd;
			for (int32 X = -4; X <= 19; ++X)
			{
				for (int32 Y = -14; Y <= 14; ++Y)
				{
					if (FMath::Abs(Y) < 5)
					{
						continue;
					}
					const FVector2D P = End + Along * (Bank * (X * 76.f + GrassRng.FRandRange(-25.f, 25.f)))
						+ Across * (Y * 72.f + GrassRng.FRandRange(-25.f, 25.f));
					PlaceGrass(P, Y % 3 == 0 ? GrassRng.FRandRange(30.f, 52.f) : GrassRng.FRandRange(14.f, 29.f));
				}
			}
		}
	}
	const int32 BridgeCards = Cards;

	for (const FNagaraTrail& Trail : T.Trails)
	{
		for (int32 Index = 1; Index < Trail.Points.Num() && Cards < MaxCards; ++Index)
		{
			const FVector2D Segment = Trail.Points[Index] - Trail.Points[Index - 1];
			const double SegmentLength = Segment.Size();
			if (SegmentLength < 1.0)
			{
				continue;
			}
			const FVector2D Along = Segment / SegmentLength;
			const FVector2D Across(-Along.Y, Along.X);
			for (double AlongDistance = GrassRng.FRandRange(0.f, 265.f); AlongDistance < SegmentLength && Cards < MaxCards; AlongDistance += 265.0)
			{
				const FVector2D Centre = Trail.Points[Index - 1] + Along * AlongDistance;
				const float EdgeDistance = NagaraTerrain::SampleTrailEdgeDistance(T, Centre);
				for (const float Side : { -1.f, 1.f })
				{
					const FVector2D Shoulder = Centre + Across * (Side * (FMath::Max(0.f, -EdgeDistance) + GrassRng.FRandRange(140.f, 520.f)));
					PlaceGrass(Shoulder, GrassRng.FRandRange(28.f, 49.f));
					PlaceGrass(Shoulder + Along * 78.f, GrassRng.FRandRange(13.f, 27.f));
				}
			}
		}
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_GRASS World 1 added %d turf and tuft cards (%d bridge approaches)"), Cards, BridgeCards);
}

void ANagaraMapGenerator::BuildScenicLandmarksV2()
{
	if (!Terrain)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	for (int32 i = 0; i < T.ScenicLandmarks.Num(); ++i)
	{
		const FNagaraScenicLandmark& Lm = T.ScenicLandmarks[i];
		FRandomStream Rng(T.Seed * 719 + T.Level * 131 + i * 53 + 17);
		if (Lm.Kind == ENagaraLandmarkKind::Waterfall)
		{
			const float LipZ = NagaraTerrain::SampleHeight(T, Lm.CliffTop);
			const FVector LipW = Terrain->ToWorld(Lm.CliffTop, LipZ);
			const FVector PoolW = Terrain->ToWorld(Lm.Point, Lm.PoolSurface);
			AddWaterfallFeature(LipW, PoolW, Lm.FlowDir, Lm.Width, Lm.DropHeight, Rng);
			if (KarstSpireMeshes.Num() > 0)
			{
				const FVector Side(-Lm.FlowDir.Y, Lm.FlowDir.X, 0.f);
				const float SpYaw = FVector(Lm.FlowDir.X, Lm.FlowDir.Y, 0.f).Rotation().Yaw;
				AddModelScaled(PickMesh(KarstSpireMeshes, Rng), LipW + Side * (Lm.Width * 0.85f) - FVector(0, 0, 260.f),
					FRotator(0.f, SpYaw + Rng.FRandRange(-25.f, 25.f), 0.f), Rng.FRandRange(1.05f, 1.35f), true, 45000.f);
			}
			if (FallenLogMeshes.Num() > 0)
			{
				const FVector Side(-Lm.FlowDir.Y, Lm.FlowDir.X, 0.f);
				AddModelScaled(PickMesh(FallenLogMeshes, Rng), PoolW + Side * 420.f - FVector(0, 0, 12.f),
					FRotator(Rng.FRandRange(-4.f, 4.f), Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(0.9f, 1.15f), true, 16000.f);
			}
			if (HangingVineMeshes.Num() > 0)
			{
				const FVector Side(-Lm.FlowDir.Y, Lm.FlowDir.X, 0.f);
				for (float Sgn : { -1.f, 1.f })
				{
					AddShape(PickMesh(HangingVineMeshes, Rng), nullptr, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion(),
						LipW + Side * (Sgn * (Lm.Width * 0.58f + 160.f)) + FVector(0, 0, 320.f), FVector(Rng.FRandRange(1.1f, 1.5f))), false, true, false, 26000.f);
				}
			}
		}
		else
		{
			// Clad the steep overlook face below the plateau with stratified mossy cliffs & boulders (plus ruin/cave focal markers)
			const FVector VistaW = Terrain->ToWorld(Lm.Point, NagaraTerrain::SampleHeight(T, Lm.Point));
			const FVector2D DropPt = Lm.Point + Lm.FlowDir * 680.f;
			const FVector DropW = Terrain->ToWorld(DropPt, NagaraTerrain::SampleHeight(T, DropPt));
			const TArray<TObjectPtr<UStaticMesh>>& BluffSrc = RockMeshes.Num() > 0 ? RockMeshes : CliffMeshes;
			const FVector Side(-Lm.FlowDir.Y, Lm.FlowDir.X, 0.f);
			const float Yaw = FVector(Lm.FlowDir.X, Lm.FlowDir.Y, 0.f).Rotation().Yaw + 90.f;
			if (StratifiedCliffMeshes.Num() > 0)
			{
				for (int32 c = -1; c <= 1; ++c)
				{
					AddStratifiedCliffWall(FVector(DropW.X, DropW.Y, VistaW.Z - 420.f) + Side * (c * 580.f),
						Yaw + c * 26.f, c == 0 ? 1.38f : 1.08f, Rng);
				}
			}
			else if (BluffSrc.Num() > 0)
			{
				for (int32 c = -1; c <= 1; ++c)
				{
					UStaticMesh* Bluff = PickMesh(BluffSrc, Rng);
					const FBox Box = Bluff->GetBoundingBox();
					const FVector Size = Box.GetSize();
					const float TargetW = (c == 0) ? 1100.f : 820.f;
					const FVector Scale(
						FMath::Clamp(TargetW / FMath::Max(float(Size.X), 100.f), 1.6f, 6.2f),
						FMath::Clamp(TargetW * 0.72f / FMath::Max(float(Size.Y), 100.f), 1.4f, 5.2f),
						FMath::Clamp(Lm.DropHeight / FMath::Max(float(Size.Z), 100.f), 1.8f, 6.5f));
					AddShape(Bluff, nullptr, FTransform(FRotator(0.f, Yaw + c * 28.f, 0.f).Quaternion(),
						FVector(DropW.X, DropW.Y, VistaW.Z - Scale.Z * float(Size.Z) * 0.65f) + Side * (c * 520.f), Scale), true, true, true);
				}
			}
			if (KarstSpireMeshes.Num() > 0)
			{
				AddModelScaled(PickMesh(KarstSpireMeshes, Rng), DropW + Side * (i % 2 == 0 ? 1350.f : -1350.f) - FVector(0, 0, 280.f),
					FRotator(0.f, Yaw + Rng.FRandRange(-35.f, 35.f), 0.f), Rng.FRandRange(1.1f, 1.45f), true, 48000.f);
			}
			if (RuinArchMeshes.Num() > 0 && i % 2 == 0)
			{
				AddShape(RuinArchMeshes[0], nullptr, FTransform(FRotator(0.f, Yaw - 90.f, 0.f).Quaternion(), VistaW - FVector(0.f, 0.f, 8.f), FVector(1.05f, 1.15f, 1.02f)),
					false, true, true, 18000.f);
			}
			// Place a walk-through grotto tunnel along flat middle stretch of alternating overlook branch trails
			if (CaveMeshes.Num() > 0 && (i % 2 == 1) && Lm.Trail.Num() >= 6)
			{
				const int32 MidIdx = Lm.Trail.Num() / 2;
				const FVector2D A = Lm.Trail[MidIdx - 1];
				const FVector2D B = Lm.Trail[MidIdx + 1];
				if (FVector2D::Distance(A, B) >= 500.f && NagaraTerrain::SampleWaterDepth(T, (A + B) * 0.5f) <= 2.f)
				{
					const float TrailYaw = FMath::RadiansToDegrees(FMath::Atan2(B.Y - A.Y, B.X - A.X));
					AddHandcraftedCaveSegment(A, B, TrailYaw, false, Rng);
					if (OverhangMeshes.Num() > 0)
					{
						const FVector Mouth = Terrain->ToWorld(A, NagaraTerrain::SampleHeight(T, A));
						AddModelScaled(PickMesh(OverhangMeshes, Rng), Mouth - FVector(0, 0, 20.f),
							FRotator(0.f, TrailYaw - 90.f, 0.f), 1.05f, true, 22000.f);
					}
				}
			}
			AddCairn(VistaW + Side * 260.f, Rng);
			AddCairn(VistaW - Side * 260.f, Rng);
			if (RockMeshes.Num() > 0)
			{
				AddModelScaled(PickMesh(RockMeshes, Rng), VistaW + Side * 360.f - FVector(0, 0, 20.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), 1.35f, true, 20000.f);
			}
			AddLight(VistaW + FVector(0.f, 0.f, 180.f), 1200.f, FLinearColor(1.f, 0.80f, 0.42f), 1200.f);
			AddPlantCluster(VistaW + Side * 300.f, Rng, 7, 180.f);
			AddPlantCluster(VistaW - Side * 300.f, Rng, 7, 180.f);
			if (JungleCanopyMeshes.Num() > 0)
			{
				AddModelScaled(PickMesh(JungleCanopyMeshes, Rng), VistaW + Side * 520.f - FVector(0, 0, 18.f),
					FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(0.9f, 1.25f), true, 18000.f);
			}
		}
		// Trailhead cairn where branch spur departs main route/site so players spot cliff/mountain/waterfall paths
		if (Lm.Trail.Num() >= 2)
		{
			const FVector2D ForkPt = Lm.Trail[FMath::Min(2, Lm.Trail.Num() - 1)];
			AddCairn(Terrain->ToWorld(ForkPt + FVector2D(-Lm.FlowDir.Y, Lm.FlowDir.X) * 260.f, NagaraTerrain::SampleHeight(T, ForkPt)), Rng);
		}
	}
	if (T.ScenicLandmarks.Num() > 0)
	{
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN v2 scenic landmarks built: %d (waterfalls, cliffs, ridge trails)"), T.ScenicLandmarks.Num());
	}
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

bool ANagaraMapGenerator::LoadFormationKit()
{
	auto Load = [](const TArray<TSoftObjectPtr<UStaticMesh>>& From, TArray<TObjectPtr<UStaticMesh>>& To)
	{
		To.Reset();
		for (const TSoftObjectPtr<UStaticMesh>& Soft : From)
		{
			if (UStaticMesh* Mesh = Soft.LoadSynchronous())
			{
				To.Add(Mesh);
			}
		}
	};
	Load(KitFormationCliffs, FormCliffs);
	Load(KitFormationBoulders, FormBoulders);
	Load(KitScree, FormScree);
	Load(KitGroundPatches, FormPatches);
	// the closed (360-degree) cliffs and boulders already on the generator join the kit (GAME_NOTES 2026-11-27 Pass 3)
	for (const TObjectPtr<UStaticMesh>& M : StratifiedCliffMeshes)
	{
		if (M && !M->GetName().Contains(TEXT("Quarry")) && !(bClosedScannedRockOnly && M->GetName().StartsWith(TEXT("SM_Nagara_Cliff_Stratified"))))
		{
			FormCliffs.Add(M);
		}
	}
	for (const TObjectPtr<UStaticMesh>& M : RockMeshes)
	{
		if (M && M->GetName().Contains(TEXT("Boulder")))
		{
			FormBoulders.Add(M);
		}
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN formation kit: %d cliffs, %d boulders, %d scree, %d ground patches"),
		FormCliffs.Num(), FormBoulders.Num(), FormScree.Num(), FormPatches.Num());
	return FormCliffs.Num() > 0;
}

void ANagaraMapGenerator::AddRockFormation(const FVector& Foot, const FVector2D& Inward, float Height, FRandomStream& Rng, bool bNarrow)
{
	const FVector In(Inward.X, Inward.Y, 0.f);
	const FVector Side(-Inward.Y, Inward.X, 0.f);
	// the scans' open backs face local +Y: turned so +Y points away from the land (into the bank)
	const float FaceYaw = FMath::RadiansToDegrees(FMath::Atan2(Inward.X, -Inward.Y));
	const float BoulderCull = RimCliffCullDistance * 0.6f;

	// 1. the main cliff: its face on the outline, its body buried in the bank, sunk 12% so no edge floats
	float MainWidth = 1200.f;
	if (UStaticMesh* Main = PickMesh(FormCliffs, Rng))
	{
		const FVector Size = Main->GetBoundingBox().GetSize().ComponentMax(FVector(50.f));
		const float Scale = FMath::Min(Height / float(Size.Z), 3500.f / float(FMath::Max(Size.X, Size.Y)));
		MainWidth = float(Size.X) * Scale;
		const float Depth = float(Size.Y) * Scale;
		// in a narrow pass the cliff sits further back, so its face does not step into the walkway
		// Sharp Cliff's scanned face is its local +Y (its back is the flat side), the others' backs are +Y
		const float MeshYaw = Main->GetName().Contains(TEXT("Cliff_Sharp")) ? 180.f : 0.f;
		AddModelScaled(Main, Foot - In * (Depth * (bNarrow ? 0.5f : 0.35f)) - FVector(0.f, 0.f, 0.12f * Height),
			FRotator(0.f, FaceYaw + MeshYaw + Rng.FRandRange(-20.f, 20.f), 0.f), Scale, true, RimCliffCullDistance, true);
	}
	// 1b. an upper tier: a second cliff further up the bank behind the first, so rock covers the bank's face instead of
	// bare steep ground (the bank rises about 30 m within 30 m of the outline)
	if (!bNarrow && FormCliffs.Num() > 0)
	{
		UStaticMesh* Upper = PickMesh(FormCliffs, Rng);
		const FVector Size = Upper->GetBoundingBox().GetSize().ComponentMax(FVector(50.f));
		const float UpperH = Height * Rng.FRandRange(0.7f, 0.9f);
		const float Scale = FMath::Min(UpperH / float(Size.Z), 3500.f / float(FMath::Max(Size.X, Size.Y)));
		const float Back = FMath::Max(1200.f, float(Size.Y) * Scale * 0.6f) + Rng.FRandRange(0.f, 500.f);
		const FVector2D At2D(Foot.X - In.X * Back + Side.X * Rng.FRandRange(-0.3f, 0.3f) * MainWidth, Foot.Y - In.Y * Back + Side.Y * Rng.FRandRange(-0.3f, 0.3f) * MainWidth);
		const float Z = Terrain->GroundZAt(FVector(At2D.X, At2D.Y, Foot.Z));
		const float MeshYaw = Upper->GetName().Contains(TEXT("Cliff_Sharp")) ? 180.f : 0.f;
		AddModelScaled(Upper, FVector(At2D.X, At2D.Y, Z - 0.25f * UpperH),
			FRotator(0.f, FaceYaw + MeshYaw + Rng.FRandRange(-30.f, 30.f), 0.f), Scale, true, RimCliffCullDistance, true);
	}
	// 2. two or three boulders overlapping its flanks and foot, turned any way, half buried: one mass, not a row
	const int32 Boulders = bNarrow ? 0 : Rng.RandRange(2, 3);
	for (int32 b = 0; b < Boulders && FormBoulders.Num() > 0; ++b)
	{
		UStaticMesh* Mesh = PickMesh(FormBoulders, Rng);
		const FVector Size = Mesh->GetBoundingBox().GetSize().ComponentMax(FVector(20.f));
		const float Want = Height * Rng.FRandRange(0.30f, 0.55f);
		const float Scale = FMath::Clamp(Want / float(Size.GetMax()), 0.6f, 4.5f);
		const float Along = (b % 2 == 0 ? 1.f : -1.f) * MainWidth * Rng.FRandRange(0.35f, 0.65f);
		const FVector2D At2D(Foot.X + Side.X * Along + In.X * Rng.FRandRange(0.f, 250.f), Foot.Y + Side.Y * Along + In.Y * Rng.FRandRange(0.f, 250.f));
		const float Z = Terrain->GroundZAt(FVector(At2D.X, At2D.Y, Foot.Z));
		AddModelScaled(Mesh, FVector(At2D.X, At2D.Y, Z - float(Size.Z) * Scale * Rng.FRandRange(0.25f, 0.4f)),
			FRotator(Rng.FRandRange(-12.f, 12.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-12.f, 12.f)), Scale, true, BoulderCull, true);
	}
	// 3. scree fallen to the foot, spread inward 1-8 m, smaller further out
	const int32 Scree = bNarrow ? Rng.RandRange(1, 3) : Rng.RandRange(4, 7);
	for (int32 r = 0; r < Scree && FormScree.Num() > 0; ++r)
	{
		UStaticMesh* Mesh = PickMesh(FormScree, Rng);
		const float Out = Rng.FRandRange(100.f, bNarrow ? 300.f : 800.f);
		const float Along = Rng.FRandRange(-0.6f, 0.6f) * MainWidth;
		const FVector2D At2D(Foot.X + In.X * Out + Side.X * Along, Foot.Y + In.Y * Out + Side.Y * Along);
		const float Z = Terrain->GroundZAt(FVector(At2D.X, At2D.Y, Foot.Z));
		const float Scale = Rng.FRandRange(0.45f, 1.1f) * FMath::Lerp(1.f, 0.6f, Out / 800.f);
		AddModelScaled(Mesh, FVector(At2D.X, At2D.Y, Z - 25.f * Scale),
			FRotator(Rng.FRandRange(-30.f, 30.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-30.f, 30.f)), Scale, false, RimScreeCullDistance, Scale > 0.8f);
	}
	// 4. now and then a patch of stony ground or roots at the foot, and plants in the cracks
	if (FormPatches.Num() > 0 && Rng.FRand() < 0.35f)
	{
		const FVector2D At2D(Foot.X + In.X * Rng.FRandRange(300.f, 600.f), Foot.Y + In.Y * Rng.FRandRange(300.f, 600.f));
		AddModelScaled(PickMesh(FormPatches, Rng), FVector(At2D.X, At2D.Y, Terrain->GroundZAt(FVector(At2D.X, At2D.Y, Foot.Z)) - 30.f),
			FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(0.8f, 1.2f), false, RimScreeCullDistance);
	}
	if (UndergrowthMeshes.Num() > 0)
	{
		AddPlantCluster(Foot + In * 350.f, Rng, Rng.RandRange(3, 6), 220.f);
	}
}

void ANagaraMapGenerator::PlanRimFormationsV2()
{
	RimPlan.Reset();
	RimFeet.Reset();
	RimInward.Reset();
	if (!Terrain)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	FRandomStream Rng(T.Seed * 389 + T.Level * 53 + 7);
	TArray<FVector2D> Placed;
	const float MinGapSq = FMath::Square(RimFormationSpacing * 0.75f);
	const float SiteClearSq = FMath::Square(T.Spec.PadRadius + 1500.f);
	auto InwardAt = [&T](const FVector2D& P)
	{
		const float C = 300.f;
		const FVector2D G(NagaraTerrain::SampleEdgeDistance(T, P + FVector2D(C, 0.f)) - NagaraTerrain::SampleEdgeDistance(T, P - FVector2D(C, 0.f)),
			NagaraTerrain::SampleEdgeDistance(T, P + FVector2D(0.f, C)) - NagaraTerrain::SampleEdgeDistance(T, P - FVector2D(0.f, C)));
		return G.GetSafeNormal();
	};
	auto Clear = [&](const FVector2D& Foot, const FVector2D& Inward)
	{
		// a formation needs land, not water, at its face and on the bank behind it (the Wetlands' outside is deep water)
		if (NagaraTerrain::SampleWaterDepth(T, Foot + Inward * 200.f) > 0.f || NagaraTerrain::SampleWaterDepth(T, Foot - Inward * 800.f) > 0.f)
		{
			return false;
		}
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::DistSquared(Site.Local, Foot) < SiteClearSq) { return false; }
		}
		for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
		{
			if (FVector2D::DistSquared(Lm.Point, Foot) < FMath::Square(2500.f) || FVector2D::DistSquared(Lm.CliffTop, Foot) < FMath::Square(2500.f)) { return false; }
			for (const FVector2D& P : Lm.Trail)
			{
				if (FVector2D::DistSquared(P, Foot) < FMath::Square(900.f)) { return false; }
			}
		}
		for (const FVector2D& P : Placed)
		{
			if (FVector2D::DistSquared(P, Foot) < MinGapSq) { return false; }
		}
		return true;
	};
	int32 Narrow = 0;
	auto Place = [&](const FVector2D& Foot, const FVector2D& Inward, float Height)
	{
		Placed.Add(Foot);
		// how much land lies in front of the wall: a spur's pass is narrow, the valley is not
		bool bNarrow = false;
		for (float D = 1000.f; D <= NarrowPassWidth && !bNarrow; D += 500.f)
		{
			bNarrow = NagaraTerrain::SampleEdgeDistance(T, Foot + Inward * D) < 0.f;
		}
		Narrow += bNarrow ? 1 : 0;
		RimFeet.Add(Terrain->ToWorld(Foot, NagaraTerrain::SampleHeight(T, Foot)));
		RimInward.Add(Inward);
		RimPlan.Add({ Foot, Inward, bNarrow ? FMath::Min(Height, RimFormationMinHeight) : Height, bNarrow });
	};

	// the spurs' tips first: the tallest masses, where the eye lands looking down the valley
	int32 Tips = 0;
	for (int32 s = 0; s < T.SpurTips.Num(); ++s)
	{
		const FVector2D Tip = T.SpurTips[s];
		const FVector2D Grad = InwardAt(Tip);
		const FVector2D Inward = Grad.IsNearlyZero() ? T.SpurDirs[s] : Grad;
		const FVector2D Foot = Tip - Inward * NagaraTerrain::SampleEdgeDistance(T, Tip);
		if (Clear(Foot, Inward))
		{
			Place(Foot, Inward, RimFormationMaxHeight * Rng.FRandRange(1.0f, 1.25f));
			++Tips;
		}
	}
	// then the whole outline: one jittered candidate per cell, moved onto the outline along the distance field
	int32 Rim = 0;
	const float Cell = RimFormationSpacing;
	for (float X = 0.f; X < T.SizeX; X += Cell)
	{
		for (float Y = -T.SizeY * 0.5f; Y < T.SizeY * 0.5f; Y += Cell)
		{
			const FVector2D P(X + Rng.FRandRange(0.f, Cell), Y + Rng.FRandRange(0.f, Cell));
			const float E = NagaraTerrain::SampleEdgeDistance(T, P);
			if (FMath::Abs(E) > Cell * 0.5f)
			{
				continue;
			}
			const FVector2D Inward = InwardAt(P);
			if (Inward.IsNearlyZero())
			{
				continue;
			}
			const FVector2D Foot = P - Inward * E;
			if (FMath::Abs(NagaraTerrain::SampleEdgeDistance(T, Foot)) > 400.f || !Clear(Foot, Inward))
			{
				continue;
			}
			Place(Foot, Inward, Rng.FRandRange(RimFormationMinHeight, RimFormationMaxHeight));
			++Rim;
		}
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN closed layout planned: %d ridge spurs, %d formations at spur tips, %d along the rim (%d slim, in passes)"), T.SpurTips.Num(), Tips, Rim, Narrow);
}

bool ANagaraMapGenerator::NearRimFormation(const FVector2D& Local) const
{
	// the cliff and its flanks, and the ground in front of its face, stay clear of trees so the rock reads
	for (const FRimPlan& R : RimPlan)
	{
		if (FVector2D::DistSquared(Local, R.Foot) < FMath::Square(RimTreeClear)
			|| FVector2D::DistSquared(Local, R.Foot + R.Inward * (RimTreeClear * 0.5f)) < FMath::Square(RimTreeClear * 0.7f))
		{
			return true;
		}
	}
	return false;
}

void ANagaraMapGenerator::BuildRimFormationsV2()
{
	if (!Terrain || RimPlan.Num() == 0)
	{
		return;
	}
	if (!LoadFormationKit())
	{
		UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_RUN rim formations skipped: the formation kit is not imported (fab_import_kit.py)"));
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	FRandomStream Rng(T.Seed * 577 + T.Level * 61 + 3);
	for (int32 i = 0; i < RimPlan.Num(); ++i)
	{
		const FRimPlan& R = RimPlan[i];
		AddRockFormation(RimFeet[i], R.Inward, R.Height, Rng, R.bNarrow);
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_RUN closed layout: %d rock formations built"), RimPlan.Num());
}

void ANagaraMapGenerator::ApplyAtmosphere(const FVector& At)
{
	const FNagaraTerrain& T = Terrain->GetTerrain();
	const FNagaraBiomeProfile Here = NagaraWorlds::ApplyLook(NagaraBiome::Profile(T.Biome), CurrentWorld);
	const float B = NagaraTerrain::SampleBiomeBlend(T, Terrain->ToLocal(At));
	const FNagaraBiomeProfile Other = NagaraWorlds::ApplyLook(NagaraBiome::Profile(B >= 0.f ? T.NextBiome.Get(T.Biome) : T.PrevBiome.Get(T.Biome)), CurrentWorld);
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
		const float Height = Terrain->GroundZAt(At) - 100.f;
		const FVector FogLocation = It->GetActorLocation();
		if (CurrentWorld != 1 || FMath::Abs(FogLocation.Z - Height) > 18.f)
		{
			It->SetActorLocation(FVector(FogLocation.X, FogLocation.Y, Height));
		}
		UExponentialHeightFogComponent* Fog = It->GetComponent();
		Fog->SetFogDensity(FMath::Lerp(Here.FogDensity, Other.FogDensity, A));
		Fog->SetFogHeightFalloff(FMath::Lerp(Here.FogFalloff, Other.FogFalloff, A));
		Fog->SetFogInscatteringColor(FMath::Lerp(Here.FogColor, Other.FogColor, A));
		{
			// ground mist: the second fog layer (lively look pass); density 0 in every other look = off
			FExponentialHeightFogData Mist = Fog->SecondFogData;
			Mist.FogDensity = FMath::Lerp(Here.FogMistDensity, Other.FogMistDensity, A);
			Mist.FogHeightFalloff = FMath::Lerp(Here.FogMistFalloff, Other.FogMistFalloff, A);
			Mist.FogHeightOffset = 0.f;
			Fog->SetSecondFogData(Mist);
		}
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
		Fog->SetStartDistance(Mix(&FNagaraBiomeProfile::FogStartDistance));
		Fog->SetVolumetricFog(true);
		Fog->SetVolumetricFogExtinctionScale(Mix(&FNagaraBiomeProfile::VolumetricThickness));
		Fog->SetVolumetricFogDistance(Mix(&FNagaraBiomeProfile::VolumetricDistance) * (CurrentWorld == 1 ? 0.75f : 1.f));
		// Warm sunlit misty valley scattering (Electric Dreams env atmospheric depth)
		const FLinearColor Hue = MixColor(&FNagaraBiomeProfile::FogColor);
		const float Peak = FMath::Max3(Hue.R, Hue.G, Hue.B);
		Fog->SetVolumetricFogAlbedo(Peak > 0.f ? (Hue * (0.95f / Peak)).GetClamped().ToFColor(true) : FColor(218, 237, 255));
		// a warm glow in the fog toward the sun (world 1 light pass, 2026-11-30); looks without one get the map's own back
		if (!bHaveMapFogGlow)
		{
			MapFogGlow = Fog->DirectionalInscatteringLuminance;
			MapFogGlowExponent = Fog->DirectionalInscatteringExponent;
			MapFogGlowStart = Fog->DirectionalInscatteringStartDistance;
			bHaveMapFogGlow = true;
		}
		const FLinearColor Glow = MixColor(&FNagaraBiomeProfile::SunGlow);
		const bool bGlow = Glow.R + Glow.G + Glow.B > 0.f;
		constexpr float GlowExponent = 6.f;        // how tightly the glow gathers round the sun
		constexpr float GlowStart = 4000.f;        // cm: no glow on the near fog round the hero
		Fog->SetDirectionalInscatteringColor(bGlow ? Glow : MapFogGlow);
		Fog->SetDirectionalInscatteringExponent(bGlow ? GlowExponent : MapFogGlowExponent);
		Fog->SetDirectionalInscatteringStartDistance(bGlow ? GlowStart : MapFogGlowStart);
	}
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		if (ULightComponent* Sun = It->GetLightComponent())
		{
			Sun->SetLightColor(MixColor(&FNagaraBiomeProfile::SunColor));
			Sun->SetIntensity(Mix(&FNagaraBiomeProfile::SunIntensity));
			Sun->SetVolumetricScatteringIntensity(Mix(&FNagaraBiomeProfile::SunShafts));
			static float MapContact = -1.f;   // the map's own length, restored for looks that set none
			if (MapContact < 0.f) { MapContact = Sun->ContactShadowLength; }
			const float Contact = Mix(&FNagaraBiomeProfile::ContactShadow) > 0.f ? Mix(&FNagaraBiomeProfile::ContactShadow) : MapContact;
			if (Sun->ContactShadowLength != Contact)
			{
				// screen-space contact shadows (per light): small shapes (stones, roots, fern stalks) stay grounded in the sun
				Sun->ContactShadowLength = Contact;
				Sun->MarkRenderStateDirty();
			}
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
			Sky->SetRealTimeCaptureEnabled(true);
			Sky->SetIntensity(Mix(&FNagaraBiomeProfile::SkyLightIntensity));
		}
	}
	for (TObjectIterator<USkyAtmosphereComponent> It; It; ++It)
	{
		if (It->GetWorld() == GetWorld())
		{
			const USkyAtmosphereComponent* Default = GetDefault<USkyAtmosphereComponent>();
			It->SetRayleighScattering(FLinearColor(0.175f, 0.410f, 1.000f, 1.f));
			It->SetRayleighScatteringScale(Default->RayleighScatteringScale * Mix(&FNagaraBiomeProfile::SkyBlue));
			It->SetMieScatteringScale(Default->MieScatteringScale * Mix(&FNagaraBiomeProfile::SkyHaze));
			It->SetMieAnisotropy(0.80f);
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
		const float Contrast = Mix(&FNagaraBiomeProfile::Contrast);
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(Contrast, Contrast, Contrast, 1.f);
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = Mix(&FNagaraBiomeProfile::Vignette);
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 0.675f;
		S.bOverride_AmbientOcclusionIntensity = true;
		S.AmbientOcclusionIntensity = Mix(&FNagaraBiomeProfile::AmbientOcclusion);
		// the tone curve is overridden only by a look that sets it; every other look gets the volume's own back (first call remembers it)
		struct FOwnCurve { bool bSlope; float Slope; bool bToe; float Toe; };
		static TMap<TWeakObjectPtr<APostProcessVolume>, FOwnCurve> OwnCurves;
		FOwnCurve& Own = OwnCurves.FindOrAdd(*It, FOwnCurve{ S.bOverride_FilmSlope != 0, S.FilmSlope, S.bOverride_FilmToe != 0, S.FilmToe });
		const float LookSlope = Mix(&FNagaraBiomeProfile::FilmSlope), LookToe = Mix(&FNagaraBiomeProfile::FilmToe);
		S.bOverride_FilmSlope = LookSlope >= 0.f ? true : Own.bSlope;
		S.FilmSlope = LookSlope >= 0.f ? LookSlope : Own.Slope;
		S.bOverride_FilmToe = LookToe >= 0.f ? true : Own.bToe;
		S.FilmToe = LookToe >= 0.f ? LookToe : Own.Toe;
		S.bOverride_AutoExposureBias = true;
		S.AutoExposureBias = Mix(&FNagaraBiomeProfile::ExposureBias);
		S.bOverride_AutoExposureMinBrightness = true;
		S.AutoExposureMinBrightness = -2.2f;
		S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMaxBrightness = 3.5f;
		S.bOverride_BloomThreshold = true;
		S.BloomThreshold = 1.2f;
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_ATMOS mood %s (blend %+.2f): sun %.0f deg, shafts %.1f, saturation %.2f, sky blue x%.2f haze x%.1f"),
		Here.Name, SignedBlend, Mix(&FNagaraBiomeProfile::SunElevation), Mix(&FNagaraBiomeProfile::SunShafts), Mix(&FNagaraBiomeProfile::Saturation),
		Mix(&FNagaraBiomeProfile::SkyBlue), Mix(&FNagaraBiomeProfile::SkyHaze));
}

void ANagaraMapGenerator::BuildHillCity()
{
	CityStreet.Reset();
	CityClimbSpawns.Reset();
	bCityEnemiesSpawned = false;
	const FNagaraTerrain& T = Terrain->GetTerrain();
	// -NagaraNoCity builds world 1 without the city (to measure what it costs)
	if (!T.Spec.Plan.City.bSet || FParse::Param(FCommandLine::Get(), TEXT("NagaraNoCity")))
	{
		return;
	}
	UNagaraCityLayout* Pieces = CityLayout.LoadSynchronous();
	if (!Pieces || Pieces->Pieces.Num() == 0)
	{
		UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_CITY no layout asset: the hill city is not built"));
		return;
	}
	const FTransform CityWorld = NagaraTerrain::CityLocalFrame(T) * FTransform(Terrain->ToWorld(FVector2D::ZeroVector, 0.f));
	CityWorldFrame = CityWorld;
	CityWallRect = FBox2D(ForceInit);
	CityEntries.Reset();
		// the forest scatter is thinned inside the city's footprint, not cleared (owner targets 2026-12-07: ruins reclaimed by the
	// forest). Trees and plants stay off the pieces' footprints, the street, the market square and the temple court; of the rest a
	// share stays (a hash of the 1 m cell, so a tree and its unseen trunk post stay or go together).
	struct FCityKeepOut { FTransform Local; FBox Box; };
	TArray<FCityKeepOut> KeepOuts;
	for (const FNagaraCityPiece& Piece : Pieces->Pieces)
	{
		if (UStaticMesh* Mesh = Piece.Mesh.LoadSynchronous())
		{
			KeepOuts.Add({ Piece.Local, Mesh->GetBoundingBox().ExpandBy(FVector(CityKeepOutMargin, CityKeepOutMargin, 100000.f)) });
		}
	}
	TArray<FVector2D> StreetLocal2D;
	{
		TMap<int32, FVector2D> Pts;
		for (const FNagaraCityPiece& Piece : Pieces->Pieces)
		{
			const FString Tag = Piece.Tag.ToString();
			if (!Piece.Mesh.ToSoftObjectPath().IsValid() && Tag.StartsWith(TEXT("street_")))
			{
				Pts.Add(FCString::Atoi(*Tag.Mid(7)), FVector2D(Piece.Local.GetLocation()));
			}
		}
		Pts.KeySort(TLess<int32>());
		for (const TPair<int32, FVector2D>& P : Pts) { StreetLocal2D.Add(P.Value); }
	}
	auto DistToStreet = [&](const FVector2D& P)
	{
		float Best = BIG_NUMBER;
		for (int32 i = 0; i + 1 < StreetLocal2D.Num(); ++i)
		{
			const FVector2D A = StreetLocal2D[i], AB = StreetLocal2D[i + 1] - A;
			const float Len2 = FVector2D::DotProduct(AB, AB);
			const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f) : 0.f;
			Best = FMath::Min(Best, FVector2D::Distance(P, A + AB * U));
		}
		return Best;
	};
	// true where nothing may grow or be dressed: footprints, street, market square, temple court (city frame)
	auto CityKeepClear = [&](const FVector& CityPos, float StreetClear)
	{
		if (DistToStreet(FVector2D(CityPos)) < StreetClear) { return true; }
		if (CityPos.X > 300.f && CityPos.X < 2500.f && FMath::Abs(CityPos.Y) < 2500.f) { return true; }
		if (CityPos.X > 9100.f && CityPos.X < 10700.f && FMath::Abs(CityPos.Y) < 1700.f) { return true; }
		for (const FCityKeepOut& K : KeepOuts)
		{
			if (K.Box.IsInside(K.Local.InverseTransformPosition(CityPos))) { return true; }
		}
		return false;
	};
	int32 Cleared = 0;
	for (FBatch& B : Batches)
	{
		const bool bTreeBatch = B.Mesh == CylinderMesh || TreeMeshes.Contains(B.Mesh);
		const float Keep = bTreeBatch ? CityForestKeepTrees : CityForestKeepPlants;
		Cleared += B.Instances.RemoveAll([&](const FTransform& X)
		{
			if (!NagaraTerrain::IsInsideCity(T, Terrain->ToLocal(X.GetLocation()), 300.f)) { return false; }
			const FVector At = X.GetLocation();
			const uint32 H = HashCombine(GetTypeHash(FMath::FloorToInt(At.X / 100.f)), GetTypeHash(FMath::FloorToInt(At.Y / 100.f)));
			if (float(H & 0xFFFF) / 65535.f >= Keep) { return true; }
			return CityKeepClear(CityWorld.InverseTransformPosition(At), 250.f);
		});
	}
	NumInstances -= Cleared;

	TMap<int32, FVector> Street;
	TArray<FVector> Adds;
	int32 Placed = 0;
	for (const FNagaraCityPiece& Piece : Pieces->Pieces)
	{
		const FTransform W = Piece.Local * CityWorld;
		const FString Tag = Piece.Tag.ToString();
		if (UStaticMesh* Mesh = Piece.Mesh.LoadSynchronous())
		{
			AddShape(Mesh, nullptr, W, true);
			++Placed;
			const FString Name = Mesh->GetName();
			if (Tag == TEXT("temple")) { CityHallFrame = W; }
			if (Name.StartsWith(TEXT("SM_City_Wall_")) || Name.StartsWith(TEXT("SM_City_Gate_")))
			{
				CityWallRect += FVector2D(Piece.Local.GetLocation());
				if (Name.StartsWith(TEXT("SM_City_Gate_")) || Name.StartsWith(TEXT("SM_City_Wall_Breach")))
				{
					CityEntries.Add(W.GetLocation());
				}
			}
		}
		else if (Tag.StartsWith(TEXT("street_")))
		{
			Street.Add(FCString::Atoi(*Tag.Mid(7)), W.GetLocation());
		}
		else if (Tag == TEXT("climb_spawn"))
		{
			CityClimbSpawns.Add(W.GetLocation());
		}
		else if (Tag == TEXT("boss_add"))
		{
			Adds.Add(W.GetLocation());
		}
		else if (Tag == TEXT("door_back"))
		{
			// a 4 m x 6 m opening in the hall's back wall; the slab fills its 2 m depth
			TempleDoor = GetWorld()->SpawnActor<ANagaraTempleDoor>(ANagaraTempleDoor::StaticClass(), W.GetLocation(), W.Rotator());
			if (TempleDoor)
			{
				TempleDoor->Setup(CubeMesh, RuinMat, FVector(200.f, 400.f, 600.f));
			}
		}
	}
	Street.KeySort(TLess<int32>());
	for (const TPair<int32, FVector>& P : Street)
	{
		CityStreet.Add(P.Value);
	}
	// packed earth instead of lawn: the street, the market square and the temple court (soft edges 1.5 m, plan 2026-12-07)
	{
		auto Strip = [&](const TArray<FVector>& WorldPts, float HalfW, uint8 Peak)
		{
			TArray<FVector2D> Local;
			for (const FVector& P : WorldPts) { Local.Add(Terrain->ToLocal(P)); }
			Terrain->PaintDirtAfterBuild(Local, HalfW, 150.f, Peak);
		};
		auto InCity = [&](float X, float Y) { return CityWorld.TransformPosition(FVector(X, Y, 0.f)); };
		Strip(CityStreet, 300.f, 235);
		Strip({ InCity(500.f, 0.f), InCity(2300.f, 0.f) }, 2300.f, 215);       // market square (stalls span y +-2400)
		Strip({ InCity(9300.f, 0.f), InCity(10500.f, 0.f) }, 1500.f, 215);     // temple court
	}
	// dressing (plan phase 2, 2026-12-07): ferns and weeds, mossy boulders, roots and hanging vines at the foot of the walls,
	// houses, shrines and the temple, off the street (2 m) and the market and court. Already imported meshes, no collision.
	{
		FRandomStream Rng(Layout.Seed * 131 + 977);
		int32 Ferns = 0, Rocks = 0, Roots = 0, Vines = 0;
		auto GroundAt = [&](const FVector& CityPos)
		{
			FVector W = CityWorld.TransformPosition(CityPos);
			W.Z = Terrain->GroundZAt(W);
			return W;
		};
		for (const FNagaraCityPiece& Piece : Pieces->Pieces)
		{
			UStaticMesh* Mesh = Piece.Mesh.Get();
			if (!Mesh) { continue; }
			const FString Name = Mesh->GetName();
			const bool bWall = Name.StartsWith(TEXT("SM_City_Wall_")) || Name.StartsWith(TEXT("SM_City_Gate_")) || Name.StartsWith(TEXT("SM_City_TerraceWall_"));
			const bool bTemple = Name.StartsWith(TEXT("SM_POI_GrandTemple"));
			const bool bBuilt = Name.StartsWith(TEXT("SM_City_House_")) || Name.StartsWith(TEXT("SM_City_Shrine_")) || Name.StartsWith(TEXT("SM_City_Niche_")) || bTemple;
			if (!bWall && !bBuilt) { continue; }
			const FBox Box = Mesh->GetBoundingBox();
			const FVector Size = Box.GetSize();
			const FVector2D Lo(Box.Min.X - 120.f, Box.Min.Y - 120.f), Hi(Box.Max.X + 120.f, Box.Max.Y + 120.f);
			// the walk round the footprint, 120 cm outside it, in mesh space
			TArray<FVector2D> Ring = { Lo, FVector2D(Hi.X, Lo.Y), Hi, FVector2D(Lo.X, Hi.Y), Lo };
			for (int32 e = 0; e + 1 < Ring.Num(); ++e)
			{
				const FVector2D A = Ring[e], B = Ring[e + 1];
				const float Len = FVector2D::Distance(A, B);
				const bool bLongSide = Len > 600.f;
				for (float D = Rng.FRandRange(0.f, 250.f); D < Len; D += Rng.FRandRange(300.f, 600.f))
				{
					const FVector2D P2 = FMath::Lerp(A, B, D / Len);
					const FVector CityPos = Piece.Local.TransformPosition(FVector(P2.X, P2.Y, 0.f));
					const FVector Outward = Piece.Local.TransformVector(FVector((B - A).Y, -(B - A).X, 0.f)).GetSafeNormal2D();
					if (DistToStreet(FVector2D(CityPos)) < 200.f) { continue; }
					if (CityPos.X > 300.f && CityPos.X < 2500.f && FMath::Abs(CityPos.Y) < 2500.f) { continue; }
					if (CityPos.X > 9100.f && CityPos.X < 10700.f && FMath::Abs(CityPos.Y) < 1700.f) { continue; }
					const FVector Ground = GroundAt(CityPos);
					const float Roll = Rng.FRand();
					if (Roll < 0.55f && UndergrowthMeshes.Num() > 0)
					{
						AddPlantCluster(Ground, Rng, Rng.RandRange(3, 6), 110.f);
						++Ferns;
					}
					else if (Roll < 0.70f && RockMeshes.Num() > 0)
					{
						UStaticMesh* Rock = PickMesh(RockMeshes, Rng);
						const float Big = FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f);
						AddModelScaled(Rock, Ground - FVector(0.f, 0.f, 12.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(60.f, 150.f) / Big, true, 5500.f);
						++Rocks;
					}
					else if (Roll < 0.78f && RootMeshes.Num() > 0)
					{
						AddModelScaled(PickMesh(RootMeshes, Rng), Ground - FVector(0.f, 0.f, 15.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Rng.FRandRange(1.2f, 2.0f), true, 5500.f);
						++Roots;
					}
					else if (Roll < 0.90f && !bTemple && bLongSide && Size.Z > 300.f && HangingVineMeshes.Num() > 0)
					{
						// a vine curtain on the wall face: top-pivoted mesh hung from near the wall top, scaled to the wall height
						UStaticMesh* Vine = PickMesh(HangingVineMeshes, Rng);
						const FBox VB = Vine->GetBoundingBox();
						const float Hang = FMath::Min(Size.Z * 0.8f, 700.f);
						const float K = Hang / FMath::Max(float(VB.GetSize().Z), 1.f);
						const FVector OnWall = Ground - Outward * 100.f + FVector(0.f, 0.f, FMath::Min(Size.Z, 900.f) - 40.f);
						const FRotator Rot(0.f, FMath::RadiansToDegrees(FMath::Atan2(Outward.Y, Outward.X)) + 90.f, 0.f);
						AddShape(Vine, nullptr, FTransform(Rot, OnWall, FVector(K)), false, true, true, 5500.f);
						++Vines;
					}
				}
			}
		}
		// round 7: the main gate gets its own dressing (the ring walk above leaves the arch bare): at the inner and outer faces,
		// ferns, mossy boulders and a vine curtain on each side of the opening, never within 2 m of the street
		int32 GateFerns = 0, GateRocks = 0, GateVines = 0;
		for (const FNagaraCityPiece& Piece : Pieces->Pieces)
		{
			UStaticMesh* Mesh = Piece.Mesh.Get();
			if (!Mesh || Mesh->GetName() != TEXT("SM_City_Gate_Main_A")) { continue; }
			const FBox Box = Mesh->GetBoundingBox();
			FBox InCityBox(ForceInit);
			for (int32 i = 0; i < 8; ++i)
			{
				InCityBox += Piece.Local.TransformPosition(FVector((i & 1) ? Box.Max.X : Box.Min.X, (i & 2) ? Box.Max.Y : Box.Min.Y, (i & 4) ? Box.Max.Z : Box.Min.Z));
			}
			const float FaceX[2] = { float(InCityBox.Min.X), float(InCityBox.Max.X) };   // outer, inner (the street climbs along +X)
			const float WallTop = FMath::Min(float(InCityBox.Max.Z), 900.f);
			FRandomStream GateRng(Layout.Seed * 17 + 3);   // round 10b: its own stream, so the framing does not move the vine curtains below
			// round 10b: what the TargetGate camera sees THROUGH the arch: fern carpets, boulders and 4-24 m inside the gate, to the sides of the road
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				for (int32 k = 0; k < 20; ++k)
				{
					const FVector CityPos(FaceX[1] + GateRng.FRandRange(400.f, 2400.f), float(Side) * GateRng.FRandRange(450.f, 1500.f), 0.f);
					if (DistToStreet(FVector2D(CityPos)) < 350.f) { continue; }
					const FVector Ground = GroundAt(CityPos);
					if (k < 13 && UndergrowthMeshes.Num() > 0) { AddPlantCluster(Ground, GateRng, GateRng.RandRange(9, 13), 190.f, true); ++GateFerns; }
					else if (k < 17 && RockMeshes.Num() > 0)
					{
						UStaticMesh* Rock = PickMesh(RockMeshes, GateRng);
						const float Big = FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f);
						const float RockSize = GateRng.FRandRange(160.f, 320.f);
						AddModelScaled(Rock, Ground - FVector(0.f, 0.f, 15.f), FRotator(0.f, GateRng.FRandRange(0.f, 360.f), 0.f), RockSize / Big, true, 9000.f);
						++GateRocks;
						AddPlantCluster(Ground + FVector(RockSize * 0.5f, 0.f, 0.f), GateRng, GateRng.RandRange(6, 9), 90.f, true);
					}
				}
			}
			// round 10: the TargetGate camera stands 6.5 m outside the arch and looks in: boulders with fern carpets round them and
			// plain fern carpets in the near and mid ground either side of the road, so the opening is framed (entrence.png)
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				for (int32 k = 0; k < 10; ++k)
				{
					const FVector CityPos(FaceX[0] - GateRng.FRandRange(150.f, 750.f), float(Side) * GateRng.FRandRange(230.f, 520.f), 0.f);
					if (DistToStreet(FVector2D(CityPos)) < 200.f) { continue; }
					const FVector Ground = GroundAt(CityPos);
					if (k < 6 && UndergrowthMeshes.Num() > 0) { AddPlantCluster(Ground, GateRng, GateRng.RandRange(9, 13), 170.f, true); ++GateFerns; }
					else if (RockMeshes.Num() > 0)
					{
						UStaticMesh* Rock = PickMesh(RockMeshes, GateRng);
						const float Big = FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f);
						const float RockSize = GateRng.FRandRange(190.f, 340.f);
						AddModelScaled(Rock, Ground - FVector(0.f, 0.f, 15.f), FRotator(0.f, GateRng.FRandRange(0.f, 360.f), 0.f), RockSize / Big, true, 6500.f);
						++GateRocks;
						for (int32 t = 0; t < 3 && UndergrowthMeshes.Num() > 0; ++t)
						{
							const float A = GateRng.FRandRange(0.f, 2.f * PI);
							const FVector Tuck = Ground + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * RockSize * 0.5f;
							if (DistToStreet(FVector2D(CityWorld.InverseTransformPosition(Tuck))) < 200.f) { continue; }
							AddPlantCluster(Tuck, GateRng, GateRng.RandRange(6, 9), 80.f, true);
							++GateFerns;
						}
					}
				}
			}
			for (int32 Face = 0; Face < 2; ++Face)
			{
				const float Out = Face == 0 ? -1.f : 1.f;
				for (int32 Side = -1; Side <= 1; Side += 2)
				{
					const float SideF = float(Side);
					for (int32 k = 0; k < 12; ++k)
					{
						const float Y = SideF * Rng.FRandRange(300.f, FMath::Max(float(InCityBox.Max.Y) * 0.9f, 700.f));
						const FVector CityPos(FaceX[Face] + Out * Rng.FRandRange(60.f, 320.f), Y, 0.f);
						if (DistToStreet(FVector2D(CityPos)) < 200.f) { continue; }
						const FVector Ground = GroundAt(k >= 10 ? FVector(FaceX[Face] + Out * 120.f, Y, 0.f) : CityPos);
						if (k < 7 && UndergrowthMeshes.Num() > 0) { AddPlantCluster(Ground, Rng, Rng.RandRange(7, 10), 140.f, true); ++GateFerns; }   // round 8: denser, ferns only
						else if (k < 10 && RockMeshes.Num() > 0)
						{
							UStaticMesh* Rock = PickMesh(RockMeshes, Rng);
							const float Big = FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f);
							const float RockSize = Rng.FRandRange(150.f, 260.f);
							AddModelScaled(Rock, Ground - FVector(0.f, 0.f, 15.f), FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), RockSize / Big, true, 6500.f);
							++GateRocks;
							// round 8: ferns tucked round the base so the boulder looks grown-in (3 clumps on the ring at 0.45 x its size)
							for (int32 t = 0; t < 3 && UndergrowthMeshes.Num() > 0; ++t)
							{
								const float A = Rng.FRandRange(0.f, 2.f * PI);
								const FVector Tuck = Ground + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * RockSize * 0.45f;
								if (DistToStreet(FVector2D(CityWorld.InverseTransformPosition(Tuck))) < 200.f) { continue; }
								AddPlantCluster(Tuck, Rng, Rng.RandRange(5, 7), 70.f, true);
								++GateFerns;
							}
						}
						else if (HangingVineMeshes.Num() > 0)
						{
							UStaticMesh* Vine = PickMesh(HangingVineMeshes, Rng);
							const FBox VB = Vine->GetBoundingBox();
							const float K = FMath::Min(WallTop * 0.8f, 700.f) / FMath::Max(float(VB.GetSize().Z), 1.f);
							const FVector Outward = CityWorld.TransformVector(FVector(Out, 0.f, 0.f));
							const FVector OnWall = Ground - Outward * 100.f + FVector(0.f, 0.f, WallTop - 40.f);
							const FRotator Rot(0.f, FMath::RadiansToDegrees(FMath::Atan2(Outward.Y, Outward.X)) + 90.f, 0.f);
							AddShape(Vine, nullptr, FTransform(Rot, OnWall, FVector(K)), false, true, true, 6500.f);
							++GateVines;
						}
					}
				}
			}
		}
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY gate dressing: %d plant clusters, %d boulders, %d vine curtains"), GateFerns, GateRocks, GateVines);
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY dressing: %d plant clusters, %d boulders, %d roots, %d vine curtains; forest kept %d instances (trees %.0f%%, plants %.0f%%)"),
			Ferns, Rocks, Roots, Vines, NumInstances, CityForestKeepTrees * 100.f, CityForestKeepPlants * 100.f);
	}
	CityHallCentre = FVector::ZeroVector;
	for (const FVector& A : Adds)
	{
		CityHallCentre += A / FMath::Max(Adds.Num(), 1);
	}
	// a soft fill inside the main gate so the shadowed entrance reads (shot_score: TargetGate p50 brightness 0.05, crushed blacks 0.21)
	AddLight(CityWorld.TransformPosition(FVector(250.f, 0.f, 420.f)), 9000.f, FLinearColor(1.f, 0.9f, 0.78f), 1800.f);
	// mood: no fire in the city; a soft cool fill so the hall floor reads (the world's own height fog does the mist: the Namaqualand fog-card material lacks the instancing flag)
	AddLight(CityHallCentre + FVector(0.f, 0.f, 500.f), 70000.f, FLinearColor(0.75f, 0.85f, 1.f), 4200.f);   // 2026-12-07: 15000 left the walls and pillars black
	// round 9b: the temple stair read dark and muddy green (owner, Screenshot_1.png): two warm shadowless fills above the upper stair so moss and steps show; the forest shade stays deep
	if (CityStreet.Num() >= 12)
	{
		// round 10: the two fills read as a spotlight pool: three softer ones, higher and wider, so the light washes the stair
		for (int32 FromEnd : { 8, 5, 2 })   // round 10b: the idx-11 light made a hot patch on the gravel seen through the arch
		{
			AddLight(FVector(CityStreet[CityStreet.Num() - FromEnd].X, CityStreet[CityStreet.Num() - FromEnd].Y, Terrain->GroundZAt(CityStreet[CityStreet.Num() - FromEnd]) + 520.f), 24000.f, FLinearColor(0.96f, 0.92f, 0.8f), 3200.f);
		}
	}
	// round 9: warm rim and accent lights so the obsidian catches specular highlights (shadowless points, low and to the sides)
	if (TempleDoor && Adds.Num() > 0)
	{
		const FVector DoorAt = TempleDoor->GetActorLocation();
		const FVector Into = (CityHallCentre - DoorAt).GetSafeNormal2D();
		const FVector Side = FVector(-Into.Y, Into.X, 0.f);
		float HallHalf = 0.f;   // how far the boss spawn points reach from the centre: the rims stay inside the hall
		for (const FVector& A : Adds) { HallHalf = FMath::Max(HallHalf, float(FVector::Dist2D(A, CityHallCentre))); }
		const float RimOut = FMath::Clamp(HallHalf * 0.8f, 300.f, 950.f);
		for (float Sgn : { -1.f, 1.f })
		{
			AddLight(DoorAt + Into * 260.f + Side * (330.f * Sgn) + FVector(0.f, 0.f, 150.f), 5200.f, FLinearColor(1.f, 0.60f, 0.26f), 1000.f);
			AddLight(CityHallCentre + Side * (RimOut * Sgn) + FVector(0.f, 0.f, 120.f), 8000.f, FLinearColor(1.f, 0.66f, 0.30f), 1700.f);
		}
	}
	BuildBossHall(CityHallFrame);
	BuildBossFight();
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY built: %d pieces, %d street points, %d climb spawn candidates, %d forest instances cleared, door %s"),
		Placed, CityStreet.Num(), CityClimbSpawns.Num(), Cleared, TempleDoor ? TEXT("yes") : TEXT("NO"));
}

void ANagaraMapGenerator::BuildBossHall(const FTransform& HallW)
{
	// PLACEHOLDER kit (SM_Boss_*, Blender-made): everything is placed in the temple frame, floor z 0, inside x 900..3900, y +-1500, entrance at -X.
	// The fight floor is the square of +-1000 around x 2400; nothing but the dais edge reaches into it. Lights: shadowless, 9 in all.
	if (FParse::Param(FCommandLine::Get(), TEXT("NagaraNoBossHall")))
	{
		return;
	}
	auto Load = [](const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/World/City/BossHall/SM_Boss_%s/SM_Boss_%s.SM_Boss_%s"), Name, Name, Name)); };
	UStaticMesh* Torch = Load(TEXT("Torch_Wall_A"));
	UStaticMesh* Flame = Load(TEXT("FlameCard"));
	UStaticMesh* Brazier = Load(TEXT("Brazier_Tall_A"));
	UStaticMesh* Dais = Load(TEXT("Dais_Altar_A"));
	UStaticMesh* Throne = Load(TEXT("Throne"));
	if (!Torch || !Flame || !Brazier || !Dais || !Throne)
	{
		UE_LOG(LogNagaraMap, Warning, TEXT("NAGARA_CITY bosshall: kit meshes missing, hall left bare"));
		return;
	}
	int32 Pieces = 0, Torches = 0, Lights = 0;
	auto Put = [&](UStaticMesh* M, const FVector& L, float Yaw, float Scale = 1.f, bool bCollide = false, bool bShadow = true)
	{
		if (!M) { return; }
		AddShape(M, nullptr, FTransform(HallW.GetRotation() * FRotator(0.f, Yaw, 0.f).Quaternion(), HallW.TransformPosition(L), FVector(Scale)), bCollide, true, bShadow);
		++Pieces;
	};
	auto Lamp = [&](const FVector& L, float Intensity, const FLinearColor& Color, float Radius) { AddLight(HallW.TransformPosition(L), Intensity, Color, Radius); ++Lights; };
	const FLinearColor Fire(1.f, 0.55f, 0.22f), Cold(0.4f, 0.85f, 1.f);
	const float WallY = 1498.f, BackX = 3898.f, TorchZ = 280.f;

	// wall torches: socket Flame (-46.6,0,60.7), Light (-58.1,0,78.8) in the torch's frame (it points -X from the mount)
	struct FTorchSpot { float X, Y, Yaw; int32 Group; };
	const TArray<FTorchSpot> Spots = {
		{ 1230.f, WallY, 90.f, 0 }, { 1675.f, WallY, 90.f, 0 }, { 3125.f, WallY, 90.f, 1 }, { 3570.f, WallY, 90.f, 1 },
		{ 1230.f, -WallY, -90.f, 2 }, { 1675.f, -WallY, -90.f, 2 }, { 3125.f, -WallY, -90.f, 3 },
		{ BackX, -420.f, 0.f, 4 }, { BackX, 420.f, 0.f, 4 } };
	TMap<int32, TPair<FVector, int32>> GroupLight;
	for (const FTorchSpot& S : Spots)
	{
		const FRotator R(0.f, S.Yaw, 0.f);
		const FVector Mount(S.X, S.Y, TorchZ);
		Put(Torch, Mount, S.Yaw);
		Put(Flame, Mount + R.RotateVector(FVector(-46.6f, 0.f, 56.f)), S.Yaw, 0.8f, false, false);
		TPair<FVector, int32>& G = GroupLight.FindOrAdd(S.Group);
		G.Key += Mount + R.RotateVector(FVector(-58.1f, 0.f, 78.8f));
		++G.Value;
		++Torches;
	}
	for (const TPair<int32, TPair<FVector, int32>>& G : GroupLight)
	{
		Lamp(G.Value.Key / float(G.Value.Value), 4000.f, Fire, 900.f);   // one light per torch group
	}
	// banners above the side-wall torches, chains with their anchors over the fight-floor edge
	UStaticMesh* BannerA = Load(TEXT("Banner_Torn_A"));
	UStaticMesh* BannerB = Load(TEXT("Banner_Torn_B"));
	int32 Alt = 0;
	for (const FTorchSpot& S : Spots)
	{
		if (S.Group < 4) { Put((Alt++ & 1) ? BannerB : BannerA, FVector(S.X, S.Y, 960.f), S.Yaw); }
	}
	UStaticMesh* ChainA = Load(TEXT("Chain_Hang_A"));
	UStaticMesh* ChainB = Load(TEXT("Chain_Hang_B"));
	UStaticMesh* Anchor = Load(TEXT("Chain_Anchor"));
	Alt = 0;
	for (float Y : { -1290.f, 1290.f })
	{
		for (float X : { 1675.f, 2400.f, 3125.f })
		{
			Put(Anchor, FVector(X, Y, 1232.f), 0.f);
			Put((Alt++ & 1) ? ChainB : ChainA, FVector(X, Y, 1245.f), 0.f);
		}
	}
	// back centre: dais with the throne, two braziers beside it (the dais edge reaches 3.2 m into the +-10 m fight square)
	Put(Dais, FVector(3655.f, 0.f, 0.f), 0.f, 1.f, true);
	Put(Throne, FVector(3685.f, 0.f, 66.f), 0.f, 1.f, true);
	Lamp(FVector(3655.f, 0.f, 256.f), 1500.f, Cold, 500.f);
	for (float Y : { 440.f, -520.f })
	{
		Put(Brazier, FVector(3600.f, Y, 0.f), 0.f, 1.f, true);
		Put(Flame, FVector(3600.f, Y, 127.f), 0.f, 1.5f, false, false);
		Lamp(FVector(3600.f, Y, 180.f), 12000.f, Fire, 1400.f);
	}
	// wall dressing in the gaps between the pillars (the back wall: relief B, mask; the -y wall: relief A)
	Put(Load(TEXT("WallRelief_B")), FVector(BackX, -890.f, 0.f), 0.f);
	Put(Load(TEXT("MaskRelief")), FVector(BackX, 1215.f, 200.f), 0.f);
	Put(Load(TEXT("WallRelief_A")), FVector(3570.f, -WallY, 0.f), -90.f);
	// the back door: a grate on the hall side of the slab, no collision so the opened door stays clear
	Put(Load(TEXT("Grate_BackDoor_A")), FVector(3890.f, -1275.f, 0.f), 0.f);
	// dressing off the fight floor, all without collision except the fallen column
	Put(Load(TEXT("Column_Fallen_A")), FVector(3560.f, 960.f, 30.f), 90.f, 0.6f, true);
	Put(Load(TEXT("Rubble_A")), FVector(1250.f, 880.f, 0.f), 30.f, 0.6f);
	Put(Load(TEXT("Rubble_B")), FVector(3560.f, -880.f, 0.f), 200.f, 0.5f);
	Put(Load(TEXT("Bones_A")), FVector(1250.f, -880.f, 0.f), 70.f);
	Put(Load(TEXT("Bones_B")), FVector(1280.f, 560.f, 0.f), 160.f, 0.8f);
	Put(Load(TEXT("Bones_C")), FVector(1250.f, 1200.f, 0.f), 20.f);
	// pale cyan fungus in four corners; only the cluster with a light socket lights
	UStaticMesh* FungusA = Load(TEXT("Fungus_A"));
	UStaticMesh* FungusB = Load(TEXT("Fungus_B"));
	Put(FungusA, FVector(1130.f, 1420.f, 0.f), 0.f);
	Put(Load(TEXT("Fungus_C")), FVector(1130.f, -1420.f, 0.f), 40.f, 0.7f);
	Put(FungusB, FVector(3560.f, 1420.f, 0.f), 0.f);
	Put(FungusA, FVector(3560.f, -1420.f, 0.f), 90.f);
	Lamp(FVector(3560.f, 1420.f, 70.f), 500.f, Cold, 280.f);
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_CITY bosshall: %d pieces, %d torches, %d lights; hall frame %s"), Pieces, Torches, Lights, *HallW.GetLocation().ToCompactString());
}

// ------------------------------------------------------------------ boss fight (M2 step 2; PLACEHOLDER names)

void ANagaraMapGenerator::BuildBossFight()
{
	if (!RaiderClass || !TempleDoor || !CubeMesh || FParse::Param(FCommandLine::Get(), TEXT("NagaraNoBoss")) || FParse::Param(FCommandLine::Get(), TEXT("NagaraNoBossHall")))
	{
		return;
	}
	UWorld* World = GetWorld();
	const FTransform& HW = CityHallFrame;
	// 3. the boss on the Owing Seat's foot, asleep. Tether centre = the seat (dais + throne at hall-local x 3655); radius 1000 keeps its front edge at x 2655,
	//    so the entrance half of the hall (x < 2400) is safe
	const FVector SeatLocal(3655.f, 0.f, 0.f), StartLocal(3250.f, 0.f, 0.f);
	const FVector Up(0.f, 0.f, 95.f);   // the elite capsule's centre above the floor
	const FRotator Face(0.f, HW.Rotator().Yaw + 180.f, 0.f);
	if (ANagaraBoss* B = World->SpawnActorDeferred<ANagaraBoss>(ANagaraBoss::StaticClass(), FTransform(Face, HW.TransformPosition(StartLocal) + Up), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		B->SetBodyFrom(GetDefault<ANagaraEnemy>(RaiderClass));
		B->SetTetherCentre(HW.TransformPosition(SeatLocal) + Up);
		B->OnBossDefeated.AddDynamic(this, &ANagaraMapGenerator::OnHallBossDefeated);
		B->FinishSpawning(FTransform(Face, B->AdjustedForBody(HW.TransformPosition(StartLocal) + Up)));
		HallBoss = B;
		BossMeasureAt = World->GetTimeSeconds() + 3.0;   // the front seal is measured once the city's collision has registered
		const float Radius = B->GetTetherRadius();
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS built: seat at hall-local x %.0f, boss start x %.0f, tether radius %.0f cm, front seal measured in 3 s"), SeatLocal.X, StartLocal.X, Radius);
	}
}


void ANagaraMapGenerator::BuildFrontSeal()
{
	bBossSealBuilt = true;
	ANagaraBoss* Boss = HallBoss.Get();
	UWorld* World = GetWorld();
	const FTransform& HW = CityHallFrame;
	// 1. measure the hall's front wall and its doorway (hall-local cm): the wall is the x where most of the width is blocked at chest height;
	//    the doorway is the free stretch of y around where the street ends
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BossHallMeasure), false);
	const FCollisionShape Probe = FCollisionShape::MakeSphere(18.f);
	auto Blocked = [&](float X, float Y) { return World->OverlapBlockingTestByChannel(HW.TransformPosition(FVector(X, Y, 130.f)), FQuat::Identity, ECC_WorldStatic, Probe, Q); };
	float WallX0 = 1.0e9f, WallX1 = -1.0e9f;
	for (float X = 300.f; X <= 1300.f; X += 20.f)
	{
		int32 Hit = 0, N = 0;
		for (float Y = -1500.f; Y <= 1500.f; Y += 25.f) { ++N; Hit += Blocked(X, Y) ? 1 : 0; }
		if (Hit * 2 > N) { WallX0 = FMath::Min(WallX0, X); WallX1 = FMath::Max(WallX1, X); }
	}
	const bool bFound = WallX1 >= WallX0;
	float GapY0 = -300.f, GapY1 = 300.f, Depth = 200.f;
	BossDoorLocalX = 900.f;
	if (bFound)
	{
		BossDoorLocalX = (WallX0 + WallX1) * 0.5f;
		Depth = FMath::Clamp(WallX1 - WallX0 + 40.f, 120.f, 360.f);
		const float StreetY = CityStreet.Num() > 0 ? float(HW.InverseTransformPosition(CityStreet.Last()).Y) : 0.f;
		float Start = FMath::Clamp(StreetY, -1450.f, 1450.f);
		for (float D = 0.f; D <= 1500.f && Blocked(BossDoorLocalX, Start); D += 25.f) { Start = FMath::Clamp(StreetY + ((int32(D / 25.f) & 1) ? -D : D), -1450.f, 1450.f); }
		GapY0 = GapY1 = Start;
		while (GapY0 > -1500.f && !Blocked(BossDoorLocalX, GapY0 - 25.f)) { GapY0 -= 25.f; }
		while (GapY1 < 1500.f && !Blocked(BossDoorLocalX, GapY1 + 25.f)) { GapY1 += 25.f; }
	}
	BossDoorLocalY = (GapY0 + GapY1) * 0.5f;
	const float GapWidth = GapY1 - GapY0 + 50.f;
	// 2. the front seal: spawned OPEN (no collision, invisible, nothing for the navmesh); Close() shuts it
	FrontSeal = World->SpawnActor<ANagaraTempleDoor>(ANagaraTempleDoor::StaticClass(), HW.TransformPosition(FVector(BossDoorLocalX, BossDoorLocalY, 0.f)), HW.Rotator());
	if (FrontSeal)
	{
		FrontSeal->Setup(CubeMesh, RuinMat, FVector(Depth, GapWidth + 40.f, 600.f));
		FrontSeal->SetFrontSeal(true);
		FrontSeal->Open();
	}
	if (Boss)
	{
		const FVector SeatLocal(3655.f, 0.f, 0.f);
		const float Radius = Boss->GetTetherRadius();
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS hall: front wall x %.0f..%.0f (%s), doorway y %.0f..%.0f (centre %.0f, width %.0f), seal slab %.0f deep; seat x %.0f is %.1f m from the doorway; hall x 900..3900 y +-1500 (half-size %.1f m x %.1f m); tether radius %.0f cm reaches x %.0f at its nearest (entrance half x < 2400 safe: %s); street end at hall-local (%.0f, %.0f)"),
			bFound ? WallX0 : 900.f, bFound ? WallX1 : 900.f, bFound ? TEXT("measured") : TEXT("FALLBACK, nothing found"), GapY0, GapY1, BossDoorLocalY, GapY1 - GapY0, Depth,
			SeatLocal.X, (SeatLocal.X - BossDoorLocalX) / 100.f, 1500.f / 100.f, 3000.f / 100.f / 2.f, Radius, SeatLocal.X - Radius, (SeatLocal.X - Radius) >= 2400.f ? TEXT("yes") : TEXT("NO"),
			CityStreet.Num() > 0 ? HW.InverseTransformPosition(CityStreet.Last()).X : 0.0, CityStreet.Num() > 0 ? HW.InverseTransformPosition(CityStreet.Last()).Y : 0.0);
	}
}

void ANagaraMapGenerator::TickBossHall()
{
	ANagaraBoss* B = HallBoss.Get();
	if (B && !bBossSealBuilt && GetWorld()->GetTimeSeconds() >= BossMeasureAt && BossMeasureAt > 0.0)
	{
		BuildFrontSeal();
	}
	if (!B || !FrontSeal)
	{
		return;
	}
	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	const INagaraCombatTarget* HeroCT = Cast<INagaraCombatTarget>(Hero);
	if (!Hero || !HeroCT || !B->IsCombatAlive())
	{
		return;
	}
	const bool bHeroDead = !HeroCT->IsCombatAlive();
	if (bBossFightStarted)
	{
		if (bHeroDead)
		{
			FrontSeal->Open();   // the hero's death reopens the front doors
			bBossFightStarted = false;
			UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS the hero died: the front seal reopens"));
		}
		return;
	}
	if (bHeroDead || (bCheck && !bBossFightArmed) || B->GetBossState() != ENagaraBossState::Asleep)
	{
		return;
	}
	// the trigger plane: the hero is past the doorway by the slab's depth (so the closing slab never lands on him), inside the hall
	const FVector L = CityHallFrame.InverseTransformPosition(Hero->GetActorLocation());
	if (L.X >= BossDoorLocalX + 200.f && L.X <= 3900.f && FMath::Abs(L.Y) <= 1500.f && FMath::Abs(L.Z) < 400.f)
	{
		FrontSeal->Close();
		B->Wake();
		bBossFightStarted = true;
		BossFightWokeAt = GetWorld()->GetTimeSeconds();
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS the hero crossed the trigger plane at hall-local (%.0f, %.0f): front seal closed, the boss wakes"), L.X, L.Y);
	}
}

void ANagaraMapGenerator::OnHallBossDefeated()
{
	if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>()) { Route->ForestHallCleared(); }
	if (FrontSeal) { FrontSeal->Open(); }
	if (TempleDoor) { TempleDoor->Open(); }
	bBossFightStarted = false;
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS defeated: front seal and back door open"));
}

void ANagaraMapGenerator::GoToBossHall()
{
	ANagaraCharacter* P = Player.Get();
	if (!P || CityStreet.Num() == 0)
	{
		UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS nagara.GoBoss: no hill city in this level"));
		return;
	}
	P->SetActorLocation(CityStreet.Last() + FVector(0.f, 0.f, P->GetSimpleCollisionHalfHeight() + 10.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
	{
		PC->SetControlRotation(FRotator(-5.f, CityHallFrame.GetUnitAxis(EAxis::X).Rotation().Yaw, 0.f));
	}
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_BOSS nagara.GoBoss: hero at the hall entrance"));
}

void ANagaraMapGenerator::GoToShrine(int32 Number)
{
	ANagaraCharacter* Hero = Player.Get();
	if (!Hero || !Terrain || Number < 1 || Number > ShrineLocations.Num() || !SiteCenters.IsValidIndex(Layout.Start.X)) { return; }
	const FVector Centre = ShrineLocations[Number - 1];
	const FVector Forward = (Centre - SiteCenters[Layout.Start.X]).GetSafeNormal2D();
	FVector At = Centre - Forward * 1950.f;
	Terrain->UpdateAround(At);
	At.Z = Terrain->GroundZAt(At) + Hero->GetSimpleCollisionHalfHeight() + 12.f;
	Hero->GetCharacterMovement()->StopMovementImmediately();
	if (!Hero->TeleportTo(At, Forward.Rotation())) { return; }
	if (APlayerController* PC = Cast<APlayerController>(Hero->GetController()))
	{
		PC->SetControlRotation(FRotator(3.f, Forward.Rotation().Yaw, 0.f));
	}
	UpdateStreaming();
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_SHRINE arrived #%d at %s"), Number, *At.ToCompactString());
}

static FAutoConsoleCommandWithWorldAndArgs GNagaraGoShrineCmd(
	TEXT("nagara.GoShrine"), TEXT("Visit a numbered forest shrine on the World 1 map, e.g. nagara.GoShrine 1"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World) { return; }
		const int32 Number = Args.Num() ? FCString::Atoi(*Args[0]) : 1;
		for (TActorIterator<ANagaraMapGenerator> It(World); It; ++It) { It->GoToShrine(Number); }
	}));

static FAutoConsoleCommandWithWorld GNagaraGoBossCmd(
	TEXT("nagara.GoBoss"), TEXT("Teleports the hero just outside the boss hall's front entrance (world 1's hill city)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		for (TActorIterator<ANagaraMapGenerator> It(World); It; ++It) { It->GoToBossHall(); }
	}));

void ANagaraMapGenerator::UpdateCityEnemies(const FVector& PlayerLocation, bool bForce)
{
	if (bCityEnemiesSpawned || CityStreet.Num() == 0 || FVector::DistSquared2D(CityStreet[0], PlayerLocation) > FMath::Square(10000.f) && !bForce)
	{
		return;
	}
	bCityEnemiesSpawned = true;
	CityEnemies.Reset();
	const TArray<int32> Picks = NagaraCity::PickClimbSpawns(CityClimbSpawns.Num(), Layout.Seed);
	for (int32 k = 0; k < Picks.Num(); ++k)
	{
		FSpawnSpec Spec;
		Spec.Kind = ESpawn::Enemy;
		Spec.Location = CityClimbSpawns[Picks[k]];
		Spec.Yaw = 180.f;
		Spec.Param = FMath::Max(Layout.Level, 1);
		Spec.bFlag = k == Picks.Num() - 1 && Picks.Num() > 2;   // the last of three or four is the elite
		if (ANagaraEnemy* E = Cast<ANagaraEnemy>(SpawnSpec(0, Spec)))
		{
			E->SetPassive(false);   // the climb enemies are awake
			CityEnemies.Add(E);
		}
	}
}

void ANagaraMapGenerator::UpdateStreamingV2(const FVector& PlayerLocation)
{
	Terrain->UpdateAround(PlayerLocation);
	UpdateCityEnemies(PlayerLocation);
	UpdateWorldPlaces(PlayerLocation);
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
	if (bStoryMode)
	{
		return; // Story checkpoints and triggers manage banners, whispers, and objectives cleanly
	}
	const int32 Here = PlayerCell.X;
	if (SiteCenters.IsValidIndex(Here) && !Runtime[Here].bAnnounced && FVector::DistSquared2D(SiteCenters[Here], PlayerLocation) < FMath::Square(Terrain->GetTerrain().Spec.PadRadius))
	{
		Runtime[Here].bAnnounced = true;
		const TCHAR* Name = nullptr;
		const TCHAR* Objective = nullptr;
		switch (Layout.Chunks[Here].Type) // descriptive placeholders, not lore
		{
		case ENagaraChunkType::Ruin: Name = TEXT("OLD RUIN"); break;
		case ENagaraChunkType::TrapGround: Name = CurrentWorld == 1 ? TEXT("SHRINE") : TEXT("OLD TRAPS"); break; // SHRINE is a PLACEHOLDER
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

void ANagaraMapGenerator::BuildStoryAct1Route()
{
	UWorld* World = GetWorld();
	if (!World || !Terrain || StoryRouteLocal.Num() < 6)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain->GetTerrain();
	auto AtRoute2D = [&](const FVector2D& L, float ExtraZ = 0.f)
	{
		return Terrain->ToWorld(L, NagaraTerrain::SampleHeight(T, L) + ExtraZ);
	};
	auto SegDir = [&](int32 Idx)
	{
		const int32 NextIdx = FMath::Min(Idx + 1, StoryRouteLocal.Num() - 1);
		const int32 PrevIdx = FMath::Max(Idx - 1, 0);
		FVector2D D = StoryRouteLocal[NextIdx] - StoryRouteLocal[PrevIdx];
		if (D.IsNearlyZero()) { D = FVector2D(1.f, 0.f); }
		D.Normalize();
		return FVector(D.X, D.Y, 0.f);
	};

	auto SpawnCheckpoint = [&](FName Id, int32 Beat, const FVector& Loc, bool bCampHub, bool bAllowRevisit,
		const FText& BannerTitle, const FText& BannerSub, const FText& ObjAfter, const FVector& NextGuide)
	{
		const FTransform Xf(FRotator::ZeroRotator, Loc);
		if (ANagaraCheckpoint* CP = World->SpawnActorDeferred<ANagaraCheckpoint>(ANagaraCheckpoint::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			CP->CheckpointId = Id;
			CP->MissionIndex = 1;
			CP->BeatIndex = Beat;
			CP->bIsCampHub = bCampHub;
			CP->bAllowRevisit = bAllowRevisit;
			CP->BannerTitle = BannerTitle;
			CP->BannerSubtitle = BannerSub;
			CP->ObjectiveAfter = ObjAfter;
			CP->bUpdateGuideTarget = !NextGuide.IsNearlyZero();
			CP->NextGuideTarget = NextGuide;
			CP->ConfigureVisualMarker(true);
			CP->FinishSpawning(Xf);
		}
	};

	auto SpawnTrigger = [&](FName Id, const FVector& Loc, const FText& Speaker, const FText& Whisper,
		const FText& BannerTitle, const FText& Obj, const FVector& Guide)
	{
		const FTransform Xf(FRotator::ZeroRotator, Loc);
		if (ANagaraStoryTrigger* Tr = World->SpawnActorDeferred<ANagaraStoryTrigger>(ANagaraStoryTrigger::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Tr->TriggerId = Id;
			Tr->WhisperSpeaker = Speaker;
			Tr->WhisperLine = Whisper;
			Tr->BannerTitle = BannerTitle;
			Tr->NewObjective = Obj;
			Tr->bUpdateGuideTarget = !Guide.IsNearlyZero();
			Tr->GuideTarget = Guide;
			Tr->FinishSpawning(Xf);
		}
	};

	const FVector P0 = AtRoute2D(StoryRouteLocal[0]);
	const FVector P1 = AtRoute2D(StoryRouteLocal[1]);
	const FVector P2 = AtRoute2D(StoryRouteLocal[2]);
	const FVector P3 = AtRoute2D(StoryRouteLocal[3]);
	const FVector P4 = AtRoute2D(StoryRouteLocal[4]);
	const FVector P5 = AtRoute2D(StoryRouteLocal[5]);

	// Beat 0: Broken Outer Gate & First Light (amber flames without white bloom blowout)
	StoryMIDs.Reset();
	UStaticMesh* ConeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	UStaticMesh* FlameMesh = ConeMesh ? ConeMesh : SphereMesh.Get();
	UMaterialInterface* GoldBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Combat/Materials/MI_Astra_Gold"));
	UMaterialInterface* BarrierBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Combat/Materials/MI_Astra_Barrier"));
	UMaterialInstanceDynamic* FireMID = GoldBase ? UMaterialInstanceDynamic::Create(GoldBase, this) : nullptr;
	if (FireMID)
	{
		FireMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.36f, 0.03f));
		FireMID->SetScalarParameterValue(TEXT("Glow"), 0.52f);
		StoryMIDs.Add(FireMID);
	}
	UMaterialInstanceDynamic* PortalMID = BarrierBase ? UMaterialInstanceDynamic::Create(BarrierBase, this) : nullptr;
	if (PortalMID)
	{
		PortalMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.04f, 0.88f, 0.38f));
		PortalMID->SetScalarParameterValue(TEXT("Glow"), 0.85f);
		PortalMID->SetScalarParameterValue(TEXT("Core"), 0.08f);
		PortalMID->SetScalarParameterValue(TEXT("RimStrength"), 0.8f);
		StoryMIDs.Add(PortalMID);
	}
	UMaterialInterface* EmberMat = FireMID ? static_cast<UMaterialInterface*>(FireMID) : (GoldBase ? GoldBase : GoldMat.Get());
	UMaterialInterface* PortalMat = PortalMID ? static_cast<UMaterialInterface*>(PortalMID) : (BarrierBase ? BarrierBase : GoldMat.Get());
	auto AddAccentMesh = [this](UStaticMesh* Mesh, UMaterialInterface* Mat, const FTransform& Xf)
	{
		if (!Mesh || !Mat || !GetRootComponent()) { return; }
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
		Comp->SetStaticMesh(Mesh);
		Comp->SetMaterial(0, Mat);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetCastShadow(false);
		Comp->SetReceivesDecals(false);
		Comp->SetCanEverAffectNavigation(false);
		Comp->SetupAttachment(GetRootComponent());
		Comp->SetWorldTransform(Xf);
		Comp->RegisterComponent();
	};
	auto AddAmberFlame = [&](const FVector& BasePos, float Scale)
	{
		NagaraAudio::AddFire(this, BasePos);
		if (RockMeshes.Num() > 0)
		{
			AddShape(RockMeshes[0], nullptr, FTransform(FRotator(0.f, 25.f, 0.f).Quaternion(), BasePos - FVector(0.f, 0.f, 8.f * Scale), FVector(0.24f, 0.24f, 0.14f) * Scale), false, true, true);
		}
		if (SphereMesh && EmberMat)
		{
			AddAccentMesh(SphereMesh, EmberMat, FTransform(FRotator::ZeroRotator, BasePos + FVector(0.f, 0.f, 10.f * Scale), FVector(0.22f, 0.22f, 0.15f) * Scale));
		}
	};
	{
		FRandomStream GateRng(101);
		const FVector Fwd0 = SegDir(0);
		const FVector Side0(-Fwd0.Y, Fwd0.X, 0.f);
		const FVector GatePos = AtRoute2D(StoryRouteLocal[0] + FVector2D(Fwd0.X, Fwd0.Y) * 750.f);
		const float GateYaw = Fwd0.Rotation().Yaw;
		if (RuinArchMeshes.Num() > 0)
		{
			AddShape(RuinArchMeshes[0], nullptr, FTransform(FRotator(0.f, GateYaw, 0.f).Quaternion(), GatePos - FVector(0.f, 0.f, 10.f), FVector(1.22f, 1.38f, 1.12f)), false, true, true);
			for (float Sgn : { -1.f, 1.f })
			{
				AddPost(GatePos + Side0 * (250.f * Sgn), 58.f, 460.f);
				const FVector ColPos = GatePos + Side0 * (380.f * Sgn) - Fwd0 * 90.f;
				if (RuinColumnMeshes.Num() > 0)
				{
					UStaticMesh* Col = RuinColumnMeshes.Num() > 1 ? RuinColumnMeshes[1].Get() : RuinColumnMeshes[0].Get();
					AddShape(Col, nullptr, FTransform(FRotator(0.f, GateYaw + Sgn * 25.f, 0.f).Quaternion(), ColPos - FVector(0.f, 0.f, 10.f), FVector(1.f)), true, true, true);
					AddAmberFlame(ColPos + FVector(0.f, 0.f, 198.f), 1.05f);
				}
				else
				{
					AddAmberFlame(GatePos + Side0 * (280.f * Sgn) + FVector(0.f, 0.f, 120.f), 1.05f);
				}
				AddStratifiedCliffWall(GatePos + Side0 * (1450.f * Sgn), GateYaw + Sgn * 72.f, 0.78f, GateRng);
			}
		}
		else
		{
			for (float Sgn : { -1.f, 1.f })
			{
				const FVector Pil = GatePos + Side0 * (340.f * Sgn);
				AddBox(Pil - FVector(75.f, 75.f, 20.f), Pil + FVector(75.f, 75.f, 340.f), RuinMat);
				AddCylinder(Pil + FVector(0.f, 0.f, 340.f), 58.f, 26.f, PathMat, true);
				AddAmberFlame(Pil + FVector(0.f, 0.f, 366.f), 1.05f);
			}
			AddShape(CubeMesh, RuinMat, FTransform((FRotator(0.f, GateYaw, 0.f)).Quaternion(),
				GatePos + FVector(0.f, 0.f, 346.f), FVector(1.45f, 8.6f, 0.65f)), true, true, true);
		}
		AddLight(GatePos + FVector(0.f, 0.f, 240.f), 2200.f, FLinearColor(1.f, 0.68f, 0.24f), 1350.f);
		SpawnCheckpoint(TEXT("M1_BrokenGate"), 0, GatePos, false, false,
			NSLOCTEXT("NagaraStory", "GateBanner", "THE OUTER TRAIL"),
			NSLOCTEXT("NagaraStory", "GateSub", "Chapter I"),
			NSLOCTEXT("NagaraStory", "GateObj", "Follow the lantern light east toward smoke"),
			P1);

		const FVector WhisperPos = AtRoute2D(StoryRouteLocal[0] + FVector2D(Fwd0.X, Fwd0.Y) * 1250.f);
		SpawnTrigger(TEXT("M1_FirstLightWhisper"), WhisperPos,
			NSLOCTEXT("NagaraStory", "SpkSelf", "VAYU (PLACEHOLDER)"),
			NSLOCTEXT("NagaraStory", "FirstLightLine", "A forge hearth still burns down the trail. Someone survived."),
			FText::GetEmpty(), FText::GetEmpty(), P1);
	}

	// Beat 1: Torvan's Roadside Forge (Sculpted Basalt Anvil + Warm Brazier + Training Dummy + Torvan NPC)
	{
		FRandomStream ForgeRng(111);
		const FVector Fwd1 = SegDir(1);
		const FVector Side1(-Fwd1.Y, Fwd1.X, 0.f);
		const FVector ForgeAt = P1 + Side1 * 240.f;
		if (RockMeshes.Num() > 0)
		{
			AddModelScaled(PickMesh(RockMeshes, ForgeRng), ForgeAt - FVector(0.f, 0.f, 24.f), FRotator(0.f, 32.f, 0.f), 0.95f, true, 14000.f);
		}
		if (RuinWallMeshes.Num() > 1)
		{
			AddShape(RuinWallMeshes[1], nullptr, FTransform(Side1.Rotation().Quaternion(), ForgeAt + Side1 * 220.f - FVector(0.f, 0.f, 12.f), FVector(0.85f)), true, true, true);
		}
		AddAmberFlame(ForgeAt + FVector(0.f, 0.f, 75.f), 1.0f);
		AddLight(ForgeAt + FVector(0.f, 0.f, 170.f), 2600.f, FLinearColor(1.f, 0.56f, 0.16f), 1200.f);

		if (RaiderClass)
		{
			const FVector DummyLoc = P1 - Side1 * 240.f + FVector(0.f, 0.f, 105.f);
			const FTransform DummyXf(((-Side1).Rotation()), DummyLoc);
			if (ANagaraEnemy* Dummy = World->SpawnActorDeferred<ANagaraEnemy>(RaiderClass, DummyXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Dummy->bPassive = true;
				Dummy->EnemyDisplayName = NSLOCTEXT("NagaraStory", "DummyName", "Practice Sparring Dummy");
				Dummy->ConfigureStats(1000.f, 0.f, 0.f);
				Dummy->FinishSpawning(DummyXf);
			}
		}

		SpawnCheckpoint(TEXT("M1_TorvansForge"), 1, P1, false, false,
			NSLOCTEXT("NagaraStory", "ForgeTitle", "TORVAN'S FORGE"),
			NSLOCTEXT("NagaraStory", "ForgeSub", "A warm anvil beside the ruined way"),
			NSLOCTEXT("NagaraStory", "ForgeObj", "Speak with Torvan at his forge"),
			P2);

		const FTransform NpcXf((-Side1).Rotation(), ForgeAt - Fwd1 * 180.f);
		if (ANagaraInteractable* Torvan = World->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), NpcXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Torvan->InteractId = TEXT("M1_TorvanBoon");
			Torvan->Kind = ENagaraInteractKind::OfferBoon;
			Torvan->PromptLabel = NSLOCTEXT("NagaraStory", "TorvanPrompt", "Speak to Torvan (Learn Technique)");
			Torvan->SpeakerName = NSLOCTEXT("NagaraStory", "TorvanName", "TORVAN (PLACEHOLDER)");
			Torvan->DialogueLine = FText::FromString(NagaraTraits::Line(TEXT("Torvan")));
			Torvan->FollowupObjective = NSLOCTEXT("NagaraStory", "AfterTorvanObj", "Cross the stone bridge to the east");
			Torvan->SurvivorToReunite = TEXT("Torvan");
			Torvan->FlagToMark = TEXT("MetTorvan");
			Torvan->bReusable = false;
			Torvan->bUpdateGuideTarget = true;
			Torvan->GuideTarget = P2;
			if (USkeletalMesh* MannyMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")))
			{
				UAnimationAsset* MannyIdle = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
				UMaterialInterface* TorvanMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Combat/Materials/MI_NPC_Torvan"));
				Torvan->SetNpcCharacter(MannyMesh, MannyIdle, TorvanMat ? TorvanMat : RuinMat.Get());
			}
			Torvan->FinishSpawning(NpcXf);
		}
	}

	// Beat 2: Handcrafted Obsidian-Gold Stone Bridge + Natural Grotto Tunnel + 2-Raider Encounter
	{
		FRandomStream BridgeRng(202);
		const FVector Fwd2 = SegDir(2);
		const FVector Side2(-Fwd2.Y, Fwd2.X, 0.f);
		const FQuat BridgeRot = Fwd2.Rotation().Quaternion();

		// Place walk-through mossy rock grotto midway between Forge and Bridge Approach when span >= 2200 cm
		if (FVector2D::Distance(StoryRouteLocal[1], StoryRouteLocal[2]) >= 2200.f)
		{
			const FVector2D GorgeMid = FMath::Lerp(StoryRouteLocal[1], StoryRouteLocal[2], 0.44f);
			const FVector2D Seg12Dir = (StoryRouteLocal[2] - StoryRouteLocal[1]).GetSafeNormal();
			const float GorgeYaw = FMath::RadiansToDegrees(FMath::Atan2(Seg12Dir.Y, Seg12Dir.X));
			AddHandcraftedCaveSegment(GorgeMid - Seg12Dir * 450.f, GorgeMid + Seg12Dir * 450.f, GorgeYaw, false, BridgeRng);
		}

		if (BridgeMesh)
		{
			// Walkable bridge deck in SM_Bridge is Z=+322cm at 1.0 scale; scale 0.85 -> sink -272cm so stone deck lies flush at P2.Z
			AddShape(BridgeMesh, nullptr, FTransform(BridgeRot, P2 - FVector(0.f, 0.f, 272.f), FVector(0.72f, 1.04f, 0.85f)), false, true, true, 24000.f);
			// Solid invisible deck + parapets match exact bridge combat bounds without catching convex steps
			AddShape(CubeMesh, nullptr, FTransform(BridgeRot, P2 + FVector(0.f, 0.f, 4.f), FVector(10.5f, 4.6f, 0.25f)), true, false, false);
			for (float Sgn : { -1.f, 1.f })
			{
				AddShape(CubeMesh, nullptr, FTransform(BridgeRot, P2 + Side2 * (235.f * Sgn) + FVector(0.f, 0.f, 55.f), FVector(10.5f, 0.45f, 1.1f)), true, false, false);
				// Keep cliff walls clear outside bridge banks (+/-1250 cm) so jagged ledges never overhang bridge deck
				AddStratifiedCliffWall(P2 + Fwd2 * (Sgn > 0.f ? 680.f : -680.f) - Side2 * 1250.f, Fwd2.Rotation().Yaw + 90.f, 1.15f, BridgeRng);
			}
		}
		else
		{
			AddShape(CubeMesh, PathMat, FTransform(BridgeRot, P2 + FVector(0.f, 0.f, 6.f), FVector(9.f, 5.2f, 0.25f)), true, true, true);
			for (float Sgn : { -1.f, 1.f })
			{
				AddShape(CubeMesh, RuinMat, FTransform(BridgeRot, P2 + Side2 * (265.f * Sgn) + FVector(0.f, 0.f, 55.f), FVector(9.f, 0.45f, 1.1f)), true, true, true);
			}
		}
		SpawnCheckpoint(TEXT("M1_BridgeApproach"), 2, AtRoute2D(StoryRouteLocal[2] - FVector2D(Fwd2.X, Fwd2.Y) * 850.f), false, false,
			NSLOCTEXT("NagaraStory", "BridgeTitle", "THE OLD STONE BRIDGE"),
			FText::GetEmpty(),
			NSLOCTEXT("NagaraStory", "BridgeObj", "Cross the bridge and face the raiders"),
			P3);

		ANagaraGate* BridgeGate = nullptr;
		if (GateClass)
		{
			const FVector GateLoc = AtRoute2D(StoryRouteLocal[2] + FVector2D(Fwd2.X, Fwd2.Y) * 600.f);
			BridgeGate = World->SpawnActor<ANagaraGate>(GateClass, GateLoc, Fwd2.Rotation());
			if (BridgeGate)
			{
				BridgeGate->SetGateMaterial(RuinMat);
				const FQuat GateRot = Fwd2.Rotation().Quaternion();
				if (RuinArchMeshes.Num() > 0)
				{
					AddShape(RuinArchMeshes[0], nullptr, FTransform(GateRot, GateLoc - FVector(0.f, 0.f, 10.f), FVector(1.15f, 1.28f, 1.05f)), false, true, true);
					for (float Sgn : { -1.f, 1.f })
					{
						AddPost(GateLoc + Side2 * (230.f * Sgn), 54.f, 440.f);
						if (RuinWallMeshes.Num() > 0)
						{
							UStaticMesh* WingWall = RuinWallMeshes.Num() > 1 ? RuinWallMeshes[1].Get() : RuinWallMeshes[0].Get();
							AddShape(WingWall, nullptr, FTransform(GateRot, GateLoc + Side2 * (460.f * Sgn) - FVector(0.f, 0.f, 10.f), FVector(0.9f)), true, true, true);
						}
					}
				}
				else
				{
					for (float Sgn : { -1.f, 1.f })
					{
						AddShape(CubeMesh, RuinMat, FTransform(GateRot, GateLoc + Side2 * (240.f * Sgn) + FVector(0.f, 0.f, 145.f), FVector(0.44f, 1.4f, 3.0f)), true, true, true);
					}
					AddShape(CubeMesh, RuinMat, FTransform(GateRot, GateLoc + FVector(0.f, 0.f, 315.f), FVector(0.56f, 6.2f, 0.45f)), true, true, true);
				}
			}
		}

		TArray<TObjectPtr<ANagaraEnemy>> BridgeRaiders;
		if (RaiderClass)
		{
			for (float Sgn : { -1.f, 1.f })
			{
				const FVector RLoc = P2 + Fwd2 * 140.f + Side2 * (170.f * Sgn) + FVector(0.f, 0.f, 108.f);
				const FTransform RXf((-Fwd2).Rotation(), RLoc);
				if (ANagaraEnemy* Raider = World->SpawnActorDeferred<ANagaraEnemy>(RaiderClass, RXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
				{
					Raider->bPassive = true;
					Raider->ConfigureStats(85.f, 11.f, 18.f);
					Raider->FinishSpawning(RXf);
					BridgeRaiders.Add(Raider);
				}
			}
		}

		const FTransform EncXf(Fwd2.Rotation(), P2 + FVector(0.f, 0.f, 120.f));
		if (ANagaraEncounter* Enc = World->SpawnActorDeferred<ANagaraEncounter>(ANagaraEncounter::StaticClass(), EncXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Enc->Enemies = BridgeRaiders;
			if (BridgeGate) { Enc->RewardGates.Add(BridgeGate); }
			Enc->StartTitle = NSLOCTEXT("NagaraStory", "BridgeEncTitle", "BRIDGE RAIDERS");
			Enc->StartObjective = NSLOCTEXT("NagaraStory", "BridgeEncStartObj", "Defeat the two raiders on the bridge");
			Enc->ClearedObjective = NSLOCTEXT("NagaraStory", "BridgeEncDoneObj", "Continue east to the sealed courtyard");
			Enc->GetTrigger()->SetBoxExtent(FVector(520.f, 480.f, 220.f));
			Enc->FinishSpawning(EncXf);
		}

		const FTransform HealXf(FRotator::ZeroRotator, AtRoute2D(StoryRouteLocal[2] + FVector2D(Fwd2.X, Fwd2.Y) * 850.f, 90.f));
		if (ANagaraPickup* HealOrb = World->SpawnActorDeferred<ANagaraPickup>(ANagaraPickup::StaticClass(), HealXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			HealOrb->Type = ENagaraPickupType::Health;
			HealOrb->FinishSpawning(HealXf);
		}
	}

	// Beat 3: Sealed Push-Stone Courtyard Puzzle
	{
		FRandomStream CourtRng(303);
		const FVector Fwd3 = SegDir(3);
		const FVector Side3(-Fwd3.Y, Fwd3.X, 0.f);
		SpawnCheckpoint(TEXT("M1_Courtyard"), 3, AtRoute2D(StoryRouteLocal[3] - FVector2D(Fwd3.X, Fwd3.Y) * 650.f), false, false,
			NSLOCTEXT("NagaraStory", "CourtTitle", "SEALED COURTYARD"),
			FText::GetEmpty(),
			NSLOCTEXT("NagaraStory", "CourtObj", "Push the heavy stone onto the pressure plate"),
			P4);

		const FVector CGatePos = AtRoute2D(StoryRouteLocal[3] + FVector2D(Fwd3.X, Fwd3.Y) * 320.f);
		ANagaraGate* CourtGate = GateClass ? World->SpawnActor<ANagaraGate>(GateClass, CGatePos, Fwd3.Rotation()) : nullptr;
		if (CourtGate)
		{
			CourtGate->SetGateMaterial(RuinMat);
		}
		const FVector PlateLoc = P3 - Fwd3 * 20.f - Side3 * 90.f;
		ANagaraPressurePlate* Plate = PlateClass ? World->SpawnActor<ANagaraPressurePlate>(PlateClass, PlateLoc + FVector(0.f, 0.f, 4.f), Fwd3.Rotation()) : nullptr;
		const FQuat CourtRot = Fwd3.Rotation().Quaternion();
		if (Plate)
		{
			AddShape(CubeMesh, RuinMat, FTransform(CourtRot, PlateLoc - FVector(0.f, 0.f, 6.f), FVector(2.2f, 2.2f, 0.24f)), true, true, true);
			AddShape(CubeMesh, GoldMat, FTransform(CourtRot, PlateLoc + FVector(0.f, 0.f, 4.f), FVector(1.30f, 0.14f, 0.04f)), false, true, false);
			AddShape(CubeMesh, GoldMat, FTransform(CourtRot, PlateLoc + FVector(0.f, 0.f, 4.f), FVector(0.14f, 1.30f, 0.04f)), false, true, false);
			AddLight(PlateLoc + FVector(0.f, 0.f, 60.f), 550.f, FLinearColor(0.12f, 0.85f, 0.45f), 380.f);
		}
		if (BlockClass)
		{
			if (ANagaraPushableBlock* Block = World->SpawnActor<ANagaraPushableBlock>(BlockClass, P3 - Fwd3 * 90.f + Side3 * 190.f + FVector(0.f, 0.f, 76.f), Fwd3.Rotation()))
			{
				if (UStaticMeshComponent* BlockMesh = Block->FindComponentByClass<UStaticMeshComponent>())
				{
					BlockMesh->SetMaterial(0, RockMat);
				}
			}
		}
		if (Plate && CourtGate)
		{
			Plate->AddTarget(CourtGate, true);
		}
		if (RuinArchMeshes.Num() > 0 && RuinWallMeshes.Num() > 0)
		{
			UStaticMesh* GateArch = RuinArchMeshes.Num() > 1 ? RuinArchMeshes[1].Get() : RuinArchMeshes[0].Get();
			AddShape(GateArch, nullptr, FTransform(CourtRot, CGatePos - FVector(0.f, 0.f, 10.f), FVector(1.18f, 1.32f, 1.08f)), false, true, true);
			UStaticMesh* BrokenWall = RuinWallMeshes.Num() > 1 ? RuinWallMeshes[1].Get() : RuinWallMeshes[0].Get();
			for (float Sgn : { -1.f, 1.f })
			{
				AddPost(CGatePos + Side3 * (235.f * Sgn), 56.f, 440.f);
				AddShape(BrokenWall, nullptr, FTransform(CourtRot, CGatePos + Side3 * (470.f * Sgn) - FVector(0.f, 0.f, 10.f), FVector(1.f)), true, true, true);
			}
		}
		else
		{
			for (float Sgn : { -1.f, 1.f })
			{
				const FVector WPos = CGatePos + Side3 * (335.f * Sgn) + FVector(0.f, 0.f, 145.f);
				AddShape(CubeMesh, RuinMat, FTransform(CourtRot, WPos, FVector(0.44f, 3.6f, 3.0f)), true, true, true);
			}
			AddShape(CubeMesh, RuinMat, FTransform(CourtRot, CGatePos + FVector(0.f, 0.f, 315.f), FVector(0.56f, 10.6f, 0.45f)), true, true, true);
		}
		// Handcrafted mossy boulders flanking courtyard instead of CubeMesh cover box
		if (RockMeshes.Num() > 0)
		{
			AddModelScaled(PickMesh(RockMeshes, CourtRng), P3 - Side3 * 330.f - FVector(0.f, 0.f, 18.f), FRotator(0.f, 38.f, 0.f), 1.3f, true, 16000.f);
			AddRubble(P3 + Side3 * 360.f, CourtRng, 4, 140.f);
		}

		// Dramatic temple-framed grotto cave only if segment [3]->[4] has >= 2200 cm clearance before Overlook P4
		if (FVector2D::Distance(StoryRouteLocal[3], StoryRouteLocal[4]) >= 2200.f)
		{
			const FVector2D TempleCaveMid = FMath::Lerp(StoryRouteLocal[3], StoryRouteLocal[4], 0.42f);
			const FVector2D Seg34Dir = (StoryRouteLocal[4] - StoryRouteLocal[3]).GetSafeNormal();
			const float CaveYaw34 = FMath::RadiansToDegrees(FMath::Atan2(Seg34Dir.Y, Seg34Dir.X));
			AddHandcraftedCaveSegment(TempleCaveMid - Seg34Dir * 460.f, TempleCaveMid + Seg34Dir * 460.f, CaveYaw34, true, CourtRng);
		}
	}

	// Beat 4: Overlook & Elite Technique Shard Boon Pickup
	{
		AddLight(P4 + FVector(0.f, 0.f, 190.f), 950.f, FLinearColor(0.25f, 0.95f, 0.55f), 700.f);
		const FTransform ShardXf(FRotator::ZeroRotator, P4 + FVector(0.f, 0.f, 95.f));
		if (ANagaraPickup* Shard = World->SpawnActorDeferred<ANagaraPickup>(ANagaraPickup::StaticClass(), ShardXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Shard->Type = ENagaraPickupType::AstraCharge;
			Shard->bRare = true;
			Shard->bBoonDraft = true;
			Shard->bRareRoll = true;
			Shard->FinishSpawning(ShardXf);
		}
		SpawnTrigger(TEXT("M1_OverlookBeat"), P4,
			NSLOCTEXT("NagaraStory", "SpkLook", "VAYU (PLACEHOLDER)"),
			NSLOCTEXT("NagaraStory", "OverlookLine", "Ember Camp lies just east among the banners."),
			NSLOCTEXT("NagaraStory", "OverlookTitle", "VALLEY OVERLOOK"),
			NSLOCTEXT("NagaraStory", "OverlookObj", "Continue east to Ember Camp"),
			P5);
	}

	// Beat 5: Ember Camp Hub + Sacred Tree + Rest Hearth + Maren + Departure Arch -> Lvl_ForgottenForest
	{
		const FVector Fwd5 = SegDir(5);
		const FVector Side5(-Fwd5.Y, Fwd5.X, 0.f);
		FRandomStream CampRng(4321);
		if (CathedralTrunkMeshes.Num() > 0)
		{
			UStaticMesh* EmberTree = CathedralTrunkMeshes.Num() > 1 ? CathedralTrunkMeshes[1].Get() : CathedralTrunkMeshes[0].Get();
			AddShape(EmberTree, nullptr, FTransform(FRotator(0.f, 42.f, 0.f).Quaternion(), P5 + Side5 * 580.f - FVector(0.f, 0.f, 24.f), FVector(1.12f)), false, true, true);
			AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P5 + Side5 * 580.f + FVector(0.f, 0.f, 260.f), FVector(1.65f, 1.65f, 5.2f)), true, false, false);
		}
		else if (SacredTreeMesh)
		{
			AddSacredTree(0, P5 + Side5 * 620.f, CampRng);
		}
		AddCylinder(P5 - FVector(0.f, 0.f, 8.f), 190.f, 16.f, PathMat, true);
		AddLight(P5 + FVector(0.f, 0.f, 110.f), 3200.f, FLinearColor(1.f, 0.52f, 0.14f), 1400.f);
		for (int32 k = 0; k < 6; ++k)
		{
			const float Ang = FMath::DegreesToRadians(k * 60.f);
			AddCylinder(P5 + FVector(FMath::Cos(Ang) * 65.f, FMath::Sin(Ang) * 65.f, 0.f), 18.f, 28.f, RockMat, false);
		}
		if (CylinderMesh && BarkMat)
		{
			for (float Yaw : { 25.f, -35.f, 85.f })
			{
				AddShape(CylinderMesh, BarkMat, FTransform(FRotator(78.f, Yaw, 0.f).Quaternion(), P5 + FVector(0.f, 0.f, 22.f), FVector(0.20f, 0.20f, 1.15f)), true, false, false);
			}
		}
		AddAmberFlame(P5 + FVector(0.f, 0.f, 16.f), 1.15f);

		SpawnCheckpoint(TEXT("M1_EmberCamp"), 5, P5 - Fwd5 * 240.f, true, true,
			NSLOCTEXT("NagaraStory", "CampTitle", "EMBER CAMP"),
			NSLOCTEXT("NagaraStory", "CampSub", "Refuge beneath the boughs"),
			NSLOCTEXT("NagaraStory", "CampObj", "Rest at the hearth, speak to Maren, or take the east arch"),
			P5 + Fwd5 * 560.f);

		const FTransform HearthXf(FRotator::ZeroRotator, P5);
		if (ANagaraInteractable* Hearth = World->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), HearthXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Hearth->InteractId = TEXT("M1_CampHearth");
			Hearth->Kind = ENagaraInteractKind::HealCamp;
			Hearth->PromptLabel = NSLOCTEXT("NagaraStory", "HearthPrompt", "Rest at Ember Hearth");
			Hearth->bReusable = true;
			Hearth->SetVisualMeshAndColor(nullptr, FLinearColor(1.f, 0.52f, 0.14f), 0.04f);
			Hearth->FinishSpawning(HearthXf);
		}

		const FTransform MarenXf((-Fwd5 - Side5 * 0.25f).Rotation(), P5 + Fwd5 * 95.f - Side5 * 145.f);
		if (ANagaraInteractable* Maren = World->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), MarenXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Maren->InteractId = TEXT("M1_MarenNPC");
			Maren->Kind = ENagaraInteractKind::Talk;
			Maren->PromptLabel = NSLOCTEXT("NagaraStory", "MarenPrompt", "Speak to Maren");
			Maren->SpeakerName = NSLOCTEXT("NagaraStory", "MarenName", "MAREN (PLACEHOLDER)");
			Maren->DialogueLine = FText::FromString(NagaraTraits::Line(TEXT("Maren")));
			Maren->SurvivorToReunite = TEXT("Maren");
			Maren->FlagToMark = TEXT("MetMaren");
			Maren->bReusable = true;
			if (USkeletalMesh* QuinnMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")))
			{
				UAnimationAsset* QuinnIdle = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
				UMaterialInterface* MarenMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Combat/Materials/MI_NPC_Maren"));
				Maren->SetNpcCharacter(QuinnMesh, QuinnIdle, MarenMat ? MarenMat : RuinMat.Get());
			}
			Maren->FinishSpawning(MarenXf);
		}

		const FVector ArchAt = AtRoute2D(StoryRouteLocal[5] + FVector2D(Fwd5.X, Fwd5.Y) * 560.f);
		const float ArchYaw = Fwd5.Rotation().Yaw;
		if (RuinArchMeshes.Num() > 0)
		{
			AddShape(RuinArchMeshes[0], nullptr, FTransform(FRotator(0.f, ArchYaw, 0.f).Quaternion(), ArchAt - FVector(0.f, 0.f, 10.f), FVector(1.22f, 1.32f, 1.12f)), false, true, true);
			for (float Sgn : { -1.f, 1.f })
			{
				AddPost(ArchAt + Side5 * (240.f * Sgn), 56.f, 440.f);
				const FVector ColPos = ArchAt + Side5 * (340.f * Sgn) - Fwd5 * 70.f;
				if (RuinColumnMeshes.Num() > 0)
				{
					UStaticMesh* Col = RuinColumnMeshes.Num() > 1 ? RuinColumnMeshes[1].Get() : RuinColumnMeshes[0].Get();
					AddShape(Col, nullptr, FTransform(FRotator(0.f, ArchYaw, 0.f).Quaternion(), ColPos - FVector(0.f, 0.f, 10.f), FVector(1.f)), true, true, true);
					AddAmberFlame(ColPos + FVector(0.f, 0.f, 198.f), 0.90f);
				}
				AddLight(ArchAt + Side5 * (220.f * Sgn) + FVector(0.f, 0.f, 260.f), 1100.f, FLinearColor(1.f, 0.68f, 0.25f), 750.f);
			}
		}
		else
		{
			for (float Sgn : { -1.f, 1.f })
			{
				const FVector Col = ArchAt + Side5 * (200.f * Sgn);
				AddBox(Col - FVector(65.f, 65.f, 15.f), Col + FVector(65.f, 65.f, 380.f), RuinMat);
				AddLight(Col + FVector(0.f, 0.f, 260.f), 1100.f, FLinearColor(1.f, 0.68f, 0.25f), 700.f);
				AddAmberFlame(Col + FVector(0.f, 0.f, 380.f), 0.90f);
			}
			AddShape(CubeMesh, RuinMat, FTransform(Fwd5.Rotation().Quaternion(), ArchAt + FVector(0.f, 0.f, 415.f), FVector(1.5f, 5.4f, 0.7f)), true, true, true);
		}
		// Subtle floor seal disc + emerald beacon inside open archway (see forest mist cleanly through arch)
		if (CylinderMesh && PortalMat)
		{
			AddAccentMesh(CylinderMesh, PortalMat, FTransform(FRotator::ZeroRotator, ArchAt + FVector(0.f, 0.f, 3.f), FVector(1.8f, 1.8f, 0.04f)));
		}
		AddLight(ArchAt + FVector(0.f, 0.f, 180.f), 1400.f, FLinearColor(0.18f, 0.90f, 0.56f), 650.f);
		const FTransform PortalXf(Fwd5.Rotation(), ArchAt);
		if (ANagaraInteractable* Portal = World->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), PortalXf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Portal->InteractId = TEXT("M1_EastArchPortal");
			Portal->Kind = ENagaraInteractKind::TravelMap;
			Portal->PromptLabel = NSLOCTEXT("NagaraStory", "PortalPrompt", "Enter Forgotten Forest (Chapter II)");
			Portal->DestinationMap = TEXT("/Game/Maps/Lvl_ForgottenForest");
			Portal->DestinationMission = 2;
			Portal->bReusable = true;
			Portal->SetVisualMeshAndColor(SphereMesh, FLinearColor(0.15f, 0.95f, 0.55f), 1.0f);
			Portal->FinishSpawning(PortalXf);
		}
	}

	// Scenic Story Map Update: clearing grass/wildflowers around Act I beats (clear of bridge stone deck), Bridge Gorge Waterfall & Overlook Cliff
	{
		FRandomStream StoryRng(9012);
		const FVector Fwd2 = SegDir(2);
		const FVector Side2(-Fwd2.Y, Fwd2.X, 0.f);
		if (UndergrowthMeshes.Num() > 0)
		{
			for (const FVector& BeatP : { P0, P1, P2, P3, P4, P5 })
			{
				for (int32 k = 0; k < 10; ++k)
				{
					const float Ang = StoryRng.FRandRange(0.f, 2.f * PI);
					const float R = StoryRng.FRandRange(440.f, 1180.f);
					const FVector Candidate = BeatP + FVector(FMath::Cos(Ang) * R, FMath::Sin(Ang) * R, 0.f);
					// Keep Beat 2 Stone Bridge stone deck & parapets completely free of grass blades
					const FVector Delta2 = Candidate - P2;
					if (FMath::Abs(FVector::DotProduct(Delta2, Fwd2)) < 780.f && FMath::Abs(FVector::DotProduct(Delta2, Side2)) < 360.f)
					{
						continue;
					}
					const FVector2D LocalC = Terrain->ToLocal(Candidate);
					if (NagaraTerrain::SampleWaterDepth(T, LocalC) <= 0.f && NagaraTerrain::SlopeDegAt(T, LocalC) < 34.f)
					{
						AddPlantCluster(FVector(Candidate.X, Candidate.Y, Terrain->ToWorld(LocalC, NagaraTerrain::SampleHeight(T, LocalC)).Z),
							StoryRng, StoryRng.RandRange(4, 7), StoryRng.FRandRange(100.f, 200.f));
					}
				}
			}
		}

		// Dramatic Twin Waterfall nested cleanly inside cliff amphitheater behind left canyon rim (never showing open sky hole behind chute)
		const FVector Pool2 = P2 + Fwd2 * 760.f - Side2 * 1380.f + FVector(0.f, 0.f, -240.f);
		const FVector Lip2 = Pool2 - Side2 * 440.f + FVector(0.f, 0.f, 820.f);
		if (WaterMat && CylinderMesh)
		{
			AddShape(CylinderMesh, WaterMat, FTransform(FRotator(0.f, Fwd2.Rotation().Yaw, 0.f).Quaternion(),
				Pool2 - FVector(0.f, 0.f, 12.f), FVector(24.f, 16.f, 0.14f)), false, true, false, 26000.f);
		}
		AddWaterfallFeature(Lip2, Pool2, FVector2D(Side2.X, Side2.Y), 760.f, 820.f, StoryRng);

		// Tiered stratified mossy cliff shelves + karst monoliths + hanging overhang framing Beat 4 Overlook (keep camera vista clear)
		const FVector Fwd4 = SegDir(4);
		const FVector Side4(-Fwd4.Y, Fwd4.X, 0.f);
		const FVector BluffAnchor = P4 + Fwd4 * 650.f + Side4 * 2350.f;
		if (StratifiedCliffMeshes.Num() > 0)
		{
			AddStratifiedCliffWall(BluffAnchor - FVector(0.f, 0.f, 180.f), Fwd4.Rotation().Yaw + 45.f, 1.25f, StoryRng);
			AddStratifiedCliffWall(BluffAnchor + Fwd4 * 360.f + Side4 * 260.f - FVector(0.f, 0.f, 240.f), Fwd4.Rotation().Yaw - 18.f, 1.10f, StoryRng);
		}
		if (KarstSpireMeshes.Num() > 0)
		{
			AddModelScaled(PickMesh(KarstSpireMeshes, StoryRng), P2 - Side2 * 1820.f + Fwd2 * 520.f - FVector(0, 0, 320.f),
				FRotator(0.f, Fwd2.Rotation().Yaw + 18.f, 0.f), 1.32f, true, 48000.f);
			AddModelScaled(PickMesh(KarstSpireMeshes, StoryRng), BluffAnchor + Side4 * 980.f - FVector(0, 0, 340.f),
				FRotator(0.f, Fwd4.Rotation().Yaw - 24.f, 0.f), 1.38f, true, 48000.f);
		}
		if (OverhangMeshes.Num() > 0)
		{
			AddModelScaled(PickMesh(OverhangMeshes, StoryRng), P3 - Fwd2 * 520.f + Side2 * 620.f - FVector(0, 0, 90.f),
				FRotator(0.f, SegDir(3).Rotation().Yaw - 95.f, 0.f), 1.12f, true, 24000.f);
		}
		if (HangingVineMeshes.Num() > 0)
		{
			// Strictly hang vines directly underneath placed overhang / waterfall crest meshes
			for (const FVector& VineAt : { Lip2 + Fwd2 * 160.f + FVector(0, 0, 140.f), P3 - Fwd2 * 520.f + Side2 * 620.f + FVector(0, 0, 210.f) })
			{
				AddShape(PickMesh(HangingVineMeshes, StoryRng), nullptr, FTransform(FRotator(0.f, StoryRng.FRandRange(0.f, 360.f), 0.f).Quaternion(),
					VineAt, FVector(StoryRng.FRandRange(1.0f, 1.35f))), false, true, false, 24000.f);
			}
		}
		if (FallenLogMeshes.Num() > 0)
		{
			AddModelScaled(PickMesh(FallenLogMeshes, StoryRng), Pool2 + Fwd2 * 380.f + Side2 * 180.f - FVector(0, 0, 14.f),
				FRotator(0.f, Fwd2.Rotation().Yaw + 55.f, 0.f), 1.05f, true, 18000.f);
		}
		if (JungleCanopyMeshes.Num() > 0)
		{
			for (const FVector& CanopyAt : { P0 - Side2 * 650.f, P1 + Side2 * 680.f, P2 + Side2 * 720.f, P4 - Side4 * 780.f })
			{
				AddShape(PickMesh(JungleCanopyMeshes, StoryRng), nullptr, FTransform(FRotator(0.f, StoryRng.FRandRange(0.f, 360.f), 0.f).Quaternion(),
					CanopyAt - FVector(0, 0, 16.f), FVector(StoryRng.FRandRange(0.95f, 1.25f))), false, true, true, 16000.f);
			}
		}
		else if (RockMeshes.Num() > 0)
		{
			const TArray<TObjectPtr<UStaticMesh>>& OverlookRocks = RockMeshes.Num() > 0 ? RockMeshes : CliffMeshes;
			if (OverlookRocks.Num() > 0)
			{
				for (int32 r = 0; r < 3; ++r)
				{
					UStaticMesh* Rock = PickMesh(OverlookRocks, StoryRng);
					const FVector Size = Rock->GetBoundingBox().GetSize();
					const float TargetH = (r == 0) ? 580.f : (r == 1 ? 420.f : 310.f);
					const float UniformScale = TargetH / FMath::Max(float(Size.Z), 80.f);
					const FVector Pos = BluffAnchor + Fwd4 * (r * 190.f) + Side4 * (r * 110.f - 40.f) - FVector(0.f, 0.f, TargetH * 0.22f);
					AddModelScaled(Rock, Pos, FRotator(StoryRng.FRandRange(-8.f, 8.f), Fwd4.Rotation().Yaw + r * 48.f, 0.f), UniformScale, true, 24000.f);
				}
			}
		}
		if (RockMeshes.Num() > 0)
		{
			// Frame overlook right edge cleanly without blocking Beat 4 pickup or mountain valley vista
			AddModelScaled(PickMesh(RockMeshes, StoryRng), P4 + Fwd4 * 260.f + Side4 * 780.f - FVector(0.f, 0.f, 22.f), FRotator(0.f, 35.f, 0.f), 1.05f, true, 22000.f);
		}
		AddCairn(P4 + Fwd4 * 240.f + Side4 * 520.f, StoryRng);
	}

	FlushBatches();
	UE_LOG(LogNagaraMap, Display, TEXT("NAGARA_STORY Act I continuous route built across %d keypoints"), StoryRouteLocal.Num());
}
