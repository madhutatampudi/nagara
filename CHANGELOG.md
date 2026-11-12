# NAGARA — Change Log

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
