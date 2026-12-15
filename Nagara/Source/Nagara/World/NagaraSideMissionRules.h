// NAGARA - side mission rules (world 1). Pure: no actors, no world. Unit tested (Nagara.SideMission.*).
// What it holds: the state machine (hidden, found, active, done, failed), the distances that trigger it, the shrine's
// waves and shrinking ring, the quiet-rescue rule and which reward each kind gives.
// Design: Docs/Design/2026-12-08-design-round/04-side-quests-mechanics.md (sections 2 and 3). Numbers are PROPOSED.
// Kinds and sites come from NagaraMissionSites.h; the actors that play them are in NagaraSideMission.h.

#pragma once

#include "CoreMinimal.h"
#include "NagaraLoot.h"
#include "NagaraMissionSites.h"

enum class ENagaraSideMissionState : uint8
{
	/** Not seen yet */
	Hidden,
	/** Seen (the hero came near, or found the clue stone); not started */
	Found,
	/** Playing */
	Active,
	/** Won, reward given; never leaves this state */
	Done,
	/** Lost (the shrine ring left too long); a retry puts it back to Found */
	Failed
};

enum class ENagaraSideMissionEvent : uint8
{
	/** The hero came within sight */
	Discover,
	/** The trigger was entered */
	Start,
	Complete,
	Fail,
	Retry
};

/** What a finished mission gives. Source feeds NagaraLoot::RollDrops; a bonus Rare is one more guaranteed Rare piece. */
struct FNagaraMissionReward
{
	ENagaraDropSource Source = ENagaraDropSource::Cache;
	int32 Gold = 0;
	bool bBonusRare = false;
};

namespace NagaraSideMission
{
	/** The state after an event. Events that do not apply leave the state as it is (Done never changes). Start from
	 *  Hidden is allowed (a hero who walks straight into a site). Retry: Failed -> Found. */
	NAGARA_API ENagaraSideMissionState Next(ENagaraSideMissionState State, ENagaraSideMissionEvent Event);
	NAGARA_API const TCHAR* StateName(ENagaraSideMissionState State);
	/** The four kinds this framework plays; the Cave is cut until after release */
	NAGARA_API bool IsPlayable(ENagaraMissionKind Kind);

	// ---------------- triggers (cm, flat distance) ----------------

	/** Hidden -> Found: within this of the site (a cache: of its clue stone, see ClueRadius) */
	constexpr float DiscoverRadius = 6000.f;
	constexpr float ClueRadius = 800.f;
	/** Found -> Active: within this of the site. The shrine starts inside its ring, a cache is opened by walking onto it. */
	NAGARA_API float StartRadius(ENagaraMissionKind Kind);
	/** Rescue: the hero this close to the captive can free them */
	constexpr float FreeRadius = 300.f;
	/** A sleeping raider wakes when the hero comes this close (the quiet option needs the captive reached before this) */
	constexpr float RaiderWakeRadius = 800.f;
	NAGARA_API bool InRadius(float DistanceCm, float RadiusCm);

	// ---------------- bounty ----------------

	constexpr int32 BountyGuards = 3;

	// ---------------- shrine trial ----------------

	constexpr int32 ShrineWaves = 3;
	constexpr float ShrineRingStart = 1400.f;
	constexpr float ShrineRingShrink = 100.f;
	constexpr float ShrineLeaveSeconds = 5.f;
	/** Ordinary raiders in a wave (0-based): 3, 4, 4 */
	NAGARA_API int32 ShrineWaveSize(int32 Wave);
	/** The last wave adds one elite */
	NAGARA_API bool ShrineWaveHasElite(int32 Wave);
	/** The ring during a wave: 14 m, 13 m, 12 m */
	NAGARA_API float ShrineRingRadius(int32 Wave);
	/** Outside-the-ring time that fails the trial (strictly more than ShrineLeaveSeconds) */
	NAGARA_API bool ShrineLeaveFails(float OutsideSeconds);
	/** Adds a tick to the time outside the ring, or clears it while inside */
	NAGARA_API float ShrineOutsideTime(float Outside, float DeltaSeconds, bool bOutsideRing);

	// ---------------- rescue ----------------

	/** The quiet option: the captive was freed before any raider woke */
	NAGARA_API bool IsQuiet(int32 RaidersWoken);

	// ---------------- reward ----------------

	/** Bounty: a set piece and an elite roll. Shrine trial: an elite drop (the boon or relic pick is not built; PLACEHOLDER).
	 *  Rescue: a cache roll, gold, and a bonus Rare when quiet. Cache hunt: a cache roll and gold. Cave: nothing. */
	NAGARA_API FNagaraMissionReward RewardFor(ENagaraMissionKind Kind, bool bQuiet);
}
