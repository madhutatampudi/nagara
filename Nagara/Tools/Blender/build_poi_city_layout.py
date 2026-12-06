"""NAGARA - lay the world 1 hill city out on the real terraced ground (plan 2026-12-01-world1-hill-city-plan.md task 4;
PLACEHOLDER names, STAND-IN kit and temple).

Loads Downloads/Blender/POI/world1_city_heights.json as a ground mesh, instances the kit FBX files and the grand temple from
city_layout_data.py, snaps each piece's base to the ground (the lowest ground under its footprint, so nothing floats: on a
slope the uphill side sinks in; Wall_Slope pieces follow their rising base), and writes
Downloads/Blender/POI/world1_city_layout.json:
    [{"mesh": "SM_City_House_M_Whole", "loc_cm": [x, y, z], "yaw": deg, "scale": s, "tag": ""}, ...]
FRAME of loc_cm and yaw: Unreal's city frame (NagaraTerrain::CityLocalFrame): origin the market gate on the ground, +X up the
axis, +Y to the right looking uphill (left-handed), yaw in Unreal degrees. Blender is right-handed, so the scene here mirrors
y and yaw (Blender y = -Unreal y).
Markers (mesh ""): street_<i> (the street centreline, in order), climb_spawn, boss_add, door_back; the temple is tag "temple".

Headless:  Tools/Blender/run_poi.ps1 -Build build_poi_city_layout.py -City        (the --city checks, poi_check.check_city)
Renders:   $env:NAGARA_CITY_RENDER = "1" before the same command (Saved/Review/poi/city_layout/).
Empty layout (the checks' RED run): $env:NAGARA_CITY_EMPTY = "1".
"""
import glob
import importlib
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import poi_kit  # noqa: E402
import city_layout_data as D  # noqa: E402

importlib.reload(poi_kit)
importlib.reload(D)

POI = poi_kit.EXPORT_DIR
HEIGHTS = os.path.join(POI, "world1_city_heights.json")
OUT = os.path.join(POI, "world1_city_layout.json")
TEMPLE = "SM_POI_GrandTemple"
SLOPE_RISE = {"SM_City_Wall_Slope_A": 2.0, "SM_City_Wall_Slope_B": 4.0}
WALL_LEN = 10.0


# ====================================================================== ground
class Ground:
    """The exported heights (Unreal city frame, cm) as a height function in metres and a Blender mesh."""

    def __init__(self, path):
        with open(path, encoding="utf-8") as fh:
            d = json.load(fh)
        self.w, self.h, self.cell = d["w"], d["h"], d["cell_cm"] / 100.0
        self.x0, self.y0 = d["x0_cm"] / 100.0, d["y0_cm"] / 100.0
        self.z = [v / 100.0 for v in d["z"]]

    def at(self, x, y):
        """Ground height (m) at Unreal city (x, y), bilinear, clamped to the grid."""
        fx = min(max((x - self.x0) / self.cell, 0.0), self.w - 1.001)
        fy = min(max((y - self.y0) / self.cell, 0.0), self.h - 1.001)
        c, r = int(fx), int(fy)
        tx, ty = fx - c, fy - r
        z = self.z
        a = z[r * self.w + c] * (1 - tx) + z[r * self.w + c + 1] * tx
        b = z[(r + 1) * self.w + c] * (1 - tx) + z[(r + 1) * self.w + c + 1] * tx
        return a * (1 - ty) + b * ty

    def mesh(self):
        verts, faces = [], []
        for r in range(self.h):
            for c in range(self.w):
                x, y = self.x0 + c * self.cell, self.y0 + r * self.cell
                verts.append((x, -y, self.z[r * self.w + c]))        # Blender y = -Unreal y
        for r in range(self.h - 1):
            for c in range(self.w - 1):
                i = r * self.w + c
                faces.append((i, i + self.w, i + self.w + 1, i + 1))   # counter-clockwise from above after the y mirror
        me = bpy.data.meshes.new("CITY_Ground")
        me.from_pydata(verts, [], faces)
        obj = bpy.data.objects.new("CITY_Ground", me)
        bpy.context.scene.collection.objects.link(obj)
        mat = bpy.data.materials.get("CITY_GroundMat") or bpy.data.materials.new("CITY_GroundMat")
        mat.use_nodes = True
        bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        bsdf.inputs["Base Color"].default_value = (0.075, 0.08, 0.05, 1.0)
        bsdf.inputs["Roughness"].default_value = 1.0
        me.materials.append(mat)
        return obj


# ====================================================================== kit sources
def load_source(name, src):
    """Import <name>.fbx once into the hidden CITY_Src collection: the mesh, its UCX_ hulls, any SOCKET_ empties."""
    if name in src:
        return src[name]
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(POI, name + ".fbx"))
    new = [o for o in bpy.data.objects if o not in before]
    coll = bpy.data.collections.get("CITY_Src")
    for o in new:
        for c in list(o.users_collection):
            c.objects.unlink(o)
        coll.objects.link(o)
    mesh = next(o for o in new if o.type == "MESH" and o.name.split(".")[0] == name)
    for slot in mesh.material_slots:        # preview look by role (the FBX brings plain materials)
        if slot.material is not None:
            slot.material = poi_kit.preview_material(slot.material.name.split(".")[0])
    hulls = [o for o in new if o.type == "MESH" and o.name.startswith("UCX_")]
    inv = mesh.matrix_world.inverted()
    src[name] = dict(mesh=mesh, hulls=[(h.data, inv @ h.matrix_world) for h in hulls])
    bb = [Vector(c) for c in mesh.bound_box]
    src[name]["box"] = (min(p.x for p in bb), max(p.x for p in bb), min(p.y for p in bb), max(p.y for p in bb))
    return src[name]


def snap_z(ground, name, x, y, yaw, box):
    """The lowest base height that keeps every footprint sample on or under the ground: z = min(ground - base offset)."""
    x0, x1, y0, y1 = box
    if name.startswith("SM_City_Wall_Straight"):
        x0, x1 = max(x0, -1.2), min(x1, 1.2)     # walls: the core strip only, so rubble spilled downhill can't sink the wall
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))      # Unreal yaw, Unreal frame
    rise = SLOPE_RISE.get(name, 0.0)
    best = 1e9
    for i in range(9):
        for j in range(9):
            lx = x0 + (x1 - x0) * i / 8
            ly_bl = y0 + (y1 - y0) * j / 8                 # Blender local y; Unreal local y = -ly_bl
            ly = -ly_bl
            wx, wy = x + c * lx - s * ly, y + s * lx + c * ly
            base = rise * min(max(ly_bl / WALL_LEN, 0.0), 1.0) if rise else 0.0   # Wall_Slope: its base rises along local +Y
            best = min(best, ground.at(wx, wy) - base)
    if name.startswith("SM_City_StreetStair"):
        best -= 0.05        # toe 5 cm into the ground, so the first riser stays one step (0.25 m) where the street meets it
    return best


def place(name, x, y, z, yaw, scale, tag, src, objs, entries):
    """One instance (Unreal frame in, Blender object out) and its layout entry."""
    if name:
        s = src[name]
        o = bpy.data.objects.new(f"CI_{len(objs):03d}_{name}", s["mesh"].data)
        bpy.context.scene.collection.objects.link(o)
        o.matrix_world = Matrix.Translation((x, -y, z)) @ Matrix.Rotation(math.radians(-yaw), 4, "Z") @ Matrix.Scale(scale, 4)
        o["city_mesh"] = name
        o["city_tag"] = tag
        objs.append(o)
    entries.append({"mesh": name, "loc_cm": [round(x * 100, 1), round(y * 100, 1), round(z * 100, 1)],
                    "yaw": round(yaw % 360.0, 2), "scale": scale, "tag": tag})


def build():
    poi_kit.reset_scene()
    for c in list(bpy.data.collections):
        bpy.data.collections.remove(c)
    coll = bpy.data.collections.new("CITY_Src")
    bpy.context.scene.collection.children.link(coll)
    coll.hide_render = True
    coll.hide_viewport = True
    objs, entries, src = [], [], {}
    if os.environ.get("NAGARA_CITY_EMPTY"):
        with open(OUT, "w", encoding="utf-8") as fh:
            json.dump([], fh)
        print(f"POI_CITY empty layout -> {OUT}")
        return
    ground = Ground(HEIGHTS)
    ground.mesh()

    def put(name, x, y, yaw, tag="", scale=1.0, z=None):
        if name:
            load_source(name, src)
            if z is None:
                z = snap_z(ground, name, x, y, yaw, src[name]["box"])
        place(name, x, y, z, yaw, scale, tag, src, objs, entries)

    # the temple and what hangs off its sockets (sockets: temple local, Blender frame)
    import build_poi_temple as T
    tx, ty, tyaw = D.TEMPLE
    put(TEMPLE, tx, ty, tyaw, "temple", z=D.TEMPLE_Z)
    socks = T.sockets()
    c, s = math.cos(math.radians(tyaw)), math.sin(math.radians(tyaw))

    def from_temple(p):
        lx, ly = p[0], -p[1]                    # Blender local y -> Unreal local y
        return tx + c * lx - s * ly, ty + s * lx + c * ly, D.TEMPLE_Z + p[2]

    for i in range(1, 4):
        (p, yaw) = socks[f"SOCKET_Shrine_{i}"]
        x, y, z = from_temple(p)
        put(f"SM_City_Shrine_{'ABC'[i - 1]}", x, y, tyaw - math.degrees(yaw), z=z)
    for i in range(1, 6):
        (p, yaw) = socks[f"SOCKET_Niche_{i}"]
        x, y, z = from_temple(p)
        put(f"SM_City_Niche_{'AB'[i % 2]}", x, y, tyaw - math.degrees(yaw), z=z)
    for i in range(1, 5):
        (p, yaw) = socks[f"SOCKET_BossAdd_{i}"]
        x, y, z = from_temple(p)
        put("", x, y, tyaw - math.degrees(yaw), "boss_add", z=z)
    (p, yaw) = socks["SOCKET_BackDoor"]
    x, y, z = from_temple(p)
    put("", x, y, tyaw - math.degrees(yaw), "door_back", z=z)

    # wall: towers, gates, runs
    for name, x, y, yaw in D.TOWERS:
        put(name, x, y, yaw)
    for name, x, y, yaw, _half in D.GATES:
        put(name, x, y, yaw)
    for side, a, b, variants in D.WALL_RUNS:
        n = max(1, math.ceil((b - a) / (WALL_LEN - 0.4)))
        step = (b - a - WALL_LEN) / (n - 1) if n > 1 else 0.0
        for k in range(n):
            u0 = a + k * step if n > 1 else (a + b - WALL_LEN) / 2
            v = variants[k % len(variants)]
            if side in ("front", "back"):
                x, y, yaw = (D.X0 if side == "front" else D.X1), u0 + WALL_LEN / 2, (0.0 if side == "front" else 180.0)
                put("SM_City_Wall_" + (v if v.startswith("Breach") else "Straight_" + v), x, y, yaw)
                continue
            y = -D.Y0 if side == "left" else D.Y0
            rise = ground.at(u0 + WALL_LEN, y) - ground.at(u0, y)
            if v == "Slope" or (rise >= 1.0 and not v.startswith("Breach")):
                # sloped ground: Wall_Slope (pivot at its low end, its base rising along Blender local +Y = up the axis)
                put("SM_City_Wall_Slope_" + ("B" if rise >= 3.0 else "A"), u0, y, 90.0)
            else:
                put("SM_City_Wall_" + (v if v.startswith("Breach") else "Straight_" + v), u0 + WALL_LEN / 2, y,
                    90.0 if (k % 2 == 0 or v.startswith("Breach")) else 270.0)

    for name, x, y, yaw in D.HOUSES + D.MARKET + D.STREET_PIECES + D.TERRACE_WALLS:
        put(name, x, y, yaw)

    # markers: the street centreline on its walking surface, climb spawns on the ground
    for i, (x, y) in enumerate(D.STREET):
        put("", x, y, 0.0, f"street_{i}", z=surface(x, y, objs, ground))
    for x, y in D.CLIMB_SPAWNS:
        put("", x, y, 0.0, "climb_spawn", z=surface(x, y, objs, ground))

    with open(OUT, "w", encoding="utf-8") as fh:
        json.dump(entries, fh, indent=0)
    meshes = sum(1 for e in entries if e["mesh"])
    print(f"POI_CITY layout {len(entries)} entries ({meshes} instances, {len(src)} meshes) -> {OUT}")
    if os.environ.get("NAGARA_CITY_RENDER"):
        render(ground)


def surface(x, y, objs, ground):
    """The walking surface at Unreal (x, y): the highest of the ground and any street piece or temple under it (below 40 m)."""
    best = ground.at(x, y)
    for o in objs:
        name = o["city_mesh"]
        if name != TEMPLE and not name.startswith(("SM_City_StreetStair", "SM_City_Paving", "SM_City_StreetRamp")):
            continue
        inv = o.matrix_world.inverted()
        lo = inv @ Vector((x, -y, best + 40.0))
        ok, hit, _, _ = o.ray_cast(lo, (inv.to_3x3() @ Vector((0, 0, -1))).normalized(), distance=80.0)
        if ok:
            wz = (o.matrix_world @ hit).z
            if wz < best + 12.0:
                best = max(best, wz)
    return best


# ====================================================================== renders (preview only)
def render(ground):
    import poi_render
    out = "D:/AI/Game/Nagara/Saved/Review/poi/city_layout"
    os.makedirs(out, exist_ok=True)
    scene = bpy.context.scene
    poi_render._engine(scene)
    if hasattr(scene, "eevee") and hasattr(scene.eevee, "taa_render_samples"):
        scene.eevee.taa_render_samples = 32
    scene.render.resolution_x, scene.render.resolution_y = 1600, 900
    scene.render.image_settings.file_format = "PNG"
    world = bpy.data.worlds.get("POIR_World") or bpy.data.worlds.new("POIR_World")
    world.use_nodes = True
    bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs["Color"].default_value = (0.30, 0.40, 0.42, 1.0)
    bg.inputs["Strength"].default_value = 0.6
    scene.world = world
    sun_data = bpy.data.lights.get("POIR_Sun") or bpy.data.lights.new("POIR_Sun", "SUN")
    sun_data.energy = 4.5
    sun_data.color = (1.0, 0.88, 0.72)
    sun = poi_render._add("POIR_Sun", sun_data)
    sun.rotation_euler = (math.radians(55), 0.0, math.radians(-35))
    cam_data = bpy.data.cameras.get("POIR_Cam") or bpy.data.cameras.new("POIR_Cam")
    cam_data.clip_end = 3000
    cam = poi_render._add("POIR_Cam", cam_data)
    scene.camera = cam
    for x, y in [(8.0, -2.0), (40.0, -3.0), (70.0, 12.0), (100.0, 4.0)]:          # 1.8 m figures for scale
        poi_render._figure((x, -y, surface(x, y, [o for o in bpy.data.objects if "city_mesh" in o], ground)))

    def eye(x, y, up):
        return Vector((x, -y, ground.at(x, y) + up))

    shots = [  # name, eye (Unreal x, y, height above ground), target (Unreal x, y, z), lens
        ("market", eye(4.0, -4.0, 1.7), Vector((30.0, 4.0, 3.0)), 22),
        ("midclimb", eye(54.0, -10.0, 1.7), Vector((95.0, 0.0, 28.0)), 22),
        ("summit", eye(84.0, 22.0, 1.7), Vector((118.0, 0.0, 38.0)), 20),
        ("top", Vector((100.0, 0.0, 330.0)), Vector((100.0, 0.0, 0.0)), 30),
        ("view300", eye(-260.0, -150.0, 25.0), Vector((90.0, 0.0, 22.0)), 40),
        ("backwall", eye(212.0, 30.0, 1.7), Vector((198.5, 10.0, 27.0)), 24),     # outside the back wall: rubble on the fall
    ]
    for label, e, t, lens in shots:
        cam_data.lens = lens
        poi_render._look(cam, e, Vector((t.x, -t.y, t.z)))
        path = os.path.join(out, f"city_{label}.png")
        scene.render.filepath = path
        bpy.ops.render.render(write_still=True)
        print(f"POI_RUN render {path}")


if __name__ == "__main__":
    build()
