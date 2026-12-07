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
