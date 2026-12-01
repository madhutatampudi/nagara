"""NAGARA - measure a built POI model (world 1 places, PLACEHOLDER names) against its written spec.

Run inside Blender (via the Blender MCP):
    import sys, importlib; sys.path.insert(0, r"D:/AI/Game/Nagara/Tools/Blender")
    import poi_check; importlib.reload(poi_check); poi_check.check("SM_POI_Proof")

check(name) returns a list of failure strings (empty = pass) and prints one POI_CHECK line per result.
Spec values come from Docs/Design/2026-11-29-world1-dungeon-places-design.md and the part A plan.
Model metadata (custom properties set by the build scripts, metres, model space):
    poi_doors     [[x, y, z, width, height, recess], ...]   threshold centre; the door faces -X
    poi_stairs    [[x0, y0, z0, x1, y1, z1], ...]           stair centrelines, bottom to top
    poi_mouth     [x, y, z, width, height, depth]           cave mouth (caves only)
    poi_footprint [size_x, size_y]
"""
import math

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROLE_SLOTS = {"Stone", "StoneTrim", "Gold", "Rock", "Wood", "Iron", "Cloth", "Door", "Mist", "Ivy", "Rust"}   # Ivy: owner 2026-11-29
# hill city kit (2026-12-01, plan 2026-12-01-world1-hill-city-plan.md task 1): the design's role list plus Rust (rusted market
# metal replaces the clean Iron look in the city). No Iron, Door or Mist in the city.
KIT_SLOTS = {"Stone", "StoneTrim", "Rock", "Gold", "Wood", "Cloth", "Ivy", "Rust"}
KIT_MAX_TRIS = 60_000
KIT_PIVOT_TOL = 0.05     # m: the object origin sits at z = 0
KIT_FOOT_RANGE = (-0.35, 0.05)   # m: the mesh's lowest point (paving and sunk rubble reach a little below the ground)
KIT_WALL_BLOCK = 3.0     # m: a wall's collision top along its length (outside its walk gaps)
KIT_WALKIN = (1.5, 4.0)  # m: how far a player gets in through a house doorway before collision stops them (corners: max only)
# temple details split out of the grand temple (2026-12-01, task 2): size (X, Y, Z) ranges in metres; they need poi_footprint
KIT_FAMILY_SIZE = {"Shrine_": ((4.0, 6.5), (4.0, 6.5), (5.0, 11.0)), "Niche_": ((0.3, 1.0), (1.8, 2.6), (3.5, 4.6))}
MAX_SLOTS = 6
THRESHOLD_TOL = 0.05     # m: the main door's threshold sits at z = 0
STEP_MAX = 0.26          # m: largest height change between stair samples 0.1 m apart (steps are 0.25 m)
STAIR_SAMPLE = 0.10      # m between stair samples
UCX_TOL = 0.30           # m: the collision ramp lies within this of the visible stair surface
HEADROOM = 2.2           # m clear above every stair sample (hero is about 1.8 m)
FOOT = 0.12              # m: the width a foot spans when the walking surface is sampled
DOOR_INSET = 0.30        # m: door rays stay this far inside the opening's edges
APPROACH_CLEAR = 2.0     # m clear in front of every door (it faces -X)
MASK = "POI_Mask"

# size: (min, max) metres for X depth, Y width, Z height
# doors: (width range, height range, minimum recess); mouth: (width, height, depth) ranges; behind: shell metres behind the back
SPECS = {
    "SM_POI_Proof": dict(size=((6, 11), (6, 10), (8, 11)), slots={"Stone", "StoneTrim", "Gold", "Door"}, min_blocks=60,
                         max_tris=300_000, doors=((3.0, 4.5), (4.0, 6.5), 0.4), stairs=1),
    # owner 2026-11-29: one big temple the player walks through (not a dungeon door): walk lines run from the stair foot into
    # the sanctum with no step over STEP_MAX, HEADROOM clear of geometry and of collision; the halls' roofs rise to the tower
    # 2026-12-01 hill city plan task 2: the temple grows to 40-45 m and its hall becomes the boss arena (temple= checks below);
    # the main body is held to 800k triangles (the shrines and niches are separate SM_City_* kit pieces)
    "SM_POI_GrandTemple": dict(size=((80, 120), (40, 75), (50, 62)), slots={"Stone", "StoneTrim", "Gold", "Door", "Ivy"},
                               min_blocks=600, max_tris=800_000, stairs=2, rise=(11, 13), min_ivy=8000,
                               rising_roofs=(3, 2.0, 38.0), temple=dict(tower=(40.0, 45.0), arena=25.0, headroom=8.0,
                                                                        level=0.10, boss_adds=4)),
    # 2026-11-30: Ivy replaces Wood (owner at gate A: moss and leafy vines on the buildings; at most 6 slots). The raiders'
    # timber lives on the separate prop meshes (barricade, rack).
    "SM_POI_RaidersKeep": dict(size=((14, 30), (24, 45), (10, 18)), slots={"Stone", "StoneTrim", "Gold", "Iron", "Door", "Ivy"},
                               min_blocks=500, max_tris=1_500_000, doors=((3.5, 4.5), (5.5, 6.5), 8.0), stairs=0, min_ivy=2000),
    # raider props for the keep (separate meshes, placed by Part B): size only, as the plan says, plus the universal checks;
    # moss=False: the raiders brought them (fresh timber and cloth), so the ruins' moss rule does not apply (2026-11-30)
    "SM_POI_Raider_Barricade": dict(size=((0.8, 3.2), (1.6, 3.6), (0.8, 2.2)), slots={"Wood", "Iron"}, min_blocks=0, max_tris=60_000, moss=False),
    "SM_POI_Raider_Banner": dict(size=((0.2, 1.6), (0.5, 2.2), (2.5, 5.0)), slots={"Wood", "Cloth", "Iron"}, min_blocks=0, max_tris=60_000, moss=False),
    "SM_POI_Raider_Brazier": dict(size=((0.5, 1.6), (0.5, 1.6), (0.6, 1.6)), slots={"Iron", "Wood"}, min_blocks=0, max_tris=60_000, moss=False),
    "SM_POI_Raider_Rack": dict(size=((0.4, 1.6), (1.2, 3.0), (1.2, 2.6)), slots={"Wood", "Iron"}, min_blocks=0, max_tris=60_000, moss=False),
    "SM_POI_MossCave": dict(size=((12, 30), (14, 30), (9, 18)), slots={"Rock", "Stone", "Gold", "Mist"}, min_blocks=0,
                            max_tris=1_500_000, mouth=((7, 9), (5.5, 7), (6, 8)), behind=6.0),
    "SM_POI_WaterfallCave": dict(size=((10, 28), (12, 28), (8, 16)), slots={"Rock", "Mist"}, min_blocks=0,
                                 max_tris=1_000_000, mouth=((5, 8), (4, 6), (6, 8)), behind=6.0),
    "SM_POI_Watchtower": dict(size=((7, 11), (7, 11), (14, 18)), slots={"Stone", "StoneTrim", "Gold", "Door", "Wood"},
                              min_blocks=300, max_tris=800_000, doors=((1.6, 2.4), (2.8, 3.6), 0.5), stairs=0),
}


def _in(v, rng):
    return rng[0] <= v <= rng[1]


def _bvh(objs):
    bm = bmesh.new()
    for o in objs:
        tmp = bmesh.new()
        tmp.from_mesh(o.data)
        tmp.transform(o.matrix_world)
        m = bpy.data.meshes.new("_poi_check_tmp")
        tmp.to_mesh(m)
        tmp.free()
        bm.from_mesh(m)
        bpy.data.meshes.remove(m)
    tree = BVHTree.FromBMesh(bm)
    return tree, bm


def _islands(bm):
    parent = list(range(len(bm.verts)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    bm.verts.index_update()
    for e in bm.edges:
        a, b = find(e.verts[0].index), find(e.verts[1].index)
        if a != b:
            parent[a] = b
    return len({find(v.index) for v in bm.verts if v.link_faces})


def _convex(o):
    me = o.data
    pts = [o.matrix_world @ v.co for v in me.vertices]
    for p in me.polygons:
        n = (o.matrix_world.to_3x3() @ p.normal).normalized()
        c = o.matrix_world @ p.center
        if any((q - c).dot(n) > 1e-3 for q in pts):
            return False
    return True


def check(name):
    """Check one model, or every mesh matching a wildcard (PowerShell passes `SM_City_*` through unexpanded). Hill city kit
    pieces (SM_City_*) use the kit rules (check_kit); the rest use SPECS."""
    if any(ch in name for ch in "*?["):
        import fnmatch
        names = sorted(o.name for o in bpy.data.objects
                       if o.type == "MESH" and not o.name.startswith("UCX_") and fnmatch.fnmatchcase(o.name, name))
        if not names:
            print(f"POI_CHECK {name} FAIL no model matches")
            return ["no model matches"]
        fails, bad = [], 0
        for n in names:
            f = check(n)
            bad += bool(f)
            fails += f
        print(f"POI_CHECK_SUMMARY {name} models={len(names)} pass={len(names) - bad} fail={bad}")
        return fails
    if name.startswith("SM_City_"):
        return check_kit(name)
    fails = []
    spec = SPECS.get(name)
    obj = bpy.data.objects.get(name)
    if spec is None:
        fails.append("no spec")
    elif obj is None or obj.type != "MESH":
        fails.append("object missing")
    else:
        fails += _check(obj, spec, name)
    for f in fails:
        print(f"POI_CHECK {name} FAIL {f}")
    if not fails:
        print(f"POI_CHECK {name} PASS")
    return fails


def _check(obj, spec, name):
    fails = []
    me = obj.data
    pts = [obj.matrix_world @ v.co for v in me.vertices]
    mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    dims = mx - mn
    for axis, label in ((0, "X depth"), (1, "Y width"), (2, "Z height")):
        if not _in(dims[axis], spec["size"][axis]):
            fails.append(f"{label} {dims[axis]:.2f} m outside {spec['size'][axis]}")

    slots = [s.material.name if s.material else "" for s in obj.material_slots]
    if len(slots) > MAX_SLOTS:
        fails.append(f"{len(slots)} material slots > {MAX_SLOTS}")
    bad = [s for s in slots if s not in spec["slots"] or s not in ROLE_SLOTS]
    if bad:
        fails.append(f"slots not allowed: {bad}")

    if "min_ivy" in spec:
        ivy = slots.index("Ivy") if "Ivy" in slots else -1
        count = sum(1 for p in me.polygons if p.material_index == ivy) if ivy >= 0 else 0
        if count < spec["min_ivy"]:
            fails.append(f"{count} Ivy faces (vines, leaves, moss) < {spec['min_ivy']}: the owner wants moss and leafy vines")

    if "rising_roofs" in spec:
        # a Hindu temple reads as a mountain range: from the entrance inward each roof stands higher, up to the tower
        count, step, summit = spec["rising_roofs"]
        line = list(obj.get("poi_roof_line", []))
        if len(line) < count:
            fails.append(f"{len(line)} roofs on the roof line < {count} (poi_roof_line: hall centres, entrance to sanctum)")
        else:
            rtree, rbm = _bvh([obj])
            hs = []
            for x in line:
                # the roof's height is its highest point across the hall (a single ray can slip through a joint)
                top = -1e9
                for dx, dy in ((0, 0), (1.0, 0), (-1.0, 0), (0, 1.0), (0, -1.0), (0, 2.0), (0, -2.0)):
                    hit, _, _, _ = rtree.ray_cast(Vector((x + dx, dy, 200.0)), Vector((0, 0, -1)), 400.0)
                    if hit is not None:
                        top = max(top, hit.z)
                hs.append(top)
            rbm.free()
            for i in range(len(hs) - 1):
                if hs[i + 1] - hs[i] < step:
                    fails.append(f"roofs do not rise toward the tower: {hs[i]:.1f} m then {hs[i + 1]:.1f} m (need +{step})")
                    break
            if hs[-1] < summit:
                fails.append(f"tower top {hs[-1]:.1f} m < {summit}")

    me.calc_loop_triangles()
    tris = len(me.loop_triangles)
    if tris > spec["max_tris"]:
        fails.append(f"{tris} triangles > {spec['max_tris']}")

    attr = me.color_attributes.get(MASK)
    if attr is None:
        fails.append(f"no {MASK} colour attribute")
    elif spec.get("moss", True) and not any(c.color[0] > 0.5 for c in attr.data):
        fails.append(f"{MASK} has no moss (R > 0.5) anywhere")
    elif not any(c.color[3] < 0.3 for c in attr.data):
        # A = contact shadow at the foot of each short piece: what makes a stair read as steps in Unreal
        fails.append(f"{MASK} has no contact shadow (A < 0.3) anywhere")

    used = set()
    for p in me.polygons:
        used.update(p.vertices)
    if len(used) != len(me.vertices):
        fails.append(f"{len(me.vertices) - len(used)} loose vertices")

    bm = bmesh.new()
    bm.from_mesh(me)
    blocks = _islands(bm)
    bm.free()
    if blocks < spec["min_blocks"]:
        fails.append(f"{blocks} separate pieces < {spec['min_blocks']} (walls must be stacked blocks)")

    ucx = [o for o in bpy.data.objects if o.name.startswith(f"UCX_{name}_") and o.type == "MESH"]
    if not ucx:
        fails.append("no UCX collision hulls")
    for o in ucx:
        if not _convex(o):
            fails.append(f"{o.name} is not convex")

    tree, tbm = _bvh([obj])
    slot_of_face = [p.material_index for p in me.polygons]
    doors = [list(d) for d in obj.get("poi_doors", [])]
    if "doors" in spec:
        if not doors:
            fails.append("no poi_doors metadata")
        for i, (x, y, z, w, h, recess) in enumerate(doors):
            if i == 0 and abs(z) > THRESHOLD_TOL:
                fails.append(f"main door threshold z {z:.3f} not at 0")
            # the door faces -X: standing on its threshold, the way out toward -X is clear for APPROACH_CLEAR metres
            for v in (0.4, 1.2, 1.7):
                hit, _, _, dist = tree.ray_cast(Vector((x - 0.02, y, z + v)), Vector((-1, 0, 0)), APPROACH_CLEAR)
                if hit is not None:
                    fails.append(f"door {i}: the way out toward -X is blocked {dist:.2f} m from the threshold at height {v}")
                    break
            if i == 0:
                wr, hr, min_recess = spec["doors"]
                if not _in(w, wr) or not _in(h, hr):
                    fails.append(f"door {i} {w:.2f} x {h:.2f} m outside {wr} x {hr}")
                if recess < min_recess:
                    fails.append(f"door {i} recess {recess:.2f} < {min_recess}")
            fails += _door_rays(tree, tbm, slot_of_face, slots, i, x, y, z, w, h, recess)

    if "mouth" in spec:
        mouth = list(obj.get("poi_mouth", []))
        if len(mouth) != 6:
            fails.append("no poi_mouth metadata")
        else:
            x, y, z, w, h, depth = mouth
            (wr, hr, dr) = spec["mouth"]
            if not (_in(w, wr) and _in(h, hr) and _in(depth, dr)):
                fails.append(f"mouth {w:.1f} x {h:.1f} x {depth:.1f} m outside {wr} x {hr} x {dr}")
            if abs(z) > THRESHOLD_TOL:
                fails.append(f"mouth floor z {z:.3f} not at 0")
            fails += _mouth_rays(tree, x, y, z, w, h, depth)
            if mx.x - (x + depth) < spec["behind"]:
                fails.append(f"shell extends {mx.x - (x + depth):.2f} m behind the back < {spec['behind']}")

    stairs = [list(s) for s in obj.get("poi_stairs", [])]
    if spec.get("stairs", 0) and len(stairs) < spec["stairs"]:
        fails.append(f"{len(stairs)} stair lines < {spec['stairs']}")
    if stairs:
        utree, ubm = _bvh(ucx) if ucx else (None, None)
        rises = []
        for i, s in enumerate(stairs):
            f, rise = _stair(tree, utree, i, s)
            fails += f
            rises.append(rise)
        if "rise" in spec and not _in(sum(rises), spec["rise"]):
            fails.append(f"total stair rise {sum(rises):.2f} m outside {spec['rise']}")
        if ubm:
            ubm.free()
    if "temple" in spec:
        fails += _temple(obj, spec["temple"], tree, ucx)
    tbm.free()
    return fails


# ====================================================================== the grand temple's boss hall (2026-12-01, task 2)
SOCKETS_JSON = "D:/AI/Game/Downloads/Blender/POI/{name}_sockets.json"


def sockets_of(obj):
    """{SOCKET_name: world position} for the SOCKET_* empties parented to obj (exported as Unreal static mesh sockets)."""
    bpy.context.view_layer.update()      # parented empties: matrix_world is stale until the view layer updates
    return {c.name: c.matrix_world.translation.copy() for c in obj.children if c.type == "EMPTY" and c.name.startswith("SOCKET_")}


def _temple(obj, t, tree, ucx):
    """Temple contract (plan 2026-12-01-world1-hill-city-plan.md task 2): the tower top 40-45 m above the temple floor (z of
    SOCKET_HallCentre); a t['arena'] m square centred on SOCKET_HallCentre with a level floor (mesh and collision within
    t['level'] m), no hull standing in it and t['headroom'] m clear above it (mesh and collision); the poi_back_walk line runs
    from the front door through the hall past SOCKET_BackDoor (walked as a stair); t['boss_adds'] SOCKET_BossAdd_* sockets on
    the hall floor; the sockets JSON (Task 4 reads it) matches the empties."""
    fails = []
    socks = sockets_of(obj)
    hc = socks.get("SOCKET_HallCentre")
    if hc is None:
        return ["no SOCKET_HallCentre empty parented to the model"]
    floor = hc.z
    top = max((obj.matrix_world @ v.co).z for v in obj.data.vertices) - floor
    if not _in(top, t["tower"]):
        fails.append(f"tower top {top:.2f} m above the temple floor outside {t['tower']}")
    utree, ubm = _bvh(ucx) if ucx else (None, None)
    half, head, tol = t["arena"] / 2, t["headroom"], t["level"]
    if utree is None:
        fails.append("arena: no collision")
    # no hull may stand in the arena box (above the floor, below the headroom)
    for o in ucx:
        ps = [o.matrix_world @ v.co for v in o.data.vertices]
        lo = Vector((min(p.x for p in ps), min(p.y for p in ps), min(p.z for p in ps)))
        hi = Vector((max(p.x for p in ps), max(p.y for p in ps), max(p.z for p in ps)))
        if (lo.x < hc.x + half and hi.x > hc.x - half and lo.y < hc.y + half and hi.y > hc.y - half and
                lo.z < floor + head and hi.z > floor + 0.15):
            fails.append(f"arena: hull {o.name} stands in the {t['arena']:.0f} m square")
            break
    n = int(t["arena"] / 0.5)
    worst_level, worst_head, worst_ucx = None, None, None
    low_head, low_at = 1e9, (0.0, 0.0)
    for i in range(n + 1):
        for j in range(n + 1):
            x, y = hc.x - half + i * t["arena"] / n, hc.y - half + j * t["arena"] / n
            f = _foot(tree, Vector((x, y, floor + 1.0)))
            fz = f.z if f is not None else -1e9
            if abs(fz - floor) > tol:
                if worst_level is None or abs(fz - floor) > abs(worst_level[2] - floor):
                    worst_level = (x, y, fz)
                continue
            up, _, _, _ = tree.ray_cast(Vector((x, y, fz + 0.05)), Vector((0, 0, 1)), 60.0)
            if up is not None:
                if up.z - fz < low_head:
                    low_head, low_at = up.z - fz, (x, y)
            if up is not None and up.z - fz < head and (worst_head is None or up.z - fz < worst_head[2]):
                worst_head = (x, y, up.z - fz)
            if utree is not None:
                uh, _, _, _ = utree.ray_cast(Vector((x, y, floor + 0.3)), Vector((0, 0, -1)), 0.3 + 2 * tol)
                uu, _, _, _ = utree.ray_cast(Vector((x, y, floor + 0.3)), Vector((0, 0, 1)), head - 0.3)
                if (uh is None or abs(uh.z - floor) > tol or uu is not None) and worst_ucx is None:
                    worst_ucx = (x, y, "no collision floor" if uh is None else
                                 (f"collision floor {uh.z - floor:+.2f} m" if abs(uh.z - floor) > tol else
                                  f"collision {uu.z - floor:.2f} m above the floor"))
    print(f"POI_CHECK {obj.name} INFO tower top {top:.2f} m above the floor; arena {t['arena']:.0f} m square at "
          f"({hc.x:.1f}, {hc.y:.1f}, {floor:.2f}); lowest headroom "
          f"{low_head:.2f} m at ({low_at[0]:.1f}, {low_at[1]:.1f}); "
          f"tris {len(obj.data.loop_triangles)}")
    if worst_level:
        fails.append(f"arena: floor not level at ({worst_level[0]:.1f}, {worst_level[1]:.1f}): "
                     f"{'no floor' if worst_level[2] < -1e8 else f'{worst_level[2] - floor:+.2f} m'} (tolerance {tol})")
    if worst_head:
        fails.append(f"arena: headroom {worst_head[2]:.2f} m < {head} at ({worst_head[0]:.1f}, {worst_head[1]:.1f})")
    if worst_ucx:
        fails.append(f"arena: {worst_ucx[2]} at ({worst_ucx[0]:.1f}, {worst_ucx[1]:.1f})")
    adds = sorted(k for k in socks if k.startswith("SOCKET_BossAdd_"))
    if len(adds) < t["boss_adds"]:
        fails.append(f"{len(adds)} SOCKET_BossAdd_* sockets < {t['boss_adds']}")
    for k in adds:
        p = socks[k]
        f = _foot(tree, p + Vector((0, 0, 1.0)))
        if abs(p.x - hc.x) > half or abs(p.y - hc.y) > half or f is None or abs(f.z - p.z) > tol or abs(p.z - floor) > tol:
            fails.append(f"{k} at ({p.x:.1f}, {p.y:.1f}, {p.z:.2f}) is not on the hall floor")
    bd = socks.get("SOCKET_BackDoor")
    walk = [Vector(p) for p in obj.get("poi_back_walk", [])]
    doors = [list(d) for d in obj.get("poi_doors", [])]
    if bd is None:
        fails.append("no SOCKET_BackDoor")
    elif len(walk) < 2 or not doors:
        fails.append("no poi_back_walk line (front door to SOCKET_BackDoor) or no poi_doors")
    else:
        front = Vector(doors[0][:3])
        if (walk[0] - front).length > 1.0:
            fails.append(f"back walk starts {(walk[0] - front).length:.2f} m from the front door (max 1.0)")
        near = min((bd - (a + (b - a) * max(0.0, min(1.0, (bd - a).dot(b - a) / max(1e-9, (b - a).length_squared)))))
                   .length for a, b in zip(walk, walk[1:]))
        if near > 0.5:
            fails.append(f"back walk passes {near:.2f} m from SOCKET_BackDoor (max 0.5)")
        for i, (a, b) in enumerate(zip(walk, walk[1:])):
            f, _ = _stair(tree, utree, i, [a.x, a.y, a.z, b.x, b.y, b.z])
            fails += ["back walk " + x for x in f]
            if f:
                break
    path = SOCKETS_JSON.format(name=obj.name)
    try:
        import json
        with open(path, encoding="utf-8") as fh:
            data = json.load(fh)
        for k, p in socks.items():
            q = data.get(k)
            if q is None or (Vector(q) - (obj.matrix_world.inverted() @ p)).length > 0.01:
                fails.append(f"sockets JSON {path}: {k} missing or differs from the empty")
                break
    except (OSError, ValueError) as e:
        fails.append(f"sockets JSON {path} unreadable: {e}")
    if ubm:
        ubm.free()
    return fails


def _door_rays(tree, tbm, slot_of_face, slots, i, x, y, z, w, h, recess):
    fails = []
    us = [-w / 2 + DOOR_INSET + k * (w - 2 * DOOR_INSET) / 3 for k in range(4)]
    vs = [DOOR_INSET + k * (h - 2 * DOOR_INSET) / 3 for k in range(4)]
    for u in us:
        for v in vs:
            o = Vector((x - 2.0, y + u, z + v))
            hit, n, fi, dist = tree.ray_cast(o, Vector((1, 0, 0)), 2.0 + recess + 6.0)
            if hit is None:
                fails.append(f"door {i}: ray at u={u:.1f} v={v:.1f} hits no door")
                return fails
            if dist < 2.0 + recess - 0.05:
                fails.append(f"door {i}: blocked {dist - 2.0:.2f} m behind the threshold at u={u:.1f} v={v:.1f} (recess {recess:.2f})")
                return fails
            face_slot = slots[slot_of_face[fi]] if fi < len(slot_of_face) else ""
            if face_slot != "Door":
                fails.append(f"door {i}: first surface is {face_slot or '?'}, not Door, at u={u:.1f} v={v:.1f}")
                return fails
    return fails


def _mouth_rays(tree, x, y, z, w, h, depth):
    for u in (-w / 2 + 1.0, 0.0, w / 2 - 1.0):
        for v in (1.0, h * 0.5, h - 1.0):
            o = Vector((x - 2.0, y + u, z + v))
            hit, n, fi, dist = tree.ray_cast(o, Vector((1, 0, 0)), 2.0 + depth + 20.0)
            if hit is not None and dist < 2.0 + depth - 0.3:
                return [f"mouth blocked {dist - 2.0:.2f} m in at u={u:.1f} v={v:.1f} (depth {depth:.1f})"]
            if hit is None:
                return [f"mouth open straight through at u={u:.1f} v={v:.1f} (no sealed back)"]
    return []


def _foot(tree, start):
    """The walking surface under a foot: the highest of five downward rays across FOOT metres (a stone joint a few
    millimetres wide cannot swallow a foot, a missing step can)."""
    best = None
    for dx, dy in ((0, 0), (FOOT / 2, 0), (-FOOT / 2, 0), (0, FOOT / 2), (0, -FOOT / 2)):
        hit, _, _, _ = tree.ray_cast(start + Vector((dx, dy, 0)), Vector((0, 0, -1)), 6.0)
        if hit is not None and (best is None or hit.z > best.z):
            best = Vector((start.x, start.y, hit.z))
    return best


def _stair(tree, utree, i, s):
    fails = []
    x0, y0, z0, x1, y1, z1 = s
    a, b = Vector((x0, y0, z0)), Vector((x1, y1, z1))
    n = max(2, int((Vector((x1 - x0, y1 - y0, 0)).length) / STAIR_SAMPLE) + 1)
    last = None
    first = None
    for k in range(n):
        p = a.lerp(b, k / (n - 1))
        start = Vector((p.x, p.y, (last if last is not None else p.z) + 1.5))
        hit = _foot(tree, start)
        if hit is None:
            fails.append(f"stair {i}: no surface at sample {k}")
            return fails, 0.0
        if last is not None and abs(hit.z - last) > STEP_MAX:
            fails.append(f"stair {i}: step of {abs(hit.z - last):.2f} m at sample {k} (max {STEP_MAX})")
            return fails, 0.0
        up, _, _, _ = tree.ray_cast(hit + Vector((0, 0, 0.05)), Vector((0, 0, 1)), HEADROOM)
        if up is not None:
            fails.append(f"stair {i}: headroom {(up.z - hit.z):.2f} m < {HEADROOM} at sample {k}")
            return fails, 0.0
        if utree is None:
            fails.append(f"stair {i}: no collision to walk on")
            return fails, 0.0
        blocker, _, _, _ = utree.ray_cast(hit + Vector((0, 0, UCX_TOL + 0.05)), Vector((0, 0, 1)), HEADROOM - UCX_TOL)
        if blocker is not None:
            fails.append(f"stair {i}: collision blocks the way {(blocker.z - hit.z):.2f} m above the floor at sample {k}")
            return fails, 0.0
        uh, _, _, ud = utree.ray_cast(hit + Vector((0, 0, UCX_TOL + 0.01)), Vector((0, 0, -1)), 2 * UCX_TOL + 0.02)
        if uh is None:
            fails.append(f"stair {i}: no UCX ramp within {UCX_TOL} m of the surface at sample {k}")
            return fails, 0.0
        if first is None:
            first = hit.z
        last = hit.z
    return fails, last - first


# ====================================================================== hill city kit (2026-12-01)
def check_kit(name):
    """Kit rules for a hill city piece SM_City_<Family>_<Variant> (plan 2026-12-01-world1-hill-city-plan.md, task 1). Fails on:
    more than KIT_MAX_TRIS triangles; more than MAX_SLOTS slots or a slot outside KIT_SLOTS; no Ivy (moss is heavy on every
    piece); no POI_Mask moss; an origin off z = 0 +- KIT_PIVOT_TOL or a lowest point outside KIT_FOOT_RANGE (the pivot is at
    ground level: the piece neither floats nor sinks); no UCX_ hull or a hull that is not convex.
    Wall_* and Gate_*: along the wall (poi_wall_x, default 0; it runs along Y) the highest collision top every 0.5 m is at least
    KIT_WALL_BLOCK, except inside poi_gaps [[y0, y1], ...], which only breaches and gates may have.
    Wall_Breach: needs a poi_walk line over the rubble; every walk line (poi_walk) and stair line (poi_stairs) on any piece is
    walked as a stair: no rise over STEP_MAX between 0.1 m samples, HEADROOM clear, a UCX surface under it.
    House_*: needs poi_walkin [[x, y, z, dx, dy, kind], ...]: from each doorway (kind 0) or broken corner (kind 1) rays at
    0.5 and 1.2 m above it along (dx, dy) hit collision no further than KIT_WALKIN[1] (doorways also no nearer than KIT_WALKIN[0]).
    Shrine_* and Niche_* (temple details, task 2): size inside KIT_FAMILY_SIZE and a poi_footprint."""
    obj = bpy.data.objects.get(name)
    fails = []
    if obj is None or obj.type != "MESH":
        fails.append("object missing")
    else:
        fails = _check_kit(obj, name)
    for f in fails:
        print(f"POI_CHECK {name} FAIL {f}")
    if not fails:
        print(f"POI_CHECK {name} PASS")
    return fails


def _check_kit(obj, name):
    fails = []
    me = obj.data
    family = name[len("SM_City_"):]
    me.calc_loop_triangles()
    tris = len(me.loop_triangles)
    if tris > KIT_MAX_TRIS:
        fails.append(f"{tris} triangles > {KIT_MAX_TRIS}")
    slots = [s.material.name if s.material else "" for s in obj.material_slots]
    if len(slots) > MAX_SLOTS:
        fails.append(f"{len(slots)} material slots > {MAX_SLOTS}")
    bad = [s for s in slots if s not in KIT_SLOTS]
    if bad:
        fails.append(f"slots not allowed: {bad} (kit: {sorted(KIT_SLOTS)})")
    if "Ivy" not in slots:
        fails.append("no Ivy (moss and vines are heavy on every city piece)")
    attr = me.color_attributes.get(MASK)
    if attr is None:
        fails.append(f"no {MASK} colour attribute")
    elif not any(c.color[0] > 0.5 for c in attr.data):
        fails.append(f"{MASK} has no moss (R > 0.5) anywhere")

    if abs(obj.location.z) > KIT_PIVOT_TOL:
        fails.append(f"pivot z {obj.location.z:.3f} not at 0 +- {KIT_PIVOT_TOL}")
    zs = [(obj.matrix_world @ v.co).z for v in me.vertices]
    low = min(zs) if zs else 0.0
    if not _in(low, KIT_FOOT_RANGE):
        fails.append(f"lowest point z {low:.3f} outside {KIT_FOOT_RANGE}: the pivot is not at ground level")

    ucx = [o for o in bpy.data.objects if o.name.startswith(f"UCX_{name}_") and o.type == "MESH"]
    if not ucx:
        fails.append("no UCX collision hulls")
        return fails
    for o in ucx:
        if not _convex(o):
            fails.append(f"{o.name} is not convex")
    utree, ubm = _bvh(ucx)
    tree, tbm = _bvh([obj])

    gaps = [list(g) for g in obj.get("poi_gaps", [])]
    if gaps and not (family.startswith("Wall_Breach") or family.startswith("Gate_")):
        fails.append("poi_gaps on a piece that must block all along (only breaches and gates have gaps)")
    if family.startswith("Wall_") or family.startswith("Gate_"):
        fails += _kit_wall_block(obj, utree, gaps)
    walks = [list(s) for s in obj.get("poi_walk", [])]
    if family.startswith("Wall_Breach") and not walks:
        fails.append("no poi_walk line over the breach rubble")
    for i, s in enumerate(walks + [list(s) for s in obj.get("poi_stairs", [])]):
        f, _ = _stair(tree, utree, i, s)
        fails += [("walk " if i < len(walks) else "stair ") + x for x in f]
    if family.startswith("House_"):
        fails += _kit_walkin(obj, utree)
    for fam, rng in KIT_FAMILY_SIZE.items():
        if family.startswith(fam):
            pts = [obj.matrix_world @ v.co for v in me.vertices]
            for axis, label in ((0, "X"), (1, "Y"), (2, "Z")):
                size = max(p[axis] for p in pts) - min(p[axis] for p in pts)
                if not _in(size, rng[axis]):
                    fails.append(f"{label} size {size:.2f} m outside {rng[axis]}")
            if len(list(obj.get("poi_footprint", []))) != 2:
                fails.append("no poi_footprint metadata")
    ubm.free()
    tbm.free()
    return fails


def _kit_wall_block(obj, utree, gaps):
    fails = []
    pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
    span = list(obj.get("poi_wall_span", [min(p.y for p in pts) + 0.5, max(p.y for p in pts) - 0.5]))
    wx = float(obj.get("poi_wall_x", 0.0))
    y = span[0]
    worst = None
    while y <= span[1] + 1e-6:
        if not any(g[0] <= y <= g[1] for g in gaps):
            top = -1e9
            for dx in (-0.8, -0.4, 0.0, 0.4, 0.8):
                hit, _, _, _ = utree.ray_cast(Vector((wx + dx, y, 80.0)), Vector((0, 0, -1)), 200.0)
                if hit is not None:
                    top = max(top, hit.z)
            if top < KIT_WALL_BLOCK and (worst is None or top < worst[1]):
                worst = (y, top)
        y += 0.5
    if worst is not None:
        fails.append(f"wall collision top {worst[1]:.2f} m < {KIT_WALL_BLOCK} at y {worst[0]:.1f} (it must block)")
    if sum(g[1] - g[0] for g in gaps) > 9.0:
        fails.append("walk gaps wider than 9 m in total")
    return fails


def _kit_walkin(obj, utree):
    fails = []
    entries = [list(e) for e in obj.get("poi_walkin", [])]
    if not entries:
        return ["no poi_walkin metadata (doorways)"]
    if not any(int(e[5]) == 0 for e in entries):
        fails.append("no doorway walk-in (kind 0)")
    for i, (x, y, z, dx, dy, kind) in enumerate(entries):
        d = Vector((dx, dy, 0.0)).normalized()
        side = Vector((-d.y, d.x, 0.0))
        for v in (0.5, 1.2):
            for lat in (-0.3, 0.0, 0.3):
                o = Vector((x, y, z + v)) + side * lat
                hit, _, _, dist = utree.ray_cast(o, d, 30.0)
                dist = 30.0 if hit is None else dist
                if dist > KIT_WALKIN[1]:
                    fails.append(f"walk-in {i}: {dist:.2f} m deep > {KIT_WALKIN[1]} at height {v} (no full interiors)")
                    return fails
                if int(kind) == 0 and dist < KIT_WALKIN[0]:
                    fails.append(f"walk-in {i}: doorway blocked {dist:.2f} m in < {KIT_WALKIN[0]} at height {v}")
                    return fails
    return fails
