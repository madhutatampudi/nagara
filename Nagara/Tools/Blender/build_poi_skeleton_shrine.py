"""NAGARA - Skeleton Shrine (PLACEHOLDER name), world 1: replaces the "OLD TRAPS" sites. STAND-IN art (Meshy later); names, footprint,
pivots and collision are the contract. Brief: .superpowers/sdd/2026-12-10-skeleton-shrine/brief.md, blueprint ref/turnaround.png.

Seven modular pieces (pivot bottom-centre, z = 0, entrance faces -X, metres) and ONE assembled mesh the game places:
  SM_Shrine_RockPlinth  SM_Shrine_MainHall  SM_Shrine_RibcageDome  SM_Shrine_TurretSpire (used twice)  SM_Shrine_Stairs
  SM_Shrine_Prop_MaskKeystone  SM_Shrine_Prop_FungiCluster (HISM scatter; not in the assembled mesh)
  SM_POI_SkeletonShrine = plinth + stairs + hall + dome + 2 turrets + 2 masks + skeletons + chains + roots (no fungi).
Model space of the assembled mesh: origin at the plinth centre, z = 0 ground at the stair foot, the stairs climb along +X from the
-X side (entrance faces -X). The main door is CLOSED (a dark iron panel set back in the arch): the hall is not enterable. The stairs
walk up onto the plinth deck (z = 2.0). Slots (max 6): Stone StoneTrim(slate, trim) Bone Porcelain Iron Ivy(moss, vines, roots);
FungiGlow only on the fungi piece. Headless:
  Tools/Blender/run_poi.ps1 -Build build_poi_skeleton_shrine.py -Check SM_POI_SkeletonShrine -Render SM_POI_SkeletonShrine -Out D:/AI/Game/Nagara/Saved/Review/poi/skeleton_shrine
"""
import importlib
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import poi_kit  # noqa: E402
import poi_city_kit  # noqa: E402

importlib.reload(poi_kit)
importlib.reload(poi_city_kit)
import bmesh  # noqa: E402
import bpy  # noqa: E402
from mathutils import Matrix, Vector, noise  # noqa: E402
from nagara_kit import arch_outline  # noqa: E402
from poi_kit import Model, wall, gate_arch, stairs, rubble  # noqa: E402
from poi_city_kit import axis_rot  # noqa: E402

NAME = "SM_POI_SkeletonShrine"
poi_kit.PREVIEW.setdefault("Bone", dict(color=(0.46, 0.41, 0.32), rough=0.7))
poi_kit.PREVIEW.setdefault("Porcelain", dict(color=(0.78, 0.76, 0.68), rough=0.22))
poi_kit.PREVIEW.setdefault("FungiGlow", dict(color=(0.30, 0.78, 0.82), rough=0.4, emit=1.1))

PX, PY, PLT = 6.0, 7.4, 2.8            # plinth half sizes and deck height
HX = HY = 4.75                          # hall half size
T, HH, ROOF_H = 0.9, 6.0, 1.8           # wall thickness, wall height, roof rise
ROOF_HALF0, ROOF_HALF1 = 5.5, 4.0       # roof half width at the eaves / at the flat top
DOME_R, DOME_H = 3.4, 3.8
DRUM_H = 1.4                            # arched drum under the ribs; the balcony ring sits at its foot
HALL_CX = 0.5                           # hall centre x on the plinth (leaves a forecourt)
STAIR_TOP_X, STEPS = -5.5, 11
STAIR_W = 5.0                           # clear stair width (balustrades outside it)
VEST = 2.9                              # depth of the walkable door vestibule (ends at the closed iron door)
TURRET_XY = (-3.9, 4.9)
ALLOWED = {"Stone", "StoneTrim", "Bone", "Porcelain", "Iron", "Ivy", "FungiGlow", "Bark"}


# ------------------------------------------------------------------ helpers
def tube(m, pts, r0, r1=None, slot="Bone", sides=6, closed=False, smooth=True):
    """A tapered tube along points (closed = a ring)."""
    pts = [Vector(p) for p in pts]
    n = len(pts)
    r1 = r0 if r1 is None else r1
    tmp = bmesh.new()
    rings = []
    for i, p in enumerate(pts):
        t = (pts[(i + 1) % n] - pts[i - 1]) if closed else (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)])
        if t.length < 1e-6:
            t = Vector((0, 0, 1))
        t.normalize()
        ref = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
        b1 = t.cross(ref).normalized()
        b2 = t.cross(b1).normalized()
        r = r0 if closed else r0 + (r1 - r0) * i / max(1, n - 1)
        rings.append([tmp.verts.new(p + (b1 * math.cos(2 * math.pi * k / sides) + b2 * math.sin(2 * math.pi * k / sides)) * r)
                      for k in range(sides)])
    for i in range(n if closed else n - 1):
        a, b = rings[i], rings[(i + 1) % n]
        for k in range(sides):
            tmp.faces.new((a[k], a[(k + 1) % sides], b[(k + 1) % sides], b[k]))
    if not closed:
        tmp.faces.new(list(reversed(rings[0])))
        tmp.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
    m.merge(tmp, slot, smooth)


def bezier(p0, p1, p2, p3, n=12):
    p0, p1, p2, p3 = (Vector(p) for p in (p0, p1, p2, p3))
    return [((1 - t) ** 3) * p0 + 3 * ((1 - t) ** 2) * t * p1 + 3 * (1 - t) * t * t * p2 + t ** 3 * p3 for t in (i / n for i in range(n + 1))]


def skull(m, c, yaw, s=1.0, tilt=0.0):
    """Stylised skull (no gore): cranium, jaw block, two dark eye sockets (Iron)."""
    c = Vector(c)
    rot = Matrix.Rotation(yaw, 3, "Z") @ Matrix.Rotation(tilt, 3, "Y")
    m.lathe(c, [(0.0, -0.085 * s), (0.07 * s, -0.07 * s), (0.105 * s, 0.0), (0.095 * s, 0.07 * s), (0.05 * s, 0.115 * s), (0.0, 0.125 * s)],
            8, "Bone", smooth=True, rot=rot)
    m.block(tuple(c + rot @ Vector((-0.075 * s, 0.0, -0.075 * s))), (0.09 * s, 0.1 * s, 0.05 * s), yaw, "Bone", chips=0, chamfer=0.01, jitter=0)
    for sd in (-1, 1):
        m.block(tuple(c + rot @ Vector((-0.095 * s, sd * 0.038 * s, 0.005 * s))), (0.03 * s, 0.04 * s, 0.04 * s), yaw, "Iron", chips=0,
                chamfer=0.005, jitter=0)


def skeleton(m, base, yaw, s=1.2):
    """A standing skeleton, arms raised toward the viewer; faces local -X turned by yaw. About 2.3 m tall at s = 1.2."""
    b = Vector(base)
    rot = Matrix.Rotation(yaw, 3, "Z")

    def W(x, y, z):
        return b + rot @ Vector((x * s, y * s, z * s))
    tube(m, [W(0.02, 0, 0.95), W(0.0, 0, 1.3), W(-0.02, 0, 1.62)], 0.045 * s, 0.035 * s, "Bone", 5)
    m.block(tuple(W(0.0, 0, 0.93)), (0.3 * s, 0.3 * s, 0.1 * s), yaw, "Bone", chips=0, chamfer=0.02, jitter=0)
    for i in range(5):
        z0 = 1.55 - 0.1 * i
        for sd in (-1, 1):
            pts = [W(0.03 - 0.2 * (1 - math.cos(t)) * 0.6, sd * (0.15 - 0.01 * i) * math.sin(t), z0 - 0.02 * t) for t in (0.0, 0.8, 1.6, 2.4)]
            tube(m, pts, 0.022 * s, 0.015 * s, "Bone", 4, smooth=False)
    skull(m, tuple(W(-0.03, 0, 1.76)), yaw, s, 0.15)
    for sd in (-1, 1):
        tube(m, [W(0, sd * 0.2, 1.55), W(-0.15, sd * 0.55, 1.62), W(-0.35, sd * 0.95, 1.95)], 0.04 * s, 0.025 * s, "Bone", 5)
        tube(m, [W(0, sd * 0.1, 0.93), W(-0.07, sd * 0.13, 0.5), W(-0.12, sd * 0.14, 0.03)], 0.045 * s, 0.03 * s, "Bone", 5)
        m.block(tuple(W(-0.14, sd * 0.14, 0.02)), (0.2 * s, 0.07 * s, 0.04 * s), yaw, "Bone", chips=0, chamfer=0.01, jitter=0)


def arch_fill(m, centre, yaw, hw, spring, rise, d0, slot, depth=0.14):
    outline = [(u * 0.998, max(0.0, v)) for u, v in arch_outline(hw, spring, rise, 12)]
    m.slab(list(reversed(outline)), depth, centre, yaw, slot, d0=d0)


def append(dst, src, off):
    """Copy a built piece into the assembled model at offset off (geometry, slots, collision hulls)."""
    off = Vector(off)
    vmap = {v: dst.bm.verts.new(v.co + off) for v in src.bm.verts}
    for f in src.bm.faces:
        try:
            nf = dst.bm.faces.new([vmap[v] for v in f.verts])
        except ValueError:
            continue
        sl = src.slots[f.material_index]
        nf.material_index = dst.idx("Stone" if sl == "StoneTrim" else sl)   # one slate-tinted stone slot in the assembled mesh (7 slots)
        nf.smooth = f.smooth
    dst.hulls += [[Vector(p) + off for p in h] for h in src.hulls]
    src.bm.free()


# ------------------------------------------------------------------ 1. rock plinth
def plinth_pt(th, z):
    c, s = math.cos(th), math.sin(th)
    x = PX * math.copysign(abs(c) ** 0.45, c)
    y = PY * math.copysign(abs(s) ** 0.45, s)
    k = max(0.0, (PLT - z) / (PLT + 0.3))
    n = noise.noise(Vector((c * 2.3, s * 2.3, z * 0.8))) * 0.3 + noise.noise(Vector((c * 6.0, s * 6.0, z * 2.0))) * 0.14
    j = 1.0 + n * (0.12 + 0.88 * k)
    f = (1.0 + 0.18 * k) * j
    return x * f, y * f


def on_stairs_side(th):
    return math.cos(th) < -0.55 and abs(math.sin(th)) < 0.55


def plinth(name):
    """Jagged rock mass about 15 x 16.4 m, deck z = 2.0 (flat, walkable), foot sunk 0.3 m. Boulders, crags and roots on it."""
    m = Model(name, seed=11)
    N = 56
    zs = [-0.3, 0.3, 1.0, 1.7, 2.3, PLT - 0.15, PLT]
    rings = []
    tmp = bmesh.new()
    for zi, z in enumerate(zs):
        ring = []
        for i in range(N):
            th = 2 * math.pi * i / N
            x, y = plinth_pt(th, z)
            zz = z if zi in (0, len(zs) - 1) else z + m.rng.uniform(-0.06, 0.06)
            ring.append(tmp.verts.new((x, y, zz)))
        rings.append(ring)
    for lo, hi in zip(rings, rings[1:]):
        for i in range(N):
            j = (i + 1) % N
            tmp.faces.new((lo[i], lo[j], hi[j], hi[i]))
    tmp.faces.new(list(reversed(rings[0])))
    tmp.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
    m.merge(tmp, "Stone")
    for _ in range(14):                                          # crags: jagged spikes on the foot
        th = m.rng.uniform(0, 2 * math.pi)
        if on_stairs_side(th):
            continue
        x, y = plinth_pt(th, 0.4)
        m.prism((x * 1.02, y * 1.02, 0.05), 5, m.rng.uniform(0.3, 0.55), m.rng.uniform(0.05, 0.12), m.rng.uniform(1.8, 3.6), "Stone",
                turn=m.rng.uniform(0, 1.2))
    for _ in range(20):                                          # boulders at the foot
        th = m.rng.uniform(0, 2 * math.pi)
        if on_stairs_side(th):
            continue
        x, y = plinth_pt(th, 0.0)
        sz = (m.rng.uniform(1.0, 2.4), m.rng.uniform(1.0, 2.2), m.rng.uniform(0.7, 1.6))
        m.block((x * 1.0, y * 1.0, sz[2] * 0.4 + 0.05), sz, m.rng.uniform(0, 3.1), "Stone", chamfer=0.25, chips=3, chip_depth=(0.2, 0.5),
                tilt=(m.rng.uniform(-0.15, 0.15), m.rng.uniform(-0.15, 0.15)), jitter=0.12)
    for _ in range(18):                                          # roots over the plinth: from the deck edge down the face and out
        th = m.rng.uniform(0, 2 * math.pi)
        if on_stairs_side(th):
            continue
        pts = [Vector((plinth_pt(th, PLT)[0] * 0.88, plinth_pt(th, PLT)[1] * 0.88, PLT + 0.05))]
        w = 0.0
        for k in range(8):
            z = PLT - 0.05 - k * (PLT + 0.1) / 7
            w += m.rng.uniform(-0.05, 0.05)
            x, y = plinth_pt(th + w, z)
            pts.append(Vector((x * 1.015, y * 1.015, z)))
        x, y = plinth_pt(th + w, 0.0)
        out = Vector((x, y, 0)).normalized()
        for k in range(1, 4):
            pts.append(Vector((x, y, 0.05)) + out * k * 0.5 + Vector((m.rng.uniform(-0.2, 0.2), m.rng.uniform(-0.2, 0.2), 0.0)))
        tube(m, pts, m.rng.uniform(0.16, 0.26), 0.05, "Bark", 6)
    # collision: the deck block as a convex hull of the top and foot outlines (the stair top overlaps it)
    pts = []
    for i in range(24):
        th = 2 * math.pi * i / 24
        tx, ty = plinth_pt(th, PLT)
        bx, by = plinth_pt(th, 0.0)
        pts += [(tx * 0.97, ty * 0.97, PLT), (bx * 0.9, by * 0.9, -0.3)]
    m.hull_points(pts)
    m.meta["poi_footprint"] = [2 * PX * 1.2, 2 * PY * 1.2]
    return m


# ------------------------------------------------------------------ 2. main hall
def hall(name):
    """Square stone hall, 9.5 m, walls 6 m + slate hip roof to 7.8 m. Origin on the floor at its centre; the door faces -X.
    Arched front door (closed: dark iron panel set back), gothic side windows, recessed rear arch."""
    m = Model(name, seed=21)
    inside_door, _ = gate_arch(m, (-HX, 0.0, 0.0), 0.0, 1.3, 2.6, 1.5, T, ring=0.4, voussoirs=9, cusps=0, cusp_depth=0.0, gold_key=False)
    arch_fill(m, (-HX, 0.0, 0.0), 0.0, 1.3, 2.6, 1.5, VEST - 0.12, "Iron", 0.14)      # the closed iron door at the end of the vestibule
    for sy in (-1, 1):                                           # vestibule: two side walls, a ceiling and the end wall behind the door
        m.block((-HX + VEST / 2, sy * 1.55, 2.1), (VEST, 0.5, 4.2), 0.0, "Stone", chamfer=0.03, chips=1, jitter=0.0)
    m.block((-HX + VEST / 2, 0.0, 4.35), (VEST, 3.8, 0.5), 0.0, "Stone", chamfer=0.03, chips=1, jitter=0.0)
    m.block((-HX + VEST + 0.15, 0.0, 2.3), (0.3, 3.8, 4.6), 0.0, "Stone", chamfer=0.03, chips=1, jitter=0.0)
    inside_back, _ = gate_arch(m, (HX, 0.0, 0.0), math.pi, 1.5, 3.2, 2.0, T, ring=0.4, voussoirs=9, cusps=0, cusp_depth=0.0, gold_key=False)
    arch_fill(m, (HX, 0.0, 0.0), math.pi, 1.5, 3.2, 2.0, 0.7, "Stone", 0.2)
    win = {}
    for tag, (cx, cy, yaw) in {"S0": (-2.3, -HY, math.pi / 2), "S1": (2.3, -HY, math.pi / 2),
                               "N0": (-2.3, HY, -math.pi / 2), "N1": (2.3, HY, -math.pi / 2)}.items():
        win[tag], _ = gate_arch(m, (cx, cy, 2.0), yaw, 0.6, 1.5, 1.0, T, ring=0.3, voussoirs=7, cusps=0, cusp_depth=0.0, gold_key=False)
        arch_fill(m, (cx, cy, 2.0), yaw, 0.6, 1.5, 1.0, 0.45, "Iron", 0.12)
    for yaw, cx, hw, sp, ri in ((0.0, -HX, 1.3, 2.6, 1.5), (math.pi, HX, 1.5, 3.2, 2.0)):        # solid backing so no gap shows the interior
        arch = [(u, max(0.0, v)) for u, v in arch_outline(hw, sp, ri, 12)]
        m.slab([(-HY + 0.3, 0.0)] + arch + [(HY - 0.3, 0.0), (HY - 0.3, HH), (-HY + 0.3, HH)], 0.45, (cx, 0.0, 0.0), yaw, "Stone", d0=0.4)
    for sy in (-1, 1):                                           # liner above the side windows
        m.block((0.0, sy * (HY - T + 0.25), 5.35), (2 * HX - 1.0, 0.5, 1.4), 0.0, "Stone", chamfer=0.03, chips=0, jitter=0.0)
    kw = dict(hull=False, core=False, missing=0.0, course=(0.6, 0.9), length=(1.3, 2.2), vines=0.15, vine_len=(1.5, 4.0), vine_side=-1, moss=0.3)
    a, b, c, d = (-HX, -HY), (HX, -HY), (HX, HY), (-HX, HY)
    inset = T / 2
    # S wall (u = x + HX), rear E (u = y + HY), N (u = HX - x), front W (u = HY - y); left of a->b is inward
    wall(m, (a[0], a[1] + inset), (b[0], b[1] + inset), 0.0, HH, T,
         holes=[lambda u, z: z >= 2.0 and win["S0"](u - (-2.3 + HX), z - 2.0), lambda u, z: z >= 2.0 and win["S1"](u - (2.3 + HX), z - 2.0)], **kw)
    wall(m, (HX - inset, -HY), (HX - inset, HY), 0.0, HH, T, holes=[lambda u, z: inside_back(u - HY, z)], **kw)
    wall(m, (HX, HY - inset), (-HX, HY - inset), 0.0, HH, T,
         holes=[lambda u, z: z >= 2.0 and win["N0"](u - (HX + 2.3), z - 2.0), lambda u, z: z >= 2.0 and win["N1"](u - (HX - 2.3), z - 2.0)], **kw)
    wall(m, (-HX + inset, HY), (-HX + inset, -HY), 0.0, HH, T, holes=[lambda u, z: inside_door(u - HY, z)], **kw)
    for sx in (-1, 1):                                           # cornice and corner piers
        for sy in (-1, 1):
            m.block((sx * (HX - 0.35), sy * (HY - 0.35), HH / 2), (1.0, 1.0, HH), 0.0, "StoneTrim", chamfer=0.06, chips=2)
    for p0, p1 in ((a, b), (b, c), (c, d), (d, a)):
        wall(m, p0, p1, HH - 0.3, 0.4, T + 0.5, "StoneTrim", hull=False, core=False, missing=0.0, course=(0.4, 0.4), length=(1.5, 2.2))
    for k in range(5):                                           # slate hip roof as stepped courses
        h0 = ROOF_HALF0 + 0.12 + (ROOF_HALF1 - ROOF_HALF0) * k / 5
        h1 = ROOF_HALF0 + 0.12 + (ROOF_HALF1 - ROOF_HALF0) * (k + 1) / 5 + 0.1
        m.prism((0, 0, HH + ROOF_H * k / 5), 4, h0 * 1.4142, h1 * 1.4142, ROOF_H / 5 + 0.02, "StoneTrim", turn=math.pi / 4)
    # walls as boxes around the walkable vestibule (open arch -> 2.9 m corridor -> closed door); the rest of the hall is solid
    sw = HY - 1.3
    for sy in (-1, 1):
        m.hull_box((0, sy * (1.3 + sw / 2), HH / 2), (2 * HX, sw, HH))
    m.hull_box((VEST / 2, 0, HH / 2), (2 * HX - VEST, 2.6, HH))
    m.hull_box((-HX + VEST / 2, 0, 4.2 + (HH - 4.2) / 2), (VEST, 2.6, HH - 4.2))
    m.hull_points([(sx * h, sy * h, HH + z) for h, z in ((ROOF_HALF0, 0.0), (ROOF_HALF1, ROOF_H)) for sx in (-1, 1) for sy in (-1, 1)])
    m.meta["poi_footprint"] = [2 * ROOF_HALF0, 2 * ROOF_HALF0]
    return m


# ------------------------------------------------------------------ 3. ribcage dome
def roof_dz(x, y):
    """Hall roof height under (x, y) relative to the dome foot (dome local z = 0 is 0.1 m above the sunk foot)."""
    half = max(abs(x), abs(y))
    return -0.1 - ROOF_H * min(1.0, max(0.0, (half - ROOF_HALF1) / (ROOF_HALF0 - ROOF_HALF1)))


def dome(name):
    """Ribcage dome: a balcony ring with a bone balustrade round its foot, an arched stone drum (1.4 m) under 12 thick curved ribs that
    meet at a top ring with a finial, three hoops and 8 ribs that flare out as buttresses onto the roof. Origin at the foot of the
    balcony (sits 0.1 m into the roof top). No collision."""
    m = Model(name, seed=31)
    DZ = DRUM_H
    amax = math.radians(82)
    m.prism((0, 0, 0.0), 24, 3.95, 3.9, 0.22, "StoneTrim", turn=0.0)                         # balcony floor
    for k in range(24):                                          # balusters + a rail
        a = 2 * math.pi * (k + 0.5) / 24
        m.lathe((3.78 * math.cos(a), 3.78 * math.sin(a), 0.22), [(0.07, 0.0), (0.05, 0.15), (0.075, 0.4), (0.04, 0.85), (0.0, 0.9)], 5, "Bone")
    tube(m, [(3.78 * math.cos(2 * math.pi * i / 24), 3.78 * math.sin(2 * math.pi * i / 24), 1.12) for i in range(24)], 0.07, slot="Bone", sides=5, closed=True)
    m.prism((0, 0, 0.2), 16, 3.55, 3.5, DZ - 0.2, "Stone", turn=0.0)                           # the drum
    ap = 3.52 * math.cos(math.pi / 16)
    for k in range(8):                                           # arched windows (dark) round the drum
        al = math.pi / 16 + k * math.pi / 4
        arch_fill(m, (ap * math.cos(al), ap * math.sin(al), 0.35), al + math.pi, 0.4, 0.45, 0.4, -0.04, "Iron", 0.1)
    tube(m, [(3.62 * math.cos(2 * math.pi * i / 24), 3.62 * math.sin(2 * math.pi * i / 24), DZ) for i in range(24)], 0.2, slot="Bone", sides=6, closed=True)
    for k in range(12):
        th = 2 * math.pi * k / 12
        pts = [Vector((DOME_R * math.cos(a) * math.cos(th), DOME_R * math.cos(a) * math.sin(th), DZ + DOME_H * math.sin(a)))
               for a in (math.radians(-3) + (amax - math.radians(-3)) * i / 11 for i in range(12))]
        tube(m, pts, 0.3, 0.14, "Bone", 6)
    for deg, rr in ((22, 0.12), (45, 0.11), (66, 0.1)):
        a = math.radians(deg)
        tube(m, [(DOME_R * math.cos(a) * math.cos(2 * math.pi * i / 24), DOME_R * math.cos(a) * math.sin(2 * math.pi * i / 24), DZ + DOME_H * math.sin(a))
                 for i in range(24)], rr, slot="Bone", sides=5, closed=True)
    zt = DZ + DOME_H * math.sin(amax)
    rt = DOME_R * math.cos(amax)
    tube(m, [(rt * math.cos(2 * math.pi * i / 8), rt * math.sin(2 * math.pi * i / 8), zt) for i in range(8)], 0.2, slot="Bone", sides=6, closed=True)
    m.lathe((0, 0, zt - 0.1), [(0.2, 0.0), (0.14, 0.5), (0.06, 1.0), (0.0, 1.4)], 6, "Bone")  # finial
    for k in range(8):                                           # buttress ribs flaring onto the roof, thickening as they land
        th = math.radians(22.5 + 45 * k)
        rho = 5.3
        ex, ey = rho * math.cos(th), rho * math.sin(th)
        a0 = math.radians(35)
        p0 = (DOME_R * math.cos(a0) * math.cos(th), DOME_R * math.cos(a0) * math.sin(th), DZ + DOME_H * math.sin(a0))
        c1 = (4.1 * math.cos(th), 4.1 * math.sin(th), DZ + 2.2)
        c2 = (5.2 * math.cos(th), 5.2 * math.sin(th), 2.0)
        tube(m, bezier(p0, c1, c2, (ex, ey, roof_dz(ex, ey) + 0.1), 12), 0.16, 0.36, "Bone", 6)
    m.meta["poi_footprint"] = [2 * 5.6, 2 * 5.6]
    return m


# ------------------------------------------------------------------ 4. turret spire
def turret(name):
    """Octagonal stone turret 1.2 m radius: shaft 5.6 m with slit windows, an open belfry (8 posts, a bell) and a pointed slate spire
    with an iron finial, 15.5 m tall. Origin at the base centre (z = 0 on the plinth deck)."""
    m = Model(name, seed=41)
    m.prism((0, 0, 0), 8, 1.6, 1.5, 0.5, "StoneTrim")
    for k in range(5):
        z0 = 0.5 + k * 1.02
        m.prism((0, 0, z0), 8, 1.22, 1.2, 0.9, "Stone")
        m.prism((0, 0, z0 + 0.88), 8, 1.34, 1.3, 0.16, "StoneTrim")
    ap = 1.2 * math.cos(math.pi / 8)
    for z0 in (1.4, 3.5):
        for k in range(8):
            al = math.pi / 8 + k * math.pi / 4
            if k % 2 == 0 and not (z0 == 3.5):
                continue
            arch_fill(m, (ap * math.cos(al) * 1.0, ap * math.sin(al) * 1.0, z0), al + math.pi, 0.3, 0.9, 0.6, -0.03, "Iron", 0.08)
    m.prism((0, 0, 5.6), 8, 1.4, 1.38, 0.25, "StoneTrim")                                          # belfry floor
    for k in range(8):
        a = 2 * math.pi * k / 8
        m.block((1.2 * math.cos(a), 1.2 * math.sin(a), 6.5), (0.36, 0.36, 1.8), a, "Stone", chamfer=0.03, chips=1)
        a2 = a + math.pi / 4                                     # pointed belfry arch to the next post (two arcs meeting at the crest)
        p0 = Vector((1.2 * math.cos(a), 1.2 * math.sin(a), 7.35))
        p1 = Vector((1.2 * math.cos(a2), 1.2 * math.sin(a2), 7.35))
        crest = (p0 + p1) / 2 * 1.04 + Vector((0, 0, 0.8))
        for q0, q1 in ((p0, p1),):
            tube(m, bezier(q0, q0 + Vector((0, 0, 0.55)), crest - (p1 - p0) * 0.2, crest, 6) + bezier(crest, crest + (p1 - p0) * 0.2, q1 + Vector((0, 0, 0.55)), q1, 6)[1:],
                 0.1, slot="StoneTrim", sides=5)
    m.lathe((0, 0, 6.0), [(0.0, 0.0), (0.12, 0.05), (0.3, 0.5), (0.34, 0.85), (0.1, 0.95)], 8, "Iron")  # the bell
    m.prism((0, 0, 8.0), 8, 1.42, 1.38, 0.35, "StoneTrim")   # belfry cap ring
    m.lathe((0, 0, 0), [(1.75, 8.35), (1.6, 8.5), (1.3, 9.3), (1.0, 11.0), (0.62, 12.7), (0.3, 13.8), (0.0, 14.6)], 8, "StoneTrim", smooth=False)
    m.lathe((0, 0, 14.4), [(0.06, 0.0), (0.045, 0.6), (0.0, 1.1)], 4, "Iron")
    m.hull_box((0, 0, 4.0), (2.5, 2.5, 8.0))
    m.meta["poi_footprint"] = [3.3, 3.3]
    return m


# ------------------------------------------------------------------ 5. stairs
def stair_piece(name):
    """8 steps (2.0 m rise) 3.6 m wide with balustrade cheek walls and a stone newel each side. Origin at the centre, toe at x = -2."""
    m = Model(name, seed=51)
    line, run, top = stairs(m, (-2.0, 0.0, 0.0), 0.0, STAIR_W, STEPS, rise=PLT / STEPS, tread=0.5, landing_every=40, cheek=1.0, cheek_thick=0.6, moss=0.3)
    for sd in (-1, 1):                                           # newel posts with a cap at the toe, and a pier at the top
        y = sd * (STAIR_W / 2 + 0.3 + 0.01)
        m.block((-2.0 + 0.3, y, 0.95), (0.7, 0.7, 1.9), 0.0, "Stone", chamfer=0.04, chips=1)
        m.block((-2.0 + 0.3, y, 2.0), (0.85, 0.85, 0.2), 0.0, "StoneTrim", chamfer=0.03, chips=0, jitter=0.0)
    m.meta["poi_stairs"] = [line]
    m.meta["poi_footprint"] = [run + 0.6, STAIR_W + 1.6]
    return m


# ------------------------------------------------------------------ skeleton-only dressing (the generic hall and stairs stay clean)
def skel_guards(name):
    """Two skeletons flanking the door (hall front face at x = 0 here, door at y = 0), arms raised. Origin on the ground at the door centre."""
    m = Model(name, seed=91)
    for sy in (-1, 1):
        skeleton(m, (-0.75, sy * 3.2, 0.0), 0.0, 1.3)
    m.meta["poi_footprint"] = [1.2, 6.5]
    return m


def skel_newel_skulls(name):
    """A skull on each stair newel. Origin at the stair centre, toe newels at x = -2 + 0.2 (SM_Shrine_Stairs frame), z = 0 ground."""
    m = Model(name, seed=92)
    for sd in (-1, 1):
        skull(m, (-1.7, sd * (STAIR_W / 2 + 0.31), 2.22), 0.0, 2.0, 0.0)
    m.meta["poi_footprint"] = [0.6, 4.4]
    return m


# ------------------------------------------------------------------ 6. mask keystone
def mask(name):
    """Pale porcelain mask on a stone keystone shield, 1.3 x 1.7 m, wall at x = 0 facing -X, origin bottom centre. Two eye holes, a nose
    slit and a mouth slit (Iron = dark). No collision."""
    m = Model(name, seed=61)
    o = Vector((0, 0, 0))
    m.slab([(-0.55, 0.15), (0.55, 0.15), (0.65, 1.1), (0.0, 1.7), (-0.65, 1.1)], 0.25, o, 0.0, "StoneTrim", d0=-0.25)
    cz = 0.95
    face = []
    for k in range(22):                                          # an oval, pointed at the chin
        t = 2 * math.pi * k / 22
        ry = 0.55 if math.sin(t) > 0 else 0.62
        face.append((0.33 * math.cos(t) * (1 - 0.18 * max(0.0, -math.sin(t))), cz + ry * math.sin(t)))
    for sc, d in ((1.0, -0.36), (0.82, -0.42), (0.6, -0.47), (0.36, -0.5)):    # domed: stacked, shrinking face plates
        m.slab([(u * sc, cz + (v - cz) * sc) for u, v in face], 0.12, o, 0.0, "Porcelain", d0=d)
    for sd in (-1, 1):
        eye = [(sd * 0.14 + 0.085 * math.cos(2 * math.pi * k / 10), cz + 0.14 + 0.05 * math.sin(2 * math.pi * k / 10) - sd * 0.03 * math.cos(2 * math.pi * k / 10))
               for k in range(10)]
        m.slab(eye, 0.03, o, 0.0, "Iron", d0=-0.53)
    m.slab([(0.0, cz - 0.02), (0.03, cz - 0.14), (-0.03, cz - 0.14)], 0.03, o, 0.0, "Iron", d0=-0.53)
    m.slab([(-0.1, cz - 0.3), (0.1, cz - 0.3), (0.08, cz - 0.34), (-0.08, cz - 0.34)], 0.03, o, 0.0, "Iron", d0=-0.53)
    m.meta["poi_footprint"] = [0.45, 1.3]
    return m


# ------------------------------------------------------------------ 7. fungi cluster
def fungi(name, seed=71, size=1.0):
    """Pale glacial-cyan glowing mushrooms on curved stems (one slot, FungiGlow), about 0.6 m wide and 0.5 m tall; origin on the ground at
    the root of the cluster; HISM-scatterable. No collision."""
    m = Model(name, seed=seed)
    for k in range(7):
        a, r = m.rng.uniform(0, 6.28), 0.22 * math.sqrt(m.rng.random())
        base = Vector((r * math.cos(a), r * math.sin(a), 0.0))
        h = m.rng.uniform(0.15, 0.45)
        rc = m.rng.uniform(0.04, 0.085)
        up = Vector((m.rng.uniform(-0.25, 0.25), m.rng.uniform(-0.25, 0.25), 1.0)).normalized()
        top = base + up * h
        tube(m, [base, base + up * h * 0.5 + Vector((0.02, 0, 0)), top], rc * 0.22, rc * 0.17, "FungiGlow", 5, smooth=False)
        m.lathe(top - up * rc * 0.3, [(0.0, -rc * 0.35), (rc * 0.8, -rc * 0.2), (rc, rc * 0.15), (rc * 0.75, rc * 0.6), (0.0, rc * 0.78)], 8,
                "FungiGlow", rot=axis_rot(up))
    if size != 1.0:
        bmesh.ops.scale(m.bm, vec=Vector((size, size, size)), verts=m.bm.verts)
    m.meta["poi_footprint"] = [0.6, 0.6]
    return m


PIECES = [("SM_Shrine_RockPlinth", plinth, True), ("SM_Shrine_MainHall", hall, True), ("SM_Shrine_RibcageDome", dome, False),
          ("SM_Shrine_TurretSpire", turret, True), ("SM_Shrine_Stairs", stair_piece, True), ("SM_Shrine_Prop_MaskKeystone", mask, False),
          ("SM_Shrine_Prop_FungiCluster", fungi, False), ("SM_Shrine_Skel_DoorGuards", skel_guards, False),
          ("SM_Shrine_Skel_NewelSkulls", skel_newel_skulls, False)]


# ------------------------------------------------------------------ assembled mesh
def chain(m, a, b, sag=1.0, pitch=0.3):
    """A rusted iron chain hung from a to b: a sagging cord of alternating boxy links (Iron)."""
    a, b = Vector(a), Vector(b)
    n = max(4, int((b - a).length / pitch))
    for i in range(n + 1):
        t = i / n
        p = a.lerp(b, t) - Vector((0, 0, sag * 4 * t * (1 - t)))
        along = (b - a).normalized()
        yaw = math.atan2(along.y, along.x)
        sz = (0.17, 0.09, 0.06) if i % 2 == 0 else (0.17, 0.06, 0.09)
        m.block(tuple(p), sz, yaw, "Iron", chamfer=0.012, chips=0, jitter=0.0)


def build_assembled():
    m = Model(NAME, seed=81)
    append(m, plinth(NAME + "_p"), (0, 0, 0))
    toe_x = STAIR_TOP_X - STEPS * 0.5
    append(m, stair_piece(NAME + "_s"), (toe_x + 2.0, 0, 0))
    append(m, hall(NAME + "_h"), (HALL_CX, 0, PLT))
    z_roof = PLT + HH + ROOF_H
    append(m, dome(NAME + "_d"), (HALL_CX, 0, z_roof - 0.1))
    for sy in (-1, 1):
        append(m, turret(NAME + "_t"), (TURRET_XY[0], sy * TURRET_XY[1], PLT))
    append(m, skel_guards(NAME + "_g"), (HALL_CX - HX, 0, PLT))
    append(m, skel_newel_skulls(NAME + "_n"), (toe_x + 2.0, 0, 0))
    append(m, mask(NAME + "_m1"), (HALL_CX - HX, 0, PLT + 4.2))                    # over the door
    a = math.radians(14)
    append(m, mask(NAME + "_m2"), (HALL_CX - DOME_R * math.cos(a) + 0.2, 0, z_roof - 0.1 + DRUM_H + DOME_H * math.sin(a) + 0.1))   # on the dome arch
    for sy in (-1, 1):                                           # rusted chains: turret belfry to the dome
        th = math.pi - sy * math.radians(35)
        end = (HALL_CX + (DOME_R * math.cos(math.radians(30)) + 0.05) * math.cos(th), (DOME_R * math.cos(math.radians(30)) + 0.05) * math.sin(th),
               z_roof - 0.1 + DRUM_H + DOME_H * math.sin(math.radians(30)))
        chain(m, (TURRET_XY[0] + 0.4, sy * TURRET_XY[1] - sy * 0.9, PLT + 8.0), end, 1.0)
    rubble(m, (toe_x + 0.4, 4.2), 1.0, 4, 0.0)
    rubble(m, (toe_x + 0.4, -4.2), 1.0, 4, 0.0)
    # glowing fungus baked into the mesh: stair foot, door base and the plinth foot (the game also scatters loose clusters)
    for i, (fx, fy, fz) in enumerate(((toe_x - 0.4, 3.6, 0.0), (toe_x - 0.3, -3.3, 0.0), (toe_x + 1.5, 3.9, 0.0), (toe_x + 1.2, -3.9, 0.0),
                                      (HALL_CX - HX - 0.5, 1.9, PLT), (HALL_CX - HX - 0.5, -2.0, PLT), (HALL_CX - HX - 0.9, 3.9, PLT),
                                      (-2.0, 8.0, 0.2), (-1.0, -8.1, 0.2))):
        append(m, fungi(f"{NAME}_f{i}", 100 + i, 1.8), (fx, fy, fz))
    m.meta["poi_footprint"] = [2 * PX * 1.2 + 4.0, 2 * PY * 1.2]
    return m, toe_x


TEXDIR = "D:/AI/Game/Downloads/Blender/POI/Textures"
PH = "D:/AI/Game/Downloads/PolyHaven"
# preview only: the same tiling sets the game uses (Bone/Porcelain from bake_shrine_textures.py, stone and bark scans), box-projected
PREVIEW_TEX = {"Bone": (f"{TEXDIR}/T_Shrine_Bone_BC.png", f"{TEXDIR}/T_Shrine_Bone_N.png", 1.6, (1, 1, 1)),
               "Porcelain": (f"{TEXDIR}/T_Shrine_Porcelain_BC.png", f"{TEXDIR}/T_Shrine_Porcelain_N.png", 1.0, (1, 1, 1)),
               "Stone": (f"{PH}/mossy_rock/mossy_rock_diff_4k.jpg", f"{PH}/mossy_rock/mossy_rock_nor_dx_4k.png", 0.6, (0.78, 0.76, 0.78)),
               "Bark": (f"{PH}/bark_brown_02/bark_brown_02_diff_2k.jpg", f"{PH}/bark_brown_02/bark_brown_02_nor_dx_2k.jpg", 0.8, (0.7, 0.7, 0.7))}


def preview_textures(obj):
    """Swap the flat/procedural preview materials for textured ones (render only; the exported FBX has already been written)."""
    for slot in obj.material_slots:
        spec = PREVIEW_TEX.get(slot.material.name) if slot.material else None
        if not spec or not all(os.path.exists(f) for f in spec[:2]):
            continue
        mat = slot.material
        nt = mat.node_tree
        bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
        coord, mapping = nt.nodes.new("ShaderNodeTexCoord"), nt.nodes.new("ShaderNodeMapping")
        mapping.inputs["Scale"].default_value = (spec[2],) * 3
        nt.links.new(coord.outputs["Object"], mapping.inputs["Vector"])
        d, n = nt.nodes.new("ShaderNodeTexImage"), nt.nodes.new("ShaderNodeTexImage")
        for node, path, cs in ((d, spec[0], "sRGB"), (n, spec[1], "Non-Color")):
            node.image = bpy.data.images.load(path, check_existing=True)
            node.image.colorspace_settings.name = cs
            node.projection, node.projection_blend = "BOX", 0.25
            nt.links.new(mapping.outputs["Vector"], node.inputs["Vector"])
        tint = nt.nodes.new("ShaderNodeMix")
        tint.data_type, tint.blend_type = "RGBA", "MULTIPLY"
        tint.inputs[0].default_value = 1.0
        tint.inputs[7].default_value = (*spec[3], 1.0)
        nt.links.new(d.outputs["Color"], tint.inputs[6])
        nt.links.new(tint.outputs[2], bsdf.inputs["Base Color"])
        nm = nt.nodes.new("ShaderNodeNormalMap")
        nt.links.new(n.outputs["Color"], nm.inputs["Color"])
        nt.links.new(nm.outputs["Normal"], bsdf.inputs["Normal"])


def check_piece(obj, name, need_hull):
    fails = []
    me = obj.data
    me.calc_loop_triangles()
    slots = [s.material.name for s in obj.material_slots]
    if len(slots) > 7:
        fails.append(f"{len(slots)} slots > 7")
    if [s for s in slots if s not in ALLOWED]:
        fails.append(f"slots not allowed {slots}")
    zs = [v.co.z for v in me.vertices]
    if not (-0.5 <= min(zs) <= 0.05) and name not in ("SM_Shrine_Prop_MaskKeystone", "SM_Shrine_RibcageDome", "SM_Shrine_Skel_NewelSkulls"):
        fails.append(f"lowest point z {min(zs):.2f}")
    ucx = [o for o in bpy.data.objects if o.name.startswith(f"UCX_{name}_")]
    if need_hull and not ucx:
        fails.append("no UCX hull")
    import poi_check
    for o in ucx:
        if not poi_check._convex(o):
            fails.append(f"{o.name} not convex")
    if me.color_attributes.get("POI_Mask") is None:
        fails.append("no POI_Mask")
    for f in fails:
        print(f"POI_CHECK {name} FAIL {f}")
    if not fails:
        print(f"POI_CHECK {name} PASS")
    return fails


def stats(obj):
    me = obj.data
    me.calc_loop_triangles()
    pts = [v.co for v in me.vertices]
    lo = [min(p[i] for p in pts) for i in range(3)]
    hi = [max(p[i] for p in pts) for i in range(3)]
    rad = max(math.hypot(p.x, p.y) for p in pts)
    hulls = sum(1 for o in bpy.data.objects if o.name.startswith(f"UCX_{obj.name}_"))
    print(f"POI_BUILD {obj.name} tris={len(me.loop_triangles)} slots={[s.material.name for s in obj.material_slots]} hulls={hulls} "
          f"size={hi[0]-lo[0]:.1f}x{hi[1]-lo[1]:.1f}x{hi[2]-lo[2]:.1f} min=({lo[0]:.1f},{lo[1]:.1f},{lo[2]:.1f}) max=({hi[0]:.1f},{hi[1]:.1f},{hi[2]:.1f}) radius={rad:.2f}")
    return rad


def remove_piece(name):
    for o in list(bpy.data.objects):
        if o.name == name or o.name.startswith(f"UCX_{name}_"):
            bpy.data.objects.remove(o, do_unlink=True)


def build():
    poi_kit.reset_scene()
    failed = False
    for name, fn, need_hull in PIECES:
        obj = fn(name).to_object()
        stats(obj)
        failed |= bool(check_piece(obj, name, need_hull))
        poi_kit.export_poi(obj)
        remove_piece(name)
    m, toe_x = build_assembled()
    m.meta["poi_stairs"] = [[toe_x + 0.15, 0.0, 0.25, STAIR_TOP_X + 0.6, 0.0, PLT]]
    m.meta["poi_turnaround"] = 1
    m.meta["poi_preview_lights"] = {"fungi_stair": [toe_x - 0.4, 0.0, 1.2, 900.0], "fungi_door": [HALL_CX - HX - 0.8, 0.0, PLT + 1.0, 500.0]}
    m.meta["poi_shrine_rig"] = 1
    obj = m.to_object()
    rad = stats(obj)
    pts = [v.co for v in obj.data.vertices]
    print(f"POI_FOOTPRINT {NAME} radius_cm={rad * 100:.0f} x_range=({min(p.x for p in pts):.1f},{max(p.x for p in pts):.1f}) "
          f"y_range=({min(p.y for p in pts):.1f},{max(p.y for p in pts):.1f})")
    poi_kit.export_poi(obj)
    preview_textures(obj)
    print("POI_SHRINE_DONE " + ("FAIL" if failed else "OK"))
    return obj


if __name__ == "__main__":
    build()
