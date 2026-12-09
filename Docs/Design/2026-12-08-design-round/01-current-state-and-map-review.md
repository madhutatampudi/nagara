# Current state and map review (PROPOSED assessment)

**Date:** 2026-12-08/09 · **Author:** Game Director agent · **Status:** assessment, PROPOSED. Built from `CHANGELOG.md` (top entries to 2026-12-01), `GAME_NOTES.md`, `Docs/OpenChecks.md` (C92-C98), the approved designs, Combat headers, and the world 1 places map image (`Docs/Design/2026-11-29-world1-places-map.png`, trail seed 3333, made **before** the hill city replaced the single temple).
**Not done:**
- no game was run (design-only round);
- `graphify query` could not be run (no shell for this agent);
- the shell UI code was not read, so "settings exists?" is unverified.

---

## 1. What the game is today

**One sentence:** a beautiful, well-checked world 1 with good melee combat and a loot core, which **ends in an empty boss hall**.

### 1.1 Built and verified (scripted checks pass on UE 5.9)

| Area | What | Evidence |
|---|---|---|
| Combat | light, heavy, charged, block, perfect block (0.22 s), dodge (i-frames 0.02-0.35 s), posture and finishers, 4 Astras with Fab effects, hit-stop, blood, blade trails, foot lock | CombatCheck 40/40 (2026-12-08) |
| Enemies | one class (raider), elite by tuning, attack tokens, tells, Shaken and Marked statuses | CityFight 3/3 |
| World | 5 fixed layouts; world 1 with 6 places, a branching trail network (new each visit), river and waterfalls, the hill city (200 x 110 m, 600 m wall, 26 houses, temple + boss hall, back door actor) | map check w1 25/25 x3 seeds |
| Look | world 1 texture rounds 1-10b; VRAM peak about 2.35-2.45 GB; 30 FPS capped (about 80-93 fps uncapped) | CHANGELOG 12-07 |
| Loot | 5 slots, 5 tiers, 13 affixes, 3 legendaries, 2 sets, stash, keep-one, echo of the fallen, gear screen, drops with beams | Nagara.Loot.* tests; MapCheck Loot rows |
| Story mode | Act I route on `Lvl_Mission1`, checkpoints, interactables, NPC traits (Torvan, Maren) | StoryCheck 6/6 |
| Shell | title, pause, moves, death, boon, mode screens | TitleUIShot; UI manager |
| Engine | UE 5.9 port | C98 |

### 1.2 Designed (approved) but not built

- Side missions as playable content (bounty, rescue, shrine trial, cache hunt): sites and markers exist, mission actors do not.
- The cave dungeon level and its "cave warden" boss.
- Relics (boons stand in), survivors beyond 4 trait lines, temple lamps.
- Breath stamina, shield raider, Astra-as-key walls, medallion trails, ghee lamp and weapon oil (all decided 2026-11-30).
- Megaplant trees (the owner's UI export is owed).
- Worlds 2-5 places and missions (terrain only).

### 1.3 Missing (not designed until this round)

- **Any boss fight** (05 designs the first).
- **Hard lock-on.**
- **A packaged build** since 28 Nov (deleted 2026-12-07; C98 item 4).
- **A sink for gold** (03 §5).
- **A full visit played end to end by a human** (C10 has been owed since November).

### 1.4 Honest health read

- **Strong:**
  - test discipline (map checks, combat checks, OpenChecks);
  - performance awareness on a 4 GB card;
  - a coherent art direction;
  - combat fundamentals with real numbers.
- **Weak:**
  - the game loop has no climax and no reward for finishing;
  - 1 enemy type;
  - many PROPOSED docs whose total scope is several times what can be built;
  - **look work has crowded out play work for 10 days.**
- **The look gap:** ten rounds and the owner still sees gaps against the reference shots. The metrics (lawn 0.26 vs 0.20 target) have stalled. Diminishing returns.

---

## 2. Five-world structure: review

**Approved (2026-11-27):** five fixed layouts; a death sends you to a different one; the goal sends you to the next.

| Strength | Weakness |
|---|---|
| Each world can be polished and checked | Five worlds at world 1's standard is the biggest cost in the project |
| Trails reshuffle per visit, so runs differ | Death → a different world means **places and bosses are rarely retried** (03, 05 §12) |
| Fixed landmarks become familiar (good for a souls-like) | No order: the player cannot feel "deeper"; worlds feel side-by-side, not a descent |

**Proposal (06, decision 4):**
- ship worlds 1-2 finished;
- make the order **fixed** (1 → 2 → ...), unlocked by beating each world's boss, as Dead Cells' biome order is fixed even though its levels vary;
- death returns you to the world you died in if you died in its boss fight (second wind), otherwise to world 1's start of the current loop.

This needs the owner, because it changes an approved rule.

---

## 3. World 1 map review

**Sources:**
- the 11-29 places map (trail seed 3333; the image has the old single temple at place 5, now the hill city footprint);
- coordinates from `2026-11-29-world1-dungeon-places-design.md`;
- the hill city design.

**Shape:** an hourglass, 1800 x 1200 m. A west lobe (start, Keep, Stone Circle, Watchtower, the lake) and an east lobe (hill city, goal) join at a narrow **waist** around X 0.45-0.62. The river runs from the lake east through the waist to the waterfall.

**Route as the player walks it (trunk):**

```
START (0.08, 0.0)
  -> SE past the Keep turn-off (0.20, 0.24) and the Stone Circle (0.27, 0.185)   [~0-4 min]
  -> NE up to the river fork near the lake (0.40, -0.05)                          [~4-6 min]
  -> SE along the river through the waist, past Moss Cave (0.49, 0.13)            [~6-9 min]
  -> Waterfall Cave / ford (0.68, 0.14)                                           [~9-10 min]
  -> N up the east lobe to the HILL CITY market (~0.66, -0.06) -> temple (0.72, -0.16) [~10-14 min walking]
  -> E along the ridge to the GOAL (0.90, 0.0)
```

Walking time is estimated at 4.5 m/s on a trunk of about 2.3-2.6 km (guess from the image): about 9-10 min of pure walking. Fine for a 35-40 min visit with 3-4 quests.

### Problems (codes are mine for this review)

| Code | Where | Problem | Evidence | Fix (proposed) |
|---|---|---|---|---|
| **CLUSTER** | SW: Keep (0.20, 0.24) and Circle (0.27, 0.185), 140 m apart; pics 1-4 all here | Two of the six places and both early combat quests sit in one corner, 3-4 min from the start. The middle of the west lobe and its north have only the watchtower | places design §5 says so itself ("putting all the places there would leave the east empty") | Fine for onboarding (early fights near the start). Make the Keep bounty a **harder** quest marked by its silhouette, so new players do the shrine first. Order by difficulty, not by distance |
| **DEAD-SE** | East lobe south, X 0.75-0.90, Y 0.05-0.35 | Several orange branches end in unlabelled clearings; no landmark; the largest empty area near the goal | map image | Force one per-visit quest end here (W7 in 04); add one **small landmark** (a collapsed root channel or a fallen city-wall tower outside the city) visible from the trunk |
| **DEAD-NW** | West lobe interior between the start and the watchtower, X 0.10-0.35, Y -0.35..-0.05 | Trails cross it with nothing at their ends except a cyan dungeon end at the north rim | map image | A cache-hunt clue line and the medallion trail here; the north rim dungeon end (cyan) can hold a "Sealed place" (04) |
| **WAIST** | X 0.45-0.62 | The only east-west link is the river trunk. Good: a natural pacing gate and a sight line to the temple. Risk: the most-walked stretch, so repetition shows first here | trails design; image | Spend dressing budget here (the "places players walk through every visit" rule): river bank rocks are already in (round 10). Add the first view of the hill city from the waist, framed by the gorge |
| **REPEAT** | Whole map | The small hills ("black dots") are spread at near-even spacing over the whole map, like a grid. That evenness may be one root of the owner's "copy-pasted, AI-made" reading (2026-11-28) | image (the hills are pre-round-10; whether this still holds was not checked) | **Guess**: cluster hills into 3-5 groups with open meadows between, one rule change in the terrain features. Owner to confirm the read from a top-down shot today |
| **SIGHT** | Hill city | The temple is meant to be seen from across the east (approved). From the west lobe it is hidden behind the waist; the first sight should be a planned moment | design goal; not verified in game | One framed reveal: leaving the waist at the ford, the gorge frames the temple tower (a check shot at the ford looking NE) |
| **PACE** | City → goal | After the boss, the back door path and the walk to the goal are a ~200-300 m anticlimax walk | image: goal is 0.18 of the map east of the temple | Put the goal (world exit) **at the back gate of the city**, or make the back path short with a view down over the east lobe. Recommend moving the goal to just outside the back gate |
| **LINEAR** | Trunk | One trunk with branches is a tree: the player always comes back along a branch (backtracking). No loops | trails design (a tree by definition) | Add 1-2 **cross-links** between branch ends in each lobe (a loop of 300-500 m), so a side trip continues forward instead of returning |
| **SCALE** | Hill city vs the old map | The image's temple is 1 place; the city is now 200 x 110 m with a 600 m wall. The city's main gate and back gate change where the trunk should arrive and leave | hill city design | Re-render the top-down trail image with the city (cheap; the `Nagara.World.Trails.Shot` test exists) before placing W7 and the goal |

### Where side content and set pieces fit (summary; full list in 04)

- **West lobe (onboarding, ~0-10 min):** W2 shrine trial (the easy teach), W1 Keep bounty (the first hard one), caches in NW.
- **Waist (~10-15 min):** W4 Moss Cave sealed place, W6 ambush at the falls, the first framed view of the temple.
- **East lobe (~15-35 min):** W3 watchtower viewpoint (the north side of the west lobe, reached from the lake fork, so it is a detour); W7 in the SE lobe; the hill city climb (2-4 enemies, quiet); the boss.
- **Set pieces:**
  1. the temple reveal at the ford;
  2. the portcullis drop at the Keep;
  3. entering the city's main gate (approved wall view);
  4. the boss hall.
  Four set pieces in a 35-40 min visit is about one per 9-10 min. About right; no more needed.

---

## 4. Critical review

**Assumptions I challenge**
- **"The world needs to look better before anything else."** The owner's look feedback is real, but the stalled metrics after 10 rounds say the method has hit its limit. Final art (Meshy) and focused dressing of the 5-6 places players stop at will do more than more ground passes.
- **"Five worlds."** See §2. The approved design itself lists "five fixed layouts get familiar" as a risk; the bigger risk is never finishing them.
- **"The trail tree reads as natural."** A tree with dead-end branches forces backtracking, which feels like busywork in an open world (`LINEAR`). Real trails loop.
- **"The goal is a separate place from the city."** Since the city now has a back gate, a separate goal 200-300 m further is a leftover of the older plan (`PACE`).

**Alternatives for the map's biggest problems**

| Problem | Option A | Option B | Pick |
|---|---|---|---|
| Dead zones | more per-visit quest ends everywhere (cheap, but icon clutter) | 1 small landmark + 1 forced end per empty lobe (a bit more art) | **B**: a landmark is something to *see*, an icon is not |
| Backtracking | accept (tree) | 1-2 cross-links per lobe | **B**: a planner change, measurable |
| Copy-paste read | more dressing everywhere | cluster the terrain features + dress only the walked corridors and places | **B** (guess: needs the owner's eye on a fresh top-down) |

**Pre-mortem:**

| Failure | Prevention |
|---|---|
| Players walk the trunk, see nothing, reach the city bored | ≥ 3 sites visible from the trunk (04 §3) |
| The SE lobe is never visited | W7 forced there |
| The boss kill ends with a long walk | goal at the back gate |
| The east-west waist feels like a corridor every visit | framed temple reveal; the dressing budget spent there |

**Real games:**
- Dark Souls 1 (shortcuts that loop back: our cross-links);
- Ghost of Tsushima (sight lines as guidance);
- Dead Cells (fixed order of varied levels).

**Unknowns:**
- the map image predates the city and round 10;
- whether the evenly spaced hills still read that way in game is a guess;
- all walk times are estimates from the image;
- not one end-to-end human play exists to confirm any pacing number.
