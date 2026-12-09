"""NAGARA - preview renders of the boss hall kit (preview only; stand-in meshes). Builds the kit first (no checks, no export), then
stages it: sheets of pieces against a wall / ceiling slab, a lit torch close-up and a dark "mood" corner of the hall lit only by
fire. Writes <out>/boss_hall/<name>.png at 1024 x 576 (1.8 m figure for scale).
    Tools/Blender/run_poi.ps1 -Build boss_hall_lineup.py
"""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import bpy  # noqa: E402
from mathutils import Vector  # noqa: E402
import build_boss_hall_kit  # noqa: E402
import poi_render  # noqa: E402

OUT = "D:/AI/Game/Nagara/Saved/Review/poi/boss_hall"
RES = (1024, 576)
WARM = (1.0, 0.62, 0.30)


def place(name, loc, yaw=0.0):
    o = bpy.data.objects[name]
    o.location = loc
    o.rotation_euler = (0, 0, yaw)
    o.hide_render = False
    for u in bpy.data.objects:
        if u.name.startswith(f"UCX_{name}_"):
            u.hide_render = True
    return o


def slab(name, mn, mx, rgb=(0.05, 0.05, 0.048)):
    me = bpy.data.meshes.new(name)
    x0, y0, z0 = mn
    x1, y1, z1 = mx
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    me.from_pydata(v, [], f)
    o = poi_render._add("POIR_" + name, me)
    me.materials.append(poi_render._mat("POIR_Wall", rgb, 0.9))
    return o


def flame_at(loc, power=60.0):
    """Flame card + a warm point light (preview of the Unreal pairing)."""
    c = bpy.data.objects["SM_Boss_FlameCard"].copy()
    c.data = c.data
    bpy.context.scene.collection.objects.link(c)
    c.name = "POIR_Flame"
    c.location = loc
    c.hide_render = False
    ld = bpy.data.lights.new("POIR_FL", "POINT")
    ld.energy = power
    ld.color = WARM
    ld.shadow_soft_size = 0.05
    lo = poi_render._add("POIR_FLo", ld)
    lo.location = Vector(loc) + Vector((-0.1, 0, 0.4))


def render(scene, cam, eye, target, path, lens=30):
    cam.data.lens = lens
    poi_render._look(cam, Vector(eye), Vector(target))
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print(f"POI_RUN render {path}")


def setup(sun=True, world=(0.30, 0.40, 0.42), strength=0.6):
    poi_render._clear_helpers()
    scene = bpy.context.scene
    poi_render._engine(scene)
    if hasattr(scene, "eevee") and hasattr(scene.eevee, "taa_render_samples"):
        scene.eevee.taa_render_samples = 32
    scene.render.resolution_x, scene.render.resolution_y = RES
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    w = bpy.data.worlds.get("POIR_World") or bpy.data.worlds.new("POIR_World")
    w.use_nodes = True
    bg = next(n for n in w.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs["Color"].default_value = (*world, 1.0)
    bg.inputs["Strength"].default_value = strength
    scene.world = w
    if sun:
        sd = bpy.data.lights.get("POIR_Sun") or bpy.data.lights.new("POIR_Sun", "SUN")
        sd.energy = 3.0
        sd.color = (1.0, 0.9, 0.78)
        so = poi_render._add("POIR_Sun", sd)
        so.rotation_euler = (math.radians(50), 0.0, math.radians(-50))
    cd = bpy.data.cameras.get("POIR_Cam") or bpy.data.cameras.new("POIR_Cam")
    cd.clip_end = 500
    cam = poi_render._add("POIR_Cam", cd)
    scene.camera = cam
    return scene, cam


def ground(x0, x1, y0, y1):
    me = bpy.data.meshes.new("POIR_Ground")
    me.from_pydata([(x0, y0, 0), (x1, y0, 0), (x1, y1, 0), (x0, y1, 0)], [], [(0, 1, 2, 3)])
    g = poi_render._add("POIR_Ground", me)
    me.materials.append(poi_render._mat("POIR_GroundMat", (0.05, 0.055, 0.04), 1.0))
    return g


def main():
    os.makedirs(OUT, exist_ok=True)
    for dn in ("Cube", "Light", "Camera"):
        if dn in bpy.data.objects:
            bpy.data.objects.remove(bpy.data.objects[dn], do_unlink=True)
    build_boss_hall_kit.build(check=False, export=False)
    names = [o.name for o in bpy.data.objects if o.name.startswith("SM_Boss_") and not o.name.startswith("UCX")]
    for n in names:
        bpy.data.objects[n].hide_render = True
    # --- sheet 1: wall pieces (against a wall at x = 0): relief A, B, grate, banners A, B
    scene, cam = setup()
    ground(-30, 8, -14, 14)
    slab("Wall", (0.0, -12, 0), (1.0, 12, 9))
    place("SM_Boss_WallRelief_A", (0, -8.0, 0))
    place("SM_Boss_WallRelief_B", (0, -4.0, 0))
    place("SM_Boss_Grate_BackDoor_A", (0, 0.0, 0))
    place("SM_Boss_Banner_Torn_A", (0, 3.8, 5.2))
    place("SM_Boss_Banner_Torn_B", (0, 6.2, 5.2))
    place("SM_Boss_Torch_Wall_A", (0, 8.4, 2.3))
    poi_render._figure((-1.5, -2.0, 0.0))
    render(scene, cam, (-13.0, 0.5, 3.4), (0, 0.0, 3.6), os.path.join(OUT, "boss_walls.png"), lens=28)
    scene, cam = setup()
    for n in names:
        bpy.data.objects[n].hide_render = True
    # --- sheet 2: floor pieces
    ground(-30, 30, -20, 20)
    place("SM_Boss_Column_Fallen_A", (0, -5.5, 0), 0.0)
    place("SM_Boss_Rubble_A", (0, 3.0, 0))
    place("SM_Boss_Rubble_B", (0, 8.5, 0))
    poi_render._figure((-3.0, 0.0, 0.0))
    render(scene, cam, (-12.0, 1.0, 5.0), (0.0, 1.5, 0.5), os.path.join(OUT, "boss_floor.png"), lens=28)
    scene, cam = setup()
    for n in names:
        bpy.data.objects[n].hide_render = True
    slab("Ceiling", (-4, -6, 6.0), (4, 6, 6.6))
    ground(-30, 30, -20, 20)
    place("SM_Boss_Chain_Hang_A", (0, -1.8, 6.0))
    place("SM_Boss_Chain_Hang_B", (0, 1.8, 6.0))
    poi_render._figure((-1.5, 0.0, 0.0))
    render(scene, cam, (-8.0, 0.0, 2.2), (0, 0, 3.0), os.path.join(OUT, "boss_chains.png"), lens=32)
    for n in names:
        bpy.data.objects[n].hide_render = True
    # --- torch close-up, lit by its own flame (dark world)
    scene, cam = setup(sun=False, world=(0.02, 0.03, 0.035), strength=0.2)
    slab("Wall", (0.0, -3, 0), (1.0, 3, 5))
    place("SM_Boss_Torch_Wall_A", (0, 0.0, 2.3))
    flame_at((-0.4662, 0.0, 2.3 + 0.6072), 40.0)
    render(scene, cam, (-2.6, -1.0, 2.6), (-0.2, 0.0, 2.6), os.path.join(OUT, "boss_torch_lit.png"), lens=40)
    # --- mood corner of the hall: wall, torches, banner, relief, brazier, dais, chain
    scene, cam = setup(sun=False, world=(0.02, 0.03, 0.035), strength=0.2)
    for n in names:
        bpy.data.objects[n].hide_render = True
    ground(-30, 8, -14, 14)
    slab("Wall", (0.0, -12, 0), (1.0, 12, 12))
    place("SM_Boss_WallRelief_A", (0, -6.0, 0))
    place("SM_Boss_WallRelief_B", (0, 6.0, 0))
    place("SM_Boss_Grate_BackDoor_A", (0, 0.0, 0))
    place("SM_Boss_Banner_Torn_A", (0, -2.7, 7.0))
    place("SM_Boss_Banner_Torn_B", (0, 2.7, 7.0))
    for y in (-9.5, -3.4, 3.4, 9.5):
        place_t = bpy.data.objects["SM_Boss_Torch_Wall_A"].copy()
        bpy.context.scene.collection.objects.link(place_t)
        place_t.name = "POIR_Torch"
        place_t.location = (0, y, 2.3)
        place_t.hide_render = False
        flame_at((-0.4662, y, 2.3 + 0.6072), 55.0)
    for sy in (-4.5, 4.5):
        place("SM_Boss_Rubble_A" if sy < 0 else "SM_Boss_Rubble_B", (-1.8, sy * 1.6, 0.0))
    place("SM_Boss_Brazier_Tall_A", (-6.0, 0.0, 0))
    flame_at((-6.0, 0.0, 1.27), 90.0)
    place("SM_Boss_Chain_Hang_A", (-4.0, -7.0, 8.0))
    poi_render._figure((-9.0, 2.0, 0.0))
    render(scene, cam, (-22.0, 0.0, 2.8), (0, 0, 4.0), os.path.join(OUT, "boss_mood.png"), lens=24)
    # --- the far end: dais + throne, bones, fungus, the anchor chain (dark, cold, fungus glow as the accent)
    scene, cam = setup(sun=False, world=(0.03, 0.05, 0.06), strength=0.5)
    for n in names:
        bpy.data.objects[n].hide_render = True
    ground(-30, 30, -20, 20)
    slab("Wall", (4.0, -12, 0), (5.0, 12, 10))
    place("SM_Boss_Dais_Altar_A", (0, 0.0, 0))
    place("SM_Boss_Throne", (0.3, 0.0, 0.66))
    place("SM_Boss_Bones_B", (-4.6, 2.2, 0.0), 0.6)
    place("SM_Boss_Bones_C", (-4.4, -2.4, 0.0), 0.3)
    place("SM_Boss_Chain_Anchor", (-5.5, 0.0, 0.0), 0.0)
    place("SM_Boss_Fungus_B", (-2.9, 3.2, 0.0))
    place("SM_Boss_Fungus_A", (-3.3, -3.4, 0.0))
    place("SM_Boss_Fungus_C", (-3.0, 2.7, 0.0))
    for fx, fy, p in ((-2.9, 3.2, 70), (-3.3, -3.4, 30), (0.0, 0.0, 120)):
        ld = bpy.data.lights.new("POIR_FG", "POINT")
        ld.energy = p
        ld.color = (0.2, 1.0, 0.7)
        ld.shadow_soft_size = 0.2
        lo = poi_render._add("POIR_FGo", ld)
        lo.location = (fx, fy, 0.9 if p != 120 else 2.5)
    for ly in (-2.2, 2.2):
        flame_at((-3.0, ly, 1.45), 25.0)
    poi_render._figure((-5.0, -1.0, 0.0))
    render(scene, cam, (-12.5, -6.5, 3.2), (0.0, 0.0, 1.6), os.path.join(OUT, "boss_throne.png"), lens=26)
    # --- bones, fungus, mask relief close sheet
    scene, cam = setup()
    for n in names:
        bpy.data.objects[n].hide_render = True
    ground(-30, 30, -20, 20)
    slab("Wall", (0.0, -12, 0), (1.0, 12, 10))
    place("SM_Boss_MaskRelief", (0, 0.0, 0.0))
    place("SM_Boss_Bones_A", (-2.0, -3.4, 0.0))
    place("SM_Boss_Bones_B", (-3.0, 3.0, 0.0))
    place("SM_Boss_Bones_C", (-2.2, 1.9, 0.0))
    place("SM_Boss_Fungus_A", (-1.3, -1.9, 0.0))
    place("SM_Boss_Fungus_B", (-1.2, -1.2, 0.0))
    place("SM_Boss_Fungus_C", (-1.1, 1.2, 0.0))
    poi_render._figure((-3.5, 0.0, 0.0))
    render(scene, cam, (-9.0, 0.0, 2.6), (0.0, 0.0, 1.2), os.path.join(OUT, "boss_props.png"), lens=30)


main()
