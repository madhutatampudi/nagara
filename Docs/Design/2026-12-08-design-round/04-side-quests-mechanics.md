# Side quests: framework and world 1 placement (PROPOSED)

**Date:** 2026-12-08/09 · **Author:** Game Director agent · **Status:** PROPOSED. Mechanics and placement only. Every "story hook" slot is for the Story Director (`11-side-quests-story.md` did not exist when this was written; align when it lands). Names are PLACEHOLDER.
**Builds on (APPROVED):**
- `2026-11-28-highland-missions-loot-cave-design.md`: five kinds; Bounty, Shrine and Cave fixed at landmarks in world 1; Rescue and caches move each visit;
- `2026-11-28-branching-trails-design.md`: new trails each visit; 2 side-quest and 2 dungeon ends;
- `2026-11-29-world1-dungeon-places-design.md`: six places with fixed spots;
- `Docs/Decisions.md` 2026-11-30: the Keep is the first bounty arena; Astra as a key; medallion trails.

**Map:** world 1 is 1800 m (west to east) by 1200 m. Spots are given as map fractions (X 0..1, Y -0.5 north .. 0.5 south) and as metres (E = from the west edge, N/S = from the centre line).

---

## 1. What a side quest must be (rules)

1. **Something to do, not somewhere to go.** No fetch, no "bring 5 herbs". Every quest is a fight with a twist, a puzzle with the tools the player has, or a choice.
2. **A trail leads to it.** Every quest site is a trail end or a landmark on a trail (approved).
3. **Readable from a distance.** Each site has a silhouette or light visible from 60 m+: a banner, a fire, a glow, a standing stone. The player chooses where to go by what they see, not only by the map.
4. **4-8 minutes, then a chest.** Chests use the tier beams [BUILT].
5. **One twist per kind**, so the five kinds do not all collapse into "kill everything, open chest".
6. **Per-visit state:** done quests stay done for that visit; a new visit (new trails) rolls the per-visit ones again [approved].

---

## 2. Quest kinds (mechanics)

| Kind | Core | The twist that makes it different | Fail / retry | Reward (approved tables) |
|---|---|---|---|---|
| **Bounty** | a named elite + 3-4 guards in an arena with a wall at its back | The arena closes (portcullis at the Keep). The target has one extra move: a charged overhead slam with a red ring [approved] | death = normal death | 1 set piece (missing-piece protection) + 1 elite roll |
| **Shrine trial** | 3 waves (3, 4, 4 + elite) inside a 14 m ring | Leaving the ring for more than 5 s fails it; [NEW] **the ring shrinks 1 m per wave**, so space is the resource | step out: the trial resets, retry at once | boon or relic pick 1 of 3 + send one piece to the stash |
| **Rescue** | a raider camp (3-5) with a bound captive | [NEW] **Quiet option:** reach the captive before any raider wakes (camp code has sleeping raiders [BUILT]) and the hold-to-free (2 s) gives a **bonus Rare**. Loud is fine too: just a fight | captive is never killable (no fail by accident) | Magic+ piece + gold; quiet bonus Rare |
| **Cache hunt** | clue stone on the trail → hidden chest 40-120 m off-trail | [NEW] Each clue is **a sight line**, not an arrow: the stone's carved notch frames a landmark (the temple tower, a dead tree), and the cache lies where the line meets a feature. It teaches looking at the world | none | elite roll + gold + 1-2 consumables |
| **Sealed place** [NEW kind] | vines or a cracked wall at a place (Astra as a key, approved) | Vajra Breaker opens it. Inside, a short alcove with one guarded chest and a lore object | none | elite roll + a codex object (story slot) |

- **Cut from the approved five, for now: the Cave dungeon.** The cave level (shuffled rooms, own boss) is cut to after release in `02-next-plan.md` §4. The Waterfall Cave mouth stays a sealed door with an ambush in front of it (W6 below).
- **"Sealed place" replaces it** with a cheap, place-bound kind built from the decided Astra-as-key rule.

---

## 3. Triggers, tracking and UI

- **Discovery:**
  - a site shows as "?" on the minimap and Tab map within 60 m [approved];
  - [NEW] it also shows from a **viewpoint** (watchtower top, circle hill, city wall towers): standing there for 2 s reveals every "?" within 300 m. This rewards climbing.
- **Start:** entering a 25 m radius (or touching the shrine stone) shows a one-line objective banner. No dialogue box and no accept button: walking in is accepting.
- **Tracking:**
  - Tab map icons per kind (5 shapes, colour-blind safe);
  - **one tracked quest** at a time shows a HUD line and a faint trail tint;
  - no quest log screen until there are more than 6 quests per world (not needed for world 1).
- **Done:** a "complete" banner, a chest, and the map icon turns to a tick. A done site stays quiet; no respawns that visit.
- **How trails lead to them:**
  - fixed quests (W1-W6) sit at the landmarks every trail network already reaches (forced trail ends, approved);
  - per-visit quests (Rescue, caches) fill the side-quest trail ends and off-trail hidden spots, drawn from the trail seed;
  - [NEW] the trunk trail passes within sight (100 m) of at least 3 site silhouettes, so a player who only follows the trunk still *sees* side content and chooses whether to leave the trunk. This is a rule for the trail planner's waypoint choice: a measurable test, "≥ 3 sites visible from the trunk".

---

## 4. World 1 placed list

Spots are from the approved places design. The hill city at (0.72, -0.16) is the climax, not a side quest.

| # | Where (fraction; metres) | Kind | Objective (banner text PLACEHOLDER) | Encounter | Reward | Est. min | Story hook (Story Director) |
|---|---|---|---|---|---|---|---|
| **W1** | **Raiders' Keep** (0.20, 0.24); 360 m E, 288 m S; gate passage facing north | **Bounty** (fixed) | "Kill the keep's master" | Target in the gate passage; portcullis drops behind; 3 raiders + 1 shield raider when built. Target: elite x3 HP, + the red-ring slam | set piece + elite roll (chest at the sealed door) | 7 | _slot_: who the target is (enemy doc's "Factor" is PROPOSED) |
| **W2** | **Stone Circle** (0.27, 0.185); 486 m E, 222 m S; hilltop | **Shrine trial** (fixed) | "Hold the circle" | 3 waves (3 / 4 / 4 + elite) from the hill's 3 paths; the ring shrinks 14 → 12 m | boon/relic pick 1 of 3 + stash send | 6 | _slot_: what the circle is |
| **W3** | **Watchtower** (0.435, -0.207); 783 m E, 248 m N; knoll | **Viewpoint + nest** (fixed) | "Take the watchtower" | 2 archers on the broken top (when archers exist; until then 3 raiders at the base) + a sealed door at the base; the top is the viewpoint (reveals "?" within 300 m) | elite roll + viewpoint reveal | 4 | _slot_: the tower's last watch (items doc: Gatekeeper's Watch set story) |
| **W4** | **Moss Cave** (0.49, 0.13); 882 m E, 156 m S; rock face on ridge 2 | **Sealed place** (fixed) | "Something behind the roots" | root curtain across the 6-8 m alcove: Vajra Breaker opens it; 1 elite inside, sleeping | elite roll + codex object | 4 | _slot_: what was kept in the cave |
| **W5** | **side-quest trail end A** (per visit; flat 12 m clearing) | **Rescue** | "Free the captive" | camp of 3-5 raiders, 1-2 asleep; captive tied at a post | Magic+ + gold; quiet bonus Rare | 6 | _slot_: who the captive is (could feed survivors) |
| **W6** | **Waterfall Cave mouth** (0.682, 0.137); 1228 m E, 164 m S; pool south shore | **Ambush at the falls** (fixed; the cave is sealed until the cave level exists) | "Clear the falls" | 2 raiders fishing at the pool (unaware), 1 elite arrives from the gorge after 20 s; fight on wet ground (ford slow, built) | elite roll + Rare cache behind the falls | 5 | _slot_: why the cave is sealed |
| **W7** | **side-quest trail end B** (per visit) | **Bounty-lite** or **Rescue** (seed picks) | as W5 or W1 | as W5, or a roaming elite with 2 guards | as kind | 5-6 | _slot_ |
| **C1, C2** | 2 hidden spots per visit, 40-120 m off a trail | **Cache hunt** | "Follow the notch" | none | elite roll + gold + consumables | 2-3 each | _slot_: who hid them (maker lines, items doc §1) |
| **M** | 1-2 per visit, within 30 m of a gold medallion | **Medallion cache** [decided] | none (found, not announced) | none | gold + consumable | 1 | none |

**Full world 1 visit:**
- if the player does everything: about 45-50 min of side content plus the city and boss (25-30 min) = **70-80 min**. Too long for one sitting.
- **Intended:** a player picks 3-4 side quests (~20 min) plus the climb and boss (~15 min) = **35-40 min**, matching the visit target in 03. The rest is reason to come back.

**Geography check (my reading of the spots):**
- West half: W1, W2 (and the start).
- Middle: W3, W4.
- East: W6, then the city.
- The per-visit ends (W5, W7, caches) fill the gaps.
- The middle stretch from 0.49 to 0.68 (about 340 m) has only W6 at its east end.
- **Corrected after looking at `2026-11-29-world1-places-map.png`:** that trail render already has a side-quest end near (0.57, 0.10) in the waist, so the waist is not reliably empty. The bigger empty areas are:
  - the **south-east lobe** (X 0.75-0.90, Y 0.05-0.35), where branches end in unlabelled clearings;
  - the **north-west lobe interior** between the start and the watchtower.
- **Planner rule (proposed):** each lobe holds at least one per-visit quest end, and W7 is forced into the south-east lobe. See 01 §3.

---

## 5. Rewards and pacing rules

- **Loot by kind:** as in the approved tables (11-28): set piece only from bounties (bad-luck protection), relic and boon from the shrine, boss table from the boss.
- **No duplicates on one visit:** two bounties cannot both drop the same set piece.
- **Difficulty by distance:** quests further east roll +1 enemy (a sawtooth toward the city).
- **Heal pacing:** each quest's chest has a 50% potion. The rescue camp always has one.

---

## 6. Critical review

**What is weak today**
1. **The five approved kinds are four combat arenas and a chest walk.** Bounty, rescue and shrine trial are all "kill a group" with different framing. Without a twist each (the shrinking ring, the quiet rescue, the sight-line clue), players learn after two visits that side quests are fights in costumes. Diablo and Hades get away with "fight rooms" because the fighting itself varies hugely; ours has 1-2 enemy types today, so it cannot carry that yet.
2. **The cave dungeon is the most expensive item and the least tested idea.** A second level, a room shuffler, a second boss, camera work in caves. The temple fight now covers "a hard place with a boss at the end". I cut the cave to after release and keep the mouth as an ambush site.
3. **Bounty location conflict:**
   - the 11-28 amendment fixed the bounty at the **Watchtower**;
   - the 11-30 delegation made the **Keep** the first bounty arena.
   I follow the later one (Keep) and give the watchtower a viewpoint-and-archers role. Owner confirms (06).
4. **The east-middle dead zone** (§4), from my reading of the coordinates. It needs a top-down check against the real trail network before building.
5. **Per-visit reshuffled trails** make it hard to promise the "trail leads to a quest" moment, because ends move. Fixed landmark quests (W1-W4, W6) give the stable spine. Only W5, W7 and the caches move. I think that balance is right.

**Alternatives weighed**

| Option | Fun | Cost | Replay | Verdict |
|---|---|---|---|---|
| A. Five approved kinds as specified (no twists) | medium, fades fast | lowest | low | rejected |
| **B. Five kinds with one twist each, cave swapped for "Sealed place" (chosen)** | good | low-medium (twists use built systems: sleep state, ring, Astra) | medium-high | **chosen** |
| C. Radiant procedural quests (random objective + random site) | low: reads as generated, which is exactly the owner's "AI-made" complaint | medium | high on paper, low in feel | rejected |
| D. Few hand-written quests with dialogue and choices | high | high (writing, VO, owner approval per line) | low (same every time) | later, for Story Mode only |

**Pre-mortem**

| Failure | Prevention |
|---|---|
| "Side quests all feel the same" | one twist per kind; enemy roles (shield, archer) arrive early |
| "I didn't know where to go" | silhouettes visible from 60 m+; viewpoints; ≥ 3 sites seen from the trunk |
| "Too long, I just want the boss" | everything optional; the boss is reachable straight up the trunk |
| "The rescue captive died and I failed" | the captive cannot be killed |
| "Caches are tedious" | sight-line clues with a 40-120 m bound; never more than 2 per visit |

**Real games:**
- Ghost of Tsushima: something visible every ~30 s of walking; landmarks as navigation.
- Breath of the Wild: towers reveal the map; our viewpoints are smaller and reveal only "?".
- Elden Ring: caves and catacombs as short optional dungeons that become formulaic. Lesson: few and distinct, not many.
- Avoid Ubisoft-style icon clutter: at most 8 icons per world visit.

**Unknowns:**
- minute estimates are guesses;
- the archer and shield raider may not exist when W1 and W3 are built (fallbacks given);
- whether the "quiet" rescue works with the current sleep and wake radius (C65 shows camps waking early once) needs a check.
