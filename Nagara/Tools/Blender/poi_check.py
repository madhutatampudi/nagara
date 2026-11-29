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

ROLE_SLOTS = {"Stone", "StoneTrim", "Gold", "Rock", "Wood", "Iron", "Cloth", "Door", "Mist", "Ivy"}   # Ivy: owner 2026-11-29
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
    "SM_POI_GrandTemple": dict(size=((45, 70), (25, 48), (34, 50)), slots={"Stone", "StoneTrim", "Gold", "Door", "Ivy"},
                               min_blocks=600, max_tris=1_500_000, stairs=2, rise=(11, 13), min_ivy=8000,
                               rising_roofs=(3, 2.0, 26.0)),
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
    tbm.free()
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
