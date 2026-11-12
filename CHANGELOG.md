# NAGARA — Change Log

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
