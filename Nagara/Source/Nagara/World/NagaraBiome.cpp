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

		// Electric Dreams Env benchmark: crisp natural sunlit jungle canopy, deep cool overhang shadows,
		// cerulean far-peak haze, and emerald-moss ground bounce (keeps foreground crisp while valleys glow).
		struct FMysticBiomeLook
		{
			float ForestTrees;
			float OpenTrees;
			float ForestPlants;
			float OpenPlants;
			FLinearColor GrassA;
			FLinearColor GrassB;
			FLinearColor Water;
			float WaterOp;
			FLinearColor Fog;
			float FogDens;
			float FogFall;
			FLinearColor SunCol;
			float SunInt;
			float SunElev;
			float SunShafts;
			float VolThick;
			float SkyInt;
			float SkyBlue;
			float SkyHaze;
			float Sat;
			float Exp;
		};
		const FMysticBiomeLook Looks[4] = {
			// Highland: sunlit vibrant green mountain slopes & rocky canyon gorges under crisp blue morning sky
			{ 86.f, 42.f, 220.f, 155.f, FLinearColor(0.24f, 0.72f, 0.14f), FLinearColor(0.30f, 0.76f, 0.16f),
			  FLinearColor(0.04f, 0.14f, 0.12f), 0.46f, FLinearColor(0.24f, 0.34f, 0.42f), 0.0085f, 0.09f,
			  FLinearColor(1.00f, 0.95f, 0.84f), 8.6f, 36.f, 1.6f, 1.00f, 1.48f, 1.95f, 0.82f, 1.12f, -0.10f },
			// Wetlands: mirror pools & mossy fallen logs beneath filtered sunlit rays
			{ 74.f, 36.f, 210.f, 140.f, FLinearColor(0.24f, 0.64f, 0.16f), FLinearColor(0.30f, 0.66f, 0.18f),
			  FLinearColor(0.03f, 0.05f, 0.03f), 0.62f, FLinearColor(0.22f, 0.31f, 0.32f), 0.013f, 0.11f,
			  FLinearColor(0.99f, 0.93f, 0.80f), 7.9f, 35.f, 1.8f, 1.15f, 1.42f, 1.42f, 1.25f, 1.08f, -0.10f },
			// Riverlands: clear sunlit jungle gorge, eroded rock creek banks, lush emerald valley
			{ 78.f, 38.f, 220.f, 155.f, FLinearColor(0.24f, 0.72f, 0.14f), FLinearColor(0.30f, 0.74f, 0.16f),
			  FLinearColor(0.03f, 0.22f, 0.19f), 0.48f, FLinearColor(0.22f, 0.33f, 0.40f), 0.009f, 0.09f,
			  FLinearColor(1.00f, 0.96f, 0.85f), 8.8f, 38.f, 1.6f, 1.02f, 1.48f, 1.75f, 0.90f, 1.12f, -0.10f },
			// Deepwood: cathedral canopy overhead, emerald ferns & wildflowers beneath warm sunbeams
			{ 84.f, 40.f, 215.f, 150.f, FLinearColor(0.22f, 0.64f, 0.14f), FLinearColor(0.28f, 0.66f, 0.16f),
			  FLinearColor(0.04f, 0.12f, 0.10f), 0.52f, FLinearColor(0.18f, 0.28f, 0.32f), 0.014f, 0.10f,
			  FLinearColor(0.99f, 0.92f, 0.78f), 8.2f, 33.f, 2.0f, 1.20f, 1.36f, 1.02f, 1.30f, 1.10f, -0.08f },
		};
		for (int32 i = 0; i < 4; ++i)
		{
			const FMysticBiomeLook& L = Looks[i];
			P[i].ForestTrees = L.ForestTrees;
			P[i].OpenTrees = L.OpenTrees;
			P[i].ForestPlants = L.ForestPlants;
			P[i].OpenPlants = L.OpenPlants;
			P[i].TreeHeightScale = FMath::Max(P[i].TreeHeightScale, 1.55f);
			P[i].GrassTintA = L.GrassA;
			P[i].GrassTintB = L.GrassB;
			P[i].WaterColor = L.Water;
			P[i].WaterOpacity = L.WaterOp;
			P[i].FogColor = L.Fog;
			P[i].FogDensity = L.FogDens;
			P[i].FogFalloff = L.FogFall;
			P[i].SunColor = L.SunCol;
			P[i].SunIntensity = L.SunInt;
			P[i].SunElevation = L.SunElev;
			P[i].SunShafts = L.SunShafts;
			P[i].VolumetricThickness = L.VolThick;
			P[i].VolumetricDistance = 9000.f;
			P[i].SkyBlue = L.SkyBlue;
			P[i].SkyHaze = L.SkyHaze;
			P[i].SkyLightIntensity = L.SkyInt;
			P[i].Saturation = L.Sat;
			P[i].ShadowTint = FLinearColor(0.94f, 0.98f, 1.03f);
			P[i].HighlightTint = FLinearColor(1.04f, 1.00f, 0.92f);
			P[i].Vignette = 0.28f;
			P[i].ExposureBias = L.Exp;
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
