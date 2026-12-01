"""NAGARA - lineup renders of the hill city kit for the owner's gate (preview only; PLACEHOLDER names, stand-in meshes).

Run AFTER the build, in its own Blender run (it moves the pieces, so never in the same run as the checks):
    Tools/Blender/run_poi.ps1 -Build poi_city_lineup.py        (builds the kit first when the scene has none)
Writes <out>/city_kit/lineup_<sheet>_<view>.png at 1024 x 576, a 1.8 m figure at the front-left of every piece.
Preview note: the Cloth slot is shown a faded ochre here; Unreal's MI_POI_Cloth is the raiders' crimson (owed: a city cloth).
"""
import fnmatch
import math
import os
import sys

import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import poi_render  # noqa: E402

OUT = os.path.join("D:/AI/Game/Nagara/Saved/Review/poi", "city_kit")
RES = (1024, 576)
SHEETS = [
    ("houses", ["SM_City_House_*"], 4),
    ("market", ["SM_City_Stall_*", "SM_City_Awning_*", "SM_City_Cart_*", "SM_City_Scale_*", "SM_City_PotSet_*",
                "SM_City_Chains_*", "SM_City_Fountain_*"], 6),
    ("street", ["SM_City_StreetStair_*", "SM_City_StreetRamp_*", "SM_City_TerraceWall_*", "SM_City_Paving_*"], 6),
    ("walls", ["SM_City_Wall_Straight_*", "SM_City_Wall_Slope_*", "SM_City_Wall_Breach_*"], 8),
    ("towers_gates", ["SM_City_Wall_Tower_*", "SM_City_Gate_*"], 4),
]


def _bbox(objs):
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    return (Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts))),
            Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts))))


def render_lineups(out_dir=OUT):
    scene = bpy.context.scene
    poi_render._engine(scene)
    if hasattr(scene, "eevee") and hasattr(scene.eevee, "taa_render_samples"):
        scene.eevee.taa_render_samples = 32
    scene.render.resolution_x, scene.render.resolution_y = RES
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    cloth = bpy.data.materials.get("Cloth")
    if cloth is not None:
        bsdf = next(n for n in cloth.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        bsdf.inputs["Base Color"].default_value = (0.21, 0.16, 0.10, 1.0)
    pieces = [o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith("SM_City_")]
    home = {o.name: o.location.copy() for o in pieces}
    os.makedirs(out_dir, exist_ok=True)
    paths = []

    world = bpy.data.worlds.get("POIR_World") or bpy.data.worlds.new("POIR_World")
    world.use_nodes = True
    bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs["Color"].default_value = (0.30, 0.40, 0.42, 1.0)
    bg.inputs["Strength"].default_value = 0.6
    scene.world = world

    for sheet, pats, cols in SHEETS:
        poi_render._clear_helpers()
        group = sorted({o for o in pieces for p in pats if fnmatch.fnmatchcase(o.name, p)}, key=lambda o: list(home).index(o.name))
        for o in pieces:
            o.hide_render = o not in group
        # lay out: columns along Y (each piece's own width plus a gap), rows along +X (back rows further away)
        y, row, x, row_depth, col = 0.0, 0, 0.0, 0.0, 0
        for o in group:
            o.location = home[o.name]
            bpy.context.view_layer.update()
            mn, mx = _bbox([o])
            if col == cols:
                x += row_depth + 6.0
                y, row_depth, col = 0.0, 0.0, 0
            o.location = home[o.name] + Vector((x - mn.x, y - mn.y, 0.0))
            ystart = y
            y += (mx.y - mn.y) + 3.0
            row_depth = max(row_depth, mx.x - mn.x)
            col += 1
            fx = x - 1.0
            poi_render._figure((fx, ystart + 0.4, 0.0))
        bpy.context.view_layer.update()
        mn, mx = _bbox(group)
        centre = (mn + mx) * 0.5
        radius = (mx - mn).length * 0.5
        sun_data = bpy.data.lights.get("POIR_Sun") or bpy.data.lights.new("POIR_Sun", "SUN")
        sun_data.energy = 4.5
        sun_data.color = (1.0, 0.9, 0.76)
        sun = poi_render._add("POIR_Sun", sun_data)
        sun.rotation_euler = (math.radians(55), 0.0, math.radians(-55))
        gm = bpy.data.meshes.new("POIR_Ground")
        s = radius * 6 + 50
        gm.from_pydata([(-s, -s, 0), (s, -s, 0), (s, s, 0), (-s, s, 0)], [], [(0, 1, 2, 3)])
        g = poi_render._add("POIR_Ground", gm)
        g.location = (centre.x, centre.y, -0.01)
        gm.materials.append(poi_render._mat("POIR_GroundMat", (0.06, 0.07, 0.045), 1.0))
        cam_data = bpy.data.cameras.get("POIR_Cam") or bpy.data.cameras.new("POIR_Cam")
        cam_data.lens = 32
        cam_data.clip_end = 3000
        cam = poi_render._add("POIR_Cam", cam_data)
        scene.camera = cam
        hfov = 2 * math.atan(36.0 / 2 / cam_data.lens)
        for label, direction in (("front", Vector((-1.0, -0.12, 0.28))), ("three_quarter", Vector((-0.8, -0.65, 0.55)))):
            dist = radius / math.sin(hfov / 2) * 0.95
            poi_render._look(cam, centre + direction.normalized() * dist, centre - Vector((0, 0, (mx.z - mn.z) * 0.15)))
            path = os.path.join(out_dir, f"lineup_{sheet}_{label}.png")
            scene.render.filepath = path
            bpy.ops.render.render(write_still=True)
            print(f"POI_RUN render {path}")
            paths.append(path)
    poi_render._clear_helpers()
    for o in pieces:
        o.location = home[o.name]
        o.hide_render = False
    return paths


if __name__ == "__main__":
    if not any(o.name.startswith("SM_City_") for o in bpy.data.objects):
        import runpy
        runpy.run_path(os.path.join(HERE, "build_poi_city_kit.py"), run_name="__main__")
    render_lineups()
