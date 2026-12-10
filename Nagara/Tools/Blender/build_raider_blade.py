"""NAGARA - PLACEHOLDER raider blade (crude dark-iron one-handed cleaver, 90 cm). Origin = grip centre, blade along +X, flat in XY,
thickness Z. Exports Saved/Art/raider_blade.fbx (cm, Z up, X forward).
  blender -b -P Tools/Blender/build_raider_blade.py -- <out.fbx>"""
import bpy, bmesh, sys
out = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bm = bmesh.new()
def prism(pts, z0, z1):
    f = bm.faces.new([bm.verts.new((x, y, z0)) for x, y in pts])
    r = bmesh.ops.extrude_face_region(bm, geom=[f])
    vs = [e for e in r["geom"] if isinstance(e, bmesh.types.BMVert)]
    bmesh.ops.translate(bm, vec=(0, 0, z1 - z0), verts=vs)
# cm units. grip x -9..9, guard at x 9..12, blade x 12..92 (falchion: straight back, curved belly, clipped point)
prism([(-9, -1.6), (9, -1.6), (9, 1.6), (-9, 1.6)], -1.6, 1.6)                    # grip
prism([(-11, -1.3), (-9, -1.3), (-9, 1.3), (-11, 1.3)], -2.2, 2.2)                # pommel
prism([(9, -6), (12, -6), (12, 6), (9, 6)], -1.0, 1.0)                            # crude guard
prism([(12, -2.2), (60, -2.4), (80, -3.6), (92, 0.6), (80, 3.4), (60, 4.6), (12, 3.0)], -0.45, 0.45)   # blade, wider belly
mesh = bpy.data.meshes.new("raider_blade"); bm.to_mesh(mesh); bm.free()
ob = bpy.data.objects.new("raider_blade", mesh); bpy.context.collection.objects.link(ob)
m = bpy.data.materials.new("M_RaiderBlade"); m.use_nodes = True
b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
b.inputs["Base Color"].default_value = (0.07, 0.065, 0.06, 1); b.inputs["Metallic"].default_value = 0.8; b.inputs["Roughness"].default_value = 0.55
ob.data.materials.append(m)
ob.scale = (0.01, 0.01, 0.01)  # coordinates above are cm; Blender is metres
bpy.context.view_layer.objects.active = ob; ob.select_set(True)
bpy.ops.object.transform_apply(scale=True)
bpy.ops.export_scene.fbx(filepath=out, use_selection=True, global_scale=1.0, apply_unit_scale=True, axis_forward='-Y', axis_up='Z', object_types={'MESH'})
print("NAGARA: blade exported", out)
