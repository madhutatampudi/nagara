# NAGARA — Antigravity → Claude Code Handoff
_Generated: 2026-11-27 (Antigravity session, Pass 3 + Dev Pin HUD + Graphify)_

---

## 1. Project Identity

| Item | Value |
|---|---|
| Game | NAGARA: The Forgotten Yuga — single-player offline third-person action roguelite (Indian mythology theme) |
| Engine | Unreal Engine 5.9 at `D:\UE\UE_5.9` |
| Project | `D:\AI\Game\Nagara\Nagara.uproject` |
| Docs root | `D:\AI\Game\` (NOT `D:\AI\Game\Nagara\`) |
| Language | C++ primary; Blueprints for content; Python for editor automation |
| Platform | PC first (Windows), Android/iOS later |
| Services | Offline only — no paid, online or backend services |

---

## 2. Authority Files — Read These First Every Session

| File | Purpose |
|---|---|
| `D:\AI\Game\Nagara\NAGARA_Claude_Code_Project_Brief.md` | Owner rules + phase plan. **Authority on process.** |
| `D:\AI\Game\CHANGELOG.md` | All verified changes, newest first. **Add an entry every session.** |
| `D:\AI\Game\Docs\OpenChecks.md` | Every check owed. **Read each session, run what is owed.** |
| `D:\AI\Game\Nagara\Nagara\Narrative\NAGARA_Master_Story_Bible_Claude_Code.md` | Story canon — only APPROVED CANON is fact |
| `D:\AI\Game\Nagara\PHASE_A_KINGDOM_DECISIONS.md` | Phase A decisions |
| `D:\AI\Game\Nagara\graphify-out\graph.html` | Codebase knowledge graph (open in browser) |

---

## 3. Build Commands (PowerShell only — Git Bash rewrites `/Game/...` paths)

```powershell
# Build (editor must be closed)
D:\UE\UE_5.9\Engine\Build\BatchFiles\Build.bat NagaraEditor Win64 Development -Project="D:\AI\Game\Nagara\Nagara.uproject" -WaitMutex

# Unit tests
UnrealEditor-Cmd.exe Nagara.uproject "-ExecCmds=Automation RunTests Nagara" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended

# Blueprints compile
UnrealEditor-Cmd.exe Nagara.uproject -run=CompileAllBlueprints -unattended -nullrhi

# Map check (Lvl_ForestWorldV2, ~2.5 min)
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestWorldV2 -game -NagaraMapCheck -windowed

# Story check
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_Mission1 -game -NagaraStoryCheck -windowed

# Route check
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForgottenForest -game -NagaraRouteCheck -windowed

# Combat check
UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_CombatArena -game -NagaraCombatCheck -windowed

# Screenshots (use shrink_shots.ps1 after, max 1024px)
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestWorldV2 -game -NagaraShot -windowed

# Shortcuts
Nagara/Tools/build_and_test.ps1 [-Tests Nagara]
Nagara/Tools/run_game.ps1 -Script|-Nav|-Check ...
```

Performance budget: `BuildWorldV2 < 5000 ms`, `>= 28 FPS`, peak VRAM `<= 3.1 GB`.

---

## 4. What Was Done This Session (2026-11-27, Antigravity)

### 4A. Graphify Knowledge Graph — COMPLETE ✅

- Ran incremental update on `D:\AI\Game\Nagara\graphify-out\` detecting 150 new files (118 code, 13 docs, 19 images)
- AST extraction: 3,459 nodes, 7,329 edges
- Doc extraction: 2 subagent chunks → 84 nodes, 92 edges combined
- Merged graph: **9,632 nodes, 18,016 edges** (318 new, 58 removed vs prior graph)
- Cluster analysis: 403 communities, avg cohesion 0.285
- **Top god nodes:** `int32` (447 edges), `UNagaraCombatComponent` (324), `ANagaraMapGenerator` (246), `ANagaraCharacter` (212)
- Exported: `graphify-out/graph.json` (11.2 MB), `graphify-out/graph.html` (9.8 MB)
- Manifest updated; all temp sidecar files cleaned

### 4B. Fab Library & Marketplace Audit — COMPLETE ✅

Confirmed ownership and UE 5.8 compatibility via browser:

| Asset | Status | Notes |
|---|---|---|
| MotionLLM Assistant (Yuri Vieira) | OWNED, UE 5.8 | Text-to-animation via MotionLLM Cloud; baked AnimSequences are native `.uasset`; **requires internet + cloud credits** for authoring |
| Handy Action Base (GenmStudio) | OWNED, UE 5.4–5.8 | Modular movement/combat/AI component; download via Fab Launcher |
| Bitpart Medieval Archetypes | OWNED, UE 5.8 | 6 NPC archetypes; requires Bitpart SDK plugin |
| Event Driven State Tree AI Spawner | OWNED, UE 5.7–5.8 | AI spawning via State Tree |
| MetaHuman Crowd Sample | OWNED, UE 5.8–5.9 | Crowd simulation |
| AnimGen Example | OWNED, UE 5.8 | ML-trained in-editor animation controllers |
| RIGIPO AI Text to Animation FREE | OWNED, UE 5.6–5.8 | 38 AnimSequences on SK_Mannequin |
| Biomes in a Box PCG | OWNED, UE 5.4/5.6 | PCG biome generation |
| NVIDIA DLSS 4.5 | NOT on Fab | Must fetch from `https://developer.nvidia.com/dlss/unreal-engine-4.26-plugin` — **ask owner before downloading** |

**None of these have been downloaded or integrated yet — awaiting owner approval for each.**

### 4C. Developer Location & Surface Debug HUD — BUILT AND COMPILED ✅

This was the **#1 priority** ("before doing anything else") per explicit owner instruction.

#### Files Changed

| File | Change |
|---|---|
| `Nagara/Source/Nagara/World/NagaraTerrainActor.h` | Added `SampleSurfaceMasks(const FVector& World, float& OutRock, float& OutDirt, float& OutWet) const;` public getter |
| `Nagara/Source/Nagara/World/NagaraTerrainActor.cpp` | Implemented `SampleSurfaceMasks()` using bilinear interpolation over `RockMask`/`DirtMask`/`WetMask` arrays |
| `Nagara/Source/Nagara/Combat/NagaraHUD.h` | Added `DrawDevInspectPanel()` declaration; added private members `bDevPinToggledOff`, `bDevPinDrawn`, `LastDevPinLogTime` |
| `Nagara/Source/Nagara/Combat/NagaraHUD.cpp` | Full `DrawDevInspectPanel()` implementation (see below) |

#### HUD Panel Specification

The dev panel appears **top-right, below the minimap** (`Y=316` when minimap present, `Y=108` otherwise; `PanelH=122`). It is hidden during automated checks (`NagaraCLI::IsAutomatedCheck()`).

**4-row layout:**
1. **Header:** `PIN:V2:X,Y,Z` (map code), Yaw/Pitch, Seed, Level name
2. **LOC:** XYZ world position in cm, biome/zone/chunk name
3. **FOOT:** Ground surface mask percentages (Rock%/Dirt%/Wet%/Grass%), slope degrees, water depth
4. **AIM:** Aim-trace distance (250m), hit mesh name, material name, primary texture name

**Controls:**
- `[F8]` — toggle panel on/off
- `[F9]` — bookmark current location → `UE_LOG(LogNagaraDevPin, Log, ...)`
- `CVarDevPin` (`nagara.HUD.DevPin`, default `-1`: auto-on in live play, auto-off in automated checks)

**Center crosshair:** 4 small gold ticks at screen center edges (65% alpha).

#### Build Result

```
Build.bat NagaraEditor Win64 Development → Result: Succeeded (10.99 s, 0 errors)
CompileAllBlueprints → 0 errors, 0 warnings, 0 blueprints that failed to load
```

Build error encountered and fixed: C4458 `declaration hides class member` — local vars `S`/`W`/`R`/`D` renamed to `Site`/`MaskR`/`MaskD`/`MaskW` to avoid shadowing `ANagaraHUD::S` (scale) and `ANagaraHUD::W` (canvas width).

**NOT yet verified visually** — no `-NagaraShot` screenshot of the HUD panel taken. This is C60 (see below).

---

## 5. What Is Still Owed

### 5A. C59 — Pass 3 Final Verification Suite (from prior session)

These checks were deferred when the owner called a safe stop. Run them on the current binary:

```powershell
# 1. CompileAllBlueprints
UnrealEditor-Cmd.exe Nagara.uproject -run=CompileAllBlueprints -unattended -nullrhi

# 2. Focused unit suite
UnrealEditor-Cmd.exe Nagara.uproject "-ExecCmds=Automation RunTests Nagara.Combat+Nagara.Astra+Nagara.Movement+Nagara.Physics+Nagara.Settings+Nagara.Story+Nagara.World.Biome+Nagara.World.Terrain.Determinism+Nagara.World.Terrain.Slope" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended

# 3. MapCheck L1 Seed 7
powershell Tools\run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck -Extra "-NagaraSeed=7"

# 4. MapCheck L3 Seed 7
powershell Tools\run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck -Extra "-NagaraSeed=7 -NagaraLevel=3"

# 5. StoryCheck, RouteCheck, CombatCheck
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_Mission1 -game -NagaraStoryCheck -windowed
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForgottenForest -game -NagaraRouteCheck -windowed
UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_CombatArena -game -NagaraCombatCheck -windowed

# 6. Play.bat smoke boot
Tools\Play.bat 7
```

Budgets: `BuildWorldV2 < 5000 ms`, `>= 28 FPS`, VRAM `<= 3.1 GB`.

### 5B. C60 — Dev Pin HUD Visual Verification (new this session)

Take a `-NagaraShot` on `Lvl_ForestWorldV2`, shrink to 1024px, check that:
- Top-right panel is visible below the minimap
- PIN code, LOC, FOOT, AIM rows are readable
- Center crosshair ticks present
- Panel does NOT appear during automated checks (`-NagaraMapCheck`)

```powershell
UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestWorldV2 -game -NagaraShot -windowed
# Then: shrink_shots.ps1; dispatch visual-scout
```

### 5C. Major Features — NOT Started (need owner approval before starting each)

**Priority order specified by owner:**

#### Priority 1: Start Menu + Persistent Loading Screen
- `Config/DefaultEngine.ini` already has `GameDefaultMap=/Game/Maps/Lvl_Title` — engine launches correctly from normal launch
- **Problem:** `Tools/Play.bat` explicitly passes `/Game/Maps/Lvl_ForestWorldV2` directly, bypassing `Lvl_Title`
- **Fix needed:** Remove explicit map override from `Play.bat` OR add `-StartMenu` flag
- **Texture pop-in root cause:** `NagaraModeScreen.cpp` line ~184 calls `UI->ClearAll(true)` **before** `OpenLevel()` with no streaming/PSO settle wait
- **Fix needed:** Add `UGameViewportClient` persistent Slate overlay spanning `OpenLevel()` → `ANagaraMapGenerator` build completion → streaming settle before hiding

#### Priority 2: DLSS / AAA Graphics
- No NVIDIA DLSS plugin in `D:\UE\UE_5.8\Engine\Plugins\Marketplace` or `Nagara/Plugins/`
- **Must ask owner:** "Download NVIDIA DLSS plugin from `https://developer.nvidia.com/dlss/unreal-engine-4.26-plugin`?"
- If approved: install to `Nagara/Plugins/DLSS/`, enable in `.uproject`, wire `UNagaraGameUserSettings` DLSS quality modes (Quality/Balanced/Performance/UltraPerformance + DLAA), fallback to UE TSR
- Skill: `nvidia-dlss-upscaling` in `C:\Users\madhu\.gemini\config\plugins\migrated-settings\skills\`

#### Priority 3: Organic Map Generation Redesign
- **Current state (seen in screenshots, 2026-11-27):** Canyon walls are smooth box-geometry, no detail rocks scattered on ground, minimal vegetation variety — looks machine-placed.
- **Target (reference images sent by owner):** Jagged layered rock formations, boulders scattered on trail floor, trees growing from cliff ledges, rich ground cover.
- **Functions to change:** `NagaraTerrainActor.cpp` → `ScatterSlopeCliffsAndBoulders()` and `AddMountainPassDressing()` in `NagaraMapGenerator.cpp`
- **Approach:** Replace straight-line/grid rock placement with Poisson disk or noise-scattered groups; blend rock formations into terrain using `DirtMask` feathering; sculpt mountain ridgelines by pushing `RegionHeightMax` variance per region cluster
- **Available assets:** Electric Dreams `SM_ED_QuarryCliff_01/02`, `SM_ED_MossyBoulder_01/03`, `SM_ED_MossyRock_01/02`, `SM_ED_SmallStonesPack_01` — all closed-3D, already imported

#### Priority 4: Fab Tool Integration (all owned, no downloads approved yet)
- `MotionLLM Assistant` — requires internet/cloud; ask owner if credits are acceptable
- `Handy Action Base` — download via Fab Launcher; integrate modular movement component  
- Bitpart Medieval Archetypes, AnimGen, RIGIPO, etc. — download via Fab Launcher

---

## 6. Workflow Used This Session

### Graphify Pipeline
1. `detect_incremental` → list new files
2. Part A: AST extraction via `graphify.extract.from_ast()` on all code files
3. Part B: Semantic cache check → doc extraction subagents for uncached doc files (2 subagents, parallelized)
4. `save_semantic_cache` → update `.graphify_semantic_cache.json`
5. `backup_graph` + `build_merge(ast, chunks)` + `cluster()` + `export()`
6. Clean temp sidecars

### Fab Audit
- Browser subagent visited `https://www.fab.com` logged in as owner
- Searched each named asset, confirmed ownership/compatibility
- Recorded results without downloading anything

### HUD Implementation
1. Read all relevant headers + `.cpp` files for `ANagaraHUD`, `ANagaraTerrain`, `NagaraCLI`
2. Identified private member name conflicts (`S`, `W`, `H` on `ANagaraHUD`)
3. Added `SampleSurfaceMasks()` to terrain class
4. Implemented full `DrawDevInspectPanel()` with line traces, PIN codes, terrain mask sampling
5. Build → fix C4458 naming conflicts → rebuild clean

---

## 7. Key Architecture Notes

### HUD Private Members (DO NOT shadow these)
```cpp
// ANagaraHUD (NagaraHUD.h ~line 68-69)
float S = 1.f;      // scale
float W = 1920.f;   // canvas width
float H = 1080.f;   // canvas height
```
Any local variable named `S`, `W`, or `H` inside `ANagaraHUD` methods will get C4458.

### Minimap Layout
```
RX = W - 56.f        // minimap right edge
MY = 108.f           // minimap top Y
MapH = 153.f         // minimap height
SeedLabel at MY + MapH + 36.f = 297.f
DevPin panel at 316.f (19px below seed label)
Moves panel at 448.f when DevPin active, 300.f otherwise
```

### Terrain APIs
```cpp
// Free functions in NagaraTerrain.h namespace
NagaraTerrain::RegionAt(world_pos)         // FNagaraRegion
NagaraTerrain::SlopeDegAt(world_pos)       // float degrees
NagaraTerrain::SampleWaterDepth(world_pos) // float cm

// ANagaraTerrain instance methods
terrain->ToLocal(world_pos)
terrain->ToWorld(local_pos)
terrain->SampleSurfaceMasks(world_pos, OutRock, OutDirt, OutWet) // NEW this session
```

### Launch / Start Menu
```ini
# Config/DefaultEngine.ini (correct — launches to Title)
GameDefaultMap=/Game/Maps/Lvl_Title.Lvl_Title
```
```bat
# Tools/Play.bat (WRONG — bypasses Title, goes straight to game)
# Line passes /Game/Maps/Lvl_ForestWorldV2 explicitly
```

---

## 8. Source Layout

```
Nagara/Source/Nagara/
├── Combat/         NagaraHUD.h/.cpp (Dev Pin HUD here), NagaraCombatComponent, combo data
├── World/          NagaraTerrainActor (SampleSurfaceMasks), NagaraMapGenerator, NagaraBiome
├── Physics/        Gates, pressure plates, breakables
├── Tests/          Automation tests
├── UI/             NagaraModeScreen (loading screen root)

Nagara/Tools/Python/    Editor scripts (fab_import_world.py, fab_update_maps.py, etc.)
Nagara/Content/Maps/    Lvl_ForestWorldV2 (open procedural), Lvl_Mission1 (story), Lvl_ForgottenForest
D:\AI\Game\Docs\        OpenChecks.md, Design specs, EngineReference/
D:\AI\Game\CHANGELOG.md
```

---

## 9. Rules That Always Apply

1. **Inspect before modifying.** Work one approved phase at a time.
2. **Ask before:** destructive changes, plugin changes, project-wide settings changes, moving between phases, any download.
3. **Never claim something works without testing it in the running game.** Report failures plainly.
4. **Build must be clean** before claiming done — always check exit code.
5. **Update `CHANGELOG.md` and `Docs/OpenChecks.md`** every session.
6. **Never read binary files:** `.uasset`, `.umap`, `.blend`, `DerivedDataCache/`, `Intermediate/`, `Binaries/`.
7. **Data before images** — run audit scripts first; shrink images to 1024px; max 6 per pass; prefer `visual-scout` subagent.
8. **PowerShell only** for running scripts — Git Bash rewrites `/Game/...` paths.
9. **Creative respect:** original universe, no real deities as characters, no retold epics. Story decisions belong to the owner.
10. **Biome names** (`Highland`, `Wetlands`, `Riverlands`, `Deepwood`) are PLACEHOLDER labels per `NagaraBiome.h:3-4`.

---

## 10. Dev Pin HUD — How to Communicate with Screenshots

**The Dev Pin HUD is the communication protocol.** When the owner shares a screenshot:
- Look at the top-right panel
- The **PIN code** (`V2:X,Y,Z` format) tells you exactly where on the map the player is standing
- The **AIM row** tells you which mesh/material the player is looking at
- The **FOOT row** tells you the terrain surface type under the player

This eliminates ambiguity about "which rock", "which wall", "where on the map". Always ask the owner to share screenshots with the Dev Pin panel visible.

---

_End of handoff. Next Claude Code session should start by running C59, then C60, then ask owner which major feature to begin (Priority 1–4 above)._
