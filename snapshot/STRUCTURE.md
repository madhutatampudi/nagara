# Code and folder structure

## Engine and build

- **Unreal Engine 5.9** (installed build at `D:\UE\UE_5.9`), C++ game module `Nagara` plus Blueprints for content.
  Project file: `Nagara/Nagara.uproject` (`EngineAssociation` 5.9). Ported from 5.8 in December 2026.
- Rendering: Lumen + Nanite, desktop "Maximum" target, scalability presets. Plugins in use include CommonUI.
- Platform: Windows first (dev laptop: Ryzen 7 6800H, RTX 3050 Ti 4 GB, 16 GB RAM).
- Git with Git LFS for Unreal binaries (`.uasset`, `.umap`). Active branch: `ue59`; `main` gets merged PRs.

## Repository layout

| Path | What is there |
|---|---|
| `Nagara/Nagara.uproject` | The Unreal project |
| `Nagara/Source/Nagara/` | Game module root: character, player controller, game mode, hero anim instance, foot lock, playtest log |
| `Nagara/Source/Nagara/Combat/` (41 files) | Combat component, combo data, enemies, enemy coordinator and rules, HUD, Astras, cast poses, combat check, CLI switches, profile save |
| `Nagara/Source/Nagara/World/` (71 files) | Open world: `NagaraMapLayout` (pure layout rules), `NagaraMapGenerator` (terrain, streaming, camps), terrain hills/erosion/trails, worlds, run and story subsystems, encounters, traps, pickups, route goal |
| `Nagara/Source/Nagara/Physics/` (28 files) | Gates, pressure plates, pushable blocks, breakables, physics budget subsystem |
| `Nagara/Source/Nagara/UI/` (42 files) | CommonUI screens: title, pause, gear, moves, settings, death, boon, loading; UI manager |
| `Nagara/Source/Nagara/Tests/` (26 files) | Automation unit tests (`Automation RunTests Nagara`) |
| `Nagara/Source/Nagara/Variant_*` | Engine template code: not edited, extended from `Nagara*` classes |
| `Nagara/Content/Maps/` | `Lvl_Title`, `Lvl_ForestWorldV2` (main open world), `Lvl_Mission1` (story act I), `Lvl_ForestRun` and `Lvl_ForgottenForest` (older), `Test/` arenas |
| `Nagara/Tools/Python/` | Editor scripts that build maps, materials, imports, navmeshes |
| `Nagara/Tools/Blender/` | Blender scripts (rigs, asset prep) |
| `Tools/` | Repo tools: `playtest_summary.py`, `record_clip.ps1` |
| `Docs/` | Design (`Docs/Design/`), art direction, decisions, open checks, engine reference, research |
| `Nagara/Narrative/` | Story bible and kingdom decisions (only APPROVED CANON is fact) |
| `CHANGELOG.md` | Full change log, newest first (every change, with what was verified) |
| `snapshot/` | This review snapshot for Claude Duet |

## Main systems

- **Player:** `ANagaraCharacter` + `ANagaraPlayerController` (input, pause, map, interact, death screen hook,
  playtest log hooks). `UNagaraCombatComponent` holds health, posture, combos, blocking and dodging.
- **Combat rules** are pure functions (namespace `NagaraCombat`), unit tested; enemies use an attack-token
  coordinator (`UNagaraEnemyCoordinatorSubsystem`).
- **World generation:** layout rules (pure) -> terrain (hills, spines, relief, erosion, river) -> trails ->
  sites -> props and foliage -> navmesh. Fixed trail seed per world; `-NagaraSeed=N` reproduces older seeds.
- **Run loop:** `UNagaraRunSubsystem` (game instance): loop, level, seed, carry-over between levels.
- **Story:** `UNagaraStorySubsystem`, checkpoints, story triggers (act I on `Lvl_Mission1`).
- **UI:** CommonUI screen stack via `UNagaraUIManager`; HUD drawn in `ANagaraHUD` (`NagaraHUDArt`).
- **Playtest log:** `UNagaraPlaytestLog` (game instance subsystem) -> `Saved/Playtest/*.jsonl`.

## Commands (Windows; close the editor before building)

```text
Build:        D:\UE\UE_5.9\Engine\Build\BatchFiles\Build.bat NagaraEditor Win64 Development -Project="D:\AI\Game\Nagara\Nagara.uproject" -WaitMutex
Unit tests:   UnrealEditor-Cmd.exe Nagara.uproject "-ExecCmds=Automation RunTests Nagara" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended
Map check:    UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestWorldV2 -game -NagaraMapCheck -NagaraWorld=1 -windowed
Playtest sum: python Tools/playtest_summary.py
```

Scripted checks print `NAGARA_CHECK` lines and write CSVs to `Nagara/Saved/Profiling/`.
