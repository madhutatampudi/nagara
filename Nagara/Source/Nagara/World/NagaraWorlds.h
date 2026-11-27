// NAGARA - the five hand-picked open-world layouts (pure rules, no actor access).
// Design: Docs/Design/2026-11-27-five-authored-worlds-design.md. The open world is one of these five fixed layouts
// instead of a world built from an unlimited random seed; runs vary through camps, enemies and loot, not the land.
// Layout names are PLACEHOLDER working labels, not lore.

#pragma once

#include "CoreMinimal.h"
#include "NagaraTerrain.h"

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

	/** The terrain spec every layout is built with: the defaults plus ridge spurs every SpurSpacing */
	NAGARA_API FNagaraTerrainSpec TerrainSpec(float InSpurSpacing = SpurSpacing);
}
