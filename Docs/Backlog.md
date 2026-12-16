# NAGARA backlog

Ideas the owner wants kept for later. Not scheduled; each needs the owner's go-ahead before work starts. Newest first.

## Massive caves and an underground that joins the map (owner, 2026-12-16)
- **What the owner asked:** the world should have massive caves, and underground caves that lead to different parts of the map.
- **Status:** in the pipeline, not designed. Design first (entrances, routes, what is down there), owner approves, then build.
- **What exists to build on:** the Moss Cave front (its back wall has a sealed slab that can become a way in) at (254, -316) m; the approved Waterfall Cave mouth at (0.682, 0.137); the rock builder in `Tools/Blender/build_poi_moss_cave.py`.
- **To settle in the design:** the land is a height field, so it cannot hold a hole: either cut holes in the terrain at the mouths or enter through a door and stream the cave in below the map. Also the navmesh under the land, the minimap underground, fog and light without sun, and the 4 GB video memory budget.

## Forma for hard-edged pieces (owner, 2026-12-07)
- **What:** Forma (https://github.com/wrong-nebula/forma, GPL-3.0, local, free): code-driven modeling (CSG, bevel, sweep) with an MCP server, GLB/OBJ/.blend export, UVs + basic PBR values. No textures, no FBX, no Unreal plugin yet; first release 2 Dec 2026.
- **Use:** quick hard-edged pieces (arches, door frames, gold trim, pillars) and maybe the Meshy-replacement step once it matures. Not a replacement for the Blender kit scripts (vertex masks, sockets).
- **Status:** tested 2026-12-07 (renders `D:/AI/_Claude-Code/tools/forma/arch_test/compare_front.png`, `compare_34.png`). Arch at kit-gate size in 2 rounds (0.55 s build, 7 s with UV unwrap), 10.5k tris, clean bevels/voussoirs/stepped piers, separate obsidian/gold materials in the GLB. Weak: ornament (scrolls are tubes, no carved relief), gold band placed on the soffit, many small UV charts, no vertex-colour masks, reads new rather than ruined. Verdict: blockout tool for clean hard pieces only; awaiting owner decision.

## Placeholder voice lines with text-to-speech (owner, 2026-12-07)
- **What:** generate scratch voice-over on the PC from written lines (barks, narrator, boss lines) to test timing and feel before real voice actors. Baked to ordinary audio files, so no runtime cost.
- **Tools (free, open source, on-device):** Chatterbox TTS (Resemble AI, 350M/500M) or Qwen 3 TTS (0.6B), both listed on NVIDIA ACE for Games (https://developer.nvidia.com/ace-for-games).
- **When:** once there is written dialogue to voice.
- **Rules:** run at dev time only, not in the shipped game. Clone only voices we have the rights to (e.g. the owner's own). Downloads need the owner's OK. Lines stay owner-approved; no AI-improvised dialogue.
- **Not doing (decided 2026-12-07):** ACE runtime LLM NPCs and speech recognition. Reasons: no VRAM left on a 4 GB 3050 Ti, the plugins list UE 5.4-5.7 (we're on 5.8), no mobile support, and story control stays with the owner.
- **Maybe later:** Audio2Face (audio to facial animation, baked) for cutscenes, if characters get facial blendshapes.

## Endless mode (owner, 2026-12-12)

Not designed yet. The open worlds are now one fixed map each (TrailSeed in NagaraWorlds.h). Endless mode keeps random maps and seed generation: the run-seed path (`NagaraMap::Generate`, `UNagaraRunSubsystem` seeds, `-NagaraSeed`) and the multi-seed trail tests stay in the code for it.
