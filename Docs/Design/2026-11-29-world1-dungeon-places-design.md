# World 1 fixed places: buildings and caves (future dungeon entrances)

**Status:** APPROVED by the owner 2026-11-29 ("ok").
**Builds on:** `2026-11-28-highland-valley-land-design.md`. That design's step 1 (land) is built on `highland-land`. This design widens its step 3 (landmark scenes) from 3 places to 6. Its step 2 (the pine and birch forest, ground cover) is unchanged.
**Map:** `2026-11-29-world1-places-map.png`. **Owner pictures:** `Refs/2026-11-29-places/`. **Research:** `../Research/2026-11-29-poi-reference-research.md`.
Every name below is a **PLACEHOLDER**, not lore.

**Owner change, 2026-11-29 (at gate A):** "there should be one big temple where the player can walk and the rest of them should be ruins the player can enter and do dungeons."
- The **Grand Temple** is no longer a dungeon door. It is one big Hindu temple in the Nagara style (reference: Kandariya Mahadeva, Khajuraho), mostly standing, weathered and overgrown with moss and leafy vines, and the player walks through it. The route runs: stair, terrace and gateway, moulded plinth, open porch with a carved arch, a 7 m doorway standing open, a pillared hall with balcony windows and a corbelled ceiling, a short passage, then the sanctum (empty, with a lotus pedestal and no deity). Above it the porch roof, the hall roof and the curved tower rise like a mountain range.
- The **Keep, Moss Cave, Waterfall Cave and Watchtower** are the ruins the player enters to do dungeons. Their entrances stay walkable; the dungeon interiors come later.
- Owner, same gate: moss and leafy vines on the buildings (role slot `Ivy`).

## 1. Intent (owner, 2026-11-29)

"The caves and buildings should be exactly on the map every run. They are going to be dungeons in the future." The owner also asked:
- 5-6 such places in every world;
- I choose where they fit and make the models myself in Blender, using the owner's pictures for the look;
- only enemy spawns and the other small things change between runs;
- "think as a senior game map designer, look at other games, make it beautiful and fitting the tone of the world."

**Why:** the owner finds today's world 1 bare and AI-made. Their pictures show what is missing:
- grass, flowers and ferns instead of dirt under the trees;
- big, overgrown, believable buildings instead of grey box pillars;
- a cave mouth that pulls you in.

Fixed places give the world landmarks the player learns and returns to. Each one is a future dungeon door.

## 2. Goals, non-goals, anti-goals

**Goals**
- World 1 has 6 fixed places on the same spot every run, each one visible from its approach.
- A trail always leads to each place, each one shows on the Tab map, and each one is reached in the NavReach check.
- Four new hand-made models: Grand Temple, Raiders' Keep, Moss Cave (plus a waterfall cave variant of it), and a new Watchtower. They are built from one shared kit of pieces so they look like one world.
- The new models look rich up close and read clearly from 300 m.

**Non-goals (this design)**
- Dungeon interiors: the doors stay sealed and the cave mouths stay dark.
- Worlds 2-5. They get their own 5-6 places when their turn comes, using the same kit and the same system.
- The world-wide forest and ground cover (step 2 of the land design). Only the ground around each place is dressed here.
- Re-skinning the seed-placed ruins and camps with the new kit. It is cheap later, but it touches worlds 2-5.

**Anti-goals (a failure even if it "works")**
- Blocky, flat-walled, or AI-looking models. A Gothic European castle look: the game's approved art direction is Indian-inspired.
- Places crowded into one corner, or a place blocking the main trail.
- Floating or sunk models, stairs the hero cannot climb, or doors you can walk through.
- Frame rate under 28 near a place (the cap is 30).
- Any change to worlds 2-5 or story mode.

## 3. Constraints

- **Art direction** (`Docs/ArtDirection.md`, approved):
  - dark mythic fantasy with Indian-inspired architecture;
  - near-black and weathered grey stone, gold as the only bright accent, moody overgrown ruins;
  - emerald is reserved for the player and Astras, and red for enemies.
- **Tone** (owner, 2026-11-16): teal-green fog, low sun, light shafts, and places that feel like pockets inside the forest.
- **Tools:**
  - models are made in Blender 5.2 through the Blender MCP, by scripts saved in the repo;
  - no AI 3D generators (they are switched off, cost credits and make lumpy meshes);
  - no downloads. Textures come from the 4K stone, moss, cliff and roots sets already in the project.
- **Budget:** PC uses Nanite and Lumen. Landmark textures are 4K (owner, 2026-11-28). Every place must hold 28+ FPS in its own check.
- **Project rules:**
  - rules stay pure functions;
  - tunables are named, with their units;
  - `Plan.OthersUnchanged` stays green and its checksums are NOT re-recorded;
  - nothing claims to work until it is seen in the running game.

## 4. Approaches considered

**Making the models**
- **A. Hand-built kit in Blender by script (CHOSEN).** Every wall is stacked from separate stone blocks with chipped edges, not one flat box. A shared kit (blocks, walls, arches, pillars, stairs, domes, tower tiers) builds all four models.
  - For: free and offline; walkable stairs, working collision and a clean door can be designed in from the start; the same kit serves worlds 2-5.
  - Cost: the most work, and quality depends on the craft. The owner reviews renders of each model before it goes into the game.
- **B. AI generators in Blender MCP (Tripo, Hunyuan, Hyper3D, Meshy).** Rejected:
  - they cost credits and run online;
  - each makes one lumpy mesh with baked low-res texture, where stairs and doors don't work;
  - they look AI-made, which is the owner's complaint.
- **C. Downloaded building packs.** Rejected: they need the owner's OK and a licence check, and most are European or Asian generic and clash with the art direction.

**Choosing the spots**
- **A. Hand-picked in world 1's plan (CHOSEN),** the same way the waterfall, tower and circle are placed. The plan already gives landmarks fixed positions, trail ends, keep-clear, Tab-map rings and NavReach.
- **B. A rule that picks spots once per world from a fixed number.** Less work per world, but less control. Not needed for one world.

## 5. The six places

Positions are map fractions (X 0..1 west to east, Y -0.5..0.5 north to south, as in `NagaraWorldPlans.cpp`). The map is 1800 m by 1200 m. The places spread along the journey from start (west) to goal (east) and are at least 140 m apart.

| # | Place | Spot | Faces toward | Ground | Status |
|---|---|---|---|---|---|
| 1 | Raiders' Keep (ruined fort gate) | (0.20, 0.24) | north, the valley | a level terrace backed against the south rim | NEW |
| 2 | Stone Circle (shrine) | (0.27, 0.185) | - | hilltop (exists) | approved, unchanged |
| 3 | Watchtower | (0.435, -0.207) | south | knoll (exists) | approved; new model |
| 4 | Moss Cave (rock-cut cave) | (0.49, 0.13) | north-west, the river crossing | a rock face of 10 m or more cut into ridge 2's west flank | NEW |
| 5 | Grand Temple (walkable, not a dungeon) | (0.72, -0.16) | south, toward the waterfall | a terrace on ridge 3's crest, with the stair down its south face | NEW |
| 6 | Waterfall Cave | (0.682, 0.137) | south | pool and gorge (exist) | approved; cave mouth added beside the falls |

**Why these spots**
- The owner's four pictures were all taken within 150 m of the stone circle hill (marked on the map). Putting all the places there would leave the east empty. So:
  - the Keep stays at the owner's raider-ruin pictures (1 and 2);
  - the cave moves to the tallest ridge, mid-journey. Picture 4 stood at the circle hill's north foot. If the owner wants it there instead, it can go there: a cave under the shrine hill is a good story beat.
- The temple takes the east's highest ground, so it is the landmark you walk toward late in the run.

**What each place is for**
- Four of the places are future dungeon doors (Keep, Moss Cave, Waterfall Cave, Watchtower). The Grand Temple is walked through; the Stone Circle is a shrine.
- Missions stay as approved: tower = bounty, circle = shrine trial, waterfall = cave mission.
- The new three host seeded enemies (the Keep always has raiders) and loot, which vary per run, until their dungeons exist.

## 6. The look (from the owner's pictures and the research)

Shared rules, from the research's top 10:
- **Silhouette:** each place reads as one shape against the sky at 300 m.
- **Gold:** only on keystones, capitals, medallion rims and one band per place.
- **Overgrowth:** on tops, joints and wall bases, never over carvings.
- **Stairs:** have landings every 8-12 steps, cracked treads and rubble.
- **Proof first:** one proof piece before the full kit (the Skyrim kit method).
- **Detail ratio:** big = mass and silhouette; medium = bevels, blocks and trim; small = chips, carvings, vines and rubble.

- **1. Raiders' Keep** (owner picture 2, in Rajput fort form):
  - a tall, narrow gate passage between two heavy octagonal bastions that are wider at the base;
  - a cusped arch with one carved medallion each side, and a half-collapsed jharokha balcony above;
  - broken merlons and a cracked chhatri dome on one bastion;
  - wall stubs running back into the rim, and fallen blocks in front;
  - the raiders' marks: a timber barricade across half the gate, red cloth banners, braziers and a weapon rack;
  - the dungeon door is a sealed iron-banded door at the back of the gate passage.
- **2. Stone Circle:** unchanged now. Step 3 of the land design dresses it.
- **3. Watchtower:**
  - an octagonal tower about 16 m tall, tapering as it rises;
  - the top is broken open on one side so the inner stair shows in section;
  - a half-fallen jharokha, roots gripping the upper courses, and one gold band near the top;
  - a sealed door at the base.
- **4. Moss Cave** (owner picture 4, in rock-cut form):
  - a rock overhang with horizontal strata;
  - inside the mouth, four rock-cut pillars (square base, octagonal shaft, cushion capital with gold) under a lintel, and an arched window carved above;
  - moss and roots hanging from the overhang lip;
  - a standing stone at the approach, as in the owner's picture;
  - worn steps down into the dark;
  - teal mist with a soft teal light coming from inside (teal, not emerald).
- **5. Grand Temple** (owner picture 3, in Indian temple form):
  - a broad processional stair (about 12 m rise, landings, low side walls, weathered stone lion balustrades at the foot) up to a walled terrace;
  - a pillared porch, each capital different, then a huge deep-set door (about 7 m) with a carved frame, a gold-trimmed lintel and a small side door;
  - above it all, a curved, tiered shikhara tower about 25 m tall: the landmark seen from across the east valley;
  - the sanctum stays intact (it "still stands"); the porch and stair are broken and root-lifted.
- **6. Waterfall Cave:** the Moss Cave kit dressed wet, with dark wet rock and no pillars, beside the falls and reached from the pool's south shore.

The pictures' other lessons for all places: ivy and roots, grass and ferns at the bases, broken blocks lying where they fell, and light shafts.

## 7. How it gets built

**Models (Blender, by script, saved in `Nagara/Tools/Blender/poi_*.py`)**
- **Kit:**
  - stone blocks in 6 or more variants with bevels and chips, and walls stacked from them (straight, broken, corner);
  - a battered bastion segment, a cusped arch and a lintel gate;
  - a pillar, whole and broken;
  - a stair flight with landing, parapet and balustrade, and merlons;
  - a chhatri dome, shikhara tiers and a jharokha;
  - a carved medallion, a great door and a sealed door;
  - rubble and fallen blocks, rock overhang shells with strata, and rock-cut pillars;
  - raider props: barricade, banner, brazier and rack.
- **Sizes:** real-world scale (hero about 1.8 m). Doors are 5-7 m tall. Stair steps are 25 cm high and 50 cm deep, below the hero's step height.
- **Material slots named by role:** Stone, StoneTrim, Gold, Rock, Wood, Iron, Cloth, Door, Mist. This follows the existing `phase5_blender_assets.py` pipeline.
- **Collision:** simple hulls exported with the mesh (`UCX_`): boxes for walls, and a ramp under every stair, so stairs are walkable and doors block.
- **Export:** FBX to `Downloads/Blender/POI/`.
- **Owner gate per model:** renders from front, three-quarter, top and a close-up, shrunk.

**Unreal**
- An import script puts the models in `/Game/World/POI/`, with Nanite on.
- **Materials:**
  - **Stone:** world-projected (no UV stretch), from the existing 4K granite, rock and ruin-stone sets, darkened to near-black or weathered grey. Moss blends in on upward faces, and vertex colour adds extra moss, dirt and damage.
  - **Gold:** worn gold, used only on Gold slots.
  - **Wood, iron and red cloth:** for the raiders.
  - **Mist:** a soft translucent card with a teal point light.

**World 1 plan and placement (C++, task by task with a builder and reviewer, as before)**
- **Landmarks:** add `RaidersKeep`, `MossCave` and `GrandTemple` to `ENagaraLandmarkId`, with Spot, Approach and footprint in `MakeWorld1Plan`. The building faces from its Spot toward its Approach, so no new field is needed.
- **Ground:**
  - a level terrace for building footprints (level within a set tolerance, blended into the slope around it);
  - a rock face of a set height for cave mouths, so the model's back sits into the land without gaps;
  - both are new landform kinds or flags on the existing kinds; the builder chooses.
- **Placement code:** places each model and its dressing (rubble, foliage, banners, braziers, mist and light) for every plan landmark, in world 1 only.
- **Trails:**
  - every landmark is a forced trail end (this already works).
  - Raise world 1's trail-end budget so the camp branches don't drop from 9 to 6. The three existing landmarks already took three branches; this was finding M2 at the last gate.
- **Unchanged rules that now cover 6 places:** sites, regions and bumps keep clear of every landmark, and Tab-map rings and NavReach cover all six.

**Builder rules (my calls, settled after the builder check)**
- **Land fit:**
  - world 1's ground is shaped to fit each place;
  - the new ground changes world 1's heights only inside each place's footprint and its blend band;
  - if a spot still cannot fit, it may move up to 40 m, keeping the 140 m spacing;
  - worlds 2-5 are untouched.
- **How far you can walk in:**
  - each cave mouth is a shallow walkable alcove, 6-8 m deep, ending at a dark sealed back with the mist;
  - the Keep's gate passage, and the Temple's stair, terrace and porch, are walkable up to their sealed doors;
  - ramparts, the tower top and the shikhara cannot be reached (blocking collision);
  - NavReach targets stand just outside each door or mouth.
- **Enemies:**
  - each new place gets seeded spawn spots in a ring in front of it, outside the footprint, using the existing camp and encounter spawning anchored to the landmark;
  - the Keep always gets a raider group, and the cave and temple get one by chance;
  - positions and counts change per run.
- **Budgets:**
  - one shared 4K texture set per material role (stone, rock, gold, wood, cloth) for all four models;
  - Nanite on, and at most 6 material slots per model;
  - the six places are not culled by stretch streaming, so their silhouettes read from afar;
  - the FPS stage is the final judge.
- **Owner gates:** work stops at every gate in section 9 until the owner says OK (the owner's standing rule).
- **Watchtower:** a drop-in at the same Spot and footprint. The old `SM_Watchtower` stays, because the seed-placed elite camps use it.
- **Waterfall Cave:** cut into the gorge's south wall beside the falls, reached from the pool's south shore without swimming. The exact spot comes from the land survey.

## 8. How we know it's done

- Each model's Blender renders are approved by the owner.
- **Unit tests** (`-Tests Nagara.World`, all pass):
  - `Plan.LandmarkTrails` over trail seeds 1-50 with 6 landmarks;
  - `Plan.LandmarkSurvey` over 200 seeds: 0 fail;
  - a new `Plan.PlacesFit` test: each footprint is level, each cave face is tall enough, no place is in water or outside the outline, places are at least 140 m apart, and each place is at least a set distance from the trunk trail;
  - `OthersUnchanged` is green.
- **World 1 MapCheck** at the pinned seed and two others:
  - all stages pass and NavReach reaches all 6;
  - the FPS stage holds 28+ with a stop at each place.
- **Ground shots** of every place (NagaraShot), looked at:
  - nothing floats or is sunk;
  - stairs are climbed in game;
  - doors block.
- Blueprints compile, a full `-Tests Nagara` run passes, and CHANGELOG and OpenChecks are updated.
- An owner gate with the shots and the Tab map.

## 9. Order of work (owner sees each step)

1. Kit proof piece, then the Grand Temple in Blender. **Gate:** renders.
2. Raiders' Keep. **Gate.**
3. Moss Cave and the Waterfall Cave variant. **Gate.**
4. Watchtower. **Gate.**
5. Import into Unreal with materials, and preview shots. **Gate.**
6. World 1 plan, ground, placement, trails, Tab map and tests, checked in game. **Gate:** shots of all 6 places.

Step 2 of the land design (the forest and grass everywhere) follows. Its open questions stay open: the ring pattern, closed-ness, and fog-gated rings.

## 10. Calls I made (owner can overrule)

- **Positions:** as on the map. The cave is on ridge 2 rather than at picture 4.
- **Look:** the owner's Gothic pictures are translated into Indian-inspired forms, keeping their composition and mood.
- **Waterfall cave:** a cave mouth beside the falls, reusing the cave kit.
- **Watchtower:** gets a new model, since the old one looks like a toy.
- **Doors:** sealed for now, with no interaction.
- **Mist:** teal, not emerald, because emerald is reserved for the player.

## 11. Left to the builder

- Exact piece counts, block variants and how ornament is split between geometry and normal maps.
- How the terrace and rock-face ground are coded (new kinds or flags).
- The exact trail-end budget number, and the minimum distance from the trunk trail.
- Material graph details.
