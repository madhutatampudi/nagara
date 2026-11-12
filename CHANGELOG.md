# NAGARA — Change Log

## 2026-11-12 — Phase 2: physics test arena
**Approved by user:** Phase 2 proposal plus the Geometry Collection and Fracture plugins.

### Added
- `Source/Nagara/Physics/`:
  - `UNagaraPhysicsSubsystem`: the budget manager. Distance activation (30 m, +20% hysteresis), active-body cap 64 (soft) / 80 (hard, freezes moving bodies), ragdoll cap 4 with settle-to-sleep after 4 s, debris cap 60 with a 6 s lifetime, on-screen stats (`nagara.Physics.Debug 1`), and CSV stats. All limits are console variables, so mobile device profiles can lower them later.
  - `UNagaraPhysicsObjectComponent`: registers a body with the budget.
  - Actors: pushable block, pressure plate, gate, hinged physics door, physics prop, boulder, boulder spawner, breakable actor (mesh-swap grid destruction), ragdoll dummy, wind zone.
  - `INagaraActivatable` (switch → gate) and `INagaraImpactReceiver` (boulder → wall or dummy) interfaces.
  - Console commands: `nagara.Physics.Stress N`, `.BreakAll`, `.RagdollAll`, `.ResetArena`.
  - `ANagaraPhysicsBenchmark`: a scripted 6-stage benchmark (`-NagaraBenchmark`) that writes a summary CSV and the full CSV profile.
- `Content/Physics/` (9 Blueprints, 4 colour materials) and `Content/Maps/Test/Lvl_PhysicsArena`, built by `Tools/Python/phase2_physics_arena.py`.
- `Tests/NagaraPhysicsTests.cpp`: 9 tests (budget cap, priority, hysteresis, hard cap, debris, ragdoll cap, plate, break grid, arena contents).
- `Config/DefaultEngine.ini`: `NagaraDebris` collision profile (ignores Pawn, Camera and Visibility).
- Plugins: `GeometryCollectionPlugin` (runtime) and `Fracture` (editor only). Not used by code yet; they're there for the Chaos-vs-mesh-swap wall comparison.

### Verified (dev PC: Ryzen 7 6800H, RTX 3050 Ti Laptop, 1080p, Lumen; `-game` with editor binaries, uncooked)
- Build: Succeeded, 0 warnings. Automation: **16/16 passed**. CompileAllBlueprints: 0 errors, 58 project Blueprints.
- Benchmark at **Scalability High (`scalability 2`)**: `Docs/Perf/PhysicsArena_High_1080p_20261112_092446.csv`

| Stage | Avg FPS | Max frame ms | Game thread ms | GPU ms | Peak simulating | Debris |
|---|---|---|---|---|---|---|
| Idle | 111.9 | 11.6 | 5.0 | 8.2 | 20 | 24 |
| 30 boulders | 111.4 | 11.9 | 5.8 | 8.2 | 51 | 24 |
| Break + ragdoll | 111.7 | 12.7 | 5.0 | 8.2 | 51 | 0 |
| 60 boulders | 110.0 | 13.0 | 6.2 | 8.3 | 83 | 0 |

  Debris shows 24 during Idle because a boulder broke the wall by itself, before the scripted break.
- Earlier run at **Scalability Epic (`scalability 3`)**, before the plate, door and threshold fixes: ~63 FPS, GPU about 15 ms (`Docs/Perf/PhysicsArena_Epic_1080p_20261112_085922.csv`).
- CSV profile at Epic, idle (about 18 bodies) vs stress (about 77 bodies): Chaos worker time 0.80 → 1.16 ms, game-thread physics 0.11 → 0.13 ms. **The frame is GPU-bound (Lumen); physics is not the bottleneck on PC.**
- **Runtime station checks** (run by the benchmark): all 6 PASS.
  - Block on plate: 300 kg pressed, gate opened.
  - Door: 56° swing on its hinge, stays upright.
  - A boulder breaks the wall and knocks a dummy down without scripting.
  - Wind moved crates up to 29 m.

### Fixed during verification
- Pressure plate disc was a collision rim the sliding block couldn't get over. It's now visual-only, with collision off and the disc thinner.
- Door: a limited Swing1 with Swing2 locked did not turn in Chaos, so it now uses the editor's "Hinge" preset (Swing1 free, the frame stops the swing). Added hinge and floor clearance, and moved the frame walls 15 cm off the leaf.
- Breakable threshold lowered from 50000 to 30000. The measured ramp-boulder impact is about 38000–40000.
- Stress bursts now spawn 1 boulder per 0.1 s. Spawning them all at once made them overlap and explode out of the arena.
- Active-body hard cap added (soft 64, hard 80), because moving bodies were never frozen and the cap was being ignored (106 bodies).
- `.gitattributes`: removed LFS `lockable`, which made committed assets read-only and broke editor saves.
- Arena script now refills an existing map instead of trying to delete it.

### Known issues / not yet verified
- **Needs a hands-on play test:** pushing the block by walking into it, pushing the door by walking into it, and the camera and player feel inside the wind zone.
- The hard cap is checked every 0.2 s, so bursts can overshoot it by a few bodies (peak 83 vs 80).
- Bodies frozen by the hard cap mid-motion hang in place until budget frees up. This is acceptable for far, low-priority props; game content should avoid relying on it.
- The Chaos Geometry Collection comparison wall isn't built yet. It needs a fracture step done by hand in the editor.
- The original Phase 2 gate asked for phone measurements. Per `Docs/Decisions.md` (PC first), phone profiling moves to the mobile port phase.

## 2026-11-12 — Direction change: PC first, mobile port later
- Decided by the user. Recorded in `Docs/Decisions.md`; `Docs/ArtDirection.md` production rules updated.
- `DefaultEngine.ini`: hardware targeting **Mobile/Scalable → Desktop/Maximum**. Lumen and Nanite are used on PC, with the port-aware rules in `Decisions.md`.
- `Nagara.uproject`: Windows is now listed first in target platforms.
- Phase 1 gate: the user confirmed movement feels good on PC.

## 2026-11-12 — Art direction recorded (proposed)
- Added `Docs/Concept/` with the user's concept art (asset showcase and protagonist sheet).
- Added `Docs/ArtDirection.md`: black, gold and emerald dark mythic fantasy, mobile production rules, and scope notes parking non-prototype content. Status: proposed and accepted as the working direction; final fidelity is set after profiling.

## 2026-11-12 — Phase 1 (Foundation), step 2: movement, camera, input

**Approved by user:** Phase 1 proposal, including enabling the editor-only Python Editor Script plugin.

### Changed
- `Nagara.uproject`: enabled `PythonScriptPlugin` (Editor targets only; not in game builds).
- `NagaraCharacter`: GTA-style camera (350 cm arm, +60 cm raise, positional lag 12 / max 120 cm, no rotation lag, wall collision); zoom 200–550 cm with smooth blend; analog walk→jog (450 cm/s), sprint (700 cm/s) via held input or touch stick-hold (full tilt 0.4 s, hysteresis); snappier turning/acceleration/braking; separate touch / mouse / gamepad look sensitivity and invert-Y. New UI hooks `DoSprintStart/End`, `DoZoom`.
- `NagaraPlayerController`: camera pitch limits (−60° / +35°); `ShouldUseTouchControls()` made public.
- `IMC_Default`: Left Shift and Gamepad L3 → `IA_Sprint`; Mouse Wheel → `IA_Zoom`.
- `BP_ThirdPersonCharacter`: `SprintAction` / `ZoomAction` assigned.

### Added
- `Source/Nagara/NagaraMovementTuning.h` — tuning struct + pure sprint/zoom logic.
- `Source/Nagara/Tests/NagaraMovementTests.cpp` — 7 automation tests.
- `Content/Input/Actions/IA_Sprint`, `IA_Zoom`.
- `Tools/Python/phase1_input_setup.py` — idempotent asset setup script.

### Verified
- Build `NagaraEditor Win64 Development`: **Succeeded**, 0 warnings.
- Automation `Nagara.*`: **7/7 passed**.
- `CompileAllBlueprints`: **0 errors, 0 warnings**, 49 project Blueprints.
- Blueprint does not override the new C++ camera/movement defaults (checked via Python).

### Not yet done
- In-editor play test of feel (user).
- Real-device touch test (Android toolchain not installed).

## 2026-11-11 — Phase 1 (Foundation), step 1: project creation

**Approved by user:** create project from the UE 5.8 **C++ Third Person** template; git + Git LFS; **Mobile + Scalable** hardware targeting.

### Added
- `Nagara/` — Unreal project created from `D:\UE\UE_5.8\Templates\TP_ThirdPerson` (UE 5.8.4, CL 58902052), replicating the editor's New Project wizard:
  - Source renamed `TP_ThirdPerson` → `Nagara` (module, targets, classes: `ANagaraCharacter`, `ANagaraGameMode`, `ANagaraPlayerController`, plus template variants Combat / Platforming / SideScrolling).
  - Template content and shared packs (`LevelPrototyping`, `Characters`, `Input`) copied unchanged.
  - `Config/DefaultEngine.ini`: `ActiveGameNameRedirects` / `ActiveClassRedirects` so template assets resolve to `/Script/Nagara`; `HardwareTargetingSettings` = Mobile / Scalable.
  - `Config/DefaultGame.ini`: new ProjectID, ProjectName "NAGARA (working title)".
  - `Nagara.uproject`: engine association to the local UE 5.8 build; `TargetPlatforms` = Android, Windows.
- Repository root: `.gitignore`, `.gitattributes` (`.uasset`/`.umap`/media via Git LFS), this changelog.

### Verified
- `Build.bat NagaraEditor Win64 Development` — **Succeeded**, 48 actions, 0 warnings, 0 errors (≈5.5 min).
- `UnrealEditor-Cmd -run=CompileAllBlueprints -nullrhi` — **0 errors, 0 warnings, 0 failed loads**; all 49 `/Game` Blueprints compiled.

### Not yet done / known gaps
- Editor not opened interactively; PIE movement/camera not yet play-tested.
- Template renderer settings (Lumen, Virtual Shadow Maps, DX12 SM6) left as-is for desktop editing; the mobile renderer does not use them. Mobile-specific renderer tuning is deferred to profiling.
- Android target component and Android SDK/NDK (r27c, android-36) not installed — Android builds are blocked.
- Unused template variants (Platforming, SideScrolling) kept intact; removal needs approval.
