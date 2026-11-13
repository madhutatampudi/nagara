// NAGARA - seeded run layout (Phase 5). Pure data and rules: which rooms a run has, where they sit on a grid
// and how they connect. No actors, so it is unit tested and a seed always reproduces the same run.

#pragma once

#include "CoreMinimal.h"
#include "NagaraWorldTypes.h"

/** One room of a generated run */
struct FNagaraRunRoom
{
	/** Grid cell (X forward, Y sideways) */
	FIntPoint Cell = FIntPoint::ZeroValue;
	ENagaraRoomType Type = ENagaraRoomType::Path;
	/** Position on the main route, or INDEX_NONE for a side branch */
	int32 MainIndex = INDEX_NONE;
	/** Branches: index (in Rooms) of the main room this hangs off */
	int32 ParentRoom = INDEX_NONE;
	/** 1 (easy) to 5 (hard) */
	int32 Difficulty = 1;
	/** Picks the room's contents and dressing */
	int32 Variant = 0;
	/** Bit per direction (see NagaraRun::Dir) with a doorway */
	uint8 Doors = 0;
	/** Direction of the doorway the player arrives through; INDEX_NONE in the start room */
	int32 EntranceDir = INDEX_NONE;
	/** Direction of the doorway to the next main room; INDEX_NONE at the end and in branches */
	int32 ExitDir = INDEX_NONE;

	bool HasDoor(int32 Dir) const { return (Doors & (1 << Dir)) != 0; }
};

struct FNagaraRunLayout
{
	int32 Seed = 0;
	/** Main route rooms first (in order), then branches */
	TArray<FNagaraRunRoom> Rooms;
	int32 NumMain = 0;

	int32 FindRoomAt(const FIntPoint& Cell) const;
};

namespace NagaraRun
{
	/** Directions: 0 = +X (forward), 1 = +Y, 2 = -X, 3 = -Y */
	enum Dir : int32 { Forward = 0, Left = 1, Back = 2, Right = 3, NumDirs = 4 };

	NAGARA_API FIntPoint DirOffset(int32 Dir);
	inline int32 Opposite(int32 Dir) { return (Dir + 2) % NumDirs; }

	/** Builds a run: MainRooms on the main route (min 5) plus up to Branches side rooms */
	NAGARA_API FNagaraRunLayout Generate(int32 Seed, int32 MainRooms = 7, int32 Branches = 2);

	/** Empty when the layout is sound, otherwise the first problem found (brief 7.5) */
	NAGARA_API FString Validate(const FNagaraRunLayout& Layout);

	/** Compact fingerprint, e.g. "S(0,0) P(1,0) C(1,1) ... | T(2,1)"; equal strings mean equal layouts */
	NAGARA_API FString Describe(const FNagaraRunLayout& Layout);

	/** Seed for the next loop; deterministic so a whole session can be replayed from its first seed */
	NAGARA_API int32 NextSeed(int32 Seed);
}
