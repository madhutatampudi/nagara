---
name: nagara-ue5-workflow
description: >-
  Use when building Nagara C++ code, running Unreal Engine 5.9 automation tests, running headless editor Python scripts, baking navmeshes, or running Nagara map and hero QA checks.
---

# Nagara UE 5.9 Build, Script, and QA Workflow

Project: **NAGARA: The Forgotten Yuga** (`Nagara.uproject`), Unreal Engine 5.9 (`D:\UE\UE_5.9`), targeting `Windows` and `Android`.
Key enabled plugins: `CommonUI`, `StateTree`, `GameplayStateTree`, `GeometryCollectionPlugin`, `Fracture`, `ModelingToolsEditorMode`, `PythonScriptPlugin`, `ModelContextProtocol`.

## Build & Automation Tests (`Tools/build_and_test.ps1`)

Close the Unreal Editor and running game before building `NagaraEditor`.

- Build only:
  ```powershell
  powershell -File Tools\build_and_test.ps1
  ```
- Build and run UE automation tests matching a filter (e.g. `Nagara` — tests live in `Source/Nagara/Tests/`):
  ```powershell
  powershell -File Tools\build_and_test.ps1 -Tests Nagara
  ```
  Optional `-Show "<regex>"` prints matching log lines from `%TEMP%\nagara_tests.log`.

## Editor Python Scripts, Navmesh & Map Checks (`Tools/run_game.ps1`)

- Run an editor Python script headless (`Tools/Python/*.py`):
  ```powershell
  powershell -File Tools\run_game.ps1 -Script <script_name.py>
  ```
- Bake navmesh for a map (launches editor and quits when done):
  ```powershell
  powershell -File Tools\run_game.ps1 -Nav /Game/Maps/Lvl_ForestWorld
  ```
  Add `-Dynamic` for dynamic navmesh mode (`Tools/Python/build_navmesh.py`).
- Run a scripted runtime check in `-game` mode:
  ```powershell
  powershell -File Tools\run_game.ps1 -Check /Game/Maps/Lvl_ForestWorld -Flag NagaraMapCheck
  ```
  Optional flags: `-Extra "-NagaraSeed=7"`, `-Show "NAGARA_CHECK"`, `-TimeoutSec 480`, `-ResX 1280`, `-ResY 720`.

## Hero Numerical QA (`Tools/hero_qa.ps1`)

Runs `/Game/Maps/Lvl_ForestWorldV2` with `-NagaraHeroQA -NagaraHeroQAShots -NagaraHeroDebug` and verifies concrete metrics (capsule/pelvis/head positions, limb swing ranges, anim blueprint `GroundSpeed`, sword socket placement, plus an expected canary failure):

```powershell
powershell -File Tools\hero_qa.ps1
```

Optional parameters: `-Level 1 -Seed 1234`. Non-canary failures exit with code `1` (or `2` on timeout).
