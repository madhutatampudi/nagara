// NAGARA - console command for the hill city (PLACEHOLDER name), type it in the ~ console or pass it with -ExecCmds:
//   nagara.ExportCityHeights [path]   writes the city's ground heights (footprint plus blend band, city frame, world cm)
//                                     to D:/AI/Game/Downloads/Blender/POI/world1_city_heights.json, or to path
// The heights come from the built terrain of the running world; Task 4's Blender layout lays the city on them.

#include "NagaraTerrain.h"
#include "NagaraTerrainActor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"

namespace
{
	/** Where the Blender layout (Tools/Blender/build_poi_city_layout.py) reads the heights */
	const TCHAR* const CityHeightsDefaultPath = TEXT("D:/AI/Game/Downloads/Blender/POI/world1_city_heights.json");

	void ExportCityHeights(const TArray<FString>& Args, UWorld* World)
	{
		const FString Path = Args.Num() > 0 ? Args[0] : FString(CityHeightsDefaultPath);
		ANagaraTerrain* Terrain = nullptr;
		for (TActorIterator<ANagaraTerrain> It(World); It && !Terrain; ++It)
		{
			Terrain = It->IsBuilt() ? *It : nullptr;
		}
		if (!Terrain)
		{
			UE_LOG(LogTemp, Error, TEXT("NAGARA_CITY_EXPORT failed: no built terrain in this world"));
			return;
		}
		const FNagaraTerrain& T = Terrain->GetTerrain();
		const FString Json = NagaraTerrain::CityHeightsJson(T, Terrain->ToWorld(FVector2D::ZeroVector, 0.f));
		if (Json.IsEmpty())
		{
			UE_LOG(LogTemp, Error, TEXT("NAGARA_CITY_EXPORT failed: this world's plan has no city (play world 1)"));
			return;
		}
		const FTransform Frame = NagaraTerrain::CityLocalFrame(T);
		const FVector2D Summit = NagaraTerrain::PlanToLocal(T, T.Spec.Plan.City.Summit);
		const bool bSaved = FFileHelper::SaveStringToFile(Json, *Path);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_CITY_EXPORT %s %s: terrain seed %d, trail seed %d, origin world %s, yaw %.2f, summit minus market %.0f cm"),
			bSaved ? TEXT("wrote") : TEXT("FAILED to write"), *Path, T.Seed, T.Spec.Trails.Seed,
			*(Frame.GetLocation() + Terrain->ToWorld(FVector2D::ZeroVector, 0.f)).ToString(), Frame.Rotator().Yaw,
			NagaraTerrain::SampleHeight(T, Summit) - Frame.GetLocation().Z);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GNagaraExportCityHeightsCmd(
	TEXT("nagara.ExportCityHeights"), TEXT("Write the hill city's ground heights (city frame, world cm) to Downloads/Blender/POI/world1_city_heights.json, or to the given path."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(&ExportCityHeights));
