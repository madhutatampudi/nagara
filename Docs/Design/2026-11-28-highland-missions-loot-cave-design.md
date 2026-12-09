# Highland Valley: side missions, Diablo-style loot, the cave dungeon — design

**Date:** 2026-11-28 · **Status:** APPROVED by the owner 2026-11-28. Names of places, enemies, bosses and items are PLACEHOLDER unless the owner picks them.
**World:** 1, Highland Valley (`Lvl_ForestWorldV2 -NagaraWorld=1`). Worlds 2-5 are not touched by this work; they keep their current trails and camps.

## Why

The owner (2026-11-28): "game looks ok, now only focus on Highland Valley, world one. Build the map and side quests in world 1." Players unlock more worlds as the story moves on; that unlock is story work for later. Side missions exist to give **loot**, and the loot should be "a bit complex", **like Diablo**: normal enemies give common loot, bosses give more and rarer loot; gear has stats; bounties give sets.

Success: the owner can start world 1, follow the trails to five kinds of side mission, fight through a cave to a boss, come out with better gear, die, and still have what they stashed.

## What the owner decided (2026-11-28)

1. **Keep relics** (the specialists' tools, canon; changes how moves work). This design does not build new relics; it only gives them a drop source (shrine trial).
2. **Add gear with stats and rarity tiers, and sets that come from bounties.** Normal enemies drop common loot; bosses drop more and rarer loot. This **reverses** the 2026-11-16 decision that rejected rarity-tier gear; record it in `Docs/Decisions.md` as the owner's change.
3. **On death (option C):** the stash is safe; everything worn and carried is lost except **one piece the player picks**, which goes to the stash. Clearing a shrine lets the player send one piece to the stash mid-run.
4. **All five side mission kinds:** bounty, ransom/rescue, cave dungeon, cache hunt, shrine trial.
5. **The cave this round:** a cave the player enters, with a specific path, fights along the way, and a boss fight at the end. **Cave approach C:** its rooms are picked and shuffled each visit from a set.
6. Trails step 2 (from `2026-11-28-branching-trails-design.md`) is built first; the mission sites sit at its ends.

## Goals

- Trails step 2 in world 1: rock clusters at bends and forks, the old wall lining removed, branch ends become mission sites.
- Five side mission kinds, each with a marker, an objective line on the HUD, a clear "done" state and a reward chest.
- Gear: 5 slots, 5 tiers, random affixes, 1-2 sets; inventory and stash screens; saved to disk.
- Drops by enemy rank (normal / elite / bounty / boss) with Diablo-like odds.
- A cave entered from a dungeon trail end: 3-4 rooms in a fixed order type (tunnel, fight, fight, boss) chosen and shuffled from a pool each visit, ending in a boss fight; leaving returns you to the cave mouth.
- One boss.

## Non-goals (this round)

- Story text, named characters, why the bounties or captives exist. All PLACEHOLDER lines.
- World unlocking by story; the menu world picker stays as is.
- Gear changing the hero's look (no art yet). The sword stays the same mesh.
- New enemy types from the roster (archer, flanker, caster). Fights use the existing melee raider and its elite; the boss is new.
- Trading, crafting, gold shops, gear salvage. (Gold drops and is counted; spending it is later.)
- Survivors and the refuge (Phase 6). The rescue mission frees a PLACEHOLDER captive who leaves; making them a survivor is the owner's call later.
- Worlds 2-5.

## Anti-goals (a failure even if it works)

- Loot that is just bigger numbers with nothing to choose: every Rare and up must offer a real trade-off (e.g. more damage vs more health vs faster Astra).
- Gear so strong that world 1 becomes trivial after three runs. Power from gear is capped (see Balance).
- A cave whose camera clips into walls or whose enemies get stuck: the cave must pass its own scripted check before it is shown.
- Pushing the world's build time or video memory further over budget (already 6.2 s / +500 MB packaged). The cave is its own level and loads only when entered.

## Constraints (found in the code)

- Ground is a height field (`NagaraTerrain*`): no roofs or overhangs, so the cave is a separate space.
- No cave or tunnel art is in the project. Underground Tunnel pack (owned on Fab) needs the owner's Epic launcher download. **The first cave uses the existing rock and cliff kit** (`ElectricDreams`, Fab cliffs, `SM_Nagara_Cliff_Stratified_*`) with dark lighting and fog; the pack replaces it later if downloaded.
- One enemy class exists (`ANagaraEnemy`, tunable melee; elites are a tuned raider placed by `ENagaraChunkType::Elite`). No boss exists.
- The seven-room run code (`NagaraRunGenerator`, `NagaraRunLayout`, `NagaraRoomModule`, `NagaraEncounter`, gates, room types incl. `Combat`, `Elite`, `Landmark`) already builds linked rooms with sockets and locks exits until an encounter is cleared. **The cave reuses it.**
- Items today (`Combat/NagaraItems.*`): 4 consumables, drops only, counts in `UNagaraRunSubsystem`, reset on death. Nothing is saved to disk except settings (`UNagaraGameUserSettings`).
- HUD is C++-drawn (`NagaraHUD`, `NagaraHUDArt`) in the owner's art. New screens follow that style.
- 4 GB laptop GPU, 30 FPS floor in checks.
- Trails: each visit makes a new network (owner's choice) with 2 side-quest and 2 dungeon ends per world. **Five mission kinds need more ends:** world 1 gets 2 side-quest ends + 2 dungeon ends + caches off-trail (see Missions).

## Approaches considered (cave)

- **A. One hand-made cave level, fixed path.** Reuses the room code, cheapest, but the same every visit.
- **B. Cave built inside the open world** out of rock pieces with roofs. Seamless, but the world is already over its build-time and memory budgets, and roofs over streamed terrain are where camera and navmesh trouble has come from before. Rejected.
- **C. Cave level with rooms shuffled each visit (owner's pick).** Like A, but rooms are drawn from a pool and joined at sockets, so each visit differs. Needs several finished rooms and a boss chamber that fits any order. It fits the game being a roguelite and the trails also being new each visit.

## Design

### 1. Trails step 2 (world 1)

As in `2026-11-28-branching-trails-design.md` step 2: rock clusters (3-7 rocks of mixed size from the world 1 rock kit) at bends sharper than ~35 degrees and at every fork; `AddMountainPassDressing`'s wall lining removed in open worlds; each trail end becomes a mission site (below) instead of a bare standing stone. Shots of a fork, a bend and each end looked at with `visual-scout`.

### 2. Missions in world 1

Each visit, the 4 trail ends are filled: the 2 dungeon ends get **1 cave mouth** and **1 bounty** (the bounty wants a steep face behind it as an arena wall); the 2 side-quest ends get **1 rescue** and **1 shrine trial**. **Cache hunts:** 2 per visit, off the trail (a hidden spot within 40-120 m of a trail, not on it), each pointed to by a clue. Which kind goes on which end is drawn from the trail seed, so it changes with the trails. **Amended 2026-11-28 (owner):** in world 1 the Bounty, Shrine Trial and Cave mouth are fixed at the three landmarks (ruined watchtower, stone circle, waterfall); only the Rescue and the caches still move each visit. See `2026-11-28-highland-valley-land-design.md`, section 5.

Every mission: a marker on the minimap and Tab map (undiscovered missions show as "?" until within 60 m), an objective banner when entered, a "complete" banner, and a **reward chest** that opens with E and drops its loot on the ground (Diablo-style beams by tier). Completed missions stay done for the rest of that visit; a new visit (new trails) rolls new ones.

| Mission | What happens | Reward |
|---|---|---|
| **Bounty** | A named PLACEHOLDER elite ("bounty target") with 3-4 guards in a clearing with a rock wall. The target has more health, a gold life bar with its name, and one extra move: a charged overhead slam with a red ring (the elite's charged swing made area-of-effect). Kill it. | 1 **set piece** (guaranteed) + 1 roll on the elite table |
| **Rescue** | A PLACEHOLDER captive tied at a small raider camp (3-5 raiders, one may be asleep, using the existing camp code). Clear the camp, walk to the captive, hold E for 2 s to free. They thank you (one PLACEHOLDER line) and walk off. | 1 guaranteed Magic-or-better piece + gold |
| **Cave dungeon** | Enter the cave mouth (E) → the cave level (section 4). | Boss table (best odds for Legendary) |
| **Cache hunt** | A clue (a carved marker stone on the trail with an arrow; PLACEHOLDER) points the way; the cache is a half-buried chest in a hidden spot (behind rocks, under a tree line). No fight. | 1 roll on the elite table + gold + 1-2 consumables |
| **Shrine trial** | Touch the shrine stone: 3 waves of raiders (3, 4, then 4 + an elite) within a ring; leaving the ring for more than 5 s fails it (you can retry). | 1 **relic** (from the existing/planned relic pool; if none are built yet, a PLACEHOLDER relic slot) + **send one piece to the stash** |

### 3. Loot

**Tiers** (colour = beam and name colour; my proposal):

| Tier | Colour | Affixes | Where it comes from |
|---|---|---|---|
| Common | grey | 0 (base stat only) | normal enemies, mostly |
| Magic | blue | 1-2 | normal enemies sometimes, elites |
| Rare | gold | 3-4 | elites, bounties, caches, the boss |
| Legendary | orange | 3 + one special power | bosses, very rarely elites |
| Set | green | 2 fixed + set bonus | bounties (guaranteed), boss (rare) |

**Slots:** weapon, armour, helm, amulet, ring (5). Each base item has one main stat by slot: weapon = damage, armour = health, helm = health + poise, amulet = Astra charge, ring = a random secondary.

**Affixes (pool, my proposal):** +damage %, +max health, +poise, Astra charge speed %, Astra damage %, crit chance %, crit damage %, lifesteal %, block damage reduction %, perfect-block window +ms, dodge cost/cooldown −%, move speed %, health from potions %. Each affix has a range that grows with **item level** (= world level of the drop).

**Legendary powers (start with 3, PLACEHOLDER names):** e.g. "every third light hit sends a shockwave", "perfect block refunds Astra", "dodging through an enemy leaves a burning trail". Each must change how you play, not just numbers.

**Sets (start with 2, 4 pieces each, PLACEHOLDER names):** e.g. a guard set (2 pieces: +block reduction; 4 pieces: a perfect block staggers all nearby enemies) and an Astra set (2: +Astra charge; 4: Astras cost no energy for 3 s after a kill). Bounties always drop a piece of a set; which piece is random among the ones not yet owned (bad-luck protection), so 4 bounties can finish a set.

**Drop odds (my proposal; numbers live in a data table so they can be tuned):**

| Source | Chance to drop gear | Common / Magic / Rare / Legendary / Set |
|---|---|---|
| Normal enemy | 12% | 75 / 22 / 3 / 0 / 0 |
| Elite | 100%, 1-2 pieces | 20 / 50 / 27 / 3 / 0 |
| Bounty target | 100%, 1 set + 1 elite roll | (set guaranteed) |
| Cache | 1 elite roll | as elite |
| Cave boss | 100%, 3 pieces | 0 / 30 / 50 / 15 / 5, at least one Rare+ |

The existing consumable drops (30% per enemy, 2-3 at a cleared camp) stay as they are. Gold drops from all sources (counted, not spent yet).

**Inventory:** worn (5 slots) + a bag of 20 pieces. **Stash:** 40 pieces, at a PLACEHOLDER stash chest by the world start. Screens: inventory (I) and stash (E at the chest), C++ HUD in the owner's style: item tooltip with tier colour, affixes, and green/red comparison against what is worn. Gamepad support follows the HUD's existing pattern.

**Death (owner's option C):** the death screen shows the worn items and the bag; the player picks one piece; it goes to the stash; the rest is lost. If the stash is full, the pick replaces nothing and the player is told it was lost (or: the pick screen lets you drop a stashed piece; builder's call). Relics, consumables and gold reset as today.

**Saving:** a `USaveGame` slot (`NagaraProfile`) with the stash, the worn gear and bag (so quitting mid-run keeps the run's gear, as if the run continued), and the set pieces owned. Saved on stash changes, on death, on world change and on quit. A version number in the save for later changes.

**Balance cap:** gear stats feed through one place (a stats component on the hero) and total gear damage bonus is capped (proposal +150%), health +200%, so world 1 enemies stay a threat; world level scales enemies as today.

### 4. The cave (approach C)

**Entering:** the cave mouth at a dungeon trail end is a rock arch with a dark opening and a prompt. E → loading screen (the existing one) → the cave level `Lvl_Cave_Highland`. The open world is not unloaded from memory permanently: the world's seed and trail seed, the player's position at the mouth, health, items, gear and mission state are kept in the run subsystem; coming out rebuilds world 1 from the same seeds and puts the player at the mouth. (Builder: an in-memory return is fine if the rebuild is too slow, but measure memory either way.)

**Layout:** a chain of rooms joined at sockets by the existing run generator: **entry tunnel → fight room → (optional trap or tunnel) → fight room → boss chamber**. 4-5 rooms per visit, drawn from a pool: 2 entry tunnels, 4 fight rooms, 2 linking tunnels, 1 boss chamber (boss chamber fixed; the rest shuffled and mirrored, seeded from the trail seed). Each fight room locks its exit until cleared (existing encounter + gate code). One side alcove per visit holds a cache chest (secret room type).

**Art:** rock walls and ceilings from the existing cliff and boulder kit, dark (the cave is lit by torches and glowing moss decals; fog), one light per room budget. Ceilings at least 6 m and corridors at least 5 m wide so the third-person camera fits; camera collision tested in every room piece.

**Fights:** existing raiders and elites, 3-6 per fight room, harder in the later room.

**The boss (PLACEHOLDER: "cave warden"):** a new enemy class on the existing placeholder body, scaled up (about 1.6x), with three telegraphed attacks and two phases:
- a wide sweep (gold tell, dodge or block),
- a guard-breaking overhead (red tell, dodge),
- a ground slam with a red ring (back away);
- at 50% health it calls 2 raiders and adds a leaping slam.
Gold life bar with name at the top of the screen. Beatable with the existing light, heavy, block, perfect block, dodge and Astra. Killing it opens the reward chest and the way out (a light at the back of the chamber returns you to the cave mouth). Death in the cave counts as a normal death.

## Checks (verification)

- **Unit tests:** loot rolls (tier odds within tolerance over 10,000 rolls, affix ranges by item level, set bad-luck protection, legendary only from allowed sources), death-keep rule, save/load round trip and version, cave layouts valid for 50 seeds (connected, boss last, exits gated), mission assignment to trail ends for 50 trail seeds (all 5 kinds placed, caches reachable). Each new test seen failing once.
- **Scripted checks:** a `-NagaraCaveCheck` that enters the cave, walks every room, clears fights, kills the boss (or confirms it can be hit and hits back), exits to the mouth, with frame rate ≥ 28 in each room and camera-clip counts; extend `MapCheck -NagaraWorld=1` with a mission stage (each mission site reachable on the navmesh, each completes when scripted). Enemy AI checks run several times.
- **Look:** shots of each mission site, a cave room of each kind, the boss and the loot screens, checked with `visual-scout` and shown to the owner.
- **Budgets:** world 1 build time and video memory measured before and after (must not get worse); cave level video memory measured on its own.

## Build order (each step shown to the owner before the next)

1. Trails step 2 in world 1 (rock clusters, lining removed, mission site slots).
2. Loot core: item data, rolls, hero stats, drops by rank, ground loot with beams, pick-up, inventory screen, save game, stash chest, death pick.
2b. **Astra overhaul (owner, 2026-11-28: "all of the astras need a total overhaul", after the loot step).** This is its own design. All four Astras (Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm) get new hero animation and new effects. The effects move from code-built meshes to Niagara GPU particles that collide with the ground and read Chaos fields. The hit sparks and the new crit and legendary effects are done in the same pass. NVIDIA PhysX Flow, Blast and Warp, and NVIDIA's MCP servers, were checked on 2026-11-28 and none of them work with UE 5.8, so they are not used.
3. Missions on the trail ends: bounty, rescue, cache hunt, shrine trial.
4. The cave: room pieces, shuffled layout, cave mouth and return, fights, cave check.
5. The boss.
6. Tuning pass on drop odds and gear power with the owner playing.

## Settled after the builder check (Claude's calls, owner can correct)

- **Run state and saving.** The trip into the cave and back keeps the whole run in memory, in `UNagaraRunSubsystem`: health, consumables, boons and relics, gold, the seeds, mission states, and which camps and chests are already done. World 1 is rebuilt from the same seeds, then that list of done things is applied on top. Only the profile goes to disk (stash, worn gear, bag, owned set pieces). Quitting during a run starts a new visit next time, as the game does today, but the gear you had on you is kept.
- **Relics.** The combat component already has **Specialist Boons** (`ApplyBoon`, ranks, reset each run). The shrine trial gives the player a choice of one of three boons. This design does not add a separate relic system.
- **Item data.** Item bases, affixes, drop odds and sets go in C++ tables, the same way the project's other tuning structs (`FNagaraItemTuning`) are done. Changing a number means one edit and a rebuild. There is no editor tool for it.
- **Cave rooms.** The run generator builds its rooms in code: walls, floors, gates and optional module actors. The cave pool is written the same way, as room recipes in code that place rock-kit meshes, made by Claude. No hand-made level art is needed.
- **Boss numbers.** These start from the elite's numbers: about 6x health, 2x poise, and the elite's telegraph times or longer. The phase change is at 50%. All of it is tuned in play.
- **Budgets.** World 1's build time and video memory are measured before and after. If either gets more than 10% worse, the step stops and the cause is fixed. Otherwise the numbers are reported and work goes on (the existing overruns stay tracked in C70 and C71).

- **Scope of gear powers (owner, 2026-11-28: option A, everything this round):** all 13 affixes, including crit chance and damage, lifesteal and potion healing, which are new combat code. All 3 legendary powers and both sets with their 2-piece and 4-piece bonuses are fully working in the loot step.

## Left to the builder

Class and file layout; whether item bases/affixes are a DataTable or C++ tables (must be editable without code changes); stash-full behaviour on death; how the return from the cave restores the world (rebuild from seeds vs keep in memory) after measuring; exact rock-cluster rules; exact HUD layout of the inventory, within the owner's HUD style.

## Open for the owner later (not blocking)

Names of the bounty targets, the captive, the boss, sets and legendaries; whether rescued captives become survivors; what gold buys.
