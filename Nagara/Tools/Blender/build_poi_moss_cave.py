"""NAGARA - Moss Cave (PLACEHOLDER name), world 1 place 4: a rock-cut cave front under a stratified overhang.
Design: Docs/Design/2026-11-29-world1-dungeon-places-design.md (owner picture 4, in rock-cut form). Four carved pillars under a lintel,
an arched window above, roots and moss over the lip, a sealed stone slab at the back (a dungeon later).
Model space: metres, the mouth faces -X, z = 0 is the cave floor. The alcove is 7.5 m deep: it stands on a 6 m flat trail-end clearing.
Headless: Tools/Blender/run_poi.ps1 -Build build_poi_moss_cave.py -Render SM_POI_MossCave
"""
import math, os, sys
import bmesh, numpy as np, openvdb
from mathutils import Vector, noise
HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path: sys.path.insert(0, HERE)
import poi_kit
from poi_kit import Model, wall, pillar, gate_arch, paving, rubble, vine
from build_poi_skeleton_shrine import tube, bezier

NAME, HW, TOP, DEEP = "SM_POI_MossCave", 5.0, 7.3, 7.5      # the mouth's half width and height, the alcove's depth
VOX, LO, HI = 0.15, np.array((-3.0, -13.0, -2.0)), np.array((17.0, 13.0, 14.0))


def smin(a, b, k):
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


def rock(m):
    """One natural outcrop from a distance field: boulders melted together, cut by bedding planes, the alcove carved out."""
    n = np.ceil((HI - LO) / VOX).astype(int)
    X, Y, Z = np.meshgrid(*[LO[i] + VOX * np.arange(n[i]) for i in range(3)], indexing="ij")
    rng = np.random.default_rng(41)
    def field(scale, seed):                                   # cheap smooth noise: a few random plane waves
        r = np.random.default_rng(seed); f = 0
        for _ in range(9):
            d = r.normal(size=3); d /= np.linalg.norm(d); f = f + np.sin((X * d[0] + Y * d[1] + Z * d[2]) * r.uniform(.7, 1.6) / scale + r.uniform(0, 6.3))
        return f / 4.5
    d = np.full(X.shape, 1e3)
    masses = [((8, 0, 3), (8, 10, 8.2)), ((4, -8, 1.5), (5, 4.2, 6.6)), ((3.6, 8.4, 1), (5, 4, 5.4)), ((3.4, 1.5, 8.2), (4.6, 6.6, 2.5)),
              ((10, -5, 6), (5, 5, 5.6)), ((9.5, 5.5, 5), (5, 5, 5)), ((1.2, -10.2, 0), (2.6, 2.2, 2.8)), ((0.4, 10.6, 0), (2.3, 2, 2.2))]
    for c, r in masses:
        q = np.sqrt(((X - c[0]) / r[0]) ** 2 + ((Y - c[1]) / r[1]) ** 2 + ((Z - c[2]) / r[2]) ** 2)
        d = smin(d, (q - 1) * min(r), 1.1)
    bed = (Z + 0.16 * Y + 0.10 * X + 0.45 * field(6.0, 3)) / 0.95       # bedding planes, dipping to one side
    bed = bed + .28 * np.sin(bed * 2.1)                       # thin beds and thick beds
    k = np.floor(bed).astype(int); t = bed - k
    edge = np.minimum(t, 1 - t) * .95                         # metres to the nearest crack
    size, shift, turn = rng.uniform(1.3, 3.6, 64), rng.uniform(0, 9, 64), rng.uniform(-.6, .6, 64)
    b = (k + 20) % 64; cell = b * 7919
    for q, o in ((Y + turn[b] * X + .25 * field(2.2, 21), 0), (X - turn[b] * Y + .25 * field(2.2, 22), 31)):   # each bed breaks into its own blocks
        u = q / size[b] + shift[b]; c = np.floor(u).astype(int); f = u - c
        edge = np.minimum(edge, np.minimum(f, 1 - f) * size[b]); cell = cell * 31 + c + o
    h = np.abs(np.sin(cell * 12.9898) * 43758.5453) % 1       # how far each block has weathered out, and how it leans
    lean = (np.abs(np.sin(cell * 78.233) * 12543.123) % 1 - .5) * .5
    d -= (h - .5) * 1.05 + lean * (t - .5) - .30 * np.exp(-(edge / .06) ** 2)
    d -= .07 * field(.9, 5) + .05 * field(.4, 6)
    w = HW + .35 * field(1.6, 8)                              # the alcove: upright walls, a low arched roof, closing toward the back
    roof = TOP - .16 * np.maximum(X, 0) - .055 * Y ** 2 + .25 * field(1.4, 9)
    cut = np.maximum.reduce([np.abs(Y) - w + .12 * np.maximum(X - 3, 0), Z - roof, X - DEEP, -Z - .25])
    d = np.maximum(d, -cut)
    solid = d < 0
    def top(x, y):                                            # the rock's upper surface, for the roots
        a, c = int((x - LO[0]) / VOX), int((y - LO[1]) / VOX); col = np.nonzero(solid[a, c])[0]
        return LO[2] + VOX * col[-1] if len(col) else None
    def lip(y):                                               # where the overhang ends above the mouth
        c = int((y - LO[1]) / VOX); a = np.nonzero(solid[:, c, int((TOP + .9 - LO[2]) / VOX):].any(axis=1))[0]
        return LO[0] + VOX * a[0]
    m.top, m.lip = top, lip
    g = openvdb.FloatGrid(); g.copyFromArray(d.astype(np.float32))
    pts, tris, quads = g.convertToPolygons(0.0, adaptivity=0.15)
    tmp = bmesh.new(); vs = [tmp.verts.new(tuple(LO + VOX * p)) for p in pts]
    for f in list(tris) + list(quads):
        try: tmp.faces.new([vs[i] for i in f])
        except ValueError: pass
    bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
    assert 5000 < len(tmp.faces) < 200000, len(tmp.faces)
    m.merge(tmp, "Rock", smooth=True)


def front(m):
    for y in (-4.15, -1.65, 1.65, 4.15):
        pillar(m, (1.6, y, 0.0), 4.0, capital="pot", width=0.66, gold=True)
    for y in (-4.4, -1.5, 1.5, 4.4):                          # the lintel in four long stones, a moulding over it
        m.block((1.6, y, 4.32), (1.15, 2.95, .64), 0.0, "Stone", chips=3)
        m.block((1.45, y, 4.76), (1.25, 2.98, .24), 0.0, "StoneTrim", chips=2)
    inside, _ = gate_arch(m, (1.15, 0.0, 5.05), 0.0, .85, .75, .6, .8, ring=.34, voussoirs=9, cusps=5, cusp_depth=.12)
    wall(m, (1.6, -5.6), (1.6, 5.6), 4.88, 2.9, .8, holes=[lambda u, z: inside(u - 5.6, z - 5.05)], hull=False, missing=.02, moss=.2)
    for sd in (-1, 1): m.hull_box((1.6, sd * 3.2, 5.9), (.9, 4.6, 2.0))
    m.hull_box((1.6, 0, 4.45), (1.15, 11, .9))
    paving(m, (-.6, -4.9), (DEEP, 4.9), 0.0)
    m.hull_box((DEEP / 2 - .3, 0, -.5), (DEEP + .6, 2 * HW, 1.0))
    m.block((-.95, 0, -.28), (.8, 5.4, .3), 0.0, "Stone", chips=3); m.block((-1.6, .3, -.5), (.8, 6.0, .3), 0.0, "Stone", chips=3)   # worn steps
    for i, x in enumerate((-.95, -1.6)): m.hull_box((x, 0, -.28 - .22 * i), (.8, 5.4, .3))
    # the sealed slab at the back, in a plain frame
    m.block((DEEP - .25, 0, 1.6), (.35, 2.3, 3.2), 0.0, "StoneTrim", chips=2)
    for sd in (-1, 1): m.block((DEEP - .35, sd * 1.5, 1.75), (.7, .7, 3.5), 0.0, "Stone", chips=2)
    m.block((DEEP - .4, 0, 3.8), (.8, 4.2, .6), 0.0, "Stone", chips=3)
    for sd in (-1, 1): m.block((DEEP - .46, 0, 1.2 + (sd + 1) * .65), (.06, 1.7, .05), 0.0, "Gold", chips=0)


def growth(m):
    rng = m.rng
    def drape(y, back, drop, sway):                           # along the top, over the lip, down
        x0 = m.lip(y); pts = []
        for i in range(12):
            x = x0 + back * (1 - i / 11) + .12; yy = y + sway * (1 - i / 11) * math.sin(i * .7)
            z = m.top(x, yy); pts.append(Vector((x, yy, (z if z is not None else pts[-1].z if pts else 8.5) + .05)))
        for i in range(1, 4): pts[-i].z = min(pts[-i].z, pts[-4].z + .1)
        e = pts[-1]
        for i in range(1, 11): pts.append(Vector((x0 - .22 - .1 * math.sin(i), y + .18 * math.sin(i * .9 + y), e.z - drop * i / 10)))
        return pts
    for i in range(17):
        y = -5.8 + i * .72 + rng.uniform(-.25, .25); drop = rng.uniform(2.4, 6.0) if abs(y) > 2.3 else rng.uniform(1.6, 2.8)
        pts = drape(y, rng.uniform(2.5, 6.0), drop, rng.uniform(-1.4, 1.4)); r0 = rng.uniform(.09, .22)
        tube(m, pts, r0, .02, slot="Wood", sides=7)
        if i % 3 == 0:                                        # a side root
            a = pts[12]; tube(m, bezier(a, a + Vector((-.3, .5, -.3)), a + Vector((-.1, .9, -1.0)), a + Vector((0, .8, -rng.uniform(1.4, 2.6))), 9), r0 * .55, .012, slot="Wood", sides=6)
    for i in range(19):
        y = -6.2 + i * .68 + rng.uniform(-.2, .2); pts = drape(y, 1.6, rng.uniform(1.8, 4.4) if abs(y) > 2 else rng.uniform(1.2, 2.2), .3)
        vine(m, pts[2::2], (-1, 0, .25), cluster=26)
    rubble(m, (-2.2, -5.2), 1.5, 9, -.5); rubble(m, (-1.8, 5.4), 1.5, 8, -.5)


def build():
    poi_kit.reset_scene()
    m = Model(NAME, seed=23)
    rock(m); front(m); growth(m)
    for sd in (-1, 1): m.hull_box((6.2, sd * 8.0, 3.2), (11.0, 5.6, 8.0))
    m.hull_box((11.0, 0, 4.5), (6.6, 12.0, 11.0)); m.hull_box((5.0, 0, 9.0), (8.0, 11.0, 3.2))
    m.meta["poi_doors"] = [[0.0, 0.0, 0.0, 2.6, 4.0, DEEP]]
    m.meta["poi_footprint"] = [19.0, 25.0]
    m.meta["poi_door_cam"] = [-10.0, -3.0, 1.7, 4.0, 0.0, 3.0]
    m.meta["poi_extra_cams"] = {"inside": [-2.5, .6, 1.7, DEEP, 0.0, 2.2], "side": [-14.0, 15.0, 4.0, 5.0, 0.0, 4.0]}
    obj = m.to_object(); obj.data.calc_loop_triangles()
    print(f"POI_BUILD {NAME} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
    poi_kit.export_poi(obj)
    return obj


if __name__ == "__main__":
    build()
