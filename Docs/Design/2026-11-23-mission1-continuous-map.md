# Mission 1 map: one continuous handcrafted route (replaces the five-room layout)

**Date:** 2026-11-23 · **Status:** PROPOSED plan. Owner chose: replace `Lvl_ForgottenForest` (the old file stays in git history), one continuous handcrafted map, the hero spawns, learns combat from an NPC, and goes on to the hub. Names are PLACEHOLDER.

## Owner's added requirements (2026-11-23)
- Hills, cliffs, waterfalls, caves, rich grass and vegetation.
- The hero meets small enemies along the way. Use placeholder models until real ones are provided.

**What the project already has:** the open world (`Lvl_ForestWorldV2`) has hills, cliffs, rivers, rich grass and plants, and the ground materials. It has **no waterfalls and no caves** (the source has no such code). Those two are new work.

**Plan:** build the mission route on the open world's terrain (the material and terrain the owner asked for), not on empty ground. Add waterfalls (a river drop at a cliff) and one or two caves (a hollow cut into a cliff, with a mesh or a placeholder). Enemies: placeholder meshes from Unreal's engine content, until real models arrive.

## Open decisions (owner)
1. **Textures.** Option A: the open world's ground and tree materials (already in the project, no download). Option B: the new Fab items (install by you from the Fab panel). Recommended: A now, B later.
2. **Combat trainer.** Proposed: Torvan, the smith from the NPC list (placeholder). He teaches the first fight at the forge. Confirm or name someone else.

## Route (one map, left to right)
1. **Spawn, the broken gate (ruins).** The hero wakes in the ruins; the first light is visible ahead. Short walk with the approved prompts (move, jump).
2. **The forge yard (trainer).** Torvan (placeholder) at a forge. He teaches the tutorial prompts in the world: attack, block, dodge against a training dummy (the existing tutorial logic, moved to this spot). The prompts stay on screen until each step is done.
3. **The bridge (first fight).** Two raiders at a bridge (placeholder enemies). Uses the existing combat.
4. **The sealed stone gate.** The push-stone puzzle (the stone is pushed onto the plate, which opens the gate). This is the working puzzle from the route check.
5. **The sunken shrine.** One elite with the shrine encounter; the first specialist relic.
6. **The camp (hub).** Maren (placeholder, healer) and the rest of the camp NPCs. Mission 1 ends here.

## Build steps (in order)
1. Create the new map `Lvl_Mission1` from the open world's terrain/material setup (the old generator's terrain is not used for the route).
2. Lay the route with placed points: spawn, forge, bridge, gate, shrine, camp.
3. Move the tutorial actor from `Lvl_ForgottenForest` to the forge; keep the check flag working on the new map.
4. Re-use the existing encounter, puzzle and gate actors at their new positions.
5. Checks on the new map: the route walk (spawn to camp), the tutorial check, the puzzle check, the shrine check. Then the owner plays it.

## Not in this plan
- Story text beyond the placeholder prompts. Story wording needs owner approval.
- Hub screens and camp services (later missions).
- Fab installs (owner's clicks in the Fab panel).
