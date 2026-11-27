# Story Mode chapter 1: level flow (DESIGN ONLY, PROPOSED)

**Date:** 2026-11-25 · **Author:** level-designer (studio round 1) · **Status:** PROPOSED. Nothing is built. All names are **PLACEHOLDER** (areas, NPCs, landmarks). No story canon is added or changed; where a story choice is needed it is listed under "Owner decisions".

**Sources read:** `2026-11-23-mission1-continuous-map.md`, `2026-11-22-story-mission-1-waking-in-the-ruins.md`, `2026-11-16-dark-forest-look-design.md`, `2026-11-17-closed-world-paths-design.md`, `2026-11-20-enemy-experience-and-attack-patterns.md`, and the Story Mode entry in `Decisions.md`. The open-chunk map design was not re-read (only needed for context; the closed-world design supersedes it for story maps).

## 0. Design stance (the rules every area follows)

- **One continuous route, walked left to right (west to east in story terms).** Chapter 1 is 7 missions. Each mission is one handcrafted or seed-built *stretch* of the route; the stretches chain through the hub camp, which stays at the forest's edge and is revisited between missions.
- **Hard corridors with a few saddles** (closed-world design, the owner's choice A with some B). Valleys 12-30 m wide, widening to pockets of 40-70 m. Every pocket has 2-3 trail openings of 6-10 m.
- **Mood:** dark, misty teal, gold the only bright accent. Emerald only on Astra things. Readability rule: enemies and red danger tells must stay clear in fog; every combat pocket gets a local light source (gold brazier, lantern post, light shaft) so fights are never in the darkest pixel.
- **Landmark rule:** every area has one tall, lit, unique landmark visible from the previous area's last 60 m, framed by a trail opening. Gold light is the guide.
- **Pacing rule:** quiet, then teach, then test, then reward, then rest. No two combat pockets back to back without a walk of at least 60 s or a checkpoint.
- **Checkpoint rule (PROPOSED):** a lantern-post checkpoint before each fight pocket group and after each reward. Banking rules for currency at checkpoints are OPEN in canon; this plan only places the posts. A death returns to the last post, with no loop explanation before mission 5 (canon: loop shown first in mission 5).
- **Enemy tell language:** the colour-coded tells from the enemy design (gold = normal, red = guard break, violet = dash, green = projectile). Placement below assumes those enemies exist; where they do not exist yet, use the existing raider as filler and say so.

### Scene budgets (30 FPS cap, check goal 28 FPS, RTX 3050 Ti 4 GB, video memory under about 3.1 GB)

| Budget item | Per area target | Why |
|---|---|---|
| Enemies alive at once | 3 normal areas, 4-5 at the hardest pocket, 1 elite + 2 fillers at most | AI plus skinned-mesh cost; attack tokens cap simultaneous attackers at 2 |
| Pockets per area | 1 main combat/story pocket + 1-2 small optional pockets | Each pocket is a dense forest ring, the costly part |
| Loaded stretches | Hero's stretch + its neighbours only | Closed-world streaming; far content unloads behind hills |
| Dense-forest ring depth | 25-40 m, 3x tree density | From the dark-forest design |
| Volumetric fog | on in pockets, reduced resolution/distance on the trail | Most expensive single effect |
| Waterfall | one per area at most, mist as one particle system, no per-droplet physics | Particles and transparency overdraw |
| Cave | interior is small (30-60 m long), no outdoor foliage inside, fog off inside, one or two point lights | Caves are cheap if the outdoors is culled |

**Draw-cost risks in dense forest (apply everywhere):**
1. **Overdraw** from stacked foliage cards and fog layers in pocket rings. Mitigation: short draw distance for band trees, LODs, instanced meshes only, no foliage inside the fight clearing.
2. **Shadow cost** from many tree casters under a low raking sun. Mitigation: only large trunks cast shadows; undergrowth does not.
3. **Volumetric fog** at pocket edges where the ring density meets the open clearing. Mitigation: lower resolution first; if under 28 FPS, drop the per-pocket strength before cutting trees.
4. **Waterfall transparency** (mist plus water sheet plus fog stack). Mitigation: one mist emitter, opaque-ish water sheet, camera-distance fade.
5. **Texture memory** (4K sets, owner rule: assets 4K, max detail). Mitigation: one dominant ground set per area plus path dirt; the unused imported sets give variety; stretch unloading frees the rest.
6. **Enemy count plus fog** hurting readability more than FPS: keep fights to the clearing, with light.

## 1. Chapter overview

```
 WEST (start)                                                                   EAST (chapter end)

 [M1: Broken Gate]->[Forge Yard]->[Bridge]->[Sealed Stone Gate]->[HUB: Ember Camp]
                                                                      |
                              +---------------------------------------+
                              v
 [M2: Mossbank Trail] -> [M3: Sunken Shrine (waterfall tarn)] -> [M4: Hollow Cliff (cave)]
                              ^                                      |
                  (hub revisit between each mission)                 v
 [M7: Gate of the Fallen (finale)] <- [M6: Obsidian Causeway] <- [M5: Drowned Terraces (cascade)]
```

| # | Mission (PLACEHOLDER) | Area | Walk time (critical path, no fights) | With fights, first play | Difficulty (1-5) |
|---|---|---|---|---|---|
| H | Hub | Ember Camp (forest's edge) | 2 min between points | n/a | 0 |
| 1 | Waking in the ruins (approved brief) | Broken Gate, Forge Yard, Bridge, Sealed Gate | about 4 min | 10-14 min | 1 |
| 2 | The lantern trail | Mossbank Trail | about 4 min | 10-12 min | 2 |
| 3 | The sunken shrine (first relic, approved placement) | Tarn Shrine with waterfall | about 3.5 min | 12-15 min | 3 |
| 4 | The hollow cliff | Hollow Cliff cave | about 3 min | 12-15 min | 3 |
| 5 | The drowned terraces (first loop hint, approved placement) | Terrace Cascade | about 4 min | 12-15 min | 3-4 |
| 6 | The obsidian causeway | Causeway ruins | about 3.5 min | 12-15 min | 4 |
| 7 | The gate of the fallen (chapter finale) | Gate Yard | about 2.5 min | 12-18 min | 4-5 |

Chapter total: about 90-110 minutes first play, excluding optional pockets (about 5 min each).

## 2. Hub: Ember Camp (forest's edge)

**What it is:** the permanent safe place. Survivors gather here as they are found (canon: reunited survivors stay reunited). Maren (PLACEHOLDER, healer) is already here in mission 1. Torvan (PLACEHOLDER, smith, trainer) works at the forge yard, not the camp, in mission 1; later he can move to the camp (owner decision).

**Top-down layout (text):**
```
                       N (dense forest ring, 30 m deep)
            ^ tree wall ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
            ^                                              ^
  trail W ->  [Gate arch]   (open circle, 45 m across)      ^
  (from M1)            [Fire] [Tent: Maren] [Supply cart]   ^-> trail E (to mission board / M2)
            ^        [Smith bench]   [Tree w/ lanterns]     ^
            ^                                              ^
            ^ tree wall ^^^^^^^^^^^^^ [Cliff face + overlook ledge] S
```
- **Zones:** one fire circle (centre, social), tent row (north, healer and rest), work corner (smith bench, south-west), an overlook ledge on the south cliff (future: mission board, survivor roll call).
- **Sightlines:** from the west arch the central fire is visible straight ahead; the tall lantern tree behind it is the camp's landmark and the guiding light from mission 1 onwards.
- **Pockets:** 1 (the camp itself). Two exits: west (arrival, M1) and east (departure to missions). A third narrow trail south up to the overlook (optional, 20 s).
- **Enemies:** none. Camp is safe; no combat. Optional: a scripted ambient raid in mission 6-7 is a separate owner decision.
- **Checkpoint:** the fire (rest point, respawn after a death that happens inside mission stretches that start from camp). This is the one hard checkpoint; the lantern posts are the soft ones.
- **Landmark:** the lantern tree (gold light, visible over the canopy from the mission 1 gate).
- **Walk time:** 30 s from the arrival arch to the fire; 20 s fire to departure trail. Whole hub is one 45 m clearing.
- **Difficulty:** 0. A rest and a story beat (Maren asks the name, per the approved brief).
- **Budget:** 0 enemies, 1 pocket, 1 volumetric fog volume, 4-6 NPC meshes visible at once at chapter end, 3-4 fire/lantern lights. Easy on cost; the dense ring is the only risk.
- **New vs existing:** NPC placement and camp props are new work. The camp generator in `ANagaraMapGenerator` exists for enemy camps only; the hub is handcrafted. The overlook uses existing cliff meshes (existing in Lvl_ForestWorldV2).

## 3. Mission 1: Waking in the ruins (areas 1a-1d)

This mission follows the approved story brief and the 2026-11-23 route plan. Map: `Lvl_ForgottenForest` (replace with continuous route). One continuous walk; four areas.

### 1a. The Broken Gate (spawn, ruins)
- **Layout:** an obsidian-and-gold arch broken at the top, a cold hearth, a broken cart, a child's toy (environmental storytelling only). The hero wakes in ash and wet moss at the arch's foot. Camera low, fade up.
```
   (ruin ring: dense forest, 25 m)
   |  [broken arch]  <- spawn            ^ light through trees (first light, PLACEHOLDER VFX)
   |  [cold hearth]  [cart]  [toy]       |
   |  [fallen log] ----------- trail ----+--> east opening (6-8 m)
```
- **Sightline:** the first light is visible through a single gap east, 80-100 m away, and is the only clear direction. The fallen log (jump lesson) sits on the trail.
- **Enemies:** none. **Checkpoint:** spawn point (wake). **Landmark:** the first light (lantern, fire or other, owner decision from the mission brief).
- **Pockets:** 1. **Walk:** about 60-75 s. **Difficulty:** 0.
- **New vs existing:** the tutorial prompt actor (move, jump, attack, block, dodge) already exists in `Lvl_ForgottenForest`; keep it. Ruin pieces use existing obsidian/gold materials where they exist. Waterfalls and caves not here.

### 1b. The Forge Yard (trainer)
- **Layout:** a small forge pocket (35 m), a training dummy, Torvan (PLACEHOLDER) at the anvil. Trail enters from the west, leaves east along a ridge.
- **Sightline:** forge fire glow visible from 30 m on the trail; smoke column is the landmark.
- **Enemies:** 0 live enemies; one training dummy. The tutorial prompts for attack, block and dodge sit here and stay on screen until done (plan 2026-11-23).
- **Checkpoint:** a lantern post at the forge. **Walk:** 60 s plus tutorial (about 2 min). **Difficulty:** 1.
- **New vs existing:** the dummy and tutorial logic exist; moving them to the forge is planned work. Torvan is a new placeholder NPC (trainer choice is an owner decision from the earlier plan).

### 1c. The Bridge (first fight)
- **Layout:** a river valley with a rope-and-plank bridge (12 m span) over a river with a shallow drop. Two enemies wait on the far side: one raider, one beast (brief decision still open, so build as two filler raiders until the owner chooses).
```
   forge ridge ---> [west bank clearing 15 m] ===bridge=== [east bank pocket 30 m] ---> trail
                                river (wadeable edges, no swimming; blocked pool)
```
- **Sightlines:** from the west bank the enemies are visible at 25 m (they are idle, not alerted); the bridge is a clear chokepoint that teaches one-on-one pressure then adds the second.
- **Enemies (2):** raider placed 4 m past the bridge end, second at the east pocket's edge, 10 m back (idle until the first is hit, then both fight; attack tokens cap at 1 attacker for this fight).
- **Checkpoint:** west bank lantern post. Death returns here (brief: back to the wake point is the brief's wording; PROPOSED change: back to the lantern post; flagged as an owner decision).
- **Walk:** 30 s; fight 1-2 min. **Difficulty:** 1-2. **Landmark:** the camp's lantern tree glow ahead.
- **New vs existing:** the river exists (Lvl_ForestWorldV2 has rivers); a bridge mesh is new (use a placeholder plank bridge). A waterfall is not here; keep the river calm.

### 1d. The Sealed Stone Gate (puzzle, then arrival)
- **Layout:** a ravine pocket (35 m) with a heavy stone gate, a 300 kg pushable stone, and a pressure plate (existing working puzzle from the route check). After the gate, a 90 s trail through a light-shaft grove to the hub arch.
```
   [bridge east bank]-> trail -> [ravine pocket: stone | plate | sealed gate] -> [grove trail] -> [Hub arch]
```
- **Sightline:** the gate's gold-lit seam is visible on entry; the plate is visible from the stone; the hub's lantern tree shows through the gate once open.
- **Enemies:** 0 (puzzle area). **Checkpoint:** post before the ravine; gate stays open afterwards (acceptance rule). **Walk:** puzzle 1-2 min plus 90 s walk.
- **Difficulty:** 1. **New vs existing:** stone, plate and gate all exist (physics module). The scripted stone push exists (commit dc70ee1).
- **Mission 1 totals:** 4 areas, 1 combat fight (2 enemies), 1 puzzle, 5 pockets, about 4 min of walking.
- **Shrine conflict:** the 2026-11-23 plan puts "the sunken shrine" with an elite and a relic inside mission 1, but the approved story brief says the first relic comes in mission 3. This plan follows the story brief: the shrine moves to mission 3. See owner decision 1.

## 4. Mission 2: The lantern trail (Mossbank Trail)

- **Purpose:** the first real travel. The hero leaves camp east along a worn trail, meets the first flanker, and learns that the world has side pockets worth visiting.
- **Layout (top-down):**
```
   [Hub east arch]
        |
   [Mossbank Trail: winding valley 15-20 m wide, 200 m long, river on the right]
        |-- saddle (hill pass 6-8 m) --> [Optional pocket A: abandoned hunter's camp, 1 filler raider + chest]
        |
   [Ford: stream crosses trail, wadeable, stepping stones]
        |
   [Main pocket: Mossbank clearing 45 m, ruined waystone]  <- fight
        |
   [Lantern-post gate -> trail east, climbs hill to a ridge, overlook of the tarn mist in the distance]
```
- **Sightlines:** the trail curves so only 60-80 m is visible ahead; a tall obsidian waystone with gold trim stands at the clearing and is visible through the pocket opening (landmark). A thin plume of tarn mist is visible from the ridge as the pointer to mission 3.
- **Enemies (budget: 4):**
  - Trail: 1 raider (filler) on the path between hub and the ford, teaching a solo fight after the tutorial.
  - Main pocket: 2 Shadow Warriors (introduce the flank dash) + 1 filler raider. Attack tokens: 2 at once.
  - Optional pocket A: 1 raider + 1 loot chest (run currency).
- **Checkpoints:** lantern post at the hub exit; post at the ford (before the main pocket); post after the fight.
- **Walk time:** about 4 min (hub arch to ridge). Fights add 6-8 min.
- **Difficulty:** 2. The first fight with a flanker; the pack is small and visible before the fight starts.
- **Pockets:** 2 (main pocket + optional pocket A) plus the ford clearing. Forest ring in the main pocket only.
- **Draw-cost risks:** the ford (water plane plus mist) and the river on the right; keep the river a plain flow (no waterfall here) and cap the mist.
- **New vs existing:** terrain, hills, cliffs, rivers, grass exist (Lvl_ForestWorldV2). Path dirt layer in the ground material and carved valleys are part of the closed-world design (not yet built). Shadow Warrior is the recommended first new enemy (enemy design): if it is not built yet, use two raiders with different spacing and mark as PLACEHOLDER. Waystone is new (use obsidian placeholder).

## 5. Mission 3: The sunken shrine (Tarn Shrine, first waterfall, first relic)

- **Purpose:** the first reward and the first elite. The player learns to read an environmental puzzle, fights one elite, and receives the first specialist relic (approved canon placement: mission 3).
- **Layout:**
```
   [Ridge overlook (from M2)] -> [Switchback trail down into a bowl valley]
                                          |
                                  [Tarn: pool 30 m across, wadeable shallows at the rim]
        waterfall (6-8 m ledge, thin) --> [Rock ledges (stacked slabs) on the north cliff]
                                          |
              [Shrine pocket on a cone hill east of the tarn, reached by a ledge path behind the falls]
                                          |
              [Shrine clearing 40 m: obsidian altar, gold trim, elite arena] -> [exit trail + lantern post]
```
- **The waterfall:** a thin 6-8 m drop on the north cliff into the tarn. The route passes along a ledge path beside (and partly behind) the falls to reach the shrine. This is the guiding landmark: mist and the sound of falling water are audible from the ridge.
- **Sightlines:** from the descent the whole tarn bowl is open (the one big vista of the chapter's first third), the shrine cone hill silhouetted against fog. Inside the tarn bowl the player can see the elite from the ledge path (a patrol, not yet alert).
- **Enemies (budget: 4):**
  - Tarn rim: 1 beast or raider guarding the descent (a short pre-fight, 1 min).
  - Shrine arena: 1 elite (Demon Knight or the existing warden, see decision 3) + 2 filler raiders that join at 60% elite health or after the first slam.
  - Optional ledge pocket under the falls: 1 Shadow Warrior and a minor cache (reachable by a wading line).
- **Checkpoints:** post at the descent; post at the tarn rim (before the ledge path); post at the shrine (before the fight, and again after).
- **Walk time:** about 3.5 min (ridge to shrine); the fight adds 4-6 min.
- **Difficulty:** 3. The elite is the first duel; the fillers add pressure but not before the elite's pattern has been seen.
- **Pockets:** 3 (tarn bowl, shrine clearing, hidden under-falls ledge). The bowl is open water, so forest density is lower here (cheaper). Use fog and mist for enclosure.
- **Draw-cost risks:** the waterfall (water sheet plus mist plus fog stack, the single most expensive item in the chapter). Keep one waterfall, one mist emitter, and drop the fog volume resolution inside the bowl. The tarn water plane is large and reflective: use a cheap water material.
- **Relic reward:** the first specialist relic (canon: relics are specialists' tools, survivors stay reunited). What the relic is or does stays an owner decision.
- **New vs existing:** the **waterfall is new work** (the open world has rivers but no waterfalls; the closed-world design plans rock ledges, a 3-12 m drop, a pool, mist and sound as placeholders). The shrine cone hill and the tarn are Highland handmade pieces from the earlier design (not yet built). Existing: the shrine encounter actor, elite code, relic pickup.

## 6. Mission 4: The hollow cliff (Hollow Cliff cave)

- **Purpose:** the first cave and the first ranged enemy. A change of mood: tight, dark, echoing, then a bright exit.
- **Layout:**
```
   [Shrine exit trail] -> [Cliff-foot trail along a river gorge, 18 m wide]
        |--> [Optional pocket B: fisher's ledge, 1 archer + cache]
   [Cave mouth: hollow cut into a cliff face, 8 m wide, gold lantern at the mouth]
        |
   [Cave interior: 45 m long, S-curve, 6-12 m wide, two small chambers]
        chamber 1: 2 filler raiders + brazier        chamber 2: archer on a raised ledge
        |
   [Exit: opens onto a sunlit ledge, view of the terraces below (guide to M5)] -> lantern post
```
- **Sightlines:** the cave mouth is a gold-lit dark arch seen 70 m down the gorge (landmark). Inside, the S-curve limits sight to about 15 m: every enemy is first seen at about 12 m (a tension plus fairness rule: no ambush from behind; enemies are set ahead of the player, never behind). The exit is a bright point at the end, the light that pulls the player on.
- **Enemies (budget: 4 in the cave, 1 outside):**
  - Gorge: 1 archer on the opposite bank (teaches cover and closing distance).
  - Chamber 1: 2 filler raiders (small tight fight, ideal for a dodge lesson).
  - Chamber 2: 1 archer on a raised ledge + 1 Shadow Warrior hidden behind a rock shelf (flank).
- **Checkpoints:** post at the cave mouth; post at the cave exit. No post inside (the cave is short enough to be one stretch).
- **Walk time:** about 3 min (gorge 90 s, cave 60-90 s). Fights add 8-10 min.
- **Difficulty:** 3 (archer pressure plus tight space).
- **Pockets:** 2 (the optional fisher's ledge, the cave itself counted as the main space).
- **Draw-cost risks:** cheap. Interior is small and outdoor foliage is culled. The risk is the transition (a bright exterior to a dark interior): keep one cave portal, preload both sides, and avoid a pop (closed-world no-pop-in rule). Do not put volumetric fog in the cave.
- **New vs existing:** the **cave is new work** (not in the project). Plan: a hollow cut in a cliff mesh plus a modular interior from placeholder rock pieces, loaded as a hidden stretch behind the cave mouth. The archer enemy is new (enemy design). If it is missing, use a raider and mark PLACEHOLDER.

## 7. Mission 5: The drowned terraces (Terrace Cascade, first loop hint)

- **Purpose:** the vertical set-piece and the first hint of the time loop. Canon: the loop is first hinted in mission 5, and may be neither shown nor explained earlier. The hint itself is a story choice: see owner decision 4.
- **Layout:**
```
   [Cave exit ledge] -> [Terrace 1 (top): flooded stone steps, shallow water, 30 m]
        |  cascade 1 (3 m drop)
   [Terrace 2 (middle): ruined colonnade, obsidian pillars, 40 m, the combat pocket]
        |  cascade 2 (6-8 m drop, the big one)
   [Terrace 3 (bottom): pool and ford, the hint pocket (see below), exit trail east]
```
- **Guidance:** the route descends along stairs cut beside the cascades; water sound and mist rise as you go down; the colonnade's gold-trimmed pillars are the landmark visible from the cave exit ledge.
- **Sightlines:** from terrace 1 the player looks down on terrace 2 and its enemies (idle) (a read-before-act moment); from terrace 2 the second cascade and pool are visible beneath.
- **Enemies (budget: 5, the highest in the first half):**
  - Terrace 2 (main pocket): 2 Shadow Warriors + 1 archer on the colonnade's far end (the pack mix from the enemy design), plus 1 filler raider at the stair.
  - Terrace 3: 1 beast as a roaming guard (circles, then pounces) near the hint spot.
- **The hint spot (PLACEHOLDER, owner choice):** a quiet pocket at terrace 3 with an environmental clue (options in decision 4). It is not combat and stays optional-looking but on the critical path's sightline.
- **Checkpoints:** post at the top; post between terraces 1 and 2 (before the pack); post at terrace 3 (before the hint spot, the most important one: a death there must not replay the pack).
- **Walk time:** about 4 min. Fights add 8-10 min.
- **Difficulty:** 3-4 (the first real pack).
- **Pockets:** 3 (one per terrace; terrace 2 is the dense one).
- **Draw-cost risks:** two waterfalls in one view (the worst case in the chapter). Mitigation: the second cascade is behind a hill from terrace 1 (not visible until the player descends), so only one cascade is drawn at once. Share one mist material. Keep terrace 2's colonnade foliage light.
- **New vs existing:** **two cascades are new work**, the stair-and-terrace set uses stacked rock ledges from scanned rocks. Obsidian pillars use the planned obsidian material.

## 8. Mission 6: The obsidian causeway (Causeway ruins)

- **Purpose:** the approach to the finale, a ruin-heavy route with the strongest "kingdom" atmosphere (no lore text; the kingdom's name stays OPEN).
- **Layout:**
```
   [Terrace exit trail] -> [Causeway: a raised obsidian road, 8 m wide, 150 m long, over a misty marsh (low fog, drops either side are non-walkable)]
        |--> [side stairs to Optional pocket C: sunken courtyard, sorcerer + 2 raiders (hard optional), cache]
   [Causeway mid-point: broken span, 6 m gap bridged by a fallen pillar (walk-across)]
        |
   [Gatehouse pocket 45 m: collapsed gatehouse, two entry arches] <- the main fight
        |
   [Lantern post -> the Gate Yard approach (M7)]
```
- **Sightlines:** a long straight-ish view along the causeway (the one open sightline of the chapter, deliberately a relief from the closed corridors), ending in the massive gatehouse silhouette against fog. This is the landmark and the promise of the finale.
- **Enemies (budget: 5):**
  - Causeway: 1 archer at the far end (long-range pressure: the first fight in open ground), 1 Shadow Warrior that drops onto the road after the broken span.
  - Gatehouse pocket: 1 Demon Knight (or the elite) with 1 archer in the back (elite room mix from the enemy design), no fillers.
  - Optional pocket C: 1 Sorcerer behind 2 raiders (caster room), a hard optional.
- **Checkpoints:** post at the causeway start; post after the broken span; post at the gatehouse entry; post at exit.
- **Walk time:** about 3.5 min. Fights add 8-10 min.
- **Difficulty:** 4 (open-ground archer pressure and an elite duel with ranged support). Optional pocket C is 4-5.
- **Pockets:** 2 (gatehouse, optional courtyard). The causeway marsh is fog-and-water, not forest, so it is cheap to draw (low tree count), except for the fog volume (reduce resolution).
- **Draw-cost risks:** the long open sightline pulls many far objects into view; keep the marsh flat, use fog to cut visibility at 120-150 m, and distance-cull. Hills do not hide anything here, so rely on fog.
- **New vs existing:** the causeway is new geometry (obsidian road, a deck over a marsh); the marsh is Wetlands terrain/water that exists. The ruined gatehouse uses the planned obsidian ruin pieces. Sorcerer is a new enemy (needs ground indicators, not built).

## 9. Mission 7: The gate of the fallen (Gate Yard, chapter finale)

- **Purpose:** the chapter-ending set-piece. Nothing in the approved canon fixes what happens here (the antagonist, the kingdom name and the chapter's story ending are the owner's call): see decision 5. The level provides a boss-capable arena and a reward moment.
- **Layout:**
```
   [Causeway exit] -> [Gate Yard approach: stepped ramp up a cliff-flanked valley, 80 m, braziers every 20 m]
        |
   [Gate Yard arena: round obsidian courtyard, 55 m across, 4 broken pillars as cover, 2 entries, 1 sealed great gate (north)]
        |  (after the fight)
   [Great gate opens: light floods out; a lantern post and a short walk to the chapter close (return to hub or cut)]
```
- **Sightlines:** the great gate's gold seam is visible the whole ramp (the strongest landmark). The arena is open enough (55 m) for dodge-heavy play; four pillars give cover from archers and area marks.
- **Enemies (budget: 1 boss + 2 adds, at most 4 actors):** the finale encounter is PLACEHOLDER: Demon Knight as the boss (the elite duel at its biggest) with 1 Archer and 1 Shadow Warrior arriving in phase 2 (below 50%, matching the enemy design's combo-enrage threshold). Fight length target: 4-6 min. If the owner chooses a story antagonist, only the actor changes; the arena stays.
- **Checkpoints:** post at the ramp's start; post at the arena entry (the boss fight itself has none, phases are the safety valve); post after the gate opens.
- **Walk time:** about 2.5 min (approach plus the walk after). Fight adds 4-6 min.
- **Difficulty:** 4-5.
- **Pockets:** 1 (the arena, ringed by cliffs rather than trees). The ramp valley is rock, so the ring cost is low; light the arena well, since red tells must read.
- **Draw-cost risks:** low (rock walls cull well). The highest risk is the boss's effects (slam ring, projectiles) plus fog.
- **New vs existing:** the arena is new geometry; use closed-world carved valley walls (cliff meshes exist). Boss behaviour reuses the Demon Knight patterns when built.

## 10. New work vs already in the project

| Item | Status | Notes |
|---|---|---|
| Terrain: hills, cliffs, rivers, grass, plants, ground materials | **Exists** (Lvl_ForestWorldV2, `M_NagaraGroundV2`, 17 sets) | Use as the base for the route |
| Mission 1 pieces: tutorial prompts, training dummy, push-stone puzzle, plate, gate | **Exists** (`Lvl_ForgottenForest`, physics module) | Move to the new route; keep route/puzzle checks working |
| Encounter, elite and relic pickup actors, combat, enemy raider | **Exists** | Fillers and the shrine elite |
| NPCs (Maren, Torvan) | **Placeholder models needed** | Per the story brief |
| Mood: fog, volumetrics, grading | Partly (mood step C42) | Per biome profile |
| Carved valleys, path network, stretches, unloading | **Designed, not built** (closed-world design parts 1-2) | Needed for story maps |
| Pockets (dense forest rings, trail openings) | **Designed, not built** (dark-forest design step 2) | Build order step 2 |
| Obsidian and gold materials, ruin gateway arches | **Designed, not built** (dark-forest step 3) | Used in M1, M3, M5-M7 |
| **Waterfalls** (M3 one, M5 two) | **New work** (none in the project) | River drop at a cliff, stacked rock ledges, mist particle, sound |
| **Caves** (M4) | **New work** (none in the project) | Hollow in a cliff plus a small interior stretch |
| Bridge (M1) | New (placeholder plank mesh) | |
| Causeway and gatehouse (M6), Gate Yard arena (M7) | New geometry | |
| Enemies: Shadow Warrior, Demon Knight, Archer, Sorcerer, Beast | **Not built** (PROPOSED in enemy design) | Use raider filler until each exists; order recommended by that design |
| Lantern post checkpoint actor | Check whether it exists; likely new | Not inspected here |
| Hub camp, overlook, mission board | New | Camp generator exists for enemy camps only |

## 11. Suggested build order (design view only; implementation is for the programmers)

1. Mission 1 on the existing route (nothing new needed except Torvan and the bridge).
2. Hub camp (handcrafted).
3. Mission 2 once carved valleys and path dirt exist, and the Shadow Warrior.
4. Mission 3 once the waterfall piece exists (it is the first waterfall: build and measure it alone first).
5. Mission 4 once the cave piece exists (build the cave alone, measure transition cost).
6. Missions 5, 6, 7 in order. The cascade (M5) and the open causeway sightline (M6) are the two performance risks; profile each before content.
7. Every area is measured with the existing check lines at 28 FPS and the video memory check before the next starts.

## 12. Owner decisions (options and recommendation)

1. **Where does the shrine and first relic sit?** The 2026-11-23 plan puts the shrine inside mission 1; the approved story brief puts the first relic in mission 3.
   - A. Follow the story brief: shrine in mission 3 (this plan). **Recommended**, since it keeps mission 1 short and gives mission 3 a real reward.
   - B. Keep the shrine in mission 1 and move the relic later.
   - C. Put a small, relic-free shrine in mission 1 as scenery and the relic shrine in mission 3.
2. **Death return point in the tutorial.** The brief says death returns to the wake point.
   - A. Last lantern post. **Recommended** (less frustrating, same loop-hiding behaviour; the wake point is also a post).
   - B. Always the wake point (as written).
3. **First elite.** The existing oversized warden (placeholder) or the new Demon Knight.
   - A. Warden as a placeholder now, swap to Demon Knight when built. **Recommended.**
   - B. Wait for the Demon Knight.
4. **The mission 5 loop hint** (a story choice, canon only says it first appears in mission 5). Options: A) a strange stone marker with an unreadable mark that the hero touches, hearing a faint echo of their own footsteps; B) a survivor in camp greets the hero as if they had met, then dismisses it; C) no hint in the level, only a short camp scene. **Recommended: C for the level layout (the pocket stays as a quiet rest point) and the owner picks A or B for the scene.**
5. **Chapter finale story.** Who or what is the Gate Yard boss, and what does the great gate hold? The level only supplies the arena. Options: A) Demon Knight placeholder and a closed gate (this plan); B) a story antagonist; C) no boss, a puzzle gate. **Recommended: A for now, since actors can be swapped without changing the level.**
6. **Mission count.** 7 missions as above, or compress to 5 (merge M2 into M1's trail and M6 into M7).
   - **Recommended: 7**, but build in the order above and cut M6 first if time or FPS fail.
7. **Torvan's home.** The forge yard in mission 1 only, or move him to the hub after mission 1. **Recommended:** hub, so the smith is a camp service later.
8. **Optional pockets.** Keep one optional pocket per mission (about 5 min each), or none for chapter 1. **Recommended:** keep 1 for missions 2, 4 and 6, drop the rest if FPS or memory is tight.
9. **Checkpoint banking.** Whether run currency is kept at lantern posts is OPEN in canon; this plan only places posts.

## 13. Acceptance for the level design (for whoever builds it)

- The route from the mission 1 spawn to the finale can be walked start to finish with no softlock, and every pocket has two reachable openings.
- Every area has its landmark visible from the previous area's last 60 m (checked in a screenshot).
- No area exceeds its enemy budget in the first play; at most 2 enemies attack at once.
- Each area's frame rate is at least 28 FPS at 1080p, with video memory under the budget (the existing check lines).
- No pop-in as stretches load (closed-world pop-in check = 0).
- Screenshots of each area's pocket, landmark and fight are looked at before the area is called done.
