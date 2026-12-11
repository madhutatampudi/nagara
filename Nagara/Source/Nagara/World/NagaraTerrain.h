// NAGARA - map generation v2: one continuous generated world (Phase 5, third pass). Pure data and rules, no actors:
// organic regions, a smooth height field, rivers and lakes, and the sites where content stands on flat pads.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "NagaraBiome.h"
#include "NagaraLandPlan.h"
#include "NagaraMapLayout.h"

/** The branching trail network of the open worlds (owner's sketch, 2026-11-28; Docs/Design/2026-11-28-branching-trails-design.md):
 *  one trunk winding from the start to the goal, branches leaving it and smaller trails leaving those, each ending at a
 *  picked site or a PLACEHOLDER side-quest or dungeon clearing. Sizes in cm; costs are per planning cell walked. */
struct FNagaraTrailSpec
{
	/** 0 = no network (story mode, raw-seed checks). Any other value picks the network: the open worlds pass a value
	 *  made from the run's seed, so each visit to a world gets new trails on the same land (owner's choice, 2026-11-28). */
	int32 Seed = 0;
	/** Waypoints the trunk winds through between the start and the goal, and how far across the land they may sit
	 *  (share of half the level's width) */
	int32 TrunkWaypoints = 4;
	float TrunkWander = 0.55f;
	/** Branch ends wanted in all: the placeholder ends plus sites picked to fill up to this */
	int32 MaxEnds = 16;
	/** PLACEHOLDER ends (no content yet): side-quest clearings and dungeon-entrance clearings */
	int32 SideQuestEnds = 2;
	int32 DungeonEnds = 2;
	/** Deepest trail: 1 a branch off the trunk, 2 a branch off a branch, 3 one more level */
	int32 MaxDepth = 3;
	/** Half widths of the graded ground: trunk, branch, and anything smaller */
	float TrunkHalfWidth = 250.f;
	float BranchHalfWidth = 175.f;
	float TwigHalfWidth = 125.f;
	/** Shoulder beside a trail blended back into the land */
	float CarveBlend = 300.f;
	/** Two ends are at least this far apart */
	float MinEndSpacing = 6000.f;
	/** A placeholder end stands at least this far from the trunk, so its branch is a real walk */
	float MinBranchLength = 5000.f;
	/** Placeholder clearings: radius of the flat ground and of its blend into the land */
	float EndClearingRadius = 600.f;
	float EndClearingBlend = 500.f;
	/** A dungeon end stands within this of ground too steep to walk (the hillside a cave will be cut into later) */
	float DungeonFaceReach = 3500.f;
	/** Extra cost (in plain cells walked) of an end joining a branch instead of the trunk, per level: a sub-branch is
	 *  made only where it saves about this much walking, so most ends branch off the trunk as in the owner's sketch */
	float SubBranchCost = 80.f;
	/** Trails keep this far inside the walking limits (degrees of slope, cm of water), so grading never leaves the
	 *  tread at the edge of what the hero can walk */
	float SlopeMarginDeg = 6.f;
	float WadeMargin = 20.f;
	/** Planned worlds: ease the graded banks down to the water beside them (off only to time the cost of doing it) */
	bool bBankEase = true;
	/** Steepest grade along a trail's tread after grading (degrees), where its two ends allow it */
	float MaxGradeDeg = 22.f;
	/** Trails stay this far inside the world's outline */
	float EdgeClear = 1500.f;
	/** Path costs on top of 1 per cell: wander (smooth noise of this size, so trails curve), slope (at the walkable
	 *  limit), wading, and running beside an earlier trail (so trails meet instead of running side by side) */
	float WanderCost = 2.5f;
	float WanderScale = 9000.f;
	float SlopeCost = 4.f;
	float WadeCost = 6.f;
	float ParallelCost = 4.f;
	/** Cell of the planning grid */
	float Cell = 400.f;
	/** The trail distance map is not kept beyond this from a trail's centre */
	float DistanceCap = 4000.f;
};

/** Every size is in cm. Defaults are the approved level 1: 1.8 km from start to goal, 1.2 km across. */
struct FNagaraTerrainSpec
{
	/** The open worlds' branching trails; off (Seed 0) unless a caller turns it on */
	FNagaraTrailSpec Trails;

	/** A hand-made land plan; when set (Plan.IsSet()) the generator builds the land from it (NagaraWorlds::WorldSpec) */
	FNagaraLandPlan Plan;

	/** Length from start to goal, and width across */
	float SizeX = 180000.f;
	float SizeY = 120000.f;
	/** Extra length per level within a loop */
	float LengthPerLevel = 6000.f;
	/** Spacing of height samples */
	float CellSize = 200.f;

	/** Regions wanted, and the closest two region centres may be */
	int32 NumRegions = 24;
	float MinRegionSpacing = 22000.f;
	/** How far region borders are pushed around by noise, so none runs straight */
	float BorderWarp = 6000.f;
	/** Width of the smooth blend between the heights of neighbouring regions */
	float RegionBlend = 5000.f;

	/** Height of the rolling hills laid over the region heights */
	float HillAmplitude = 900.f;
	/** Region heights: the start is lowest, the goal highest */
	float RegionHeightMin = 0.f;
	float RegionHeightMax = 1600.f;
	/** Random spread of a region's height around its place on the climb, for valleys and plateaus */
	float RegionHeightSpread = 350.f;

	/** Steepest slope the hero and enemies can walk up, in degrees */
	float MaxWalkSlopeDeg = 35.f;
	/** Steepest slope the hero can physically climb (the character's walkable floor angle, about 44.8 degrees by
	 *  default). Steeper than MaxWalkSlopeDeg is a wall for routes; only steeper than this can trap anyone. */
	float ClimbSlopeDeg = 44.f;

	// ---- water
	/** Rivers cross the level from one long side to the other, so the hero meets each one */
	int32 NumRivers = 2;
	float RiverWidthMin = 900.f;
	float RiverWidthMax = 2200.f;
	/** Deepest a river gets; narrow rivers are shallower (RiverDepthPerWidth of their width) so their beds stay smooth */
	float RiverDepth = 220.f;
	float RiverDepthPerWidth = 0.12f;
	/** Rise of the ground per cm away from the water's edge, where banks are cut */
	float BankSlope = 0.4f;
	/** Water no deeper than this is waded; deeper is swum (blocked until swimming lands) */
	float WadeDepth = 60.f;
	/** A ford: the bed raised to this depth for FordLength along the river */
	float FordDepth = 40.f;
	float FordLengthMin = 800.f;
	float FordLengthMax = 1400.f;
	/** Longest stretch of river without a ford */
	float CrossingEvery = 40000.f;
	int32 NumLakes = 2;
	float LakeRadiusMin = 4000.f;
	float LakeRadiusMax = 9000.f;
	float LakeDepth = 300.f;
	/** No water this close to the start or the goal */
	float WaterClearOfEnds = 6000.f;

	// ---- sites: the places content stands, each on a flat pad
	/** How many of each kind of site a level holds (start and goal are always one each). About the old level's mix. */
	int32 NumElite = 4;
	int32 NumSecret = 4;
	int32 NumPuzzle = 4;
	int32 NumCamp = 40;
	int32 NumTrapGround = 28;
	int32 NumCache = 14;
	int32 NumRuin = 34;
	int32 NumClearing = 40;
	/** Closest two site centres may be (pads stay clear of each other's flat ground down to about 50 m) */
	float MinSiteSpacing = 5500.f;
	/** Flat ground around a site centre (today's content fits a 30 m square), then a smooth blend into the land */
	float PadRadius = 1700.f;
	float PadBlend = 1200.f;
	/** Most the ground may rise or fall across a pad and its blend: keeps the blend under about 16 degrees */
	float PadMaxRise = 350.f;
	/** No site centre this close to an edge of the level: the band of dense forest and the unseen border wall
	 *  (30 m in) stand there */
	float SiteEdgeClear = 6000.f;
	/** No water this close to a site centre (the biome sets it; the Wetlands let pools come to the pad's edge) */
	float SiteWaterClear = 3200.f;
	/** Old content was placed by distance in 30 m chunk steps; sites keep that unit for their Distance */
	float SiteDistanceUnit = 3000.f;

	// ---- the world's outline (handmade-pieces design, section 5): an irregular playable area inside the rectangle
	/** Share of the level's rectangle that is playable land */
	float PlayableShareMin = 0.60f;
	float PlayableShareMax = 0.75f;
	/** The playable land is never narrower than this */
	float MinPlayableWidth = 15000.f;
	/** The start and the goal stand at least this far inside the outline */
	float EndsInside = 6000.f;
	/** How far the ground beyond the outline rises within 30 m: about 45 degrees, steeper than the hero can climb */
	float EdgeRise = 3000.f;

	// ---- ridge spurs (five-worlds design, "a bit closed", 2026-11-27): tongues of the outer bank reaching into the
	// land from alternating sides, so the long band becomes a winding valley and no sight line runs down the level.
	// They are cut after the playable share is fitted (so the band is not widened to make up for them) and rise as banks.
	/** Spacing of the spurs along the level; 0 = no spurs (story mode and raw-seed checks) */
	float SpurSpacing = 0.f;
	/** How far a spur's tip reaches across the land, as a share of the land's width at that column */
	float SpurReach = 0.58f;
	/** Half a spur's length along the level at its root */
	float SpurHalfLength = 9000.f;
	/** Spurs stop where the land between a tip and the far side would be narrower than MinPlayableWidth plus this */
	float SpurGapMargin = 3000.f;
	/** Every spur has a pass cut through it near its root (the "saddle gaps" of the owner's 2026-11-17 choice), so
	 *  there are always two ways on: round the tip or through the pass. Width of the pass, and how far from the wall
	 *  it runs (random between the two, so the passes of successive spurs do not line up into a view down the level). */
	float SpurPassWidth = 5000.f;
	float SpurPassFromMin = 4000.f;
	float SpurPassFromMax = 9000.f;

	// ---- hills (handmade-pieces design, sections 3.4 and 4): triangle hills of three sizes over the land
	/** Test only: no hills, so a test can measure what the hills add */
	bool bNoHills = false;

	// ---- erosion (handmade-pieces design, section 4): rain carves gullies after the hills, before the water
	/** Test only: no erosion, so a test can measure what erosion adds and run Erode on the world itself */
	bool bNoErosion = false;
	/** Test only: the plan's hill city is kept (trails still keep off it) but its ground is left natural, so a test can
	 *  measure what the terraces change */
	bool bNoCityTerraces = false;
	/** Raindrops run over the playable land, each down the slope for up to 64 steps, carrying soil off and dropping it.
	 *  The plan's starting value was 120000; at that count 2-3 of seeds 1-5 (level 1) stayed under the Gullies test's
	 *  1.5 times, so it was raised. Generation with erosion: about 2.8 s at level 1 and up to about 3.6 s at level 8. */
	int32 ErosionDroplets = 240000;
	/** Passes that slump ground steeper than 40 degrees (talus) toward its lowest neighbour */
	int32 ThermalPasses = 4;

	// ---- validator
	/** Spacing of the walking grid the validator checks */
	float WalkCell = 400.f;
	/** A second route counts only if it stays this far from the first, away from the start and the goal */
	float SeparateRouteGap = 2000.f;
	/** Most land that may be unwalkable or cut off, as a share */
	float MaxUnwalkableShare = 0.05f;
};

/** A place content stands: a flat pad in the land. Chunk carries the old per-chunk record (type, difficulty, variant). */
struct FNagaraSite
{
	FVector2D Local = FVector2D::ZeroVector;
	/** Height of the flat pad */
	float Height = 0.f;
	FNagaraChunk Chunk;
	int32 Region = 0;
};

/** A river (its course runs downstream) or a lake (its course is the centre alone) */
struct FNagaraWaterBody
{
	bool bLake = false;
	TArray<FVector2D> Course;
	/** Per course point for rivers; one value for lakes */
	TArray<float> Width;
	TArray<float> Surface;
};

/**
 * A triangle hill: an elongated cone along its crest, steeper on one side than the other, its outline wobbled by noise.
 * Its height is added to the land, so hills that overlap stack into ridges. See NagaraTerrain::HillHeightAt.
 */
struct FNagaraHill
{
	FVector2D Centre = FVector2D::ZeroVector;
	/** Unit direction the crest runs in. The steeper side lies to its left (+90 degrees: -Crest.Y, Crest.X). */
	FVector2D Crest = FVector2D(1.f, 0.f);
	/** Height of the top above the land under it (cm) */
	float Height = 0.f;
	/** Farthest the hill reaches from its centre, noise included (cm): nothing of it lies beyond */
	float Radius = 0.f;
	/** 0 small (4-8 m, walked over), 1 medium (12-20 m), 2 large (25-40 m, hides what is behind it); before HillScale */
	uint8 Size = 0;

	// the shape (all cm): half the crest's length, and the reach of the steeper and of the gentler side from the crest
	float HalfLength = 0.f;
	float SteepWidth = 0.f;
	float GentleWidth = 0.f;
	/** Phases of the two waves of noise on the outline */
	float NoisePhaseA = 0.f;
	float NoisePhaseB = 0.f;
	/** The one large hill always placed on the line ahead of the start, its wall toward it, to hide the way ahead */
	bool bScreen = false;
	/** Level top (cm): inside this distance of the centre the hill holds its full height; the sides start outside it.
	 *  Radius includes it. 0 = a pointed hill, as every hill of an unplanned world. */
	float FlatTopRadius = 0.f;
};

struct FNagaraRegion
{
	/** Centre of the region before its borders were warped, in local space */
	FVector2D Seed = FVector2D::ZeroVector;
	ENagaraChunkType Type = ENagaraChunkType::Forest;
	float BaseHeight = 0.f;
	/** 1 (easy) upward; rises with distance from the start and with the level */
	uint8 Difficulty = 1;
	/** Regions crossed from the start region */
	int32 Distance = 0;
	TArray<int32> Neighbours;
};

/**
 * Local space: X runs 0..SizeX from start to goal, Y runs -SizeY/2..+SizeY/2, heights are cm above the generator.
 * Sample (x, y) sits at (x * CellSize, -SizeY/2 + y * CellSize); arrays are indexed y * NumX + x.
 */
enum class ENagaraLandmarkKind : uint8
{
	CliffOverlook,
	MountainRidge,
	Waterfall
};

/** Scenic destination (waterfall plunge basin, mountain crest, or cliff lookout) paired with a walkable dirt spur trail */
struct FNagaraScenicLandmark
{
	ENagaraLandmarkKind Kind = ENagaraLandmarkKind::Waterfall;
	FVector2D Point = FVector2D::ZeroVector;
	FVector2D CliffTop = FVector2D::ZeroVector;
	FVector2D FlowDir = FVector2D(1.f, 0.f);
	float DropHeight = 700.f;
	float Width = 750.f;
	float PoolRadius = 900.f;
	float PoolSurface = 0.f;
	TArray<FVector2D> Trail;
};

enum class ENagaraTrailEnd : uint8
{
	None,
	/** The trunk: ends at the goal */
	Goal,
	/** An existing site (EndSite) */
	Site,
	/** PLACEHOLDER clearing for a side quest */
	SideQuest,
	/** PLACEHOLDER clearing beside a steep face for a dungeon entrance */
	Dungeon,
	/** a planned landmark's spot; PLACEHOLDER scene until step 3 */
	Landmark
};

/** One trail of the network. Points run from where it leaves its parent (the start, for the trunk) to its end. */
struct FNagaraTrail
{
	TArray<FVector2D> Points;
	/** Index of the trail it leaves; INDEX_NONE for the trunk (index 0) */
	int32 Parent = INDEX_NONE;
	/** 0 trunk, 1 branch, 2 sub-branch, ... */
	int32 Depth = 0;
	float HalfWidth = 0.f;
	ENagaraTrailEnd End = ENagaraTrailEnd::None;
	/** The site it ends at, when End is Site or Goal */
	int32 EndSite = INDEX_NONE;
	/** The plan landmark it ends at (index into Plan.Landmarks), when End is Landmark */
	int32 Landmark = INDEX_NONE;
};

struct FNagaraTerrain
{
	int32 Seed = 0;
	int32 Level = 1;
	FNagaraTerrainSpec Spec;
	/** Length of this level (grows with the level) and its width */
	float SizeX = 0.f;
	float SizeY = 0.f;
	int32 NumX = 0;
	int32 NumY = 0;

	TArray<float> Height;
	TArray<uint8> RegionId;
	TArray<FNagaraRegion> Regions;
	int32 StartRegion = 0;
	int32 GoalRegion = 0;

	/** The level's landscape, and the ones it blends into at its far end and carries in at its start */
	ENagaraBiome Biome = ENagaraBiome::Highland;
	TOptional<ENagaraBiome> NextBiome;
	TOptional<ENagaraBiome> PrevBiome;
	/** Per sample: 0 in this biome, rising to 1 toward the next at the far end, -1..0 where the previous carries in */
	TArray<float> BiomeBlend;

	/** Wetlands: the one water level the pools share (cm); 0 elsewhere */
	float WaterTable = 0.f;
	/** Water surface height per sample; -BIG_NUMBER where there is no water */
	TArray<float> WaterSurface;
	TArray<FNagaraWaterBody> Water;
	/** Middle of every ford: where a bridge or a fallen trunk can go later */
	TArray<FVector2D> Crossings;

	TArray<FNagaraSite> Sites;
	int32 StartSite = 0;
	int32 GoalSite = 0;

	/** Signed distance to the world's outline per sample (cm): positive inside the playable land. The ends of the
	 *  rectangle count as outline too. */
	TArray<float> EdgeDistance;
	/** 1 where a ridge spur was cut out of the land (Spec.SpurSpacing); empty when there are none. Spur ground rises as
	 *  a bank even in the Wetlands, where the rest of the outside is deep water. */
	TArray<uint8> SpurMask;
	/** Each spur's tip (local cm) and the direction it points into the land, for the rock formations that dress it */
	TArray<FVector2D> SpurTips;
	TArray<FVector2D> SpurDirs;
	/** True where the point lies inside the outline (NagaraTerrain::SampleEdgeDistance > 0) */
	bool IsPlayable(const FVector2D& Local) const;

	/** The triangle hills laid over the land (none where Spec.bNoHills) */
	TArray<FNagaraHill> Hills;

	/** Optional carved path polyline (e.g. Mission1Route) so terrain materials & tree scatter keep it clear */
	TArray<FVector2D> CarvedRoute;
	float CarvedHalfWidth = 0.f;
	float CarvedBlend = 0.f;

	int32 Index(int32 X, int32 Y) const { return Y * NumX + X; }
	bool IsInside(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < NumX && Y < NumY; }
	FVector2D SampleLocal(int32 X, int32 Y) const { return FVector2D(X * Spec.CellSize, -SizeY * 0.5f + Y * Spec.CellSize); }

	/** Waterfalls, cliff overlooks and mountain ridge vistas with carved walkable trails */
	TArray<FNagaraScenicLandmark> ScenicLandmarks;

	/** The branching trail network (Spec.Trails); empty when it is off. Trails[0] is the trunk. */
	TArray<FNagaraTrail> Trails;
	/** Per sample, when there are trails: distance to the nearest trail's centre line (capped at Spec.Trails.DistanceCap)
	 *  and that trail's half width, so scatter can keep off the trails with one lookup */
	TArray<float> TrailCentreDistance;
	TArray<float> TrailHalfWidth;
};

enum class ENagaraRockSpotKind : uint8
{
	/** On the outside of a sharp bend */
	Bend,
	/** Beside a branch where it leaves its parent */
	Fork
};

/** Where a cluster of rocks stands beside a trail (trails step 2: the rocks that make bends and forks read) */
struct FNagaraRockClusterSpot
{
	/** Cluster centre, terrain local cm */
	FVector2D Local = FVector2D::ZeroVector;
	/** Unit vector from the tread towards the cluster */
	FVector2D Outward = FVector2D(1.f, 0.f);
	/** cm, 150..300 */
	float Radius = 0.f;
	ENagaraRockSpotKind Kind = ENagaraRockSpotKind::Bend;
};

namespace NagaraTerrain
{
	/** Builds a world. The same arguments always give the same world. The level's biome profile (NagaraBiome)
	 *  overrides the matching numbers of Spec; the result's Spec holds the numbers actually used. */
	NAGARA_API FNagaraTerrain Generate(int32 Seed, int32 Level = 1, const FNagaraTerrainSpec& Spec = FNagaraTerrainSpec());

	/** Ground height at a local point, interpolated between samples; clamped to the map */
	NAGARA_API float SampleHeight(const FNagaraTerrain& T, const FVector2D& Local);
	/** Carves a fixed corridor along a route (local points, cm): ground within HalfWidth of the route is set to the
	 *  route's height there, blending out over Blend cm. Used by the mission 1 map so its path is always the same. */
	NAGARA_API void CarvePath(FNagaraTerrain& T, const TArray<FVector2D>& Route, float HalfWidth, float Blend);
	/** The fixed mission 1 route: the generator's start and goal sites with four bends between them (placeholder layout). */
	NAGARA_API TArray<FVector2D> Mission1Route(const FNagaraTerrain& T);
	/** Height a small model (grass, flowers, pebbles) of Footprint cm across should rest at so none of its edge floats:
	 *  the lowest ground under its centre and four footprint edge points, never more than 30 cm below the centre */
	NAGARA_API float RestingHeight(const FNagaraTerrain& T, const FVector2D& Local, float Footprint);
	/** True when the local point lies on the height field (not beyond its ends or sides) */
	NAGARA_API bool OnMap(const FNagaraTerrain& T, const FVector2D& Local);
	/** Steepness of the ground at a local point, in degrees */
	NAGARA_API float SlopeDegAt(const FNagaraTerrain& T, const FVector2D& Local);
	/** Water depth at a local point; 0 where dry */
	NAGARA_API float SampleWaterDepth(const FNagaraTerrain& T, const FVector2D& Local);
	/** The biome blend at a local point (see FNagaraTerrain::BiomeBlend) */
	NAGARA_API float SampleBiomeBlend(const FNagaraTerrain& T, const FVector2D& Local);
	/** Width of the blend band at the far end, and of the carried-in band at the start (cm) */
	constexpr float BlendFar = 25000.f;
	constexpr float BlendNear = 12000.f;
	/** Signed distance to the outline at a local point, interpolated between samples (cm, positive inside). Beyond the
	 *  map it falls on with the distance past the map's edge. A world without an outline is inside everywhere. */
	NAGARA_API float SampleEdgeDistance(const FNagaraTerrain& T, const FVector2D& Local);
	/** Region of the nearest sample */
	NAGARA_API int32 RegionAt(const FNagaraTerrain& T, const FVector2D& Local);

	/** One line of counts for logs */
	NAGARA_API FString Describe(const FNagaraTerrain& T);

	// ---- landform passes per biome (NagaraTerrainLandforms.cpp), run after the shared heights, before water
	/** Highland: mountain walls along both long sides, fading at the far end's pass; low plateaus in the valley */
	void ApplyHighland(FNagaraTerrain& T, FRandomStream& Rng);
	/** Wetlands: low ground around one water table, about 40% shallow pools, raised islands, short deep channels,
	 *  dry ground at the start, the goal and toward the neighbouring biomes. Sets WaterSurface. */
	void ApplyWetlands(FNagaraTerrain& T, FRandomStream& Rng);

	// ---- the world's outline (NagaraTerrainShape.cpp). BuildOutline runs before the biome frame (it needs only the
	// start and the goal, and the Wetlands set their water table from the playable land); ShapeOutside runs after the
	// frame and DropPastGoal, before hills and water.
	/** Draws the playable land (60-75% of the rectangle, an irregular band from the near end to the far end, never
	 *  narrower than MinPlayableWidth, with room round the start and the goal) and fills EdgeDistance */
	void BuildOutline(FNagaraTerrain& T, FRandomStream& Rng);
	/** Fills EdgeDistance (cm, positive inside the land, negative outside) from a per-sample inside mask; the map's
	 *  own edge counts as outline from inside. Shared by BuildOutline and BuildPlannedOutline. */
	void BuildEdgeDistance(FNagaraTerrain& T, const TArray<uint8>& Inside);

	// ---- the land plan (NagaraTerrainPlan.cpp)
	/** A plan fraction (of SizeX, SizeY) as a local position in cm */
	NAGARA_API FVector2D PlanToLocal(const FNagaraTerrain& T, const FVector2D& Fraction);
	/** Empty when the plan's data is sound; names the first problem otherwise. Distances use Spec.SizeX / SizeY. */
	NAGARA_API FString ValidatePlan(const FNagaraLandPlan& Plan, const FNagaraTerrainSpec& Spec);
	/** BuildOutline's counterpart when Spec.Plan is set: the land is the drawn polygon with its edge pushed out
	 *  by gentle bays (outward only) and a fine wobble. No ridge spurs (SpurMask stays empty); fills EdgeDistance. */
	void BuildPlannedOutline(FNagaraTerrain& T, FRandomStream& Rng);
	/** Beyond the outline the ground rises in a bank steeper than the hero can climb, then on as scenery; in the
	 *  Wetlands it drops to deep water instead */
	void ShapeOutside(FNagaraTerrain& T);

	// ---- triangle hills (NagaraTerrainHills.cpp), after ShapeOutside and before water
	/** Places small, medium and large hills on the playable land (per 100 ha: 26, 9 and 3, scaled to the biome's
	 *  HillScale; the Wetlands get small ones only, their islands) and adds their heights to the land */
	void PlaceHills(FNagaraTerrain& T, FRandomStream& Rng);
	/** PlaceHills when T.Spec.Plan is set: the plan's ridges, knolls and hilltops as hills, its hollows cut into the
	 *  land, then small bumps only where a noise allows (T.Hills holds the raised ones; the hollows are in T.Height) */
	void PlacePlannedLandforms(FNagaraTerrain& T, FRandomStream& Rng);
	/** One hill's own height at a local point (cm, 0 beyond it) */
	NAGARA_API float HillHeightAt(const FNagaraHill& Hill, const FVector2D& Local);

	// ---- erosion (NagaraTerrainErosion.cpp), after the hills and before the rivers and lakes
	/** Samples erosion must leave untouched (1): under water, in the Wetlands within 60 cm of the water table, and within
	 *  60 m of the start and the goal regions' seeds */
	NAGARA_API TArray<uint8> ErosionProtectMask(const FNagaraTerrain& T);
	/** Rain erosion over the playable land (Spec.ErosionDroplets droplets), then Spec.ThermalPasses passes of slumping
	 *  past 40 degrees. Protected samples neither give nor take; the land beyond the outline is never touched (its bank
	 *  must stay steeper than the hero can climb). Uses only Rng: the same Rng state gives the same result. */
	NAGARA_API void Erode(FNagaraTerrain& T, FRandomStream& Rng, const TArray<uint8>& Protect);

	// ---- the hill city's terraced ground (NagaraTerrainCity.cpp), the last height pass of Generate
	/** Re-shapes the ground inside T.Spec.Plan.City's footprint into its terraces (heights above the natural ground at the
	 *  market) and blends it into the land over the city's BlendBand. Nothing beyond the band changes; nothing at all
	 *  when the plan has no city (City.bSet false). */
	NAGARA_API void ApplyCityTerraces(FNagaraTerrain& T);
	/** Whether Local lies within Margin (cm) of the city's footprint rectangle; false when there is no city */
	NAGARA_API bool IsInsideCity(const FNagaraTerrain& T, const FVector2D& Local, float Margin = 0.f);
	/** The city's frame in terrain local space: origin the market (gate centre) at ground height; +X toward the summit */
	NAGARA_API FTransform CityLocalFrame(const FNagaraTerrain& T);
	/** Whether the trail planner keeps off Local: within the city's footprint plus its blend band (the terraces reshape
	 *  that ground after the trails are graded, and the wall closes it), except the apron before the main gate, where the
	 *  city's own trail comes in. False when there is no city. */
	NAGARA_API bool IsCityTrailKeepOut(const FNagaraTerrain& T, const FVector2D& Local);
	/** cm from the market edge to the footprint's far (uphill) end */
	NAGARA_API float CityLength(const FNagaraTerrain& T);
	/** The ground heights of the footprint plus the blend band in the city frame, 100 cm cells, as the JSON Task 4's layout
	 *  reads: {"cell_cm","origin" (world cm: the frame's origin plus WorldOffset),"yaw_deg","w","h","z" (cm above the
	 *  origin, row by row: y from -(Width/2+Band), x from -Band)}. Empty when there is no city. */
	NAGARA_API FString CityHeightsJson(const FNagaraTerrain& T, const FVector& WorldOffset);

	/** What a point of the land is to the player */
	enum class EGround : uint8 { Walk, Wall, Water };
	NAGARA_API EGround ClassifyGround(const FNagaraTerrain& T, const FVector2D& Local);
	/** Small walkable pockets (under 30 x 30 m) the player could drop into but not walk out of */
	NAGARA_API int32 FindTrapPockets(const FNagaraTerrain& T);
	/** Raises every trap pocket to the lowest point of its rim, so it can be walked out of. Uses the start region
	 *  (sites need not exist yet). */
	void FillTrapPockets(FNagaraTerrain& T);
	/** Planned worlds: small walkable pockets at the hero's climbing limit that the start cannot reach, near the waterfall
	 *  pool and the planned river's gorge, are built into the wall round them. Nothing in a world with no plan. */
	void FillGorgeIslets(FNagaraTerrain& T);

	/**
	 * Empty when the world is sound; otherwise the first hard failure, one of:
	 * "pads N and M overlap", "site N under water", "site N on a slope", "site N unreachable",
	 * "fewer than two routes", "unwalkable land X%".
	 */
	NAGARA_API FString Validate(const FNagaraTerrain& T);
	/** 0..1, higher is better: route length, variety of regions, spacing of fights, open share */
	NAGARA_API float Score(const FNagaraTerrain& T);
	/** Separate routes from the start to the goal (each stays SeparateRouteGap clear of the ones before), up to MaxRoutes */
	NAGARA_API int32 CountSeparateRoutes(const FNagaraTerrain& T, int32 MaxRoutes = 2);
	/** Number of sites of a type */
	NAGARA_API int32 CountSites(const FNagaraTerrain& T, ENagaraChunkType Type);
	/** A shortest walk over walkable ground from one local point to another, a point every WalkCell; empty if none */
	NAGARA_API TArray<FVector2D> FindWalkPath(const FNagaraTerrain& T, const FVector2D& From, const FVector2D& To);
	/** For each point: can the hero walk to it from the start? One flood over the walking grid; a point counts only when
	 *  its own cell is walkable and reached (no snapping to a walkable neighbour) */
	NAGARA_API TArray<bool> ReachableFromStart(const FNagaraTerrain& T, const TArray<FVector2D>& Points);
	/** Grades a walkable dirt/gravel scenic branch trail into T without mutating T.CarvedRoute */
	NAGARA_API void CarveBranchTrail(FNagaraTerrain& T, const TArray<FVector2D>& Trail, float HalfWidth = 200.f, float Blend = 260.f);
	/** Places scenic waterfalls, cliff overlooks, mountain ridge viewpoints and walkable trails leading to them */
	void BuildScenicLandmarks(FNagaraTerrain& T, FRandomStream& Rng);

	/** How far the hero sees along level ground (cm): from the eye (EyeCm above the ground at From) the straight level line
	 *  along Dir (unit, local) is followed in 200 cm steps until the ground rises to it, the map ends, or MaxCm.
	 *  Terrain only: trees and rocks are not counted. Task 3 of Docs/Plans/2026-12-10-world1-lively-land-plan.md. */
	NAGARA_API float LongestOpenRay(const FNagaraTerrain& T, const FVector2D& From, const FVector2D& Dir, float MaxCm, float EyeCm = 170.f);

	struct FNagaraSightRay
	{
		FVector2D From = FVector2D::ZeroVector;
		float AngleDeg = 0.f;
		float LengthCm = 0.f;
	};
	struct FNagaraSightlines
	{
		int32 Rays = 0;
		int32 Over100m = 0;
		int32 PointsSkipped = 0;
		float LongestCm = 0.f;
		/** The 5 longest rays, longest first */
		TArray<FNagaraSightRay> Worst;
		float ShareOver100m() const { return Rays > 0 ? float(Over100m) / Rays : 0.f; }
		/** Owner 2026-12-11: at most 20% of rays past 100 m and none past 400 m */
		bool Passes() const { return Rays > 0 && ShareOver100m() <= 0.20f && LongestCm <= 40000.f; }
	};
	/** Sightline survey: Points trunk points (evenly by length along Trails[0]) x Directions rays, eye 170 cm. Points within
	 *  VistaReach of a named vista (the start look-out, the city's market and summit, the waterfall landmark) are skipped. */
	NAGARA_API FNagaraSightlines SurveySightlines(const FNagaraTerrain& T, int32 Points = 40, int32 Directions = 16, float VistaReach = 12000.f);

	/** Plans, grades and maps the branching trail network of T.Spec.Trails (nothing when its Seed is 0). Generate calls it. */
	NAGARA_API void PlanTrailNetwork(FNagaraTerrain& T);
	/** Distance from the nearest trail's edge (negative on the trail); BIG_NUMBER when there are no trails */
	NAGARA_API float SampleTrailEdgeDistance(const FNagaraTerrain& T, const FVector2D& Local);
	/** Empty when the network is sound: a tree rooted at the start, trunk at the goal, ends spaced, ends reachable */
	NAGARA_API FString ValidateTrails(const FNagaraTerrain& T);
	/** True when ground too steep to walk (a face a cave can be cut into later) lies beside a clearing at P, within
	 *  Spec.Trails.DungeonFaceReach */
	NAGARA_API bool SteepFaceNearEnd(const FNagaraTerrain& T, const FVector2D& P);
	/** One line for logs: trails by depth, ends by kind, total length */
	NAGARA_API FString DescribeTrails(const FNagaraTerrain& T);
	/** Rock-cluster spots beside the trails: one beside each branch where it leaves its parent, then the outsides of
	 *  sharp bends, sharpest first. Never on a tread, in water, on ground steeper than 35 degrees, within 15 m of the
	 *  outline or another spot, in an end's clearing or on a site's pad; at most MaxSpots. Empty without trails. */
	NAGARA_API TArray<FNagaraRockClusterSpot> TrailRockClusterSpots(const FNagaraTerrain& T, int32 MaxSpots = 40);
}
