// NAGARA - the five hand-picked open-world layouts (pure rules, no actor access).
// Design: Docs/Design/2026-11-27-five-authored-worlds-design.md. The open world is one of these five fixed layouts
// instead of a world built from an unlimited random seed; runs vary through camps, enemies and loot, not the land.
// Layout names are PLACEHOLDER working labels, not lore.

#pragma once

#include "CoreMinimal.h"
#include "NagaraTerrain.h"
#include "NagaraBiome.h"

struct FNagaraWorldLayout
{
	/** 1..NagaraWorlds::Count */
	int32 Index = 0;
	/** PLACEHOLDER working label */
	const TCHAR* Name = TEXT("");
	/** Terrain seed, hand-picked from the seed survey (Nagara.World.Layouts.SeedSurvey, 2026-11-27) */
	int32 TerrainSeed = 0;
	/** Terrain level fed to NagaraTerrain::Generate: picks the biome and the land's size (1 Highland .. 4 Deepwood) */
	int32 TerrainLevel = 1;
	/** Side missions stand at the trail ends (NagaraMissions) and rock clusters replace the trail lining. World 1 only
	 *  for now (owner 2026-11-28); the other worlds get theirs with the story. */
	bool bMissions = false;
	/** Trail seed: ONE fixed map per world (owner 2026-12-12). The trails and side-mission sites no longer change per visit;
	 *  runs still vary through loot and enemies. 1234 = the seed every check and review shot used. Random maps are kept
	 *  for the future endless mode (NagaraMap::Generate + the run seed). */
	int32 TrailSeed = 1234;
};

/** How one layout looks, on top of its biome (five world looks, owner 2026-11-28: "each map should look different").
 *  Light and density live here as pure data; the meshes and ground material of each look are set on the map's
 *  generator (WorldLooks, Tools/Python/world_looks.py). Values are PROPOSED for the owner's review. */
struct FNagaraWorldLook
{
	/** PLACEHOLDER working label of the look, shown in logs */
	const TCHAR* Mood = TEXT("");
	FLinearColor FogColor = FLinearColor::Black;
	float FogDensity = 0.05f;
	FLinearColor SunColor = FLinearColor::White;
	float SunIntensity = 4.f;
	/** Degrees above the horizon */
	float SunElevation = 14.f;
	float SkyLightIntensity = 0.85f;
	float Saturation = 0.7f;
	float ExposureBias = -0.2f;
	FLinearColor ShadowTint = FLinearColor::White;
	/** Multipliers on the biome's tree and plant densities */
	float TreeDensity = 1.f;
	float PlantDensity = 1.f;
	/** Optional overrides of the biome's sky and fog (2026-11-30 light pass); a negative value keeps the biome's own */
	float FogFalloff = -1.f;
	/** cm; 900 = the old fixed start (lively look pass 2026-12-10) */
	float FogStartDistance = 900.f;
	/** Second fog layer (ground mist): density 0 = none (default), falloff high = hugs the ground (lively look pass) */
	float FogMistDensity = 0.f;
	float FogMistFalloff = 2.f;
	float SkyBlue = -1.f;
	float SkyHaze = -1.f;
	float SunShafts = -1.f;
	float VolumetricThickness = -1.f;
	float Contrast = -1.f;
	FLinearColor SunGlow = FLinearColor(-1.f, -1.f, -1.f, 1.f);
	/** Contrast pass 2026-12-07 (world 1 only so far): ambient occlusion, sun contact shadows, tone curve; negative keeps the biome's own */
	float AmbientOcclusion = -1.f;
	float ContactShadow = -1.f;
	float FilmSlope = -1.f;
	float FilmToe = -1.f;
};

namespace NagaraWorlds
{
	constexpr int32 Count = 5;

	/** Clamps any number into 1..Count */
	NAGARA_API int32 ClampIndex(int32 Index);

	/** The layout with this index (clamped into 1..Count) */
	NAGARA_API const FNagaraWorldLayout& Get(int32 Index);

	/** First layout of a session, chosen from any entropy (a clock, a seed): 1..Count */
	NAGARA_API int32 PickFirst(uint32 Entropy);

	/** Goal reached: the next layout of the journey, wrapping from Count back to 1 */
	NAGARA_API int32 Next(int32 Index);

	/** After a death: a layout different from Index, chosen from Entropy */
	NAGARA_API int32 PickOther(int32 Index, uint32 Entropy);

	/** Spacing of the ridge spurs that close in every layout ("a bit closed", owner 2026-11-27); the generator's
	 *  OpenWorldSpurSpacing starts from this */
	constexpr float SpurSpacing = 30000.f;

	/** The look of a layout (index clamped into 1..Count). -NagaraOldLight gives world 1 its look from before the
	 *  2026-11-30 light pass, to compare. */
	NAGARA_API const FNagaraWorldLook& Look(int32 Index);

	/** Look, with the old-light choice made by the caller (tests) instead of the command line */
	NAGARA_API const FNagaraWorldLook& LookFor(int32 Index, bool bOldLight);

	/** True when the game was started with -NagaraOldLight */
	NAGARA_API bool OldLightSwitch();

	/** A biome profile with a layout's look laid over it: fog, sun, sky light, colour grade and densities.
	 *  Index 0 (story mode, raw-seed worlds) returns Base unchanged. */
	NAGARA_API FNagaraBiomeProfile ApplyLook(const FNagaraBiomeProfile& Base, int32 Index);

	/** ApplyLook with the old-light choice made by the caller */
	NAGARA_API FNagaraBiomeProfile ApplyLook(const FNagaraBiomeProfile& Base, int32 Index, bool bOldLight);

	/** The terrain spec every layout is built with: the defaults plus ridge spurs every SpurSpacing */
	NAGARA_API FNagaraTerrainSpec TerrainSpec(float InSpurSpacing = SpurSpacing);

	/** The layout's land plan; an empty plan for layouts without one and for Index <= 0 */
	NAGARA_API const FNagaraLandPlan& LandPlan(int32 Index);

	/** TerrainSpec(InSpurSpacing) plus the layout's plan; a set plan turns the spurs off (SpurSpacing 0).
	 *  Index <= 0 (story mode, raw seeds) gets TerrainSpec(InSpurSpacing) with no plan. */
	NAGARA_API FNagaraTerrainSpec WorldSpec(int32 Index, float InSpurSpacing = SpurSpacing);
}
