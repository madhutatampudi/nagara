// NAGARA - map generation v2: draws the generated world (NagaraTerrain) as streamed mesh tiles. Full detail and
// collision near the hero, a coarse copy further out, so the horizon is always whole. Water follows the banks;
// deep water is blocked by an unseen wall until swimming lands.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraTerrain.h"
#include "NagaraTerrainActor.generated.h"

class UDynamicMeshComponent;
class UMaterialInterface;
class ANavMeshBoundsVolume;
class ANagaraCharacter;

UCLASS()
class ANagaraTerrain : public AActor
{
	GENERATED_BODY()

public:

	ANagaraTerrain();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category="Terrain") TObjectPtr<UMaterialInterface> GroundMat;
	UPROPERTY(EditAnywhere, Category="Terrain") TObjectPtr<UMaterialInterface> WaterMat;

	/** Side of one streamed tile (an internal unit the player never sees) */
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ClampMin=2000, Units="cm"))
	float TileSize = 10000.f;

	/** Tiles this close to the hero have collision (and so navigation) */
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ClampMin=5000, Units="cm"))
	float CollisionRadius = 15000.f;

	/** Tiles this close to the hero are drawn at full detail (every 2 m) */
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ClampMin=5000, Units="cm"))
	float HighDetailRadius = 25000.f;

	/** Sample step of far tiles: 4 gives a vertex every 8 m */
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ClampMin=2, ClampMax=10))
	int32 FarStep = 4;

	/** Navigation is built inside a box this wide around the hero, moved as they travel */
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ClampMin=5000, Units="cm"))
	float NavBoxSize = 24000.f;

	/** The box moves once the hero is this far from its middle */
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ClampMin=1000, Units="cm"))
	float NavBoxStep = 6000.f;

	/** On a test map: build a world from this seed when play begins (0 = wait for the map generator) */
	UPROPERTY(EditAnywhere, Category="Terrain")
	int32 StandaloneSeed = 0;

	/** Builds every tile. The world's local (0, 0) is placed at this actor's location. */
	void Build(const FNagaraTerrain& InTerrain);
	/** Moves detail, collision and navigation to follow the hero; cheap when nothing changes */
	void UpdateAround(const FVector& HeroLocation);

	const FNagaraTerrain& GetTerrain() const { return Terrain; }
	bool IsBuilt() const { return bBuilt; }
	FVector2D ToLocal(const FVector& World) const;
	FVector ToWorld(const FVector2D& Local, float Z) const;
	/** Ground height in world space at a world point */
	float GroundZAt(const FVector& World) const;
	/** Water depth at a world point; 0 where dry */
	float WaterDepthAt(const FVector& World) const;
	/** Interpolated terrain layer masks (0..1) at World */
	void SampleSurfaceMasks(const FVector& World, float& OutRock, float& OutDirt, float& OutWet) const;
	/** Tree canopy density (0..1 from tree positions in world space) into the ground's vertex alpha, for the layer that puts forest floor under
	 *  trees (world 1). Tiles already drawn are rebuilt a few per update as the hero moves (UpdateAround), nearest first. */
	void SetCanopy(const TArray<FVector>& TreeWorldPositions, float Radius);
	bool HasCanopy() const { return CanopyMask.Num() > 0; }
	/** Canopy density 0..1 at a terrain-local point (nearest sample); 0 when no canopy was set */
	float CanopyAt(const FVector2D& Local) const;
	/** Paints a packed-earth strip into the dirt mask after Build (the hill city's street, market and court) and redraws the tiles it touches */
	void PaintDirtAfterBuild(const TArray<FVector2D>& Route, float HalfW, float BlendW, uint8 Peak);
	/** World location of a site's pad centre */
	FVector SiteLocation(int32 Site) const;

	/** Worst single frame and the tiles rebuilt, for the checks */
	float GetWorstFrameMs() const { return WorstFrameMs; }
	void ResetWorstFrame() { WorstFrameMs = 0.f; }

protected:

	virtual void BeginPlay() override;

private:

	struct FTile
	{
		TObjectPtr<UDynamicMeshComponent> Ground;
		TObjectPtr<UDynamicMeshComponent> Water;
		TObjectPtr<UDynamicMeshComponent> Blocker;
		int32 Step = 0;          // sample step the ground mesh was built with (0 = not built)
		bool bCollision = false;
	};

	void BuildTileGround(int32 TX, int32 TY, int32 Step);
	void BuildTileWater(int32 TX, int32 TY);
	void BuildTileBlocker(int32 TX, int32 TY);
	void SetTileCollision(int32 TX, int32 TY, bool bOn);
	void PrepareMasks();
	void PaintRouteDirtMask(const TArray<FVector2D>& Route, float HalfW, float BlendW, uint8 Peak);
	UDynamicMeshComponent* MakeComponent(const FString& Name, UMaterialInterface* Material, bool bVisible);

	// ---- -NagaraTerrainCheck on the test map
	void TickCheck(float DeltaSeconds);
	void CheckRecord(const FString& Name, bool bPass, const FString& Detail);

	FNagaraTerrain Terrain;
	bool bBuilt = false;
	int32 TilesX = 0;
	int32 TilesY = 0;
	int32 CellsPerTile = 50;
	TArray<FTile> Tiles;
	/** Per height sample: rock, dirt and wet weights (0..255) for the ground material */
	TArray<uint8> RockMask;
	TArray<uint8> DirtMask;
	TArray<uint8> WetMask;
	/** Canopy density per height sample (empty = none): vertex alpha when present, else the normalised height */
	TArray<uint8> CanopyMask;
	TArray<float> WaterLevel;   // surface carried a little past the shore, so the water mesh tucks under the banks
	float MinHeight = 0.f;
	float MaxHeight = 1.f;

	UPROPERTY() TObjectPtr<ANavMeshBoundsVolume> NavBox;
	FVector NavBoxAt = FVector(BIG_NUMBER);
	FIntPoint LastHeroTile = FIntPoint(-1000, -1000);
	float WorstFrameMs = 0.f;
	int32 TilesRebuilt = 0;
	/** What the last update did, so a slow frame can be traced to its cause */
	float LastUpdateMs = 0.f;
	int32 LastUpdateRebuilt = 0;
	int32 LastUpdateCollisions = 0;
	bool bLastNavMoved = false;

	// check state
	bool bCheck = false;
	int32 CheckStage = 0;
	double CheckStageTime = 0.0;
	int32 CheckPassed = 0;
	int32 CheckFailed = 0;
	TArray<FVector> CheckPath;
	int32 CheckPathIndex = 0;
	float CheckLowest = 0.f;
	float CheckFrameSum = 0.f;
	int32 CheckFrames = 0;
	int32 CheckBorders = 0;
	int32 CheckSlowFrames = 0;
	TWeakObjectPtr<ANagaraCharacter> Hero;
};
