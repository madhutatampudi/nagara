// NAGARA - shared types and pure rules for handcrafted rooms, traps and route validation (Phase 4).
// Kept free of actors so they can be unit tested and reused by procedural generation (Phase 5).

#pragma once

#include "CoreMinimal.h"
#include "NagaraWorldTypes.generated.h"

/** What a room module is for (brief section 7.2) */
UENUM(BlueprintType)
enum class ENagaraRoomType : uint8
{
	Start,
	Transition,
	Path,
	Combat,
	TrapPuzzle,
	Secret,
	Elite,
	Landmark,
	Boss,
	Treasure
};

/** Phase of a spike trap cycle */
enum class ENagaraSpikePhase : uint8
{
	Rest,
	Warn,
	Up,
	Down
};

/** Room facts the route validator needs */
struct FNagaraRoomInfo
{
	int32 RouteIndex = INDEX_NONE;
	ENagaraRoomType Type = ENagaraRoomType::Path;
	int32 NumEntrances = 0;
	int32 NumExits = 0;
};

namespace NagaraWorld
{
	/** Spike phase and spike height (0 = hidden, 1 = fully up) at a time in the cycle */
	NAGARA_API ENagaraSpikePhase SpikePhaseAt(float Time, float RestTime, float WarnTime, float UpTime, float DownTime, float& OutHeightAlpha);

	/** Pendulum angle (degrees) of a swinging trap */
	NAGARA_API float SwingAngleAt(float Time, float AmplitudeDeg, float PeriodSeconds, float PhaseOffset);

	/**
	 * Checks a main route: indices 0..N-1 used exactly once, first room is Start, last room is a
	 * Landmark/Boss/Elite finale, every room after the first has an entrance and every room before the last an exit.
	 * Returns an empty string when valid, otherwise the first problem found.
	 */
	NAGARA_API FString ValidateRoute(const TArray<FNagaraRoomInfo>& Rooms);
}
