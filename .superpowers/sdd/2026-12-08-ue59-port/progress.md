# UE 5.9 port progress (branch ue59), 2026-12-08

## Result so far: STOPPED at step 1/2 - project plugins do not compile on 5.9 (owner decision needed)

1. EngineAssociation -> "5.9" in Nagara.uproject (byte-safe, no BOM).
2. `Build.bat NagaraEditor Win64 Development -Project=D:\AI\Game\Nagara\Nagara.uproject -WaitMutex` (log: scratchpad build1.log). 1,396 actions; I stopped it at 656/1396 after ~70 failed compiles (all plugin code). The Nagara module had not yet been reached.
3. Failing PROJECT plugins (third-party, NOT patched, uproject NOT touched):
   - **MCPAutomd3f54c6f0b24V2 (EngineWire)**: ~67 files. Causes: `Particles/Emitter.h` (50 files, via McpEnvShared.h:56) and `Particles/ParticleSystem.h` (9, McpCombatPrivate.h:38, McpEffectParticlePreset.cpp:11) do not exist in 5.9 (Cascade removed); `McpAIStateTreeFeature.h(121)` TArray<FString>::Add no overload; FormatStringSan %d errors (McpGeometrySplitMesh.cpp etc).
   - **NVIDIA/StreamlineCore** (StreamlineRHI StreamlineAPI.cpp:101, StreamlineCore StreamlineDLSSG.cpp:681) and **NVIDIA/DLSS** (DLSSUpscaler.cpp:901): `%d`/`%u` given an enum / 64-bit value -> 5.9 format-string static_assert (C2338).
   - Not yet reached (build stopped): Substance*, others. Compiled OK before stop: GVBlendByGameplayTag, NGXRHI, StreamlineNGXCommon/DXGIRHI/Extension, SubstanceCore.
   - Engine plugins: no failure seen.
4. Our own code: built in a scratch copy `D:\AI\_ue59_probe` (uproject + Source + Config + only the ModularWeaponTrailsLite plugin `Untitleddd764f0e7d49V5`; real project untouched). One error: NagaraHUD.cpp:983 RoundToInt int64 in Printf %d. Fixed (static_cast<int32>). Probe build: Succeeded, 0 warnings, 176 actions.
5. Tool paths UE_5.8 -> UE_5.9 done (build_and_test.ps1, hero_qa.ps1, run_game.ps1, Play.bat, Play World 1.bat, Play Nagara.bat, fab_*.py, CLAUDE.md); VERSION.md updated; breaking-changes.md has a 5.8 -> 5.9 section.
6. NOT done: steps 4-7 (editor never opened: it needs the plugins built; no tests, checks, shots, CVar check).

## To resume (owner choices)
- (a) update/replace MCPAuto + NVIDIA DLSS/Streamline plugins for 5.9 (DLSS/Streamline also ship with UE 5.9 as engine plugins? check D:\UE\UE_5.9\Engine\Plugins), or
- (b) owner OKs disabling them in Nagara.uproject (`"Name":"...","Enabled":false`) or moving them out of Plugins/, then rebuild, then run steps 4-8. Nagara.Build.cs needs only ModularWeaponTrailsLite among project plugins.
- Fallback: tag `ue58-final`.

## PAUSED (owner order) after plugins parked: rebuild of NagaraEditor on 5.9 started then stopped with TaskStop at the point above (UBT resumes incrementally). Next on resume: re-run Build.bat NagaraEditor, then steps 4-8 (CVar check on warm-up, tests, Blueprints, map checks, shots, docs incl. parked-plugin notes).

## RESUMED 2026-12-08 after the owner parked MCPAuto (EngineWire) and NVIDIA (DLSS/Streamline)
- Parked at `D:\AI\Game\Downloads\Plugins_parked_5.8` (uproject untouched). DLSS can return when NVIDIA ships 5.9; EngineWire is replaced by the built-in ModelContextProtocol plugin.
- Build NagaraEditor 5.9: Result Succeeded (resumed 2 min; 55 actions). 1 warning (third-party Substance C4265). No other plugin failed. Several plugins only warn "requires engine version 5.8.0" (TextureToPBR, Substance, RootMotionSourcePlus, RootMotionNormalizer, PHInterchange, NiagaraUIRenderer) - they load.
- Step 4: megaplant_probe.py runs as a commandlet on 5.9 (static mesh list and API names printed, no errors).
- Step 5 warm-up (w1 seed 1234): map check 24/25, only Layout FAIL (5873 ms vs 5000, the known flake C94 item 2). CVar lines applied at startup: r.Streaming.PoolSize 1100, fx.GPUSimulationTextureSizeX/Y 512, r.Shadow.Virtual.MaxPhysicalPages 1024, r.LumenScene.SurfaceCache.AtlasSize 3072, r.Nanite.Streaming.StreamingPoolSize 256. No unknown-CVar lines. t.MaxFPS is code (NagaraGameMode SetMaxFPS), Perf 30/30/30 fps. VideoMem peak 2356 MB loop 1, 2165 MB loop 2 (numbers here are from the warm-up; saved in warmup.txt/warmup.log).
- Step 6 unit tests: 142 of 143 pass. Only fail: Nagara.World.Layouts.World1ClearLight "a warm glow in the fog toward the sun" (NagaraWorldsTests.cpp:285). Cause is data, not the engine: NagaraWorlds.cpp:110 sets a cool SunGlow since round 9b (c9ae8d9), the test still wants warm. Pre-existing, not touched.
- Step 6 CompileAllBlueprints: process KILLED by Claude Code (system critically low on memory). Per the note I did not restart it. NOT RUN.
- STOPPED HERE. Still to run when memory allows and the coordinator asks: CompileAllBlueprints, map checks (w1 1234 again, 7, 42, w2 1234), CombatCheck, StoryCheck, RouteCheck, Lvl_Title launch, shots (step 7), final docs (step 8).

## Second session part (after "resume")
- CompileAllBlueprints (with `-IgnoreFolder=/Game/Megaplant_Library,/Game/DRKR_PXLS_Overlays,/Game/BloodDecals`, run alone): completed, exit 3 (errors). Errors are the same two third-party packs as on 5.8: `PWL_Light_Manager/BP_Lighting_Manager` ("Film Grain Texel Size" pin gone from Make/Break Post Process Settings, a 5.9 struct change) and `InGamePhotoMode/WBP_PhotoMode` ("Grain Intensity" pin). Warnings: DynamicGrassLite `AddInstanceWorldSpace` deprecated, ExampleAIController_BP ActionsComp load warning; Free_Spells/Free_Magic CR_Mannequin_Body RigVM load errors (packs, not ours). No NAGARA content errors.
- Map checks seeds 7, 42, w2 1234, w1 1234 again: NO RESULT. 5 runs in a loop each hung 1500 s at startup on a MODAL DIALOG: "'NiagaraUIRenderer' is Incompatible - The plugin was designed for build 5.8.0. Attempt to load it anyway?" (also AnimationFPSWizard and AnimGenExample). Cause: project plugins whose .uplugin says EngineVersion 5.8.0. The warm-up run earlier got the dialogs answered "Yes" automatically (log line "Message dialog closed, result: Yes"), the later runs did not (unknown why; possibly an answer window or the machine state). Interactive fix: click Yes, or pass `-unattended`. I retried seed 7 with `-unattended`; that run was killed by Claude Code for low memory (second time) so there is still no result. NOT retried (rule).
- Not run: seeds 7, 42, w2, the repeat of 1234, CombatCheck, StoryCheck, RouteCheck, Lvl_Title launch, shots (step 7). Logs of the hung runs are mc_*.log (startup only).
- Machine is the limit: 15 GB RAM; two background commands were reaped for memory. Run these with nothing else open (browser, Gemini, etc.).

## Third part: owner marked 3 plugins 5.9
- Owner changed `"EngineVersion"` to `"5.9.0"` in the .uplugin of AnimGenExample, AnimationFPSWizard (Animatio1efb00dad8aeV2) and NiagaraUIRenderer (backups in `D:\AI\_backup_ue58_owner_local_2026-12-08\uplugin`). Goal: stop the "designed for build 5.8.0" dialog. Remaining 5.8.0 plugins (TextureToPBR, Substance, RootMotionSourcePlus, RootMotionNormalizer, PHInterchange) only warn.
- Rest of the checks run strictly one process at a time with `-unattended`, RAM >= 5 GB checked before each launch (scratchpad runall.ps1; output files r_<name>.txt/.log here).
- Results (all launches `-unattended`, RAM 5.4-7.6 GB free, one process at a time, nothing killed or hung; files r_*.txt/.log):
  - w1 seed 7: 25/25, Layout 4044 ms, Perf 30/30/30, City walk 31.7 s, CityFight/CityBackDoor pass, VideoMem 2352 / 2131 MB.
  - w1 seed 42: 25/25, Layout 3864 ms, VideoMem 2384 / 2129 MB.
  - w2 seed 1234: 16/16, Layout 2748 ms (no city), VideoMem 2173 / 2242 MB.
  - w1 seed 1234 again: 25/25, Layout 4783 ms, VideoMem 2351 / 2128 MB, CityFight hero took 48 dmg in 11.9 s (warm-up run: 40 dmg, 10.9 s).
  - CombatCheck 40/40. RouteCheck 17/17 (30 fps rooms). StoryCheck (`Lvl_Mission1 -NagaraStoryCheck`) 6/6.
  - Title: `/Game/Maps/Lvl_Title -game` loads, `NagaraMenuGameMode`, `NagaraTitleScreen_0` takes input (title.log), killed by me after 90 s.
- IMPORTANT side effect of `-unattended`: the "designed for build 5.8.0, load anyway?" dialog is answered NO, so these plugins did NOT load in those runs: BlenderLiveLink, MetaxisAITools, GVBlendByGameplayTag, RootMotionSourcePlus, Substance, PHInterchange, TextureToPBR (the interactive/warm-up run answered Yes). The checks pass without them (editor/tool plugins; GVBlendByGameplayTag and RootMotionSourcePlus are anim/gameplay runtime plugins: check that no Blueprint depends on them: CompileAllBlueprints ran with the dialog answered Yes, so it did load them and had no NAGARA errors). Fix when wanted: owner marks them 5.9 like the other three.
- Shots: copied `NagaraMap_City_Hall`, `City_TempleDoor`, `City_TargetTemple`, `Loop1_middle` to `Nagara/Saved/Review/ue59/` (1024 px) with side-by-side `cmp_*.png` (left after11 / after10, right 5.9). By eye: City Hall, TempleDoor and TargetTemple are indistinguishable (same exposure, torch glow, mist, moss, mossy stone); the ground shot has the same light, shadows and colour, only the random plant placement differs. No visible exposure, Lumen or TSR change.
