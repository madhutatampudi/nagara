// NAGARA - the world 1 hill city's hand-laid layout (PLACEHOLDER names), written by Tools/Python/poi_city_import.py from
// Downloads/Blender/POI/world1_city_layout.json (Blender, Tools/Blender/build_poi_city_layout.py). Plan:
// Docs/Plans/2026-12-01-world1-hill-city-plan.md, Task 5. Local transforms are in the city frame
// (NagaraTerrain::CityLocalFrame): origin the market gate on the ground, +X up the axis, cm.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NagaraCityLayout.generated.h"

class UStaticMesh;

USTRUCT(BlueprintType)
struct FNagaraCityPiece
{
	GENERATED_BODY()

	/** Null for markers (street_<i>, climb_spawn, boss_add, door_back) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="City") TSoftObjectPtr<UStaticMesh> Mesh;
	/** In the city frame, cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="City") FTransform Local;
	/** "" for plain pieces; temple, street_<i>, climb_spawn, boss_add, door_back */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="City") FName Tag;
};

UCLASS(BlueprintType)
class UNagaraCityLayout : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="City") TArray<FNagaraCityPiece> Pieces;
};

namespace NagaraCity
{
	/** Which of NumCandidates climb_spawn points hold the climb enemies this run: 2-4 distinct indices (fewer when there are
	 *  fewer candidates), chosen by the run seed. Pure. */
	NAGARA_API TArray<int32> PickClimbSpawns(int32 NumCandidates, int32 Seed);
}
