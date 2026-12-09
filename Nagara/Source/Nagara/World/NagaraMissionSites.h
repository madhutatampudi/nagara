// NAGARA - where world 1's side missions stand. The trail planner leaves PLACEHOLDER ends (two dungeon, two side
// quest); this gives each a mission kind and finds two hidden caches off the trails, each with a clue stone on the
// nearest trail. Pure rules: no actors.
// Design: Docs/Design/2026-11-28-highland-missions-loot-cave-design.md (section 2);
// plan: Docs/Plans/2026-11-28-highland-step1-trails-mission-sites.md (task 2).

#pragma once

#include "CoreMinimal.h"

struct FNagaraTerrain;

/** The five side-mission kinds of the open worlds (names are PLACEHOLDERS, not lore) */
enum class ENagaraMissionKind : uint8
{
	/** A named enemy at a dungeon end */
	Bounty,
	/** Someone held at a side-quest end */
	Rescue,
	/** A cave entrance at a dungeon end */
	Cave,
	/** A hidden cache off the trails, found from a clue stone */
	CacheHunt,
	/** A shrine's trial at a side-quest end */
	ShrineTrial
};

struct FNagaraMissionSite
{
	ENagaraMissionKind Kind = ENagaraMissionKind::Bounty;
	/** Centre of the site, terrain local cm */
	FVector2D Local = FVector2D::ZeroVector;
	/** The trail it ends (caches: the nearest trail) */
	int32 TrailIndex = INDEX_NONE;
	/** Caches only: the point on the nearest trail's centre line where the clue stone stands */
	FVector2D ClueLocal = FVector2D::ZeroVector;
};

namespace NagaraMissions
{
	/** Cave and Bounty on the dungeon ends, Rescue and ShrineTrial on the side-quest ends (a missing end falls back to
	 *  the farthest clearing or camp site end), then two caches 40-120 m off the trails. Empty without trails. */
	NAGARA_API TArray<FNagaraMissionSite> AssignSites(const FNagaraTerrain& T, int32 TrailSeed);
	/** Empty when valid: one each of Bounty, Rescue, Cave and ShrineTrial, two caches, all 60 m apart, the Cave on a
	 *  dungeon end */
	NAGARA_API FString Validate(const FNagaraTerrain& T, const TArray<FNagaraMissionSite>& Sites);
	/** "Bounty", "Rescue", "Cave", "CacheHunt", "ShrineTrial" */
	NAGARA_API const TCHAR* KindName(ENagaraMissionKind Kind);
	/** One line for logs */
	NAGARA_API FString Describe(const TArray<FNagaraMissionSite>& Sites);
}
