---
name: blender-to-ue5-pipeline
description: Use when preparing, exporting or importing Blender models, rigs and animations into Unreal Engine 5: scale, naming, FBX settings, skeletons, materials, collision, LODs, ragdoll and batch-export scripts.
---

# Blender -> Unreal Engine 5 Pipeline

## 1. Blender setup
- Units: Metric, Meters, Unit Scale 1.0. UE5 Mannequin is ~1.8 m - keep it in the scene for size reference.
- Character faces -Y; origin at the feet (props: bottom center).

## 2. Clean before export
- Ctrl+A > All Transforms (scale 1,1,1). Recalculate normals (Shift+N).
- Apply/remove modifiers. Tri budgets: hero 5-8k, enemy 2-4k, boss 10-15k, prop <1k.

## 3. Naming
SM_ static, SK_ skeletal, M_ material, MI_ instance, T_Name_D/N/ORM textures, A_Name_Action animations, UCX_SM_Name_00 custom convex collision. Armature object must be named exactly `Armature` at export (avoids an extra root bone).

## 4. Rigging
Humanoids: UE5 Mannequin bone names (`humanoid-character-builder` generates them) -> IK Retargeter. Non-humanoids (tanks, fortress bosses): simple custom skeleton.

## 5. FBX export
Selected Objects; Armature + Mesh; Scale 1.0; Apply Scalings = FBX All; Forward -Y, Up Z (if rotated 90 deg in UE, try -Z/Y and keep it project-wide); Smoothing = Face; Tangent Space on; Add Leaf Bones OFF; Primary Bone Axis Y, Secondary X; Baked Animation on for animation exports. Save as preset `UE5`.
Batch: `blender file.blend --background --python scripts/export_ue.py -- //export/` exports every collection starting with SM_ or SK_.
If Blender is open with the Blender MCP connected, the same code can be run live through it instead.

## 6. UE5 import
- Skeletal: reuse the existing Skeleton for new animations/skins of the same rig.
- Materials: "Do Not Create Material", build one master M_Toy (Color param, Roughness ~0.35, Metallic 0) + MI_ per character color. Robot faces: M_RobotFace with EyeColor, EyeShape (flipbook index) and Emissive params for emotions.
- Retarget: IK Rig for the character + IK Retargeter from UE5 Mannequin; fix toy-proportion clipping with retarget pose / chain offsets.
- Ragdoll: check Physics Asset bodies, death = Simulate Physics.
- LODs: auto LOD for enemies; crowds -> instancing or vertex animation textures.
- If the unreal-mcp skill/connection is available, use it to import, assign materials and place assets.

## 7. After-import checks
Size vs Mannequin, faces +X, no black faces, animations on the right skeleton, collision visible, ragdoll stable.

## Troubleshooting
100x size -> unit/apply scaling. Rotated 90 deg -> forward axis. Extra root bone -> armature not named `Armature`. Smoothing warning -> Smoothing = Face. Ragdoll explodes -> overlapping physics bodies.
