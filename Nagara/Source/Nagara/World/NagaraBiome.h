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
	/** cm from the camera where the height fog starts (900 = old behaviour; world 1 lively look pass pushes it out so the near ground is clear) */
	float FogStartDistance = 900.f;
	/** Second fog layer (ground mist): density 0 = none (default), falloff high = hugs the ground (lively look pass) */
	float FogMistDensity = 0.f;
	float FogMistFalloff = 2.f;
	/** Sunlight colour and brightness */
	FLinearColor SunColor = FLinearColor(1.f, 0.89f, 0.71f);
	float SunIntensity = 5.f;

	// ---- mood (dark forest look, 2026-11-16; values PROPOSED, tuned from screenshots) ----
	/** Sun height above the horizon in degrees: low sun gives long shadows and raking shafts through the canopy */
	float SunElevation = 34.f;
	/** How strongly the sun lights the volumetric fog (light shafts); 0 = none */
	float SunShafts = 0.4f;
	/** Volumetric fog thickness (extinction scale) and how far it is drawn (cm): the main frame-rate cost of the mood */
	float VolumetricThickness = 1.f;
	float VolumetricDistance = 6000.f;
	/** Sky: blue (Rayleigh) and haze (Mie) multipliers on the atmosphere's defaults; less blue and more haze reads misty */
	float SkyBlue = 1.f;
	float SkyHaze = 1.f;
	/** Ambient sky light brightness */
	float SkyLightIntensity = 0.8f;
	/** Grading: overall saturation (1 = unchanged), a tint for shadows and one for highlights, edge darkening, exposure */
	float Saturation = 1.f;
	FLinearColor ShadowTint = FLinearColor(1.f, 1.f, 1.f);
	FLinearColor HighlightTint = FLinearColor(1.f, 1.f, 1.f);
	float Vignette = 0.4f;
	float ExposureBias = -0.9f;
	/** Grading contrast (1 = unchanged) */
	float Contrast = 1.f;
	/** Post and light extras (2026-12-07 contrast pass): ambient occlusion strength, screen-space contact shadows of the sun (0 = off,
	 *  else the ray length as a share of the screen), and the tone curve's slope and toe (negative = the engine's own) */
	float AmbientOcclusion = 0.65f;
	float ContactShadow = 0.f;
	float FilmSlope = -1.f;
	float FilmToe = -1.f;
	/** A warm glow in the height fog toward the sun (directional inscattering, fog-colour units); black = the map's own */
	FLinearColor SunGlow = FLinearColor::Black;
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
