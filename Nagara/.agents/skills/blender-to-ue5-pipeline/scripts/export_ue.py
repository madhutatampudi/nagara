"""
export_ue.py - batch-export Blender collections to FBX with UE5 settings.

Every collection named SM_* (static) or SK_* (skeletal) is exported to <out>/<collection>.fbx.
An armature inside an SK_ collection is temporarily renamed to "Armature".

    blender file.blend --background --python export_ue.py -- //export/
"""
import bpy
import os
import sys

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
out = bpy.path.abspath(argv[0] if argv else "//export/")
os.makedirs(out, exist_ok=True)

for col in bpy.data.collections:
    if not col.name.startswith(("SM_", "SK_")):
        continue
    skeletal = col.name.startswith("SK_")
    bpy.ops.object.select_all(action="DESELECT")
    renamed = []
    for ob in col.all_objects:
        ob.select_set(True)
        if ob.type == "ARMATURE" and ob.name != "Armature":
            renamed.append((ob, ob.name))
            ob.name = "Armature"
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(out, col.name + ".fbx"),
        use_selection=True, object_types={"ARMATURE", "MESH"},
        apply_scale_options="FBX_SCALE_ALL", axis_forward="-Y", axis_up="Z",
        mesh_smooth_type="FACE", use_tspace=True, add_leaf_bones=False,
        primary_bone_axis="Y", secondary_bone_axis="X", bake_anim=skeletal,
    )
    for ob, name in renamed:
        ob.name = name
    print(f"[export_ue] {col.name}.fbx")
