// NAGARA - the five hand-picked open-world layouts.

#include "NagaraWorlds.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	// Seeds picked from the 2026-11-27 survey (40 seeds per biome; all valid with two separate routes).
	// Highest layout score per biome; the second Highland valley is a different seed of the same biome.
	const FNagaraWorldLayout GLayouts[NagaraWorlds::Count] = {
		{ 1, TEXT("Highland Valley"),   1, 1, true }, // score 0.872; side missions (owner 2026-11-28)
		{ 2, TEXT("Wetland Pools"),    17, 2 }, // score 0.866
		{ 3, TEXT("River Steps"),      17, 3 }, // score 0.892 closed; re-picked 2026-11-27: seed 25 lost its second route to the ridge spurs
		{ 4, TEXT("Deepwood Gorge"),   30, 4 }, // score 0.862
		{ 5, TEXT("Highland Pass"),    12, 1 }, // score 0.868
	};

	// Five looks (owner approved the table 2026-11-28; values PROPOSED): 1 warm gold meadow, 2 low green marsh mist,
	// 3 clear cool river light, 4 dense teal fog under a deep canopy (the 2026-11-26 reference shot), 5 cold thin haze.
	const FNagaraWorldLook GLooks[NagaraWorlds::Count] = {
		// Mood, fog colour, fog, sun colour, sun, elevation, sky light, saturation, exposure, shadow tint, trees, plants
		{ TEXT("warm gold meadow"),  FLinearColor(0.16f, 0.14f, 0.09f), 0.030f, FLinearColor(1.00f, 0.80f, 0.52f), 4.6f, 18.f, 0.90f, 0.82f, -0.10f,
		  FLinearColor(0.98f, 0.98f, 1.02f), 0.80f, 1.10f },
		{ TEXT("low green marsh mist"), FLinearColor(0.10f, 0.17f, 0.11f), 0.070f, FLinearColor(0.92f, 0.88f, 0.70f), 3.4f, 11.f, 0.80f, 0.66f, -0.20f,
		  FLinearColor(0.92f, 1.02f, 0.96f), 0.95f, 1.15f },
		{ TEXT("clear cool river light"), FLinearColor(0.10f, 0.15f, 0.19f), 0.025f, FLinearColor(0.96f, 0.94f, 0.86f), 5.0f, 28.f, 1.00f, 0.78f, -0.15f,
		  FLinearColor(0.94f, 0.98f, 1.06f), 0.75f, 1.00f },
		{ TEXT("dense teal fog, deep canopy"), FLinearColor(0.05f, 0.13f, 0.13f), 0.060f, FLinearColor(0.98f, 0.80f, 0.56f), 3.8f, 13.f, 0.80f, 0.64f, -0.25f,
		  FLinearColor(0.92f, 1.01f, 1.05f), 1.15f, 1.10f },
		{ TEXT("cold thin haze"), FLinearColor(0.14f, 0.16f, 0.20f), 0.040f, FLinearColor(0.90f, 0.92f, 1.00f), 4.2f, 22.f, 0.95f, 0.60f, -0.15f,
		  FLinearColor(0.94f, 0.97f, 1.08f), 0.45f, 0.80f },
	};

	uint32 Mix(uint32 X)
	{
		// integer hash so neighbouring entropies give unrelated picks
		X ^= X >> 16; X *= 0x7FEB352Du; X ^= X >> 15; X *= 0x846CA68Bu; X ^= X >> 16;
		return X;
	}
}

int32 NagaraWorlds::ClampIndex(int32 Index)
{
	return FMath::Clamp(Index, 1, Count);
}

const FNagaraWorldLayout& NagaraWorlds::Get(int32 Index)
{
	return GLayouts[ClampIndex(Index) - 1];
}

int32 NagaraWorlds::PickFirst(uint32 Entropy)
{
	return int32(Mix(Entropy) % uint32(Count)) + 1;
}

int32 NagaraWorlds::Next(int32 Index)
{
	return ClampIndex(Index) % Count + 1;
}

int32 NagaraWorlds::PickOther(int32 Index, uint32 Entropy)
{
	const int32 Current = ClampIndex(Index);
	// one of the Count - 1 others, never the current one
	const int32 Offset = int32(Mix(Entropy) % uint32(Count - 1)) + 1;
	return (Current - 1 + Offset) % Count + 1;
}

FNagaraTerrainSpec NagaraWorlds::TerrainSpec(float InSpurSpacing)
{
	FNagaraTerrainSpec Spec;
	Spec.SpurSpacing = FMath::Max(InSpurSpacing, 0.f);
	return Spec;
}

namespace
{
	// World 1 after the 2026-11-30 light pass (owner: "improve the lighting for the game, it should look visually eye
	// pleasing"). The warm gold meadow kept its low warm sun, but the Highland biome's hazy sky (haze x4.5, blue x0.35)
	// and a brown fog that barely thinned with height covered the sky: the valley read as a flat beige haze. Now a clear
	// golden valley: a blue sky, cool blue distance against the warm sun, fog lying low in the valley, a warm glow in the
	// fog toward the sun, light shafts and a touch more contrast. Values PROPOSED for the owner; -NagaraOldLight = GLooks[0].
	FNagaraWorldLook MakeClearWorld1()
	{
		FNagaraWorldLook L = GLooks[0];
		L.Mood = TEXT("clear golden valley");
		L.FogColor = FLinearColor(0.15f, 0.23f, 0.31f);     // cool teal-grey distance (the references' mist); round 9b: brighter, so the warm sun x teal albedo no longer reads olive
		L.FogDensity = 0.0299f;                             // lead 2026-12-10: 0.032 -> just under 0.03 (World1ClearLight wants < 0.03 strictly; the mist is the second layer below)
		// round 9 contrast pass (2026-12-07, owner: flat and grey-washed next to the references): a lower, warmer sun, less sky fill so
		// shadows go dark, more AO and contact shadows, a steeper tone curve
		L.SunColor = FLinearColor(1.00f, 0.76f, 0.46f);
		L.SunIntensity = 6.0f;
		L.SunElevation = 14.f;
		L.SkyLightIntensity = 1.1f;                          // rounds 2-3: shade read near black at 1.0 (the old fog lit it); round 9 wants dark shade again
		L.Saturation = 0.9f;
		L.ExposureBias = 0.25f;
		L.AmbientOcclusion = 1.0f;
		L.ContactShadow = 0.05f;
		L.FilmSlope = 0.90f;
		L.FilmToe = 0.60f;
		L.ShadowTint = FLinearColor(0.94f, 0.98f, 1.06f);   // cool shadows against the warm sun
		L.FogFalloff = 0.22f;                               // the fog thins with height: it lies in the valley
		L.FogStartDistance = 6500.f;                        // lively look pass 2026-12-10: clear near ground, the far ridges fade into the haze
		L.FogMistDensity = 0.06f;                           // ground mist: the exponential fog's second layer, hugging the ground
		L.FogMistFalloff = 1.5f;
		L.SkyBlue = 0.9f;
		L.SkyHaze = 1.0f;                                  // round 9: 1.5 left a beige wash through the gate
		L.SunShafts = 1.6f;                                // round 9b: the warm sun scattered by teal fog went olive through the gate
		L.VolumetricThickness = 1.6f;
		L.Contrast = 1.18f;
		L.SunGlow = FLinearColor(0.12f, 0.16f, 0.18f);   // round 9b: cool, not the warm gold that went olive over the valley
		return L;
	}
}

bool NagaraWorlds::OldLightSwitch()
{
	static const bool bOld = FParse::Param(FCommandLine::Get(), TEXT("NagaraOldLight"));
	return bOld;
}

const FNagaraWorldLook& NagaraWorlds::LookFor(int32 Index, bool bOldLight)
{
	const int32 I = ClampIndex(Index);
	if (I == 1 && !bOldLight)
	{
		static const FNagaraWorldLook Clear = MakeClearWorld1();
		return Clear;
	}
	return GLooks[I - 1];
}

const FNagaraWorldLook& NagaraWorlds::Look(int32 Index)
{
	return LookFor(Index, OldLightSwitch());
}

FNagaraBiomeProfile NagaraWorlds::ApplyLook(const FNagaraBiomeProfile& Base, int32 Index)
{
	return ApplyLook(Base, Index, OldLightSwitch());
}

FNagaraBiomeProfile NagaraWorlds::ApplyLook(const FNagaraBiomeProfile& Base, int32 Index, bool bOldLight)
{
	if (Index <= 0)
	{
		return Base;
	}
	const FNagaraWorldLook& L = LookFor(Index, bOldLight);
	FNagaraBiomeProfile P = Base;
	P.FogColor = L.FogColor;
	P.FogDensity = L.FogDensity;
	P.SunColor = L.SunColor;
	P.SunIntensity = L.SunIntensity;
	P.SunElevation = L.SunElevation;
	P.SkyLightIntensity = L.SkyLightIntensity;
	P.Saturation = L.Saturation;
	P.ExposureBias = L.ExposureBias;
	P.ShadowTint = L.ShadowTint;
	P.ForestTrees *= L.TreeDensity;
	P.OpenTrees *= L.TreeDensity;
	P.ForestPlants *= L.PlantDensity;
	P.OpenPlants *= L.PlantDensity;
	// optional sky and fog overrides; a negative value keeps the biome's own
	auto Keep = [](float Look, float Own) { return Look >= 0.f ? Look : Own; };
	P.FogFalloff = Keep(L.FogFalloff, P.FogFalloff);
	P.FogStartDistance = L.FogStartDistance;
	P.FogMistDensity = L.FogMistDensity;
	P.FogMistFalloff = L.FogMistFalloff;
	P.SkyBlue = Keep(L.SkyBlue, P.SkyBlue);
	P.SkyHaze = Keep(L.SkyHaze, P.SkyHaze);
	P.SunShafts = Keep(L.SunShafts, P.SunShafts);
	P.VolumetricThickness = Keep(L.VolumetricThickness, P.VolumetricThickness);
	P.Contrast = Keep(L.Contrast, P.Contrast);
	P.AmbientOcclusion = Keep(L.AmbientOcclusion, P.AmbientOcclusion);
	P.ContactShadow = Keep(L.ContactShadow, P.ContactShadow);
	P.FilmSlope = Keep(L.FilmSlope, P.FilmSlope);
	P.FilmToe = Keep(L.FilmToe, P.FilmToe);
	if (L.SunGlow.R >= 0.f)
	{
		P.SunGlow = L.SunGlow;
	}
	return P;
}
