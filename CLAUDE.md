# NAGARA: The Forgotten Yuga

A single-player, offline, third-person action roguelite inspired by Indian mythology. Unreal Engine 5.8, C++.
PC first; Android and iOS later.

## Read these before working

- `NAGARA_Claude_Code_Project_Brief.md`: the owner's rules and the phase plan. It is the authority on process.
- `CHANGELOG.md`: what was built, verified and found broken, newest first. Add an entry for every change.
- `Docs/SharedMemory.md`: memory shared with Codex: the owner's standing decisions, how to make animation, how to work on this PC. Read it each session and add to it.
- `Docs/OpenChecks.md`: every check, test or seed run that is owed. The owner wants nothing forgotten: read it each session, run what is owed, add anything skipped.
- `Nagara/Narrative/NAGARA_Master_Story_Bible_Claude_Code.md` and `PHASE_A_KINGDOM_DECISIONS.md`: story canon. Only APPROVED CANON is fact.
- `Docs/Design/`: approved designs (open chunk map, enemy roster). Build to these; changes to them need the owner.
- `Docs/`: art direction, character blueprint, decisions, performance results.
- `Docs/EngineReference/unreal/`: Unreal notes written for 5.8 (the project is on 5.9 now; breaking changes, deprecated APIs, per-module guides). Check here before relying on memory for engine APIs.

## Rules that always apply

- Inspect before modifying. Work one approved phase at a time.
- Ask before: destructive changes, plugin changes, project-wide settings changes, moving between phases, and any download. Otherwise act.
- Never claim something works without testing it in the running game. Report failures, skipped steps and intermittent results plainly.
- No paid, online or backend services.
- Creative respect: an original universe. No real deities as characters or enemies, no retold epics.
- Story decisions belong to the owner. Offer a few options, recommend one, wait. Label everything else PROPOSED or PLACEHOLDER.
- Names in prototype levels (shrine, warden, relic names, room titles) are placeholders, not lore.
- Do not edit engine-template files under `Nagara/Source/Nagara/Variant_*`; extend them from `Nagara*` classes.

## Layout

| Path | Contents |
|---|---|
| `Nagara/Nagara.uproject` | The Unreal project |
| `Nagara/Source/Nagara/Combat/` | Combat component, combo data, enemy, HUD, combat check |
| `Nagara/Source/Nagara/World/` | Open level: `NagaraMapLayout` (pure rules) and `NagaraMapGenerator` (terrain, streaming, camps). Also rooms, encounters, traps, pickups, route goal, the older run generator, loop subsystem |
| `Nagara/Source/Nagara/Physics/` | Gates, pressure plates, pushable blocks, breakables, physics budget |
| `Nagara/Source/Nagara/Tests/` | Automation tests |
| `Nagara/Tools/Python/` | Editor scripts that build maps, materials and navmeshes |
| `Nagara/Content/Maps/` | `Lvl_ForestWorldV2` (the open procedural level: the main game map; `Lvl_ForestWorld` is the OLD chunk map, "32x20 chunks" in a log means the wrong map), `Lvl_ForestRun` (older seven-room runs), `Lvl_ForgottenForest` (handcrafted), `Test/` arenas |
| `Downloads/` | Third-party source files; git-ignored |

## Commands (Windows, engine at `D:\UE\UE_5.9`)

The editor or game must be closed before building.

```text
Build:      D:\UE\UE_5.9\Engine\Build\BatchFiles\Build.bat NagaraEditor Win64 Development -Project="D:\AI\Game\Nagara\Nagara.uproject" -WaitMutex
Unit tests: UnrealEditor-Cmd.exe Nagara.uproject "-ExecCmds=Automation RunTests Nagara" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended
Blueprints: UnrealEditor-Cmd.exe Nagara.uproject -run=CompileAllBlueprints -unattended -nullrhi
Map check:  UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestWorldV2 -game -NagaraMapCheck -windowed   (two levels, a death, about 2.5 min)
Run check:  UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestRun -game -NagaraRunCheck=6 -windowed
Route check:UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForgottenForest -game -NagaraRouteCheck -windowed
Combat check:UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_CombatArena -game -NagaraCombatCheck -windowed
HUD shots:  UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestRun -game -NagaraShot -windowed
Map script: UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
Navmesh:    UnrealEditor.exe Nagara.uproject "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/build_navmesh.py" -unattended   (env NAGARA_NAV_MAP, NAGARA_NAV_DYNAMIC)
```

Shortcuts (run from PowerShell, not Git Bash, which rewrites `/Game/...` paths): `Nagara/Tools/build_and_test.ps1 [-Tests Nagara]` and `Nagara/Tools/run_game.ps1 -Script|-Nav|-Check ...`.
un_game.ps1 -Script|-Nav|-Check ...`.

Checks print `NAGARA_CHECK` lines and write CSVs to `Nagara/Saved/Profiling/`. Re-running a map script wipes that map's navmesh: rebake it. `-NagaraSeed=N` reproduces a procedural run.

## Verification standard

A change is done when: the build is clean, unit tests pass, Blueprints compile, the relevant scripted check passes (run anything involving enemy AI several times), any visual change has been looked at in a screenshot, and `CHANGELOG.md` says what was verified and what was not.

## Specialist agents

`.claude/agents/` holds 29 roles adapted from Claude Code Game Studios (MIT): Unreal specialists, programmers, designers, narrative, art, audio, QA and production. Use one when the owner asks for it or for a second opinion in its field. Each starts with a NAGARA note that makes this file win over the framework's own conventions. Path-scoped rules are in `.claude/rules/`.

## Commit messages

Short imperative subject, a body saying what changed and what was verified.
