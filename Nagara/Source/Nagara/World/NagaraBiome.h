// NAGARA - biomes of the journey inward: each level of a run is mostly one landscape (Highland, Wetlands,
// Riverlands, Deepwood, then the journey repeats). Pure data: the numbers that make each biome.
// Design: Docs/Design/2026-11-14-biome-map-generation-design.md. Biome names are PLACEHOLDER working labels;
// mountains (Highland) and Riverlands are PROPOSED canon, not approved regions.

#pragma once

#include "CoreMinimal.h"

enum class ENagaraBiome : uint8
{
	Highland,
	Wetlands,
	Riverlands,
	Deepwood
};

/** Which way the land runs from the start to the goal */
enum class ENagaraTrend : uint8
{
	Climb,          // rises toward the goal
	ClimbThenDrop,  // rises to a high pass near the far end, then falls into the next biome
	Flat,           // stays near one level, falling a little toward the goal
	Fall            // falls toward the goal
};

struct FNagaraBiomeProfile
{
	ENagaraBiome Biome = ENagaraBiome::Highland;
	const TCHAR* Name = TEXT("Highland"); // PLACEHOLDER working label

	ENagaraTrend Trend = ENagaraTrend::Climb;
	/** Region heights span this range along the trend (cm) */
	float HeightMin = 0.f;
	float HeightMax = 1600.f;
	/** Rolling hills laid over the region heights (cm) */
	float HillAmplitude = 900.f;
	/** Scale of the triangle hills' heights (NagaraTerrain::PlaceHills); the Wetlands get small ones only */
	float HillScale = 1.f;

	int32 NumRivers = 2;
	float RiverWidthMin = 900.f;
	float RiverWidthMax = 2200.f;
	int32 NumLakes = 2;

	/** Share of the standard number of sites */
	float SiteScale = 1.f;
	/** Closest two site centres may be (cm) */
	float MinSiteSpacing = 5500.f;
	/** Water no closer than this to a site centre (cm); the Wetlands allow pools nearer, at the pad's edge */
	float SiteWaterClear = 3200.f;

	/** Trees and plant clumps per hectare in forest regions and in open ones */
	float ForestTrees = 60.f;
	float OpenTrees = 12.f;
	float ForestPlants = 80.f;
	float OpenPlants = 30.f;
	/** Tree height multiplier (1 = the scans' usual 8-13.5 m) */
	float TreeHeightScale = 1.f;

	/** Ground grass tints (two, mixed by soft noise) */
	FLinearColor GrassTintA = FLinearColor(0.36f, 0.50f, 0.27f);
	FLinearColor GrassTintB = FLinearColor(0.44f, 0.50f, 0.24f);
	/** Water colour and opacity */
	FLinearColor WaterColor = FLinearColor(0.02f, 0.10f, 0.11f);
	float WaterOpacity = 0.78f;
	/** Height fog */
	FLinearColor FogColor = FLinearColor(0.05f, 0.07f, 0.06f);
	float FogDensity = 0.01f;
	float FogFalloff = 0.12f;
	/** Sunlight colour and brightness */
	FLinearColor SunColor = FLinearColor(1.f, 0.89f, 0.71f);
	float SunIntensity = 5.f;
	/** How far past the goal the Great Tree's hazy silhouette stands (cm); it nears through the journey */
	float HorizonTreeDistance = 230000.f;
};

namespace NagaraBiome
{
	/** Level 1 Highland, 2 Wetlands, 3 Riverlands, 4 Deepwood, then the journey repeats */
	NAGARA_API ENagaraBiome ForLevel(int32 Level);
	/** The biome the far end of a level blends into; none after a Deepwood (the forest's edge before the Nagara) */
	NAGARA_API TOptional<ENagaraBiome> Next(ENagaraBiome Biome);
	/** The biome carried into the start of a level; none for any Highland (each journey starts fresh) */
	NAGARA_API TOptional<ENagaraBiome> Previous(int32 Level);
	NAGARA_API const FNagaraBiomeProfile& Profile(ENagaraBiome Biome);
}
