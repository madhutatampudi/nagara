# World 1 Places, Part A: Kit and Models Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build one shared Indian-inspired ruin kit and four hand-made models in Blender (Grand Temple, Raiders' Keep, Moss Cave plus a Waterfall Cave variant, Watchtower), then import them into Unreal with materials and preview shots. The owner approves each model before the next starts.

**Architecture:**
- Each model is built by a Python script in `Nagara/Tools/Blender/`, run in the owner's live Blender 5.2 through the Blender MCP.
- The scripts use the existing `nagara_kit.py` helpers plus a new `poi_kit.py`, which adds block-stacked walls, Indian pillars, arches, domes, stairs and rock shells.
- A checker (`poi_check.py`) measures each built model against a written spec: size, door clearance by raycast, stair walkability by raycast, collision, material slots, triangle and block counts. It runs before and after each build.
- FBX files go to `Downloads/Blender/POI/`. An Unreal Python script imports them into `/Game/World/POI/` with Nanite and role materials. A preview map plus an editor screenshot script give the owner Unreal-lit pictures.
- Part B (world 1 plan landmarks, ground, placement C++, trails, tests) is a separate plan written after this plan's last gate, because it needs the models' real sizes.

**Tech Stack:**
- Blender 5.2.3 (bpy, bmesh, mathutils) via the Blender MCP `execute_blender_code` and `look` tools;
- Unreal 5.8 editor Python (`unreal`);
- PowerShell for the `run_game.ps1` and editor commands.

**Spec:** `Docs/Design/2026-11-29-world1-dungeon-places-design.md` (APPROVED 2026-11-29). Reference research: `Docs/Research/2026-11-29-poi-reference-research.md`. Owner pictures: `Docs/Design/Refs/2026-11-29-places/`.

## Global Constraints

- **Art direction:** dark mythic fantasy with Indian-inspired architecture; near-black and weathered grey stone; gold as the only bright accent; moody overgrown ruins. Emerald is reserved for the player and Astras, red for enemies. The mist is **teal, not emerald**.
- **Gold:** only on keystones, capitals, medallion rims and one band per place.
- **Overgrowth:** on tops, joints and wall bases, never over carvings.
- **Silhouette:** each place reads as one shape against the sky at 300 m.
- **Detail:** big = mass and silhouette; medium = bevels, blocks and trim; small = chips, carvings, vines and rubble. Walls are stacked from separate stone blocks with chipped edges, never one flat box.
- **Scale:**
  - real-world size, hero about 1.8 m; doors 5-7 m tall;
  - stair steps **25 cm high and 50 cm deep**, with landings every **8-12 steps**.
- **Kit convention** (`nagara_kit.py`): metres, +Z up, entrance faces **-X**. The origin is on the ground at the footprint centre, with z = 0 at the main door's threshold.
- **Material slots by role, only these:** `Stone, StoneTrim, Gold, Rock, Wood, Iron, Cloth, Door, Mist`. At most 6 slots per model.
- **Collision:** simple hulls named `UCX_<Model>_NN`: boxes for walls, **a ramp under every stair**; doors block.
- **Tools:**
  - no AI 3D generators and no downloads;
  - Unreal textures come from the 4K stone, rock, moss and roots sets already in the project, one shared set per role;
  - Nanite is on.
- **Names:** all names are **PLACEHOLDER**, not lore.
- **Never read** `.blend`, `.uasset` or `.umap` files, `DerivedDataCache/`, `Intermediate/`, `Binaries/`, or `Saved/`, except the PNG and log outputs this plan writes.
- **Shell:**
  - Unreal and game commands run from PowerShell, not Git Bash.
  - The editor and game must be closed before any C++ build. This plan has no C++.
- **Who does the work:** the controller does the Blender work inline, because there is one live Blender instance. No subagent drives Blender.
- **Owner gates:** stop at every gate until the owner says OK.
- **Commits:** a short imperative subject and a body saying what changed and what was verified, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. No merge or push without asking.

## Review Focus

1. **Stairs that look fine but can't be climbed in Unreal** (a step over 45 cm, or a missing ramp hull). The checker raycasts every stair line (rise ≤ 0.26 m between samples) and requires a `UCX_` ramp under it (Tasks 1-5).
2. **Wrong scale against the hero** (a 3 m "great door", or a 20 m one). The checker raycasts each door opening against the spec's size range, and the preview shots stand a 1.8 m figure at every door (Tasks 1-6).
3. **Blocky or AI look** (walls as single boxes). The checker counts separate block pieces per model (spec minimum), and each render pass is reviewed with game-visual-qa before the owner sees it (Tasks 1-5).
4. **Default checker material in Unreal** (a slot name outside the role list, or more than 6 slots). The checker rejects unknown slots, and the import script logs every slot it mapped and fails on any it could not (Tasks 1-6).
5. **Wrong pivot or facing**, so Part B places the model sunk, floating or backwards. The checker asserts the threshold at z = 0 ± 0.05 m and the door on the -X side (Tasks 1-5).

---

## File Structure

| File | Responsibility |
|---|---|
| `Nagara/Tools/Blender/poi_kit.py` (new) | Kit builders: chipped block, block-stacked wall (straight, broken, corner), battered octagonal bastion, Indian pillar (square base, octagonal shaft, bracket or cushion capital; whole or broken), cusped arch, lintel gate, stair flight with landing and ramp hull, parapet or balustrade, merlon row, chhatri dome, shikhara tier stack, jharokha balcony, carved medallion, great door, sealed door, rubble scatter, rock shell with strata, mist card, mask painter (vertex colour `POI_Mask`: R moss on upward faces and joints, G dirt near the ground, B damage), `ucx_box`, `ucx_ramp`, `export_poi(obj, name)`. |
| `Nagara/Tools/Blender/poi_check.py` (new) | `SPECS` dict and `check(name) -> list[str]` (empty = pass); prints `POI_CHECK <name> PASS` or one `POI_CHECK <name> FAIL <reason>` line per failure. |
| `Nagara/Tools/Blender/poi_render.py` (new) | `render_views(name, out_dir)`: studio scene (low sun, teal-grey sky, ground plane, a 1.8 m figure at each door), EEVEE renders at 1600x900 of front, three_quarter, top and door close-up to `Nagara/Saved/Review/poi/<name>_<view>.png`. |
| `Nagara/Tools/Blender/build_poi_proof.py`, `build_poi_temple.py`, `build_poi_keep.py`, `build_poi_caves.py`, `build_poi_tower.py` (new) | One model each (caves: both variants). Each resets the scene, builds, tags metadata, exports. |
| `Nagara/Tools/Python/poi_import.py` (new) | Unreal: imports `Downloads/Blender/POI/*.fbx` to `/Game/World/POI/<Name>/`, Nanite on, `UCX_` collision, creates role materials and instances, assigns them by slot name, and logs `POI_IMPORT` lines. |
| `Nagara/Tools/Python/poi_preview_map.py` (new) | Builds `/Game/Maps/Test/Lvl_POIPreview`: ground, low sun, sky, teal height fog, every POI mesh in a row 90 m apart, a 1.8 m figure at each door. |
| `Nagara/Tools/Python/poi_shot_editor.py` (new) | Editor tick-driven `HighResShot` views per model (pattern: `hero_shot_editor.py`), writing `Saved/Screenshots/WindowsEditor/poi_*.png`. |

**Model metadata.** Every build script sets these custom properties on the final object; the checker reads them:
- `poi_doors`: a list of `[x, y, z, width, height, recess]`, where x, y, z is the threshold centre in metres;
- `poi_stairs`: a list of `[x0, y0, x1, y1]` stair centrelines, bottom to top;
- `poi_mouth` (caves only): `[x, y, z, width, height, depth]`;
- `poi_footprint`: `[size_x, size_y]` in metres.

## Model specs (the checker's `SPECS`, exact values from the design)

```python
SPECS = {
  "SM_POI_Proof":       dict(size=((5, 9), (2, 5), (4, 8)),   slots={"Stone","StoneTrim","Gold"}, min_blocks=60,  max_tris=300_000, doors=((3.0, 4.5), (4.0, 6.5), 0.4), stairs=1),
  "SM_POI_GrandTemple": dict(size=((45, 70), (25, 48), (34, 50)), slots={"Stone","StoneTrim","Gold","Door"}, min_blocks=600, max_tris=1_500_000, doors=((3.5, 4.5), (6.5, 7.5), 1.5), stairs=1, rise=(11, 13)),
  "SM_POI_RaidersKeep": dict(size=((14, 30), (24, 45), (10, 18)), slots={"Stone","StoneTrim","Gold","Iron","Wood","Door"}, min_blocks=500, max_tris=1_500_000, doors=((3.5, 4.5), (5.5, 6.5), 8.0), stairs=0),
  "SM_POI_MossCave":    dict(size=((12, 30), (14, 30), (9, 18)),  slots={"Rock","Stone","Gold","Mist"}, min_blocks=0,   max_tris=1_500_000, mouth=((7, 9), (5.5, 7), (6, 8)), behind=6.0),
  "SM_POI_WaterfallCave": dict(size=((10, 28), (12, 28), (8, 16)), slots={"Rock","Mist"}, min_blocks=0, max_tris=1_000_000, mouth=((5, 8), (4, 6), (6, 8)), behind=6.0),
  "SM_POI_Watchtower":  dict(size=((7, 11), (7, 11), (14, 18)), slots={"Stone","StoneTrim","Gold","Door","Wood"}, min_blocks=300, max_tris=800_000, doors=((1.6, 2.4), (2.8, 3.6), 0.5), stairs=0),
}
# raider props, separate meshes for Part B: SM_POI_Raider_Barricade, _Banner, _Brazier, _Rack (slots Wood, Iron, Cloth; max_tris 60_000 each; size only)
```

**Field meanings:**
- `size`: (min, max) metres per axis (X depth, Y width, Z height).
- `doors`: (width range, height range, minimum recess).
- `rise`: the total stair rise range.
- `mouth`: (width, height, depth) ranges.
- `behind`: metres the rock shell extends behind the mouth's back wall, so Part B can sink it into the hill.

**Universal checks for every model:**
- the threshold z is within ±0.05 m of 0, and every door x is less than the bounding centre x (faces -X);
- slots are a subset of the model's set and number 6 or fewer;
- the `POI_Mask` colour attribute exists with some R > 0.5;
- every `UCX_` hull is convex;
- no loose vertices.

**Raycast checks:**
- **Door clear:** rays along +X from 2 m in front of the threshold, on a grid inside the opening (inset 0.3 m), first hit at least the recess deep, on a `Door` face. A cave mouth's first hit is at least `depth` deep.
- **Stair walkable:** rays straight down every 0.1 m along each stair centreline. Consecutive surface heights differ by 0.26 m or less; total rise is within `rise`. A `UCX_` hull lies 0.30 m or less below every sample.
- **Blocks:** `min_blocks` counts the mesh's loose islands.

---

### Task 0: Branch and docs

**Files:**
- Commit: `Docs/Design/2026-11-29-world1-dungeon-places-design.md`, `Docs/Design/2026-11-29-world1-places-map.png`, `Docs/Design/Refs/2026-11-29-places/*.jpg`, `Docs/Research/2026-11-29-poi-reference-research.md`, this plan.

- [ ] **Step 1:** `git switch -c world1-places` from `highland-land` (HEAD 801b7be).
- [ ] **Step 2:** Commit the docs: "World 1 places: approved design, map, owner pictures, research, part A plan".

### Task 1: Kit, checker, renderer and proof piece

**Files:**
- Create: `poi_kit.py`, `poi_check.py`, `poi_render.py`, `build_poi_proof.py` (all in `Nagara/Tools/Blender/`).

**Interfaces:**
- Consumes: `nagara_kit.material, box, lathe, prism, arch_outline, finish, export_fbx`.
- Produces:
  - `poi_kit.block_wall(name, length, height, thickness, origin, yaw, broken=0.0, seed=0) -> Object`
  - `pillar(name, height, origin, capital="bracket"|"cushion", broken_at=None, seed=0)`
  - `cusped_arch(name, half_width, spring, rise, depth, origin)`
  - `stair_flight(name, origin, yaw, width, steps, rise=0.25, tread=0.50, landing=0.0) -> (Object, ucx_ramp)`
  - `bastion(name, radius, height, origin, batter=0.08, seed=0)`
  - `chhatri(name, radius, origin, cracked=False)`
  - `shikhara(name, base_half, height, tiers, origin)`
  - `jharokha(name, origin, yaw, collapsed=0.0)`
  - `rock_shell(name, mouth_w, mouth_h, depth, behind, seed)`
  - `mist_card(name, origin, w, h)`
  - `paint_masks(obj)`, `ucx_box(model, idx, mn, mx)`, `export_poi(obj, name)`, which writes the FBX with its `UCX_` children to `D:/AI/Game/Downloads/Blender/POI/<name>.fbx`;
  - `poi_check.check(name) -> list[str]`;
  - `poi_render.render_views(name, out_dir) -> list[str]`.

**Steps:**
- [ ] **Step 1:** Write `poi_check.py` with the `SPECS` and checks above.
- [ ] **Step 2:** Run it in Blender via MCP:
  ```
  import sys, importlib; sys.path.insert(0, r"D:/AI/Game/Nagara/Tools/Blender"); import poi_check; importlib.reload(poi_check); print(poi_check.check("SM_POI_Proof"))
  ```
  Expected: `POI_CHECK SM_POI_Proof FAIL object missing`.
- [ ] **Step 3:** Write `poi_kit.py` and `build_poi_proof.py`. The proof piece is a 7 m block wall section with a cusped arch gateway (gold keystone), one bracket-capital pillar, a 10-step flight with ramp hull, a broken end, rubble and painted masks.
- [ ] **Step 4:** Run the build via MCP. The pattern for every build script, with module reloads:
  ```
  import runpy; runpy.run_path(r"D:/AI/Game/Nagara/Tools/Blender/build_poi_proof.py", run_name="__main__")
  ```
- [ ] **Step 5:** Run the checker. Expected: `POI_CHECK SM_POI_Proof PASS`.
- [ ] **Step 6:** Write `poi_render.py`.
  - Call `render_views("SM_POI_Proof", "D:/AI/Game/Nagara/Saved/Review/poi")`.
  - Shrink with `C:/Users/madhu/.claude/skills/game-map-asset-fixer/scripts/shrink_shots.ps1 -Dir D:/AI/Game/Nagara/Saved/Review/poi -Max 1024`.
  - Review against game-visual-qa and the research's top 10 rules.
  - Fix and rerun at most 3 times. Log what changed each round in `Saved/Review/poi/notes.md`.
- [ ] **Step 7:** Commit: "POI kit: block walls, Indian pillars, arch, stairs with ramp hulls, checker and renderer".

### Task 2: Grand Temple, then GATE A

**Files:**
- Create: `Nagara/Tools/Blender/build_poi_temple.py`.

**Must show:**
- a broad processional stair, 8 m or wider, with a 11-13 m total rise in flights of 8-12 steps with landings; low side walls; weathered stone lion balustrades at the foot (lions only);
- a walled terrace with one central gateway;
- a pillared porch of 6-8 pillars, each capital different, gold only on the capitals;
- a deep-set great door, 3.5-4.5 m wide and 6.5-7.5 m tall, recess 1.5 m or more, with a carved frame, a gold lintel band and a small side postern;
- a curved, tiered shikhara about 25 m above the terrace, with the sanctum intact;
- a broken, root-lifted porch and stair, cracked treads and rubble.

**Steps:**
- [ ] **Step 1:** Run `check("SM_POI_GrandTemple")`. Expected: FAIL, object missing.
- [ ] **Step 2:** Write and run the build script; it exports `SM_POI_GrandTemple.fbx`.
- [ ] **Step 3:** Run the check. Expected: PASS.
- [ ] **Step 4:** Render, shrink and review, at most 3 rounds.
- [ ] **Step 5:** Commit: "POI: Grand Temple model (PLACEHOLDER name)".
- [ ] **Step 6: GATE A.** Show the owner the proof and temple renders: front, three-quarter, top, door with figure. Stop until OK. Owner changes loop back to Step 2.

### Task 3: Raiders' Keep and raider props, then GATE B

**Files:**
- Create: `Nagara/Tools/Blender/build_poi_keep.py`.

**Must show:**
- two octagonal bastions about 12 m tall, wider at the base, with a decorated base band;
- a gate passage 3.5-4.5 m wide and 5.5-6.5 m tall, 8 m or more deep, walkable to a sealed iron-banded `Door` at its back;
- a cusped arch with one gold-rimmed medallion each side;
- a half-collapsed jharokha above the gate, broken merlons, a cracked chhatri on one bastion;
- wall stubs of 10-15 m each side, ending broken, and fallen blocks in front.

**Separate prop meshes:** `SM_POI_Raider_Barricade` (timber, half the gate width), `_Banner` (red `Cloth`), `_Brazier` (`Iron`), `_Rack` (`Wood` and `Iron`).

**Steps:**
- [ ] **Step 1:** Run the check. Expected: FAIL.
- [ ] **Step 2:** Build.
- [ ] **Step 3:** Run the check. Expected: PASS.
- [ ] **Step 4:** Render and review.
- [ ] **Step 5:** Commit: "POI: Raiders' Keep model and raider props (PLACEHOLDER)".
- [ ] **Step 6: GATE B.**

### Task 4: Moss Cave and Waterfall Cave, then GATE C

**Files:**
- Create: `Nagara/Tools/Blender/build_poi_caves.py`.

**Moss Cave must show:**
- a rock overhang with horizontal strata, and a mouth 7-9 m wide and 5.5-7 m tall;
- a walkable alcove 6-8 m deep ending at a dark sealed back with a teal `Mist` card;
- four rock-cut pillars (square base, octagonal shaft, cushion capital with `Gold`) under a lintel, and a carved arched window above the mouth;
- worn steps down;
- the shell extending 6 m or more behind the back wall;
- moss and roots on the overhang lip only;
- a separate `SM_POI_StandingStone` for the approach.

**Waterfall Cave:** the same shell, no pillars, a mouth 5-8 m wide.

**Steps:**
- [ ] **Step 1:** Run the check for both caves. Expected: FAIL.
- [ ] **Step 2:** Build.
- [ ] **Step 3:** Run the check. Expected: PASS for both.
- [ ] **Step 4:** Render and review.
- [ ] **Step 5:** Commit: "POI: Moss Cave and Waterfall Cave models (PLACEHOLDER)".
- [ ] **Step 6: GATE C.**

### Task 5: Watchtower, then GATE D

**Files:**
- Create: `Nagara/Tools/Blender/build_poi_tower.py`.

**Must show:**
- an octagonal tower 14-18 m tall, tapering;
- the top broken open on one side, with the inner stair visible in section;
- a half-fallen jharokha, and one gold band near the top;
- a sealed `Door` at the base, 1.6-2.4 m by 2.8-3.6 m;
- a clean, heavily weathered lower third.

**Steps:**
- [ ] **Step 1:** Run the check. Expected: FAIL.
- [ ] **Step 2:** Build.
- [ ] **Step 3:** Run the check. Expected: PASS.
- [ ] **Step 4:** Render and review.
- [ ] **Step 5:** Commit: "POI: Watchtower model (PLACEHOLDER)".
- [ ] **Step 6: GATE D.**

### Task 6: Unreal import, materials, preview shots, then GATE E

**Files:**
- Create: `Nagara/Tools/Python/poi_import.py`, `poi_preview_map.py`, `poi_shot_editor.py`.
- Create: `Nagara/Content/World/POI/**`, `Nagara/Content/Maps/Test/Lvl_POIPreview.umap`.
- Modify: `CHANGELOG.md`, `Docs/OpenChecks.md`.

**Materials:**
- **Stone:** world-aligned (triplanar) from the existing 4K ruin-stone and granite sets, tinted near-black or weathered grey. A moss blend on upward normals uses the existing mossy textures. `POI_Mask` R adds moss, G dirt, B damage.
- **Rock:** from the rock-pack or cliff sets; the Waterfall Cave uses a wet variant by mesh-name rule.
- **Gold:** worn gold, roughness about 0.35.
- **Wood, Iron, Cloth (red), Door:** dark bronze with gold studs.
- **Mist:** unlit translucent teal with soft edges.

Use the blender-to-ue5-pipeline skill.

**Steps:**
- [ ] **Step 1:** Run the import:
  ```
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/poi_import.py" -unattended -nullrhi
  ```
  Expected:
  - one `POI_IMPORT <asset> nanite=1 collision=<n> slots=<list>` line per mesh, with collision > 0 for every building and cave;
  - no `POI_IMPORT FAIL` line.
- [ ] **Step 2:** Build the preview map with the same command, using `poi_preview_map.py`.
- [ ] **Step 3:** Take the shots:
  ```
  UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_POIPreview "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/poi_shot_editor.py"
  ```
  Copy the shots to `Saved/Review/poi_ue/` and shrink them. Look for default material, stretched textures, too much shine, gold beyond the trims, mist reading as emerald, and figure scale at every door.
- [ ] **Step 4:** `CompileAllBlueprints`: 0 errors.
- [ ] **Step 5:** CHANGELOG entry (what was built and verified, and what was not: no in-world placement yet). OpenChecks row: "Part B owed: place the 6 world 1 places, ground, trails, tests, in-game shots".
- [ ] **Step 6:** Commit: "POI: import to Unreal with role materials, preview map and shots".
- [ ] **Step 7: GATE E.** Show the owner the Unreal preview shots. Then write the Part B plan.

### Task 7: Capture the method as a skill (owner invited it)

- [ ] **Step 1:** Write the `indian-ruin-kit-blender` skill. Contents: the kit rules, `poi_kit` usage, checker pattern, render and review loop, and pitfalls met in Tasks 1-6.
  - Install it in `~/.claude/skills/indian-ruin-kit-blender/`.
  - Copy it to `D:/AI/_Claude-Code/skills/nagara/`.
  - Add a row to `D:/AI/_Claude-Code/SKILLS_INDEX.md`.
- [ ] **Step 2:** Add the new commands and paths to `GAME_NOTES.md`.
