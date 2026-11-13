// NAGARA - builds a run from a seed (Phase 5): lays the rooms of a FNagaraRunLayout on a grid, dresses them,
// and places encounters, traps, puzzles, secrets, pickups and the goal. Also drives the loop (death or finishing
// starts the next run with a new seed) and, with -NagaraRunCheck, validates several seeds in a row.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "NagaraPickup.h"
#include "NagaraRunLayout.h"
#include "NagaraRunGenerator.generated.h"

class ANagaraBreakableActor;
class ANagaraEncounter;
class ANagaraEnemy;
class ANagaraGate;
class ANagaraPressurePlate;
class ANagaraPushableBlock;
class ANagaraRouteGoal;
class ANagaraCharacter;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class ANagaraRunGenerator : public AActor
{
	GENERATED_BODY()

public:

	ANagaraRunGenerator();

	virtual void Tick(float DeltaSeconds) override;

	// ---------------- run shape ----------------

	UPROPERTY(EditAnywhere, Category="Run", meta=(ClampMin=5, ClampMax=24))
	int32 MainRooms = 7;

	UPROPERTY(EditAnywhere, Category="Run", meta=(ClampMin=0, ClampMax=8))
	int32 Branches = 2;

	/** 0 = a new seed each session (or -NagaraSeed=N); anything else always builds that run */
	UPROPERTY(EditAnywhere, Category="Run")
	int32 FixedSeed = 0;

	UPROPERTY(EditAnywhere, Category="Run", meta=(ClampMin=2000, Units="cm"))
	float CellSize = 3000.f;

	UPROPERTY(EditAnywhere, Category="Run", meta=(ClampMin=300, Units="cm"))
	float WallHeight = 700.f;

	UPROPERTY(EditAnywhere, Category="Run", meta=(ClampMin=200, Units="cm"))
	float DoorWidth = 400.f;

	// ---------------- content ----------------

	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraEnemy> RaiderClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraGate> GateClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraPressurePlate> PlateClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraPushableBlock> BlockClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraBreakableActor> BreakableClass;

	/** Chance (0-1) that a defeated enemy drops a pickup */
	UPROPERTY(EditAnywhere, Category="Content", meta=(ClampMin=0, ClampMax=1))
	float EnemyDropChance = 0.35f;

	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> GroundMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> PathMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> WallMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> RuinMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> BarkMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> LeafMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> LeafDarkMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> GoldMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> DangerMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> RopeMat;

	// ---------------- queries ----------------

	const FNagaraRunLayout& GetLayout() const { return Layout; }
	FVector RoomCenter(int32 RoomIndex) const;
	int32 FindRoomIndexAt(const FVector& WorldLocation) const;
	int32 GetNumRooms() const { return Layout.Rooms.Num(); }

protected:

	virtual void BeginPlay() override;

private:

	// ---- building blocks
	struct FBatch
	{
		UStaticMesh* Mesh = nullptr;
		UMaterialInterface* Material = nullptr;
		bool bCollide = true;
		TArray<FTransform> Instances;
	};

	void AddShape(UStaticMesh* Mesh, UMaterialInterface* Material, bool bCollide, const FTransform& T);
	void AddBox(const FVector& Min, const FVector& Max, UMaterialInterface* Material, bool bCollide = true);
	void AddCylinder(const FVector& Base, float Radius, float Height, UMaterialInterface* Material, bool bCollide = true);
	void AddLight(const FVector& Location, float Intensity, const FLinearColor& Color, float Radius);
	void FlushBatches();

	FVector DirVector(int32 Dir) const;
	FVector DoorLocation(int32 RoomIndex, int32 Dir) const;

	// ---- rooms
	void BuildRoom(int32 RoomIndex);
	void BuildShell(int32 RoomIndex);
	void DressRoom(int32 RoomIndex, FRandomStream& Rng, int32 MinTrees, int32 MaxTrees);
	void BuildStart(int32 RoomIndex, FRandomStream& Rng);
	void BuildPath(int32 RoomIndex, FRandomStream& Rng);
	void BuildCombat(int32 RoomIndex, FRandomStream& Rng, bool bElite);
	void BuildTrapPuzzle(int32 RoomIndex, FRandomStream& Rng);
	void BuildBranch(int32 RoomIndex, FRandomStream& Rng, bool bSecret);
	void BuildLandmark(int32 RoomIndex, FRandomStream& Rng);
	void SpawnRoomModule(int32 RoomIndex);

	ANagaraGate* GetDoorGate(int32 RoomIndex, int32 Dir);
	ANagaraGate* SpawnGate(const FVector& Location, int32 Dir);
	ANagaraPickup* SpawnPickup(const FVector& Location, ENagaraPickupType Type, bool bRare);
	ANagaraEnemy* SpawnEnemy(const FVector& Location, const FVector& FaceToward, bool bWarden, int32 Difficulty);
	void SpawnSpikes(const FVector& Location, float Offset);
	void SpawnSwing(const FVector& Location, int32 Dir, float Phase);

	void SetUpPlayer();
	void OnPlayerDied();
	void PollRewards();

	// ---- multi-seed check
	void TickCheck(float DeltaSeconds);
	void CheckRecord(const FString& Name, bool bPass, const FString& Detail);
	void CheckFinishRun();

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> BatchComponents;

	TArray<FBatch> Batches;
	FNagaraRunLayout Layout;
	FRandomStream DropRng;
	double BuildMs = 0.0;

	struct FPendingReward
	{
		TWeakObjectPtr<ANagaraEncounter> Encounter;
		FVector Location = FVector::ZeroVector;
		ENagaraPickupType Type = ENagaraPickupType::Health;
		bool bRare = false;
	};
	TArray<FPendingReward> PendingRewards;

	struct FTrackedEnemy
	{
		TWeakObjectPtr<ANagaraEnemy> Enemy;
		FVector LastLocation = FVector::ZeroVector;
	};
	TArray<FTrackedEnemy> TrackedEnemies;

	TMap<FIntVector, TWeakObjectPtr<ANagaraGate>> DoorGates;
	TArray<TWeakObjectPtr<ANagaraEncounter>> Encounters;
	TArray<TWeakObjectPtr<ANagaraPickup>> PlacedPickups;
	TWeakObjectPtr<ANagaraRouteGoal> Goal;
	TWeakObjectPtr<ANagaraCharacter> Player;
	int32 NumTraps = 0;
	int32 NumEnemies = 0;
	bool bVictoryHandled = false;

	// check state
	bool bCheck = false;
	bool bShots = false;
	int32 CheckStage = 0;
	double CheckStageTime = 0.0;
	int32 CheckFrames = 0;
	double CheckFpsStart = 0.0;
	int32 CheckLocalFails = 0;
	FString CheckSummary;
	TWeakObjectPtr<ANagaraEncounter> CheckEncounter;
	int32 CheckBuffsBefore = 0;
};
