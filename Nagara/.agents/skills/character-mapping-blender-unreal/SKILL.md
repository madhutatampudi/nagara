---
name: character-mapping-blender-unreal
description: Use for character pipeline work between Blender and Unreal Engine - rigging for UE, skeleton naming, FBX export settings, importing skeletal meshes, IK Rig / IK Retargeter to the UE5 Mannequin (Manny/Quinn), Rigify interop, Send to Unreal, Live Link streaming, and automating it via blender-mcp / Unreal MCP.
---

# Character mapping: Blender to Unreal

## Ask first
- UE version (5.x retargeting changed between releases), Blender version
- Is the target the UE5 Mannequin skeleton, or a custom skeleton with retargeting?
- Source rig: Rigify, Auto-Rig Pro, Mixamo, custom?
- Need animations, or only the mesh? Root motion?

## Start with Epic's tooling
- **Send to Unreal** (Epic's free Blender add-on): one-click static mesh, skeletal mesh (with LODs), animation and groom export, inferred from an `Export` collection, with shareable settings templates ([docs](https://epicgames.github.io/BlenderTools/send2ue/), [repo](https://github.com/EpicGames/BlenderTools)).
- **UE to Rigify:** converts a Mannequin to a Rigify control rig in Blender and back, for animating UE skeletons in Blender ([docs](https://epicgames.github.io/BlenderTools/ue2rigify/)).

## Manual FBX export (fallback; forum and tutorial starting point, not Epic docs)
Use this only if Send to Unreal doesn't fit. Re-check every setting against your UE and Blender versions. From the [UE forum thread](https://forums.unrealengine.com/t/fbx-importing-and-exporting-from-blender-to-unreal-engine-5/535219) and [Ultidigi workflow](https://ultidigi.com/tutorials/blender-to-unreal-engine-5-animation-workflow):
- Apply transforms (scale and rotation) on mesh and armature before export.
- Unit scale: work in metric with the scene unit scale at 0.01 (1 unit = 1 cm), or handle the 100x scale on export. A mismatch causes the classic 100x-size or 0.01-size import.
- Forward -Y or Y, Up Z, matching your import; Smoothing: Face; **Only Deform Bones** on; **Add Leaf Bones** off.
- Check the bone hierarchy after import for a stray extra root bone; forum reports tie it to the armature object name.
- Bake animation, with NLA strips or all actions as needed.

## Retargeting in UE5
1. Import the mesh with its own skeleton (don't force it onto Manny unless the bone hierarchy matches).
2. Create an **IK Rig** for your character. Set the pelvis as the Retarget Root and use auto chain creation, then fix left/right and finger chains by hand.
3. Create an **IK Retargeter** from IK_Mannequin (source) to your IK Rig (target). Check the chain mapping and match the retarget pose (A-pose vs T-pose differences are the commonest cause of twisted arms).
4. Batch-retarget animations, or use runtime retargeting.
Docs: [Epic: IK Rig retargeting](https://dev.epicgames.com/documentation/en-us/unreal-engine/ik-rig-animation-retargeting-in-unreal-engine), [Epic: Auto Retargeting](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-retargeting-in-unreal-engine).

**Common mistakes:**
- Retarget poses that don't match
- Unapplied scale, so a 0.01 bone scale breaks IK and physics assets
- Leaf bones exported
- Twist bones mapped into chains
- Forgetting to regenerate the physics asset after a skeleton change
- Mixamo root motion on the hips instead of a root bone. The Hookah House dev retargeted Mixamo animations onto one shared rig, which is a good pattern ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)).

## Live Link (Blender streaming poses to UE)
There's no official Blender Live Link from Epic. A community option is Viga's Unreal-LiveLink-for-Blender: a Blender add-on plus a UE plugin, with a Live Link Pose node in the Anim Blueprint using the armature name as the subject ([repo](https://github.com/Viga-Entertainment-Technology/Unreal-LiveLink-for-Blender)). Check plugin and engine version compatibility before relying on it.

## MCP automation
- **Blender:** [blender-mcp / mcp-for-blender](https://github.com/ahujasid/mcp-for-blender) (MIT). It's an add-on socket server plus an MCP server; the agent runs Blender Python and gets multi-angle and wireframe views to check its own work. The PyPI package was renamed to `mcp-for-blender`, and `blender-mcp` still works ([PyPI](https://pypi.org/project/blender-mcp/)). **Security:** it executes arbitrary Python in Blender, so save first and review scripts. Some features (Sketchfab, Hyper3D, Meshy...) call third-party services that may need keys or credits.
- **Unreal:** Epic's experimental **Unreal MCP** plugin (ModelContextProtocol + AllToolsets) runs an MCP server inside the editor at `http://127.0.0.1:8000/mcp`. It can generate `.mcp.json` for Claude Code with `ModelContextProtocol.GenerateClientConfig ClaudeCode`, and has toolsets for actors, Blueprints, materials, Control Rig, Sequencer and automation tests ([Epic docs](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor?lang=en-US), [Epic Claude Code plugin](https://github.com/EpicGames/unreal-engine-skills-for-claude-code-plugin)). Community alternatives: [ue-mcp](https://github.com/db-lyon/ue-mcp), [flopperam/unreal-engine-mcp](https://github.com/flopperam/unreal-engine-mcp) (the hosted variant needs an API key).
- **Pattern:** Blender MCP prepares and validates the rig (bone names, scale, deform-only), then exports via Send to Unreal, then Unreal MCP creates the IK Rig and Retargeter and runs a retarget, then screenshots compare poses.

## Validation checklist
- [ ] Scale 1.0 on the armature after import; character height is right next to Manny
- [ ] No leaf bones or extra root; bone count as expected
- [ ] Retarget pose matched; no twisted wrists or knees on 5 test animations (idle, walk, run, jump, crouch)
- [ ] Physics asset regenerated; feet grounded (no float or sink)
- [ ] Root motion on the root bone if used

## Example prompts
- "Use character-mapping-blender-unreal. Via Blender MCP, check this armature for UE export issues (scale, leaf bones, non-deform bones) and report before changing anything."
- "Write the step list to retarget Mixamo animations to our custom skeleton in UE 5.x via IK Retargeter, including pose matching."

## Lessons from a real project (NAGARA, 2026-11-17): AI-generated figurine to game character
- **Meshy "texture_fbx" zip = one fused mesh, colour map only in the FBX.** The normal, metallic and roughness PNGs sit beside it; wire them by hand (Principled BSDF, Non-Color, Normal Map node) before baking. Expect millions of triangles, no rig, and a decorative plinth.
- **Loose-part split finds nothing** when the plinth, body and a back-mounted sword are welded. Cut by geometry instead: z-slices to find the plinth top, then render the vertices behind the back and fit the sword axis from two orthographic views (an axis-aligned selection that follows the blade's flat, not a radius, avoids grabbing the cape).
- **Bake recipe that worked (Blender 5.x, headless, about 1 minute):** decimate COLLAPSE to the target (50k body, 6k prop), fill holes, `smart_project`, Cycles CPU 4 samples, selected-to-active, cage extrusion about 0.01 m, then DIFFUSE (colour only), NORMAL, ROUGHNESS, and metallic through an Emission shader with EMIT. Keep the same UV set name.
- **Check the result by rendering** front/back (Workbench, TEXTURE colour) before rigging. Look for floating leftovers from the cut and for patches where the bake had nothing to hit (they come out as a wrong-coloured band).
- **Windows gotchas:** Python run from Git Bash gets `/c/...` paths that Windows Python cannot open; pass Windows paths. Do not run GPU/CPU-heavy Blender while measuring frame rate on the same laptop: it throttled the game checks.

## Lesson (NAGARA, 2026-11-17): retargeted clip moves only the pelvis
- Symptom: character stiff, pelvis moves, limbs frozen at ref pose, no warnings in the log. Cause: a freshly created IK Retargeter had no TARGET IK rig (`get_ik_rig(TARGET)` is None); every FK chain is silently skipped. Fix: `ctrl.set_ik_rig(TARGET, dst_rig)` and self-check after the batch: evaluate the jog with AnimPoseExtensions and require >= 12 bones with changing local rotation.
- Check poses by numbers (bone rotation ranges, foot swing along the actor's forward axis), not by eye or by a single world axis.
- If the retargeted root bone travels, hold it at frame 0 (capsule does the moving) or the mesh runs ahead of the capsule.
