// NAGARA - biome profiles. Starting values from the biome design; tuned against the owner's reference pictures.

#include "NagaraBiome.h"

namespace
{
	TArray<FNagaraBiomeProfile> MakeProfiles()
	{
		TArray<FNagaraBiomeProfile> P;
		P.SetNum(4);

		// Highland (picture 3): golden meadow valley under mountains, clear streams, scattered pines, cool clear air
		FNagaraBiomeProfile& H = P[0];
		H.Biome = ENagaraBiome::Highland;
		H.Name = TEXT("Highland");
		H.Trend = ENagaraTrend::ClimbThenDrop;
		H.HeightMin = 0.f;
		H.HeightMax = 2500.f;
		H.HillAmplitude = 1000.f;
		H.HillScale = 1.0f;
		H.NumRivers = 2;
		H.RiverWidthMin = 500.f;
		H.RiverWidthMax = 1000.f;
		H.NumLakes = 0;
		H.ForestTrees = 30.f;
		H.OpenTrees = 6.f;
		H.ForestPlants = 40.f;
		H.OpenPlants = 25.f;
		H.TreeHeightScale = 1.15f;
		H.GrassTintA = FLinearColor(0.30f, 0.36f, 0.20f);
		H.GrassTintB = FLinearColor(0.26f, 0.33f, 0.19f);
		H.WaterColor = FLinearColor(0.03f, 0.09f, 0.11f);
		H.WaterOpacity = 0.7f;
		// mood (PROPOSED): cold grey-teal mist on the slopes, low gold sun
		H.FogColor = FLinearColor(0.06f, 0.13f, 0.14f);
		H.FogDensity = 0.05f;   // mood pass 2026-11-25 (art-director fix 1): was 0.03
		H.FogFalloff = 0.12f;
		H.SunColor = FLinearColor(1.f, 0.82f, 0.58f);
		H.SunIntensity = 3.8f;
		H.SunElevation = 12.f;
		H.SunShafts = 2.f;
		H.VolumetricThickness = 2.2f;
		H.SkyBlue = 0.35f;
		H.SkyHaze = 4.5f;
		H.SkyLightIntensity = 0.85f;
		H.Saturation = 0.68f;
		H.Vignette = 0.4f;   // mood pass 2026-11-25 (art-director fix 2)
		H.ExposureBias = -0.25f;
H.ShadowTint = FLinearColor(0.93f, 1.01f, 1.04f);   // teal shadows
		H.HighlightTint = FLinearColor(1.06f, 1.0f, 0.88f);  // gold highlights
		H.HorizonTreeDistance = 230000.f;

		// Wetlands (picture 5): low flat land at a water table, dark water, big-root trees, low mist, soft light
		FNagaraBiomeProfile& W = P[1];
		W.Biome = ENagaraBiome::Wetlands;
		W.Name = TEXT("Wetlands");
		W.Trend = ENagaraTrend::Flat;
		W.HeightMin = 0.f;
		W.HeightMax = 400.f;
		W.HillAmplitude = 200.f;
		W.HillScale = 0.25f;
		W.NumRivers = 0; // the water table is the water (NagaraTerrain::ApplyWetlands)
		W.RiverWidthMin = 900.f;
		W.RiverWidthMax = 1800.f;
		W.NumLakes = 0;
		W.SiteScale = 0.6f;
		W.MinSiteSpacing = 4500.f;
		W.SiteWaterClear = 2000.f;
		W.ForestTrees = 45.f;
		W.OpenTrees = 18.f;
		W.ForestPlants = 90.f;
		W.OpenPlants = 50.f;
		W.TreeHeightScale = 1.2f;
		W.GrassTintA = FLinearColor(0.28f, 0.34f, 0.20f);
		W.GrassTintB = FLinearColor(0.30f, 0.30f, 0.19f);
		W.WaterColor = FLinearColor(0.025f, 0.03f, 0.02f);
		W.WaterOpacity = 0.9f;
		// mood (PROPOSED): thick, low, green fog over the water
		W.FogColor = FLinearColor(0.12f, 0.19f, 0.16f);
		W.FogDensity = 0.06f;
		W.FogFalloff = 0.6f;
		W.SunColor = FLinearColor(0.95f, 0.84f, 0.64f);
		W.SunIntensity = 4.2f;
		W.SunElevation = 16.f;
		W.SunShafts = 1.5f;
		W.VolumetricThickness = 2.f;
		W.SkyBlue = 0.45f;
		W.SkyHaze = 4.f;
		W.SkyLightIntensity = 0.90f;
		W.Saturation = 0.72f;
		W.ExposureBias = -0.15f;
W.ShadowTint = FLinearColor(0.93f, 1.01f, 1.04f);   // teal shadows
		W.HighlightTint = FLinearColor(1.06f, 1.0f, 0.88f);  // gold highlights
		W.HorizonTreeDistance = 190000.f;

		// Riverlands (picture 4): a valley falling toward the goal, turquoise water, green slopes, bright day
		FNagaraBiomeProfile& R = P[2];
		R.Biome = ENagaraBiome::Riverlands;
		R.Name = TEXT("Riverlands");
		R.Trend = ENagaraTrend::Fall;
		R.HeightMin = 0.f;
		R.HeightMax = 2200.f;
		R.HillAmplitude = 800.f;
		R.HillScale = 0.8f;
		R.NumRivers = 2;
		R.RiverWidthMin = 1000.f;
		R.RiverWidthMax = 2400.f;
		R.NumLakes = 2;
		R.ForestTrees = 55.f;
		R.OpenTrees = 14.f;
		R.ForestPlants = 80.f;
		R.OpenPlants = 40.f;
		R.GrassTintA = FLinearColor(0.22f, 0.36f, 0.18f);
		R.GrassTintB = FLinearColor(0.26f, 0.38f, 0.17f);
		R.WaterColor = FLinearColor(0.02f, 0.24f, 0.21f);
		R.WaterOpacity = 0.72f;
		// mood (PROPOSED): lighter teal haze with shafts over the water
		R.FogColor = FLinearColor(0.08f, 0.16f, 0.15f);
		R.FogDensity = 0.04f;   // mood pass 2026-11-25 (art-director fix 1): was 0.025
		R.FogFalloff = 0.07f;
		R.SunColor = FLinearColor(1.f, 0.85f, 0.62f);
		R.SunIntensity = 4.2f;
		R.SunElevation = 15.f;
		R.SunShafts = 1.8f;
		R.VolumetricThickness = 2.f;
		R.SkyBlue = 0.25f;
		R.SkyHaze = 5.f;
		R.SkyLightIntensity = 0.85f;
		R.Saturation = 0.65f;
		R.ExposureBias = -0.25f;
R.ShadowTint = FLinearColor(0.93f, 1.01f, 1.04f);   // teal shadows
		R.HighlightTint = FLinearColor(1.06f, 1.0f, 0.88f);  // gold highlights
		R.HorizonTreeDistance = 150000.f;

		// Deepwood (pictures 1 and 2): rising forest, densest and tallest trees, dim blue-grey air
		FNagaraBiomeProfile& D = P[3];
		D.Biome = ENagaraBiome::Deepwood;
		D.Name = TEXT("Deepwood");
		D.Trend = ENagaraTrend::Climb;
		D.HeightMin = 0.f;
		D.HeightMax = 1600.f;
		D.HillAmplitude = 900.f;
		D.HillScale = 0.9f;
		D.NumRivers = 1;
		D.RiverWidthMin = 700.f;
		D.RiverWidthMax = 1400.f;
		D.NumLakes = 1;
		D.ForestTrees = 85.f;
		D.OpenTrees = 30.f;
		D.ForestPlants = 110.f;
		D.OpenPlants = 50.f;
		D.TreeHeightScale = 1.35f;
		D.GrassTintA = FLinearColor(0.26f, 0.34f, 0.17f);
		D.GrassTintB = FLinearColor(0.36f, 0.30f, 0.16f);
		D.WaterColor = FLinearColor(0.04f, 0.09f, 0.10f);
		D.WaterOpacity = 0.75f;
		// mood (PROPOSED): the darkest, closest to the owner's concept picture: deep teal-green haze, shafts through the canopy
		D.FogColor = FLinearColor(0.06f, 0.14f, 0.12f);
		D.FogDensity = 0.05f;   // mood pass 2026-11-25 (art-director fix 1): was 0.035
		D.FogFalloff = 0.2f;
		D.SunColor = FLinearColor(0.95f, 0.80f, 0.55f);
		D.SunIntensity = 4.2f;
		D.SunElevation = 14.f;
		D.SunShafts = 1.8f;
		D.VolumetricThickness = 2.f;
		D.SkyBlue = 0.4f;
		D.SkyHaze = 4.f;
		D.SkyLightIntensity = 0.85f;
		D.Saturation = 0.68f;
		D.Vignette = 0.55f;
		D.ExposureBias = -0.20f;
		D.ShadowTint = FLinearColor(0.93f, 1.01f, 1.04f);   // teal shadows
		D.HighlightTint = FLinearColor(1.06f, 1.0f, 0.88f);  // gold highlights
		D.HorizonTreeDistance = 110000.f;

		// Electric Dreams pass (2026-11-27) density and water, kept. Its bright midday light (sun 8.6 at 36 degrees, almost no
		// fog, saturation 1.1) and lawn-green grass tint were removed on 2026-11-28 at the owner's request ("very bright";
		// wants the misty forest of the 2026-11-26 shot), so each biome's mood-pass light above applies again.
		// Plants are 30% denser than that pass (owner 2026-11-28: "more grass and plants").
		struct FDenseBiomeLook
		{
			float ForestTrees;
			float OpenTrees;
			float ForestPlants;
			float OpenPlants;
			FLinearColor Water;
			float WaterOp;
		};
		constexpr float MorePlants = 1.3f;
		const FDenseBiomeLook Looks[4] = {
			{ 86.f, 42.f, 220.f, 155.f, FLinearColor(0.04f, 0.14f, 0.12f), 0.46f },   // Highland
			{ 74.f, 36.f, 210.f, 140.f, FLinearColor(0.03f, 0.05f, 0.03f), 0.62f },   // Wetlands
			{ 78.f, 38.f, 220.f, 155.f, FLinearColor(0.03f, 0.22f, 0.19f), 0.48f },   // Riverlands
			{ 84.f, 40.f, 215.f, 150.f, FLinearColor(0.04f, 0.12f, 0.10f), 0.52f },   // Deepwood
		};
		for (int32 i = 0; i < 4; ++i)
		{
			const FDenseBiomeLook& L = Looks[i];
			P[i].ForestTrees = L.ForestTrees;
			P[i].OpenTrees = L.OpenTrees;
			P[i].ForestPlants = L.ForestPlants * MorePlants;
			P[i].OpenPlants = L.OpenPlants * MorePlants;
			P[i].TreeHeightScale = FMath::Max(P[i].TreeHeightScale, 1.55f);
			P[i].WaterColor = L.Water;
			P[i].WaterOpacity = L.WaterOp;
		}
		return P;
	}
}

ENagaraBiome NagaraBiome::ForLevel(int32 Level)
{
	return ENagaraBiome((FMath::Max(Level, 1) - 1) % 4);
}

TOptional<ENagaraBiome> NagaraBiome::Next(ENagaraBiome Biome)
{
	return Biome == ENagaraBiome::Deepwood ? TOptional<ENagaraBiome>() : TOptional<ENagaraBiome>(ENagaraBiome(uint8(Biome) + 1));
}

TOptional<ENagaraBiome> NagaraBiome::Previous(int32 Level)
{
	const ENagaraBiome Here = ForLevel(Level);
	return Here == ENagaraBiome::Highland ? TOptional<ENagaraBiome>() : TOptional<ENagaraBiome>(ENagaraBiome(uint8(Here) - 1));
}

const FNagaraBiomeProfile& NagaraBiome::Profile(ENagaraBiome Biome)
{
	static const TArray<FNagaraBiomeProfile> Profiles = MakeProfiles();
	return Profiles[FMath::Clamp(int32(Biome), 0, 3)];
}
