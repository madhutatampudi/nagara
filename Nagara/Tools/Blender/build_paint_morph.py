"""NAGARA - turns the bending sheets of Tools/UIArt/src/paint_morph.py into meshes: SM_FX_M_<name>.fbx.
A flat 1 m sheet, the picture's right along +X and its foot along +Y in Unreal, like the engine's plane. The stages travel in the
UV channels: 0 = picture B and stage B, 1 = picture A, 2..5 = stages A, C, D, E. Run: blender -b -P build_paint_morph.py"""
import glob, os
import bpy
import numpy as np
SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../UIArt/FX/morph"); OUT = "D:/AI/Game/Downloads/Blender/FX"
for f in sorted(glob.glob(os.path.join(SRC, "*.npz"))):
    z = np.load(f); n = int(z["n"]); name = "SM_FX_M_" + os.path.splitext(os.path.basename(f))[0]; B = z["B"]
    me = bpy.data.meshes.new(name); idx = lambda j, i: j * (n + 1) + i
    me.from_pydata([(u - .5, .5 - v, 0) for u, v in B], [], [(idx(j, i), idx(j + 1, i), idx(j + 1, i + 1), idx(j, i + 1)) for j in range(n) for i in range(n)])
    vi = np.empty(len(me.loops), int); me.loops.foreach_get("vertex_index", vi)
    for k, key in enumerate(("B", "uvA", "A", "C", "D", "E")):
        q = z[key][vi].copy(); q[:, 1] = 1 - q[:, 1]                 # Unreal turns V over
        me.uv_layers.new(name=f"UV{k}", do_init=False).data.foreach_set("uv", q.astype(np.float32).ravel())
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", bake_anim=False); print("MORPH", name, len(me.vertices), len(me.uv_layers))
