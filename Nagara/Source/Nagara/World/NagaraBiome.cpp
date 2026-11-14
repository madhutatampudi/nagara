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
		H.GrassTintA = FLinearColor(0.52f, 0.46f, 0.24f);
		H.GrassTintB = FLinearColor(0.44f, 0.42f, 0.22f);
		H.WaterColor = FLinearColor(0.03f, 0.09f, 0.11f);
		H.WaterOpacity = 0.7f;
		H.FogColor = FLinearColor(0.10f, 0.12f, 0.14f);
		H.FogDensity = 0.004f;
		H.FogFalloff = 0.05f;
		H.SunColor = FLinearColor(1.f, 0.93f, 0.82f);
		H.SunIntensity = 5.5f;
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
		W.FogColor = FLinearColor(0.26f, 0.29f, 0.28f); // pale ground mist
		W.FogDensity = 0.06f;
		W.FogFalloff = 0.6f;
		W.SunColor = FLinearColor(0.86f, 0.88f, 0.86f);
		W.SunIntensity = 3.8f;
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
		R.GrassTintA = FLinearColor(0.30f, 0.50f, 0.22f);
		R.GrassTintB = FLinearColor(0.36f, 0.52f, 0.20f);
		R.WaterColor = FLinearColor(0.02f, 0.24f, 0.21f);
		R.WaterOpacity = 0.72f;
		R.FogColor = FLinearColor(0.09f, 0.12f, 0.13f);
		R.FogDensity = 0.004f;
		R.FogFalloff = 0.08f;
		R.SunColor = FLinearColor(1.f, 0.95f, 0.86f);
		R.SunIntensity = 6.f;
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
		D.FogColor = FLinearColor(0.16f, 0.20f, 0.26f); // blue-grey forest haze
		D.FogDensity = 0.035f;
		D.FogFalloff = 0.2f;
		D.SunColor = FLinearColor(0.92f, 0.90f, 0.82f);
		D.SunIntensity = 4.5f;
		D.HorizonTreeDistance = 110000.f;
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
