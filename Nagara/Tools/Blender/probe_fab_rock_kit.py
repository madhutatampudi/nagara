"""Probe the 2026-11-27 Fab rock/cave downloads before prep: triangles, size, materials, open edges.

An "open" scan (a shell with no back) shows floating slabs when rotated (GAME_NOTES 2026-11-27), so each mesh
reports its boundary-edge share and the average direction its open side faces.

Run headless:
  D:/AI/Blender/blender.exe --background --python D:/AI/Game/Nagara/Tools/Blender/probe_fab_rock_kit.py
"""
import pathlib
import tempfile
import zipfile

import bmesh
import bpy
from mathutils import Vector

FAB3D = pathlib.Path(r"D:\AI\Game\Downloads\Fab\3D")
SOURCES = [
    ("sharp_cliff_rcygn_high.zip", ".fbx"),
    ("massive_nordic_coastal_cliff_veqnci0db_high.zip", ".fbx"),
    ("ancient_temple_jungle_roots_tjztef0fa_high.zip", ".fbx"),
    ("mossy_forest_roots_wgxjfhr_high.zip", ".fbx"),
    ("rock_pack_vol_01_g5n1k9t4l7.zip", ".fbx"),
    ("forest_ground_rock_group_treehouseassets_CCBY.glb", None),
]


def report(obj, tag):
    me = obj.data
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.transform(obj.matrix_world)
    edges = len(bm.edges)
    boundary = [e for e in bm.edges if e.is_boundary]
    open_dir = Vector((0, 0, 0))
    for e in boundary:
        f = e.link_faces[0]
        open_dir += f.normal
    tris = sum(len(f.verts) - 2 for f in bm.faces)
    xs = [v.co.x for v in bm.verts]; ys = [v.co.y for v in bm.verts]; zs = [v.co.z for v in bm.verts]
    dims = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)) if xs else (0, 0, 0)
    mats = [m.name for m in me.materials if m]
    od = open_dir.normalized() if open_dir.length > 0 else open_dir
    print(f"NAGARA_PROBE {tag} | {obj.name} | tris={tris} | dims_m=({dims[0]:.2f},{dims[1]:.2f},{dims[2]:.2f}) | "
          f"boundary={len(boundary)}/{edges} ({100.0 * len(boundary) / max(edges, 1):.2f}%) | open_dir=({od.x:.2f},{od.y:.2f},{od.z:.2f}) | mats={mats}")
    bm.free()


def main():
    for src, ext in SOURCES:
        path = FAB3D / src
        bpy.ops.wm.read_factory_settings(use_empty=True)
        with tempfile.TemporaryDirectory() as td:
            if ext:
                with zipfile.ZipFile(path) as z:
                    fbxs = [n for n in z.namelist() if n.lower().endswith(ext)]
                    for n in fbxs:
                        z.extract(n, td)
                        bpy.ops.import_scene.fbx(filepath=str(pathlib.Path(td) / n))
            else:
                bpy.ops.import_scene.gltf(filepath=str(path))
            for obj in bpy.data.objects:
                if obj.type == "MESH":
                    report(obj, src.split("_")[0] + "_" + src.split("_")[1])
            imgs = [(i.name, tuple(i.size)) for i in bpy.data.images]
            print(f"NAGARA_PROBE {src} images={imgs}")


main()
