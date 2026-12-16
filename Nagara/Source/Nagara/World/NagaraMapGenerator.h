// NAGARA - builds one large open level from a seed (Phase 5, open chunk map): tiered ground with cliffs and
// ramps, rivers with fords, rock ridges, and a type of content per chunk. Enemies, traps and pickups only
// exist near the hero and are removed again when far away; what was defeated or collected is remembered.
// Design: Docs/Design/2026-11-13-open-chunk-map-design.md

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "NagaraMapLayout.h"
#include "NagaraPickup.h"
#include "NagaraMissionSites.h"
#include "NagaraLoot.h"
#include "NagaraMapGenerator.generated.h"

class ANagaraBreakableActor;
class ANagaraCharacter;
class ANagaraEnemy;
class ANagaraGate;
class ANagaraPressurePlate;
class ANagaraPushableBlock;
class ANagaraRouteGoal;
class ANagaraTerrain;
struct FNagaraTerrain;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/** The meshes and ground of one open-world look (owner 2026-11-28: each world looks different). Soft references, so
 *  only the chosen world's set loads; set on the map by Tools/Python/world_looks.py. An empty list keeps the default. */
USTRUCT()
struct FNagaraWorldAssets
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Look") TSoftObjectPtr<UMaterialInterface> Ground;
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> Trees;
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> Plants;
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> Rocks;
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> FormationCliffs;
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> FormationBoulders;
	/** Index 0 is the main arch (gates, vistas); empty keeps RuinArchMeshes */
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> RuinArches;
	/** Index 0 whole, index 1 broken (the generator's convention); empty keeps RuinColumnMeshes */
	UPROPERTY(EditAnywhere, Category="Look") TArray<TSoftObjectPtr<UStaticMesh>> RuinColumns;
};

UCLASS()
class ANagaraMapGenerator : public AActor
{
	GENERATED_BODY()

public:

	ANagaraMapGenerator();

	virtual void Tick(float DeltaSeconds) override;

	/** nagara.GoBoss: puts the hero just outside the boss hall's front entrance (world 1's hill city) */
	void GoToBossHall();
	/** nagara.GoPlace: 1 = the Keep, 2 = the Watchtower, 3 = the Stone Circle */
	void GoToPlace(int32 Number);
	void GoToShrine(int32 Number);

	// ---------------- level shape ----------------

	/** Chunks from start to goal */
	UPROPERTY(EditAnywhere, Category="Level", meta=(ClampMin=6, ClampMax=96))
	int32 Length = 32;

	/** Chunks across */
	UPROPERTY(EditAnywhere, Category="Level", meta=(ClampMin=5, ClampMax=64))
	int32 Width = 20;

	/** Extra chunks of length added per level within a loop */
	UPROPERTY(EditAnywhere, Category="Level", meta=(ClampMin=0, ClampMax=8))
	int32 LengthPerLevel = 2;

	/** 0 = a new seed each session (or -NagaraSeed=N); anything else always builds that level */
	UPROPERTY(EditAnywhere, Category="Level")
	int32 FixedSeed = 0;

	UPROPERTY(EditAnywhere, Category="Level", meta=(ClampMin=2000, Units="cm"))
	float ChunkSize = 3000.f;

	/** Height between low, mid and high ground */
	UPROPERTY(EditAnywhere, Category="Level", meta=(ClampMin=200, Units="cm"))
	float TierHeight = 400.f;

	// ---------------- map generation v2 (Docs/Design/2026-11-14-map-generation-v2-design.md) ----------------

	/** Build one continuous generated world (NagaraTerrain) instead of the chunk grid. Content stands on the world's
	 *  sites, each a flat pad; the chunk-grid level is left exactly as it was when this is off. */
	UPROPERTY(EditAnywhere, Category="World V2")
	bool bWorldV2 = false;

	/** Mission 1 map: carve the fixed path (NagaraTerrain::Mission1Route) into the generated world, so it is the same every time */
	UPROPERTY(EditAnywhere, Category="Map|World")
	bool bFixedRoute = false;

	/** Story Act I map (Lvl_Mission1): widens Mission 1 route, suppresses Open World camps/loops, and builds Story beats */
	UPROPERTY(EditAnywhere, Category="Map|World")
	bool bStoryMode = false;

	/** Material of the generated ground (M_NagaraGround: blends by the tiles' vertex colour) */
	UPROPERTY(EditAnywhere, Category="World V2") TObjectPtr<UMaterialInterface> TerrainMat;

	/** A site's enemies, traps and pickups exist while the hero is this close. Kept inside the navigation box's
	 *  sure cover (half its 240 m width minus its 60 m step) so nothing spawns where there is no navmesh yet. */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=2000, Units="cm"))
	float SiteActiveDistance = 5500.f;

	/** Multiplies every biome's tree and plant densities (each biome's own numbers live in NagaraBiome) */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0, ClampMax=4))
	float DensityScale = 1.f;

	/** Multiplies undergrowth only, on top of DensityScale (sunlit lush grass update, paired with tight cull distance) */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0, ClampMax=5))
	float PlantRichness = 2.2f;

	/** Wildflower and grass meadows per hectare of open ground: patches of several plant clumps, 7-12 m across */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0, ClampMax=5))
	float MeadowsPerHectare = 1.6f;

	/** Extra carpet-grass & path-verge density multiplier along trails, waterbanks, boulders, and meadows */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0.2, ClampMax=6))
	float GrassDensityBoost = 2.4f;

	/** Small groups of loose stones per hectare, anywhere flat and dry; no collision */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0, ClampMax=10))
	float StonesPerHectare = 2.f;

	/** Water material per biome, indexed Highland, Wetlands, Riverlands, Deepwood (MI_Water_*); WaterMat if unset */
	UPROPERTY(EditAnywhere, Category="World V2") TArray<TObjectPtr<UMaterialInterface>> BiomeWaterMats;

	/** Ground material per biome, indexed like BiomeWaterMats (MI_Ground_*); the tinted TerrainMat if unset */
	UPROPERTY(EditAnywhere, Category="World V2") TArray<TObjectPtr<UMaterialInterface>> BiomeGroundMats;
	/** One look per open-world layout, index 0 = world 1 (NagaraWorlds); see FNagaraWorldAssets */
	UPROPERTY(EditAnywhere, Category="World V2|Looks") TArray<FNagaraWorldAssets> WorldAssets;

	/** The biome's entry of a per-biome material list, or the fallback when the list has none for it */
	static UMaterialInterface* PickBiomeMaterial(const TArray<TObjectPtr<UMaterialInterface>>& Mats, int32 BiomeIndex, UMaterialInterface* Fallback);

	/** Trees of the generated world are not drawn beyond this distance */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=5000, Units="cm"))
	float TreeCullDistance = 30000.f;

	/** Chance that a Wetlands tree gets an enlarged root stand-in at its foot (PLACEHOLDER big-root trees); 0 to 1 */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0, ClampMax=1))
	float WetlandRootChance = 0.25f;

	/** The Wetlands root stand-ins are not drawn beyond this distance (they are low, so far ones are hidden by trees anyway) */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=1000, Units="cm"))
	float WetlandRootCullDistance = 12000.f;

	/** The unseen wall around the world stands this far inside its edge, behind a band of dense forest */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=500, Units="cm"))
	float BorderInset = 3000.f;

	// ---------------- closed layouts (five-worlds design, "a bit closed", 2026-11-27) ----------------
	/** Spacing of the ridge spurs that close in the five open-world layouts; 0 leaves the land an open band */
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=0, Units="cm"))
	float OpenWorldSpurSpacing = 30000.f; // NagaraWorlds::SpurSpacing

	/** Spacing of the rock formations along the outline of a closed layout */
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=1500, Units="cm"))
	float RimFormationSpacing = 3000.f;

	/** Main cliff height of a rim formation (random between the two); spur tips get the upper end and more */
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=500, Units="cm"))
	float RimFormationMinHeight = 1800.f;
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=500, Units="cm"))
	float RimFormationMaxHeight = 3200.f;

	/** In a closed layout the walls hide the far land: trees, rim cliffs and boulders are not drawn beyond these */
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=5000, Units="cm"))
	float ClosedTreeCullDistance = 45000.f;
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=5000, Units="cm"))
	float RimCliffCullDistance = 60000.f;
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=1000, Units="cm"))
	float RimScreeCullDistance = 9000.f;

	/** No tree within this of a rim formation's foot (nor in front of its face), so the rock is seen, not the canopy */
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=0, Units="cm"))
	float RimTreeClear = 1800.f;

	/** The five open-world layouts leave out the Blender-made SM_Nagara_Cliff_Stratified_* blocks (low-poly, smeared
	 *  tops; owner 2026-11-28) and use the scanned kit and quarry cliffs instead; story mode keeps them */
	UPROPERTY(EditAnywhere, Category="World V2|Closed")
	bool bClosedScannedRockOnly = true;

	/** A plant or pebble clump whose centre is within this height of the ground gets each piece rested on the ground
	 *  under it; clumps set higher (on a ledge, bridge or rock) keep their given height */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=0, Units="cm"))
	float SnapToGroundTolerance = 120.f;

	/** Most plant clumps per hectare the V2 scatter grid can hold (sets its cell size). Was a fixed 385, which the
	 *  forest density already filled; 500 is about 30% more grass and plants (owner 2026-11-28). Costs build time. */
	UPROPERTY(EditAnywhere, Category="World V2", meta=(ClampMin=50, ClampMax=1000))
	float MaxPlantClumpsPerHectare = 500.f;

	/** The rock-formation kit (Tools/Python/fab_import_kit.py): soft paths, so no map edit is needed to use it */
	UPROPERTY(EditAnywhere, Category="World V2|Closed") TArray<TSoftObjectPtr<UStaticMesh>> KitFormationCliffs;
	UPROPERTY(EditAnywhere, Category="World V2|Closed") TArray<TSoftObjectPtr<UStaticMesh>> KitFormationBoulders;
	UPROPERTY(EditAnywhere, Category="World V2|Closed") TArray<TSoftObjectPtr<UStaticMesh>> KitScree;
	UPROPERTY(EditAnywhere, Category="World V2|Closed") TArray<TSoftObjectPtr<UStaticMesh>> KitGroundPatches;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> FormCliffs;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> FormBoulders;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> FormScree;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> FormPatches;

	// ---------------- streaming and camps ----------------

	/** Enemies, traps and pickups exist within this many chunks of the hero */
	UPROPERTY(EditAnywhere, Category="Streaming", meta=(ClampMin=1, ClampMax=6))
	int32 ActiveRadius = 2;

	/** A camp wakes when the hero comes this close to its centre */
	UPROPERTY(EditAnywhere, Category="Streaming", meta=(ClampMin=300, Units="cm"))
	float WakeDistance = 1300.f;

	/** Awake raiders give up beyond this distance from their camp */
	UPROPERTY(EditAnywhere, Category="Streaming", meta=(ClampMin=1000, Units="cm"))
	float LeashDistance = 5500.f;

	/** Movement speed while wading through a ford */
	UPROPERTY(EditAnywhere, Category="Level", meta=(ClampMin=0.2, ClampMax=1))
	float WadeSpeedScale = 0.6f;

	/** Chance (0-1) that a defeated enemy drops a pickup */
	UPROPERTY(EditAnywhere, Category="Content", meta=(ClampMin=0, ClampMax=1))
	float EnemyDropChance = 0.35f;

	/** Gear drop numbers (loot core, world 1): drop chances and stat caps, PROPOSED */
	UPROPERTY(EditAnywhere, Category="Content")
	FNagaraLootTuning LootTuning;

	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraEnemy> RaiderClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraGate> GateClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraPressurePlate> PlateClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraPushableBlock> BlockClass;
	UPROPERTY(EditAnywhere, Category="Content") TSubclassOf<ANagaraBreakableActor> BreakableClass;

	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> GroundMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> PathMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> RockMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> RuinMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> BarkMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> LeafMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> LeafDarkMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> GoldMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> DangerMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> RopeMat;
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> WaterMat;
	/** The Great Tree on the horizon: far, hazy, and deliberately unreadable (its fate is open canon) */
	UPROPERTY(EditAnywhere, Category="Materials") TObjectPtr<UMaterialInterface> SilhouetteMat;

	// ---------------- scanned models (optional: simple shapes are used where a list is empty) ----------------

	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> TreeMeshes;
	/** Ferns, shrubs, grass and flowers scattered over the ground; no collision */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> UndergrowthMeshes;
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> RockMeshes;
	/** Rock faces that clad cliffs and the wall around the level */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> CliffMeshes;
	/** Curved cascading water sheet mesh for waterfalls (SM_Nagara_WaterfallChute) */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> WaterfallChuteMesh;
	/** Radial swirling splash foam disc at waterfall plunge pools (SM_Nagara_WaterfallFoamRing) */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> WaterfallFoamMesh;
	/** Stumps, fallen trunks and roots */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> DeadwoodMeshes;

	/** Roots that break the ground around the oldest trees */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> RootMeshes;
	/** Fallen trunks, used as seats in camps */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> LogMeshes;
	/** Hand-sized stones, enlarged into rubble and fire rings */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> PebbleMeshes;

	/** Built in Blender (Tools/Blender/build_grand_temple.py): stands at the goal, its doors toward the start.
	 *  "Grand Temple" is a placeholder label from the asset sheet, not lore. */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> GrandTempleMesh;
	/** Hill city: the share of the forest's trees and of its plants and stones that stay inside the footprint (off the pieces, street, market and court) */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=0, ClampMax=1)) float CityForestKeepTrees = 0.3f;
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=0, ClampMax=1)) float CityForestKeepPlants = 0.5f;
	/** cm round every city piece's footprint kept free of the returned forest */
	UPROPERTY(EditAnywhere, Category="Models", meta=(Units="cm")) float CityKeepOutMargin = 250.f;
	/** World 1's hand-laid hill city (Tools/Python/poi_city_import.py), placed by BuildHillCity when the plan has a city */
	UPROPERTY(EditAnywhere, Category="Models") TSoftObjectPtr<class UNagaraCityLayout> CityLayout;
	/** Built in Blender (Tools/Blender/build_sacred_tree.py): a blossom tree on a stone terrace, at the start and in
	 *  a few clearings. "Sacred Tree" is a placeholder label from the asset sheet, not lore. */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> SacredTreeMesh;

	// More models built in Blender (Tools/Blender/build_buildings.py). All names are placeholder labels, not lore.
	/** A hall in some clearings (the sheet's "Royal Hall"; the kingdom has no royal line, so it is not called that) */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> HallMesh;
	/** An open market hall in some clearings */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> MarketMesh;
	/** Stands over the warden's ground */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> WatchtowerMesh;
	/** Shelters the reward of a cache */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> PavilionMesh;
	/** Ruins are assembled from these: walls block, arches can be walked through, columns stand around them */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> RuinWallMeshes;
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> RuinArchMeshes;
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> RuinColumnMeshes;
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> BannerMeshes;

	/** Handcrafted dark obsidian + gold bridge span (`SM_Bridge`) */
	UPROPERTY(EditAnywhere, Category="Models") TObjectPtr<UStaticMesh> BridgeMesh;
	/** Handcrafted stratified mossy cliff shelves (`SM_Nagara_Cliff_Stratified_*`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> StratifiedCliffMeshes;
	/** Handcrafted walk-through caves and temple grottos (`SM_Nagara_Cave_*`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> CaveMeshes;
	/** Handcrafted ancient stone paver walkways (`SM_Nagara_Walkway_Pavers_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> WalkwayPaverMeshes;
	/** Handcrafted ancient stepped flagstones (`SM_Nagara_Walkway_Steps_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> WalkwayStepMeshes;
	/** Towering buttressed forest trunks with overhead god-ray canopy (`SM_Nagara_CathedralTrunk_*`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> CathedralTrunkMeshes;
	/** Gnarled mossy root arches spanning trails and canyons (`SM_Nagara_RootArch_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> RootArchMeshes;
	/** Towering vertical karst rock spires rising out of canopy (`SM_Nagara_KarstSpire_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> KarstSpireMeshes;
	/** Vine-draped stratified rock overhangs framing gorges and cave mouths (`SM_Nagara_CliffOverhang_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> OverhangMeshes;
	/** Moss-draped decaying fallen trunks for stream banks & trail shoulders (`SM_Nagara_FallenLog_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> FallenLogMeshes;
	/** Broad mid-story jungle canopy frond clusters (`SM_Nagara_JungleCanopy_A`) */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> JungleCanopyMeshes;
	/** Top-pivoted draping vines hung from cliff overhangs, grotto arches and waterfall lips */
	UPROPERTY(EditAnywhere, Category="Models") TArray<TObjectPtr<UStaticMesh>> HangingVineMeshes;

	/** How far east of the goal chunk's centre the temple stands: its steps then end at the centre */
	UPROPERTY(EditAnywhere, Category="Models", meta=(Units="cm"))
	float TempleOffset = 520.f;

	/** Height of the rare giant trees that stand out above the forest */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=1000, Units="cm"))
	float ElderTreeHeight = 3000.f;

	/** How much the smallest plant scans (under 45 cm) are enlarged */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=1, ClampMax=5))
	float SmallPlantScale = 2.2f;

	/** Share of forest chunks that hold one giant tree */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=0, ClampMax=1))
	float ElderTreeChance = 0.12f;

	/** Clumps of plants per forest chunk (other chunks use a share of this) */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=0, ClampMax=400))
	int32 UndergrowthPerChunk = 42;

	/** Small plants are not drawn beyond this distance */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=1000, Units="cm"))
	float UndergrowthCullDistance = 5800.f;

	/** Multiplies tree height (1 = 11 to 19 m) */
	UPROPERTY(EditAnywhere, Category="Models", meta=(ClampMin=0.2, ClampMax=3))
	float TreeHeightScale = 1.f;

	// ---------------- queries (HUD, checks) ----------------

	const FNagaraMapLayout& GetLayout() const { return Layout; }
	/** World location of the middle of a chunk, on its ground */
	FVector ChunkCenter(const FIntPoint& Cell) const;
	FIntPoint WorldToCell(const FVector& WorldLocation) const;
	bool IsRevealed(int32 ChunkIndex) const { return Runtime.IsValidIndex(ChunkIndex) && Runtime[ChunkIndex].bRevealed; }
	bool IsCampCleared(int32 ChunkIndex) const { return Runtime.IsValidIndex(ChunkIndex) && Runtime[ChunkIndex].CampState == 2; }
	FIntPoint GetPlayerCell() const { return PlayerCell; }
	FVector GetGoalLocation() const { return ChunkCenter(Layout.Goal); }
	/** True when this level is the continuous v2 world; then each "chunk" of the layout is one site */
	bool IsWorldV2() const { return bWorldV2 && Terrain != nullptr; }
	ANagaraTerrain* GetTerrain() const { return Terrain; }
	/** World 1's side-mission sites (NagaraMissions), empty in every other world; for the mission actors and the HUD */
	const TArray<FNagaraMissionSite>& GetMissionSites() const { return MissionSites; }
	const TArray<FVector>& GetShrineLocations() const { return ShrineLocations; }
	/** v2: has the hero been near this point (local to the terrain)? The HUD map shows only ground seen so far. */
	bool IsSeenV2(const FVector2D& Local) const
	{
		const int32 X = FMath::FloorToInt(Local.X / SeenCell), Y = FMath::FloorToInt((Local.Y + SeenHalfY) / SeenCell);
		return X >= 0 && Y >= 0 && X < SeenNX && Y < SeenNY && SeenV2[Y * SeenNX + X] != 0;
	}
	/** Size of one cell of the seen-ground record */
	static constexpr float SeenCell = 1600.f;

protected:

	virtual void BeginPlay() override;

private:

	enum class ESpawn : uint8 { Pickup, Spikes, Swing, Enemy, Breakable, Gate, Plate, Block };

	struct FSpawnSpec
	{
		ESpawn Kind = ESpawn::Pickup;
		FVector Location = FVector::ZeroVector;
		float Yaw = 0.f;
		/** Pickup type, or enemy difficulty */
		int32 Param = 0;
		/** Rare pickup, or warden */
		bool bFlag = false;
		/** Trap timing offset */
		float Offset = 0.f;
		/** Kept once spawned (puzzle pieces keep their state) */
		bool bPersistent = false;
		bool bSpawned = false;
		/** Collected, defeated or broken: never comes back this level */
		bool bConsumed = false;
		TWeakObjectPtr<AActor> Actor;
		FVector LastLocation = FVector::ZeroVector;
	};

	struct FChunkRuntime
	{
		TArray<FSpawnSpec> Specs;
		/** Circles (x, y, radius) that scenery must stay out of */
		TArray<FVector> KeepOut;
		bool bActive = false;
		bool bRevealed = false;
		bool bAnnounced = false;
		/** 0 dormant, 1 awake, 2 cleared; only for chunks with enemies */
		uint8 CampState = 0;
		int32 NumEnemySpecs = 0;
	};

	struct FBatch
	{
		UStaticMesh* Mesh = nullptr;
		UMaterialInterface* Material = nullptr;
		bool bCollide = true;
		bool bVisible = true;
		bool bShadow = true;
		float CullDistance = 0.f;
		TArray<FTransform> Instances;
	};

	// ---- building blocks
	void AddShape(UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& T, bool bCollide = true, bool bVisible = true, bool bShadow = true, float CullDistance = 0.f);
	/** A scanned model standing on Base, scaled so it is Height tall (keeps its own materials, no collision) */
	void AddModelByHeight(UStaticMesh* Mesh, const FVector& Base, float YawDeg, float Height, bool bShadow = true, float CullDistance = 0.f, float WidthScale = 1.f);
	/** A scanned model stretched to fill the box Min..Max (rocks and rock faces) */
	void AddModelInBox(UStaticMesh* Mesh, const FVector& Min, const FVector& Max, float YawDeg = 0.f);
	/** A rock face cladding a vertical rectangle that faces Outward; falls back to a flat slab */
	void AddCliffFace(const FVector& A, const FVector& B, float ZBottom, float ZTop, const FVector& Outward, FRandomStream& Rng);
	/** A scanned model turned any way, uniformly scaled, with its lowest point resting on Base */
	void AddModelScaled(UStaticMesh* Mesh, const FVector& Base, const FRotator& Rot, float Scale, bool bShadow = true, float CullDistance = 0.f, bool bCollide = false);
	UStaticMesh* PickMesh(const TArray<TObjectPtr<UStaticMesh>>& List, FRandomStream& Rng) const;
	// set pieces composed from several scanned models
	void AddPlantCluster(const FVector& P, FRandomStream& Rng, int32 Count, float Radius, bool bFernsOnly = false);
	/** True when P lies on the height field's ground (within SnapToGroundTolerance), so small models round it can be
	 *  rested on the ground under each one instead of at P's height */
	bool OnTerrainGround(const FVector& P) const;
	/** World height a small model of Footprint cm across rests at, at P's spot on the height field (needs Terrain) */
	float GroundRestZ(const FVector& P, float Footprint) const;
	double LastProfileFrameTime = 0.0;
	void AddRubble(const FVector& P, FRandomStream& Rng, int32 Count, float Radius);
	void AddOutcrop(int32 Index, const FVector& P, FRandomStream& Rng, float Size);
	void AddCairn(const FVector& P, FRandomStream& Rng);
	void AddStandingStone(int32 Index, const FVector& P, float Yaw, float Height, FRandomStream& Rng);
	void AddElderTree(int32 Index, const FVector& P, FRandomStream& Rng);
	void AddSacredTree(int32 Index, const FVector& P, FRandomStream& Rng);
	/** A model at P turned by YawDeg; bBlock adds an unseen box the size of its bounds */
	void AddBuilding(UStaticMesh* Mesh, const FVector& P, float YawDeg, bool bBlock);
	/** An unseen post that blocks movement (columns, arch feet) */
	void AddPost(const FVector& P, float Radius, float Height);
	/** One wall or arch of a ruin from the kit; false when the kit is not set */
	bool AddRuinPiece(const FVector& P, float YawDeg, FRandomStream& Rng);
	void BuildTempleGoal(int32 Index, const FVector& C, FRandomStream& Rng);
	void ScatterUndergrowth(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear);
	void ScatterDeadwood(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear);
	void AddBox(const FVector& Min, const FVector& Max, UMaterialInterface* Material, bool bCollide = true);
	void AddCylinder(const FVector& Base, float Radius, float Height, UMaterialInterface* Material, bool bCollide = true);
	void AddLight(const FVector& Location, float Intensity, const FLinearColor& Color, float Radius);
	void FlushBatches();

	FVector DirVector(int32 Dir) const;
	float GroundZ(const FNagaraChunk& Chunk) const;
	/** Top of whatever fills a chunk as seen from a neighbour (ground, water bed, rock mass) */
	float SurfaceZ(const FNagaraChunk& Chunk) const;

	// ---- v2 world
	/** bClosedLayout: one of the five open-world layouts, closed in by ridge spurs and rim formations */
	/** TrailSeed: the open worlds' branching trail network (0 = none; story mode and raw-seed checks) */
	void BuildWorldV2(int32 Seed, int32 Level, bool bClosedLayout = false, int32 TrailSeed = 0);
	/** Where the rock formations go: every ridge spur's tip, then along the outline (closed layouts only). Runs before
	 *  the forest is scattered, so trees keep clear of them (NearRimFormation). */
	void PlanRimFormationsV2();
	/** Builds the planned formations */
	void BuildRimFormationsV2();
	/** True on or in front of a planned rim formation (no tree stands there) */
	bool NearRimFormation(const FVector2D& Local) const;
	struct FRimPlan
	{
		FVector2D Foot;
		FVector2D Inward;
		float Height = 0.f;
		bool bNarrow = false;
	};
	TArray<FRimPlan> RimPlan;
	/** One rock formation: a main cliff with its open back to Inward's opposite, 2-3 overlapping boulders beside it,
	 *  scree and a ground patch at its foot. Foot is the valley-floor point its face stands on; Height in cm. */
	void AddRockFormation(const FVector& Foot, const FVector2D& Inward, float Height, FRandomStream& Rng, bool bNarrow = false);
	/** Land in front of a wall narrower than this (a spur's pass) gets a slim formation: no boulders, small scree */
	UPROPERTY(EditAnywhere, Category="World V2|Closed", meta=(ClampMin=1000, Units="cm"))
	float NarrowPassWidth = 6000.f;
	/** Loads the rock-formation kit (soft paths below) into the Form* lists; false when none of it exists */
	bool LoadFormationKit();
	/** True while the built world is one of the closed open-world layouts */
	bool bClosedWorld = false;
	/** The open-world layout being built (1..5), 0 for story mode and raw-seed worlds */
	int32 CurrentWorld = 0;
	/** The asset set of CurrentWorld, or null */
	const FNagaraWorldAssets* CurrentWorldAssets() const;
	void BuildStoryAct1Route();
	void ScatterForestV2();
	void BuildWorld1TrailBridge();
	void ScatterWorld1TrailGrass();
	FVector TrailBridgeStart = FVector::ZeroVector;
	FVector TrailBridgeEnd = FVector::ZeroVector;
	float TrailBridgeDeckZ = 0.f;
	bool bBridgeCheckSawDeck = false;
	void BuildScenicLandmarksV2();
	void BuildBorderV2();
	void AddWaterfallFeature(const FVector& LipWorld, const FVector& PoolWorld, const FVector2D& FlowDir2D, float FallWidth, float DropHeight, FRandomStream& Rng);
	void AddPathVergeFoliage(const TArray<FVector2D>& Route, float HalfWidth, int32 SeedOffset);
	void AddMountainPassDressing(const TArray<FVector2D>& Route, float HalfWidth, int32 SeedOffset);
	/** Where the side missions stand, when the layout has them (NagaraWorlds bMissions) */
	TArray<FNagaraMissionSite> MissionSites;
	/** Rock clusters at the trails' bends and forks (NagaraTerrain::TrailRockClusterSpots): 3-7 rocks each, one large */
	void AddTrailRockClusters(const FNagaraTerrain& T);
	/** PLACEHOLDER markers until the mission actors exist: an upright rock at each mission site, a cairn at each cache's
	 *  clue point and a rock pile at the cache */
	void AddMissionSiteMarkers(const FNagaraTerrain& T);
	void ScatterSlopeCliffsAndBoulders(const FNagaraTerrain& T, FRandomStream& Rng);
	void AddHandcraftedWalkway(const TArray<FVector2D>& Route, float SampleSpacing, int32 SeedOffset, bool bMainTrail);
	void AddHandcraftedCaveSegment(const FVector2D& A, const FVector2D& B, float YawDeg, bool bTempleMouth, FRandomStream& Rng);
	void AddStratifiedCliffWall(const FVector& Base, float YawDeg, float Scale, FRandomStream& Rng);
	void AddCathedralColonnade(const TArray<FVector2D>& Route, int32 SeedOffset);
	void AddKarstSpiresAndLogs(const FNagaraTerrain& T, FRandomStream& Rng);
	void UpdateStreamingV2(const FVector& PlayerLocation);
	/** Fog and sunlight for the biome at the hero, blended toward the next or previous one in the bands */
	void ApplyAtmosphere(const FVector& At);
	/** The biome blend the sun, sky and grading were last set for: they change only when it moves (render state is not free) */
	float AppliedMoodBlend = -10.f;
	/** The map fog's own sun glow (directional inscattering), kept for looks that do not set one */
	FLinearColor MapFogGlow = FLinearColor::Black;
	float MapFogGlowExponent = 4.f;
	float MapFogGlowStart = 10000.f;
	bool bHaveMapFogGlow = false;

	// ---- level
	void BuildLevel();
	void BuildGround(int32 Index);
	void BuildEdges(int32 Index);
	void BuildContent(int32 Index);
	void BuildUndergrowth();
	void BuildBorder();
	void BuildHorizon();
	void ScatterTrees(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear, bool bCollide = true);
	void ScatterRocks(int32 Index, FRandomStream& Rng, int32 Count, float CenterClear);
	bool IsKeptOut(int32 Index, const FVector& Location, float CenterClear) const;
	void BuildCell(int32 Index, const FVector& Center, bool bGate);
	FSpawnSpec& AddSpec(int32 Index, ESpawn Kind, const FVector& Location, float Yaw = 0.f, int32 Param = 0, bool bFlag = false, float Offset = 0.f);

	// ---- streaming
	void UpdateStreaming();
	void ActivateChunk(int32 Index);
	void DeactivateChunk(int32 Index);
	void UpdateChunk(int32 Index, const FVector& PlayerLocation);
	AActor* SpawnSpec(int32 Index, FSpawnSpec& Spec);

	void SetUpPlayer();
	void OnPlayerDied();

	// ---- scripted check (-NagaraMapCheck)
	void TickCheck(float DeltaSeconds);
	void CheckRecord(const FString& Name, bool bPass, const FString& Detail);
	void CheckTeleport(const FVector& Location);
	// ---- world 1's hand-placed places (NagaraWorldPlaces.cpp): the Keep, the Watchtower, the Stone Circle (PLACEHOLDER names)
	struct FPlace
	{
		FText Name;
		/** Where the trail ends; what to look at; the way out, toward the trail */
		FVector Spot = FVector::ZeroVector, Look = FVector::ZeroVector, Out = FVector::ForwardVector;
		TArray<FVector> Guards;
		FVector Reward = FVector::ZeroVector;
		bool bAwake = false, bNamed = false;
	};
	TArray<FPlace> Places;
	void BuildWorldPlaces();
	/** Wakes a place's guards and reward within 90 m; names it on the first visit */
	void UpdateWorldPlaces(const FVector& PlayerLocation);

	// ---- the hill city (PLACEHOLDER names), built in world 1 when its plan has a city
	void BuildHillCity();
	/** The boss hall's dressing (PLACEHOLDER kit SM_Boss_*): torches, braziers, dais + throne, banners, chains, reliefs, bones, fungus. HallW = the temple's world frame (model z 0 = hall floor) */
	void BuildBossHall(const FTransform& HallW);
	/** Spawns the climb enemies once the hero comes within 100 m of the market */
	void UpdateCityEnemies(const FVector& PlayerLocation, bool bForce = false);
	/** The street centreline, market first (world cm); the hall centre; the main gate; the back door */
	TArray<FVector> CityStreet;
	FVector CityHallCentre = FVector::ZeroVector;
	TArray<FVector> CityClimbSpawns;
	TArray<TWeakObjectPtr<AActor>> CityEnemies;
	/** City frame in world space; the wall pieces' extent in that frame; where the wall may be entered (gates, breaches) */
	FTransform CityWorldFrame;
	/** The temple's world frame (hall-local cm: x 900..3900 inside, y +-1500, floor z 0, entrance at -X, Unreal y = -Blender y) */
	FTransform CityHallFrame;
	FBox2D CityWallRect = FBox2D(ForceInit);
	TArray<FVector> CityEntries;
	bool bCityEnemiesSpawned = false;
	UPROPERTY() TObjectPtr<class ANagaraTempleDoor> TempleDoor;

	// ---- boss fight (M2 step 2): the front seal, the boss on the Owing Seat, the trigger plane. PLACEHOLDER names.
	void BuildBossFight();
	/** Measures the hall's front wall and doorway and builds the sealing door (a few seconds after the city is built: its collision must be registered) */
	void BuildFrontSeal();
	double BossMeasureAt = 0.0;
	bool bBossSealBuilt = false;
	void TickBossHall();
	UFUNCTION() void OnHallBossDefeated();
	UPROPERTY() TObjectPtr<class ANagaraTempleDoor> FrontSeal;
	UPROPERTY() TObjectPtr<class ANagaraBoss> HallBoss;
	/** Hall-local cm of the front doorway (wall middle x, doorway middle y) */
	float BossDoorLocalX = 900.f;
	float BossDoorLocalY = 0.f;
	bool bBossFightStarted = false;
	/** Second winds used this visit (one allowed: NagaraBossRules::SecondWindAvailable) */
	int32 BossSecondWindsUsed = 0;
	/** Map check: the trigger is blocked until the BossFight stage arms it (the other city stages walk through the hall) */
	bool bBossFightArmed = false;
	double BossFightWokeAt = 0.0;
	bool bBossCheckOutsideOk = false;

	/** Camp check: walk far away so the camp unloads (the Remember stage) */
	void CheckCampGoFar(float FeetUp);
	int32 CountLiveActors() const;

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> BatchComponents;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> StoryMIDs;
	UPROPERTY() TObjectPtr<ANagaraTerrain> Terrain;
	TArray<FVector2D> StoryRouteLocal;
	/** v2: world location of each site's pad centre, indexed like Layout.Chunks */
	TArray<FVector> SiteCenters;
	TArray<FVector> ShrineLocations;
	FVector OpeningShrineStep = FVector::ZeroVector;
	/** v2: ground the hero has come within 60 m of, one byte per SeenCell square */
	TArray<uint8> SeenV2;
	int32 SeenNX = 0;
	int32 SeenNY = 0;
	float SeenHalfY = 0.f;

	TArray<FBatch> Batches;
	FNagaraMapLayout Layout;
	TArray<FChunkRuntime> Runtime;
	TSet<int32> ActiveChunks;
	FRandomStream DropRng;
	/** -NagaraShot: the Tab map shot has been taken */
	bool bMapShotTaken = false;
	/** Quick-slot item drops: their own stream, so adding them left the older drops unchanged */
	FRandomStream ItemDropRng;
	/** Gear drops (loot core task 3, world 1): their own stream, so the older drops stay as they were */
	FRandomStream GearDropRng;
	/** Gear on the ground this level (the loot check finds them here) */
	TArray<TWeakObjectPtr<class ANagaraLootDrop>> LootDrops;
	/** The map check forces gear drops from the camp it clears */
	bool bForceLootDrops = false;
	int32 LootBagBefore = 0;
	TWeakObjectPtr<class ANagaraLootDrop> LootTarget;
	/** The loot check lays one drop of each tier in a row for its beam screenshot (they do not count in the check) */
	TArray<TWeakObjectPtr<class ANagaraLootDrop>> ShowcaseDrops;
	/** The loot check opens the gear screen and wears the picked piece through it */
	TWeakObjectPtr<class UNagaraGearScreen> CheckGear;
	int32 GearItemId = 0;
	int32 GearSlot = 0;
	/** The stash chest at the world start (open world; PLACEHOLDER chest) */
	TWeakObjectPtr<class ANagaraInteractable> StashChest;
	int32 StashBefore = 0;
	/** Rolls and lays the gear an enemy drops where it fell (world 1 only for now) */
	void SpawnGearDrops(const FVector& At, ENagaraDropSource Source);
	/** The hero's item numbers (drop chance, camp cache size), or the defaults before there is a hero */
	const FNagaraItemTuning& HeroItemTuning() const;
	FIntPoint PlayerCell = FIntPoint(-1, -1);
	double BuildMs = 0.0;
	double NextStreamTime = 0.0;
	int32 NumInstances = 0;
	int32 NumSpecs = 0;
	bool bVictoryHandled = false;

	TWeakObjectPtr<ANagaraRouteGoal> Goal;
	TWeakObjectPtr<ANagaraCharacter> Player;

	// check state
	bool bCheck = false;
	bool bShots = false;
	/** -NagaraClosedShot: a short screenshot tour of a closed layout (valley, spurs, a ridge view) */
	bool bClosedShots = false;
	/** -NagaraTrailTour: a screenshot tour of world 1's trails and mission sites (rock clusters, markers, a clue stone) */
	bool bTrailTour = false;
	/** The tour's stops, terrain local cm: where the hero stands, what the camera looks at, and the shot's name */
	TArray<FVector2D> TrailTourFrom;
	TArray<FVector2D> TrailTourTo;
	TArray<FString> TrailTourNames;
	/** Fills the trail tour's stops; none when the world has no mission sites */
	void PlanTrailTour(const FNagaraTerrain& T);
	/** Rim formations built (world foot, direction into the land), for the closed tour's close-up stops */
	TArray<FVector> RimFeet;
	TArray<FVector2D> RimInward;
	int32 CheckStage = 0;
	int32 CheckStep = 0;
	double CheckStageTime = 0.0;
	double CheckClock = 0.0;
	int32 CheckFrames = 0;
	int32 CheckCamp = INDEX_NONE;
	int32 CheckIndex = INDEX_NONE;
	float CheckValue = 0.f;
	FVector CheckFight = FVector::ZeroVector;   // CityFight: x closest approach, y hero damage taken, z enemy damage taken
	double CheckContactAt = 0.0;
	FString CheckText;
	FVector CheckMark = FVector::ZeroVector;
	TArray<FVector> CheckSpots;
};
