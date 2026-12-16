---
name: nagara-architecture-perf-guard
description: Enforces RTX 3050 Ti 4 GB VRAM and 60 FPS@1080p budgets, modular Z=0 shrine/POI blueprints, lightweight physics, Common UI/HUD layout rules, and event-driven C++ architecture for NAGARA: The Forgotten Yuga.
---

# NAGARA Hardware Budget, Architecture & UI Guard

## 1. Strict Hardware & Memory Guardrails
- **Target:** 60 FPS at 1080p (High) on **RTX 3050 Ti (4 GB VRAM cap)**, mobile-ready (Android/iOS later).
- **VRAM Cap:** Keep `Stat RHI` safely under **3.6–3.8 GB**. Never fix a VRAM overflow simply by inflating `r.Streaming.PoolSize`—cut actual memory waste (channel-packed ORM, shared Master Materials, tight HISM culling, 1K–2K non-hero textures).
- **Profiling Gate:** Every major pass must verify `Stat RHI`, `Stat Streaming`, `Stat GPU`, and `Stat FPS` (>= 60 FPS) with zero "Video memory has been exhausted" warnings.

## 2. Modular Asset & Physics Rules
- **Pivots & Export:** Place architectural/shrine pivots at exact bottom-center (`Z = 0`), weapon pivots at grip center, and boulders ~10–15 cm above bottom base. Export `.fbx` with `Scale = 1.0`, `Smoothing = FACE`, `Apply Transform = True`.
- **Shrine Base Class (`ANagaraShrineBase`):** Reuse shared modular meshes (`SM_Shrine_RockPlinth`, `SM_Shrine_MainHall`, `SM_Shrine_Stairs`, `SM_Shrine_TurretSpire`) across all 5 POIs (`ObsidianMandala`, `OssuaryBell`, `BasaltWaterfall`, `BanyanCrypt`, `CharredPyre`).
- **Lightweight Physics:** Use clean `UCX_` convex collision hulls (smooth ramps on stairs). Never run per-tick Chaos cloth on banners/vines (use WPO vertex wind); use damped `PhysicsConstraintComponent` with `SleepFamily = Sensitive` on hanging chains.

## 3. Event-Driven C++ & Gameplay Rules
- Avoid heavy per-tick Blueprint polling; use event-driven C++ delegates and `UGameInstanceSubsystem` (`UNagaraObjectiveSubsystem`, `ANagaraWindSubsystem`).
- **Swimming Rules:** Extending `UCharacterMovementComponent`—strict combat/weapon lockout in water, C++ breath limit timer triggering health drain, and persistent enemy aggro tracking to the shoreline.

## 4. Common UI & HUD Layout Standards
- Use **Common UI + Widget Switcher** for seamless PC keyboard/mouse and gamepad focus (Main Menu, Pause Menu, Graphics/Audio/Controls/Gameplay Settings).
- **UI Art:** Black obsidian panels, royal gold filigree borders, glowing emerald strictly for hover/selection states.
- **No HUD Overlap:** Never let Boss Health Bars collide with the top Compass Bar (either offset cleanly below the compass or auto-fade the compass during boss encounters).
- **Full-Screen Map:** Use a compressed top-down 2D orthographic texture (never a live 3D RenderTarget) with smooth `FMath::VInterpTo` marker interpolation.