"""NAGARA - world 1 hill city kit (2026-12-01; all names PLACEHOLDER). Plan: Docs/Plans/2026-12-01-world1-hill-city-plan.md task 1,
design: Docs/Design/2026-12-01-world1-hill-city-temple-design.md sections 4, 5, 8.

STAND-IN MESHES (owner, 2026-12-01): the final art will be regenerated with Meshy and swapped in under the same names, so what is
binding here is the contract: name, size, footprint, pivot, UCX_ collision and the metadata the checks read. The look is a
readable stand-in (stacked chipped blocks, moss, vines, rusted metal, torn cloth), not final art.

Conventions (as poi_kit): metres, +Z up, the front faces -X, pivot (object origin) on the ground, z = 0. One builder per piece
family; each returns a poi_kit.Model ready for finish(). Contract values (Task 4 lays the city out with them):
  WALL_T 2.4 m thick, wall sections WALL_LEN 10 m along Y centred on the origin (y -5..5); Wall_Slope runs y 0..10 with its
  pivot on the ground at the LOW end (y = 0) and rises toward +Y (A: 2 m, B: 4 m); towers centred on the origin; Gate_Main
  ~22 m along Y (opening 5.2 m), Gate_Back 10 m (opening 3.2 m); walls stand 8-12 m, the stump 3.3-4.6 m (still blocks).
  StreetStair: 8 steps of 0.25 m (2 m rise), 5 m clear, pivot at the toe centre, climbing +X. StreetRamp: 8 m run, 1 m rise,
  5 m wide, pivot at the toe. TerraceWall: 2 m tall, 10 m long, retains toward +X. Paving: 5 x 5 m tiles, top at z = 0.
  Houses S/M/L/XL: front door faces -X, walk-in 2.5-3.8 m from the doorway to the rubble-blocked inner wall.
Metadata read by poi_check.check_kit: poi_gaps, poi_wall_x, poi_wall_span, poi_walk, poi_stairs, poi_walkin, poi_footprint.
"""
import math

import bmesh
from mathutils import Matrix, Vector

from poi_kit import GAP, Model, moss_pad, paving, pillar, platform, rubble, stairs, vine, wall, gate_arch, shikhara, phamsana
from poi_fort import bastion, merlons

WALL_T = 2.4
WALL_LEN = 10.0
GROUND_CLAMP = -0.30     # m: anything sunk deeper than this is cut flat (it is underground in the game)


# ====================================================================== helpers
def axis_rot(d):
    d = Vector(d).normalized()
    z = Vector((0.0, 0.0, 1.0))
    if (d - z).length < 1e-6:
        return Matrix.Identity(3)
    if (d + z).length < 1e-6:
        return Matrix.Rotation(math.pi, 3, "X")
    return z.rotation_difference(d).to_matrix()


def log(m, a, b, r, slot="Wood", segments=8):
    """A round timber (or a rusted rod) from a to b."""
    a, b = Vector(a), Vector(b)
    length = (b - a).length
    prof = [(r * 0.9, 0.0), (r, 0.03), (r * 0.96, length * 0.5), (r, length - 0.03), (r * 0.9, length)]
    m.lathe(a, prof, segments, slot, rot=axis_rot(b - a))


def ring(m, at, axis, r, w=0.05, t=0.03, slot="Rust", segments=14):
    """A flat band/ring (a rusted tyre, a pot rim) round `axis` at `at`."""
    m.lathe(Vector(at) - Vector(axis).normalized() * (w / 2), [(r - t, 0.0), (r, 0.0), (r, w), (r - t, w), (r - t, 0.0)],
            segments, slot, smooth=False, rot=axis_rot(axis))


def xform_since(m, nv0, nh0, mat):
    """Apply a 4x4 matrix to every vertex and hull point added since counts (nv0, nh0)."""
    m.bm.verts.ensure_lookup_table()
    for i in range(nv0, len(m.bm.verts)):
        v = m.bm.verts[i]
        v.co = mat @ v.co
    for h in m.hulls[nh0:]:
        h[:] = [mat @ Vector(p) for p in h]


def rot_about(axis, angle, pivot):
    p = Vector(pivot)
    return Matrix.Translation(p) @ Matrix.Rotation(angle, 4, axis) @ Matrix.Translation(-p)


def sheet(m, corners, nu=8, nv=6, sag=0.15, missing=0.12, ragged=0.35, slot="Cloth"):
    """A torn cloth sheet over 4 corners (p00, p10, p11, p01): a grid with sag, missing panels and a ragged free edge
    (the v = 1 side). Single sided (Unreal's cloth material is two sided)."""
    p00, p10, p11, p01 = (Vector(c) for c in corners)
    tmp = bmesh.new()
    grid = {}
    for i in range(nu + 1):
        for j in range(nv + 1):
            u, v = i / nu, j / nv
            p = (p00 * (1 - u) + p10 * u) * (1 - v) + (p01 * (1 - u) + p11 * u) * v
            p.z -= sag * math.sin(math.pi * u) * math.sin(math.pi * min(1.0, v * 1.2)) + m.rng.uniform(-0.02, 0.02)
            grid[i, j] = tmp.verts.new(p)
    for i in range(nu):
        for j in range(nv):
            if j > 0 and m.rng.random() < missing:
                continue
            if j == nv - 1 and m.rng.random() < ragged:
                continue
            tmp.faces.new((grid[i, j], grid[i + 1, j], grid[i + 1, j + 1], grid[i, j + 1]))
    loose = [v for v in tmp.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(tmp, geom=loose, context="VERTS")
    m.merge(tmp, slot, smooth=True)


def moss_on(m, x, y, z, sx, sy, n=1):
    for _ in range(n):
        moss_pad(m, (x + m.rng.uniform(-0.1, 0.1), y + m.rng.uniform(-0.1, 0.1), z + 0.004), sx * m.rng.uniform(0.6, 1.0),
                 sy * m.rng.uniform(0.6, 1.0), m.rng.uniform(0, math.pi))


def hang_vine(m, x, y, top, drop, out):
    pts = [Vector((x, y, top - k * 0.14)) for k in range(max(3, int(drop / 0.14)))]
    pts = [p + Vector((m.rng.uniform(-0.03, 0.03), m.rng.uniform(-0.05, 0.05), 0.0)) for p in pts]
    vine(m, pts, out, cluster=12)


def hull_slices(m, a, b, thick, top_fn, base=0.0, skip=(), step=1.0, cut=0.15):
    """Collision for a wall from 2D a to b: one box per ~1 m slice, its top the lowest visible top across the slice (minus
    cut), so it never stands above the stones. skip: (u0, u1) spans left open (doorways). Returns the slices' (u0, u1, top)."""
    a, b = Vector(a[:2]), Vector(b[:2])
    length = (b - a).length
    d = (b - a) / length
    yaw = math.atan2(d.y, d.x)
    spans, u = [], 0.0
    for s0, s1 in sorted(skip) + [(length, length)]:
        if s0 > u + 0.05:
            spans.append((u, min(s0, length)))
        u = max(u, s1)
    out = []
    for s0, s1 in spans:
        n = max(1, int(round((s1 - s0) / step)))
        for k in range(n):
            u0, u1 = s0 + (s1 - s0) * k / n, s0 + (s1 - s0) * (k + 1) / n
            top = min(top_fn(u0 + (u1 - u0) * f) for f in (0.0, 0.25, 0.5, 0.75, 1.0)) - cut
            if top - base < 0.3:
                continue
            c = a + d * ((u0 + u1) / 2)
            m.hull_box((c.x, c.y, (base + top) / 2), (u1 - u0, thick, top - base), yaw)
            out.append((u0, u1, top))
    return out


def heap(m, x0, x1, y0, y1, h, z=0.0, count=None, hull=True):
    """A rubble heap filling a rectangle up to height h: a hidden core mound and fallen blocks on it; one collision box."""
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    m.block((cx, cy, z + h * 0.35), (x1 - x0 - 0.3, y1 - y0 - 0.3, h * 0.7), m.rng.uniform(-0.05, 0.05), "Stone", chamfer=0.2,
            chips=3, chip_depth=(0.2, 0.4))
    n = count or int((x1 - x0) * (y1 - y0) * 2.2) + 4
    for _ in range(n):
        px, py = m.rng.uniform(x0 + 0.2, x1 - 0.2), m.rng.uniform(y0 + 0.2, y1 - 0.2)
        # higher in the middle of the heap
        f = 1.0 - max(abs(px - cx) / ((x1 - x0) / 2), abs(py - cy) / ((y1 - y0) / 2))
        s = m.rng.uniform(0.25, 0.6)
        m.block((px, py, z + h * (0.35 + 0.55 * f) + s * 0.1), (s * m.rng.uniform(1.0, 1.8), s, s * 0.6), m.rng.uniform(0, math.pi),
                "Stone", chips=2, tilt=(m.rng.uniform(-0.4, 0.4), m.rng.uniform(-0.3, 0.3)))
    for _ in range(max(1, n // 6)):
        moss_on(m, m.rng.uniform(x0 + 0.3, x1 - 0.3), m.rng.uniform(y0 + 0.3, y1 - 0.3), z + h * 0.9, 0.7, 0.6)
    if hull:
        m.hull_box((cx, cy, z + h / 2), (x1 - x0 - 0.2, y1 - y0 - 0.2, h))


def ground_clamp(m):
    for v in m.bm.verts:
        if v.co.z < GROUND_CLAMP:
            v.co.z = GROUND_CLAMP


# ====================================================================== city wall
def city_wall(m, y0, y1, top_fn, base=0.0, x=0.0, parapet=False, holes=(), vines=0.5, moss=0.45, fall=True, hull=True,
              skip_hull=(), fall_ok=None):
    """A section of the city wall along Y at x, from y0 to y1, its top top_fn(y) (absolute z). A moulded plinth (two courses
    and a trim band), then the wall body of full-thickness blocks; blocks above the broken top fall outside (-X).
    parapet: a string course, a thinner parapet and merlons where the top is at full height. Returns the hull slices."""
    hmax = max(top_fn(y0 + (y1 - y0) * i / 40) for i in range(41))
    a, b = (x, y0), (x, y1)
    L = y1 - y0
    tfn = lambda t: top_fn(y0 + t * L)                                     # noqa: E731
    clamp = lambda v: max(0.0, min(1.0, v))                                # noqa: E731
    wall(m, a, b, base, 0.55, WALL_T + 0.5, "Stone", course=(0.55, 0.55), length=(1.0, 1.7),
         broken=lambda t: clamp((tfn(t) - base) / 0.55), holes=holes, hull=False, core=False, missing=0.0,
         fall_ok=lambda px, py: False)
    wall(m, a, b, base + 0.55, 0.32, WALL_T + 0.22, "StoneTrim", course=(0.32, 0.32), length=(0.8, 1.4),
         broken=lambda t: clamp((tfn(t) - base - 0.55) / 0.32), holes=holes, hull=False, core=False, missing=0.0,
         fall_ok=lambda px, py: False)
    body0 = base + 0.87
    if hmax > body0 + 0.3:
        wall(m, a, b, body0, hmax - body0, WALL_T, "Stone", course=(0.48, 0.7), length=(0.9, 1.7),
             broken=lambda t: clamp((tfn(t) - body0) / (hmax - body0)), holes=holes, hull=False, core=not holes, missing=0.015,
             fall_side=1, fall_reach=(0.3, 2.6), fall_z=base, fall_ok=(fall_ok if fall else (lambda px, py: False)),
             vines=vines, vine_len=(2.0, 6.0), vine_side=0, moss=moss)
    if parapet:
        top = hmax
        full = [y0 + (y1 - y0) * i / 20 for i in range(21) if top_fn(y0 + (y1 - y0) * i / 20) >= hmax - 0.05]
        if len(full) > 1:
            fa, fb = full[0], full[-1]
            wall(m, (x, fa), (x, fb), top, 0.3, WALL_T + 0.3, "StoneTrim", course=(0.3, 0.3), length=(0.8, 1.3), hull=False,
                 core=False, missing=0.04, fall_ok=lambda px, py: False)
            px = x - WALL_T / 2 + 0.4
            wall(m, (px, fa), (px, fb), top + 0.3, 0.75, 0.75, "Stone", course=(0.36, 0.4), length=(0.7, 1.2), hull=False,
                 core=False, missing=0.05, fall_ok=lambda px, py: False, moss=0.4)
            merlons(m, (px, fa + 0.4), (px, fb - 0.4), top + 1.05, width=0.85, height=0.95, thick=0.75, spacing=1.6, missing=0.3)
    if not hull:
        return []
    return hull_slices(m, (x, y0), (x, y1), WALL_T, lambda u: top_fn(y0 + u), base, skip=skip_hull)


def _jag(m, n=24, amp=0.4):
    """A smooth random wobble function of t in 0..1 (amplitude amp)."""
    ph = [m.rng.uniform(0, 6.28) for _ in range(3)]
    return lambda t: amp * (0.5 * math.sin(7.1 * t + ph[0]) + 0.3 * math.sin(17.3 * t + ph[1]) + 0.2 * math.sin(41.0 * t + ph[2]))


def wall_straight(name, variant):
    m = Model(name, seed={"Whole": 101, "Stump": 103, "Cracked": 107, "Leaning": 109}[variant])
    y0, y1 = -WALL_LEN / 2, WALL_LEN / 2
    if variant == "Whole":
        city_wall(m, y0, y1, lambda y: 9.6, parapet=True, vines=0.45)
        m.meta["poi_wall_span"] = [-4.6, 4.6]
        rubble(m, (-2.6, 2.6), 1.0, 5, 0.0)
    elif variant == "Stump":
        jag = _jag(m, amp=0.6)
        city_wall(m, y0, y1, lambda y: 4.1 + jag((y - y0) / WALL_LEN) + 0.15 * math.sin(y * 2.3), vines=0.6, moss=0.8)
        rubble(m, (-3.2, -1.5), 1.6, 12, 0.0)
        rubble(m, (-2.8, 3.0), 1.3, 9, 0.0)
        for y in (-3.5, -1.0, 1.5, 3.8):
            moss_on(m, 0.0, y, 3.2, 1.2, 1.4)
    elif variant == "Cracked":
        jag = _jag(m, amp=0.7)
        top = lambda y: 9.0 + jag((y - y0) / WALL_LEN) - (1.6 if -0.4 < y < 1.9 else 0.0)   # noqa: E731
        cu = 5.6            # the crack runs from the top down to 2.6 m, zig-zagging about u = 5.6 (y = 0.6)

        def crack(u, z):
            if z < 2.6:
                return False
            c = cu + 0.35 * math.sin(z * 1.9) + 0.15 * math.sin(z * 5.3)
            w = 0.06 + 0.035 * (z - 2.6)
            return abs(u - c) < w
        city_wall(m, y0, y1, top, holes=[crack], vines=0.55)
        rubble(m, (-2.8, 0.6), 1.5, 10, 0.0)
    else:  # Leaning: the middle 6 m leans 7 degrees outward over a crushed foundation; the ends stand, a timber prop holds it
        for ya, yb in ((y0, -3.0), (3.0, y1)):
            city_wall(m, ya, yb, lambda y: 9.2 - (0.0 if abs(y) > 3.6 else 0.9), vines=0.4)
        city_wall(m, -2.98, 2.98, lambda y: 0.86, vines=0.0, moss=0.6, hull=False)
        nv, nh = len(m.bm.verts), len(m.hulls)
        jag = _jag(m, amp=0.5)
        wall(m, (0.0, -2.95), (0.0, 2.95), 0.87, 8.2, WALL_T, "Stone", course=(0.48, 0.7), length=(0.9, 1.7),
             broken=lambda t: 0.92 + jag(t) * 0.15, hull=False, missing=0.01, fall_ok=lambda px, py: False, vines=0.5,
             vine_len=(2.0, 5.0), moss=0.4)
        m.hull_box((0.0, 0.0, 0.87 + 3.7), (6.0, WALL_T, 7.4), math.pi / 2)
        xform_since(m, nv, nh, rot_about("Y", math.radians(-7.0), (-WALL_T / 2, 0.0, 0.87)))
        # shims under the lifted inner edge, a timber prop against the outer face
        m.block((0.55, 0.0, 0.98), (1.4, 5.6, 0.22), 0.0, "Stone", chips=3, tilt=(0.0, math.radians(-4)))
        for y in (-1.6, 1.7):
            log(m, (-4.3, y, 0.0), (-2.3, y, 4.8), 0.13)
            m.hull_box((-3.3, y, 2.4), (0.3, 0.3, 4.6), 0.0)
        rubble(m, (-3.0, 0.0), 1.8, 12, 0.0)
        m.hull_box((0.0, 0.0, 0.43), (WALL_T, 5.9, 0.86))
    m.meta.setdefault("poi_wall_span", [-4.6, 4.6])
    m.meta["poi_footprint"] = [WALL_T, WALL_LEN]
    return m


def wall_slope(name, variant):
    """Stepped wall up a slope: four 2.5 m sections along +Y, each standing on the ground at its low edge; pivot at y = 0."""
    rise = {"A": 2.0, "B": 4.0}[variant]
    m = Model(name, seed={"A": 113, "B": 127}[variant])
    n = 4
    for k in range(n):
        ya, yb = k * 2.5, (k + 1) * 2.5
        base = rise * k / n
        city_wall(m, ya, yb, lambda y, base=base: base + 9.4, base=base, parapet=True, vines=0.35)
        if k > 0:      # the step in the plinth is buried in the slope: a stepped footing block fills under the joint
            m.block((0.0, ya + 0.6, base / 2), (WALL_T + 0.4, 1.4, base), 0.0, "Stone", chips=1)
    m.meta["poi_footprint"] = [WALL_T, WALL_LEN]
    m.meta["poi_slope"] = rise
    m.meta["poi_wall_span"] = [0.4, 9.6]
    return m


def wall_breach(name, variant):
    """A collapsed stretch you climb through over a graded rubble ramp (outside foot -> crest over the wall line -> inside)."""
    m = Model(name, seed={"A": 131, "B": 137}[variant])
    if variant == "A":
        gap, hl, hr, crest, R, c = 2.6, 9.0, 8.6, 1.3, 6.0, 1.6
    else:
        gap, hl, hr, crest, R, c = 3.0, 7.6, 5.6, 1.8, 6.6, 1.7
    jag = _jag(m, amp=0.5)

    def top(y):
        a = abs(y)
        h = hl if y < 0 else hr
        if a < gap:
            return crest - 0.6
        f = min(1.0, (a - gap) / 1.6)
        return crest - 0.6 + (h - crest + 0.6) * (f ** 0.7) + jag((y + 5) / 10) * f
    slices = city_wall(m, -5.0, 5.0, top, vines=0.5, moss=0.6, fall_ok=lambda px, py: abs(py) > 1.9)
    block = [(-5.0 + s[0], -5.0 + s[1]) for s in slices if s[2] >= 3.0]
    left = max([b for a, b in block if b <= 0.0] or [-5.0])
    right = min([a for a, b in block if a >= 0.0] or [5.0])
    m.meta["poi_gaps"] = [[left, right]]          # where the wall is down to the rubble (collision under 3 m)
    m.meta["poi_wall_span"] = [-4.6, 4.6]
    # the graded ramp: a hidden core prism, then flat stones laid on the planned surface
    W = gap + 0.8

    def h(x):
        ax = abs(x)
        return crest if ax <= c else max(0.0, crest * (R - ax) / (R - c))
    prof = [(-R, 0.0)] + [(x, h(x) - 0.2) for x in (-c, c)] + [(R, 0.0)]
    m.slab(prof, 2 * W, (0.0, W, 0.0), -math.pi / 2, "Stone")
    x = -R + 0.05
    while x < R - 0.1:
        lx = min(m.rng.uniform(0.45, 0.65), R - x)
        xm = x + lx / 2
        slope = (h(x + lx) - h(x)) / lx
        y = -W
        while y < W - 0.1:
            ly = min(m.rng.uniform(0.5, 0.9), W - y)
            zt = h(xm) + m.rng.uniform(0.0, 0.035)
            m.block((xm, y + ly / 2, zt - 0.14), (lx - GAP, ly - GAP, 0.28), m.rng.uniform(-0.08, 0.08), "Stone", chamfer=0.03,
                    chips=1, tilt=(m.rng.uniform(-0.03, 0.03), -math.atan(slope)), jitter=0.006)
            y += ly
        x += lx
    for _ in range(18):            # bigger fallen blocks on the mound's flanks, clear of the walk lane (|y| < 1.3)
        py = m.rng.choice((-1, 1)) * m.rng.uniform(1.4, W)
        px = m.rng.uniform(-R + 0.8, R - 0.8)
        s = m.rng.uniform(0.45, 0.85)
        m.block((px, py, h(px) + s * 0.25), (s * 1.5, s, s * 0.7), m.rng.uniform(0, math.pi), "Stone", chips=2,
                tilt=(m.rng.uniform(-0.3, 0.3), m.rng.uniform(-0.2, 0.2)))
    for _ in range(10):
        px = m.rng.uniform(-R + 1.0, R - 1.0)
        moss_on(m, px, m.rng.choice((-1, 1)) * m.rng.uniform(1.3, W - 0.3), h(px) + 0.03, 0.9, 0.7)
    for sd in (-1, 1):
        m.hull_points([(sd * R, -W, 0.0), (sd * R, W, 0.0), (sd * c, -W, 0.0), (sd * c, W, 0.0), (sd * c, -W, crest),
                       (sd * c, W, crest)])
    m.hull_box((0.0, 0.0, crest / 2), (2 * c, 2 * W, crest))
    m.meta["poi_walk"] = [[-R + 0.4, 0.0, 0.0, R - 0.4, 0.0, 0.0]]
    m.meta["poi_footprint"] = [2 * R, WALL_LEN]
    return m


def wall_tower(name, variant):
    m = Model(name, seed={"A": 139, "B": 149}[variant])
    if variant == "A":
        bastion(m, (0.0, 0.0, 0.0), 4.6, 4.1, 13.5, sides=12, broken=0.2, vines=9)
        rubble(m, (-5.6, 2.0), 1.2, 6, 0.0)
    else:
        bastion(m, (0.0, 0.0, 0.0), 4.6, 4.2, 8.6, sides=12, broken=0.9, crown=False, vines=7)
        # the collapsed upper half lies as a spill on the outside
        heap(m, -8.2, -4.6, -3.0, 2.5, 1.4, hull=False)
        rubble(m, (-6.5, 3.6), 2.0, 14, 0.0, size=(0.5, 1.1))
        for a in (0.4, 1.9, 3.6, 5.0):
            moss_on(m, math.cos(a) * 2.6, math.sin(a) * 2.6, 8.65, 1.6, 1.4)
    m.meta["poi_wall_span"] = [-3.5, 3.5]
    m.meta["poi_footprint"] = [9.2, 9.2]
    return m


def _gate_passage(m, hw, spring, rise, x0, x1, ring_front=0.65):
    """Front cusped arch at x0, plain rings through to x1, a paved floor with a floor hull. Returns the front arch's hole."""
    inside, _ = gate_arch(m, (x0, 0.0, 0.0), 0.0, hw, spring, rise, 1.0, ring=ring_front, gold_key=False)
    x = x0 + 1.0
    while x < x1 - 0.1:
        d = min(0.9, x1 - x)
        gate_arch(m, (x, 0.0, 0.0), 0.0, hw, spring, rise, d, ring=0.5, voussoirs=9, cusps=1, cusp_depth=0.0, gold_key=False,
                  key_slot="Stone")
        x += d
    paving(m, (x0 - 5.0, -hw), (x1 + 4.0, hw), 0.0, keep=[(x0 - 5.0, x1 + 4.0, -hw, hw)])
    m.hull_box(((x0 - 5.0 + x1 + 4.0) / 2, 0.0, -0.15), (x1 - x0 + 9.0, 2 * hw, 0.3))
    return inside


def gate_main(name):
    """The ruined main gate (market side): a projecting gate block with a cusped arch 5.2 m wide, a vaulted passage, two flanking
    bastions (one broken), wall stubs; the old gate leaf lies against the wall outside."""
    m = Model(name, seed=151)
    HW, SPRING, RISE = 2.6, 5.2, 1.6
    x0, x1 = -2.6, WALL_T / 2                  # passage front face, back face
    GB = 5.4                                  # gate block half width
    inside = _gate_passage(m, HW, SPRING, RISE, x0, x1)
    jag = _jag(m, amp=0.6)
    gtop = lambda u: 11.0 - (2.4 * max(0.0, 1 - abs(u - GB * 1.25) / 2.2)) + jag(u / (2 * GB))   # noqa: E731  a V notch
    wall(m, (x0 + 0.5, -GB), (x0 + 0.5, GB), 0.0, 11.6, 1.0, holes=[lambda u, z: inside(u - GB, z)], hull=False, core=False,
         broken=lambda t: gtop(t * 2 * GB) / 11.6, missing=0.01, vines=0.4, vine_len=(2.0, 5.0),
         vine_ok=lambda x, y, z: abs(y) > HW + 0.9, moss=0.4, fall_ok=lambda x, y: abs(y) > HW + 0.6)
    vz = SPRING + RISE + 0.55
    for sd in (-1, 1):
        wall(m, (x0 + 1.0, sd * (HW + 1.45)), (x1, sd * (HW + 1.45)), 0.0, 10.4, 1.8, missing=0.0, hull=False, moss=0.3)
        m.hull_box(((x0 + 1.0 + x1) / 2, sd * (HW + GB) / 2, 5.2), (x1 - x0 - 1.0, GB - HW, 10.4))
    m.block(((x0 + 1.0 + x1) / 2, 0.0, (vz + 10.2) / 2), (x1 - x0 - 1.0, 2 * HW + 0.2, 10.2 - vz), 0.0, "Stone", chips=1)
    for sd in (-1, 1):
        m.hull_box((x0 + 0.5, sd * (HW + 0.7 + GB) / 2, 5.0), (1.0, GB - HW - 0.7, 10.0))
    m.hull_box((x0 + 0.5, 0.0, (vz + 9.0) / 2), (1.0, 2 * HW + 1.4, 9.0 - vz))
    m.hull_box(((x0 + 1.0 + x1) / 2, 0.0, (vz + 10.0) / 2), (x1 - x0 - 1.0, 2 * HW, 10.0 - vz))
    # flanking bastions and wall stubs to the section ends (y = +-11)
    bastion(m, (-0.4, -8.0, 0.0), 3.3, 2.95, 12.2, sides=10, broken=0.3, vines=5, skip=lambda a: math.sin(a) > 0.8)
    bastion(m, (-0.4, 8.0, 0.0), 3.3, 3.0, 8.4, sides=10, broken=0.9, crown=False, vines=4, skip=lambda a: math.sin(a) < -0.8)
    rubble(m, (-5.0, 9.0), 1.8, 12, 0.0, size=(0.4, 0.9))
    # the fallen gate leaf: timber planks with rusted bands, leaning on the wall face left of the arch
    nv, nh = len(m.bm.verts), len(m.hulls)
    for k in range(6):
        m.block((0.0, -0.95 + k * 0.38, 2.1), (0.12, 0.36, 4.2 - (0.6 if k == 5 else 0.0)), 0.0, "Wood", chamfer=0.02, chips=1)
    for z in (0.7, 2.1, 3.5):
        m.block((-0.08, 0.0, z), (0.04, 2.3, 0.12), 0.0, "Rust", chamfer=0.01, chips=0, jitter=0.0)
    m.hull_box((0.0, 0.0, 2.1), (0.2, 2.3, 4.2))
    xform_since(m, nv, nh, Matrix.Translation((x0 - 1.05, -GB + 1.4, 0.0)) @ Matrix.Rotation(math.radians(14), 4, "Y"))
    m.meta["poi_gaps"] = [[-HW - 0.2, HW + 0.2]]
    m.meta["poi_wall_x"] = -0.6
    m.meta["poi_wall_span"] = [-10.5, 10.5]
    m.meta["poi_walk"] = [[x0 - 4.5, 0.0, 0.0, x1 + 3.5, 0.0, 0.0]]
    m.meta["poi_footprint"] = [10.0, 22.6]
    return m


def gate_back(name):
    """The back gate (summit far side): a 10 m wall section, 8 m tall with a broken top, a pointed arch 3.2 m wide through it."""
    m = Model(name, seed=157)
    HW, SPRING, RISE = 1.6, 3.4, 1.1
    inside, _ = gate_arch(m, (-WALL_T / 2, 0.0, 0.0), 0.0, HW, SPRING, RISE, WALL_T, ring=0.55, voussoirs=11, cusps=5,
                          cusp_depth=0.16, gold_key=False)
    jag = _jag(m, amp=0.8)
    top = lambda y: 8.0 + jag((y + 5) / 10) - (1.8 if y > 2.2 else 0.0)   # noqa: E731
    holes = [lambda u, z: inside(u - 5.0, z)]
    city_wall(m, -5.0, 5.0, top, holes=holes, vines=0.6, moss=0.5, hull=False, fall_ok=lambda px, py: abs(py) > HW + 1.0)
    hull_slices(m, (0.0, -5.0), (0.0, 5.0), WALL_T, lambda u: top(-5.0 + u), skip=[(5.0 - HW - 0.6, 5.0 + HW + 0.6)])
    m.hull_box((0.0, 0.0, (SPRING + RISE + 0.6 + 7.4) / 2), (WALL_T, 2 * HW + 1.2, 7.4 - SPRING - RISE - 0.6))
    paving(m, (-5.0, -HW), (4.5, HW), 0.0, keep=[(-5.0, 4.5, -HW, HW)])
    m.hull_box((-0.25, 0.0, -0.15), (9.5, 2 * HW, 0.3))
    rubble(m, (-3.2, 3.4), 1.4, 9, 0.0)
    m.meta["poi_gaps"] = [[-HW - 0.2, HW + 0.2]]
    m.meta["poi_walk"] = [[-4.6, 0.0, 0.0, 4.1, 0.0, 0.0]]
    m.meta["poi_wall_span"] = [-4.6, 4.6]
    m.meta["poi_footprint"] = [WALL_T, WALL_LEN]
    return m


# ====================================================================== houses
HOUSE = {  # depth (X), width (Y), storeys, eave height, front room depth, roof kind
    "S": (4.6, 4.4, 1, 3.3, 2.1, "flat"),
    "M": (6.0, 5.6, 1, 3.5, 2.6, "gable"),
    "L": (7.4, 7.0, 2, 6.6, 3.0, "flat"),
    "XL": (9.0, 9.0, 2, 6.9, 3.1, "gable"),
}
HT = 0.55                # house wall thickness


def _rect_hole(u0, u1, z0, z1):
    return lambda u, z: u0 < u < u1 and z0 < z < z1


def house(name, size, state):
    D, W, storeys, H, room, roof = HOUSE[size]
    m = Model(name, seed=401 + 10 * ("S", "M", "L", "XL").index(size) + ("Whole", "HalfFallen", "Roofless").index(state))
    fx, bx = -D / 2, D / 2                      # front and back faces
    hy = W / 2
    door_y = -W * 0.17
    dhw, dh = 0.75, 2.3
    ridge = 1.5 if roof == "gable" else 0.0
    CRS, LEN = ((0.36, 0.52), (0.55, 1.1)) if storeys == 1 else ((0.42, 0.6), (0.7, 1.35))
    jag = _jag(m, amp=0.35)
    fallen = state == "HalfFallen"
    roofless = state == "Roofless"

    def wall_top(y, along_front=True):
        """Top of the front/back wall at lateral y (gable included), after damage."""
        t = (y + hy) / W
        z = H + (ridge * (1 - abs(2 * t - 1)) if along_front else 0.0)
        if roofless:
            z = z * (0.78 + 0.12 * math.sin(7 * t + 1.3)) + jag(t)
            if abs(y - door_y) < 1.2:
                z = max(z, dh + 0.75)          # the doorway keeps its lintel
        if fallen and y > -0.2:
            f = min(1.0, (y + 0.2) / 1.6)
            z = z * (1 - f) + (1.7 + jag(t)) * f
        return max(1.2, z)

    def side_top(x, sd):
        t = (x - fx) / D
        z = H
        if roofless:
            z = H * (0.8 + 0.1 * math.sin(5 * t + 2.0)) + jag(t)
        if fallen and sd > 0:
            z = 1.6 + jag(t) + 0.6 * math.sin(4 * t)
        return max(1.2, z)

    # openings in the front wall (u from y = -hy + HT), windows, upper windows; lintel zone included in each hole
    u_of = lambda y: y - (-hy + HT)            # noqa: E731
    holes = [_rect_hole(u_of(door_y) - dhw, u_of(door_y) + dhw, -1.0, dh + 0.26)]
    wins = [y for y in (-hy + 1.2, hy - 1.2) if abs(y - door_y) > 1.6]
    for wy in wins:
        holes.append(_rect_hole(u_of(wy) - 0.42, u_of(wy) + 0.42, 1.0, 2.26))
    if storeys == 2:
        for wy in (door_y, hy - 1.4):
            holes.append(_rect_hole(u_of(wy) - 0.45, u_of(wy) + 0.45, 4.3, 5.66))
    Lf = W - 2 * HT
    wall(m, (fx + HT / 2, -hy + HT), (fx + HT / 2, hy - HT), 0.0, H + ridge, HT, "Stone", course=CRS,
         length=LEN, broken=lambda t: wall_top(-hy + HT + t * Lf) / (H + ridge), holes=holes, hull=False, core=False,
         missing=0.02, fall_side=1, fall_reach=(0.2, 1.6), vines=0.25, vine_len=(1.0, 2.6), vine_side=1, moss=0.35)
    wall(m, (bx - HT / 2, -hy + HT), (bx - HT / 2, hy - HT), 0.0, H + ridge, HT, "Stone", course=CRS,
         length=LEN, broken=lambda t: wall_top(-hy + HT + t * Lf) / (H + ridge), hull=False, missing=0.02,
         fall_side=-1, moss=0.3, vines=0.15, vine_side=-1)
    for sd in (-1, 1):
        sy = sd * (hy - HT / 2)
        side_holes = [_rect_hole(1.0, 1.8, 1.0, 2.26)] if size != "S" else []
        wall(m, (fx, sy), (bx, sy), 0.0, H, HT, "Stone", course=CRS, length=LEN,
             broken=lambda t, sd=sd: side_top(fx + t * D, sd) / H, holes=side_holes, hull=False, core=not side_holes,
             missing=0.02, fall_side=-sd, fall_reach=(0.2, 1.4), vines=0.2, vine_side=-sd, moss=0.35)
        hull_slices(m, (fx, sy), (bx, sy), HT, lambda u, sd=sd: side_top(fx + u, sd))
    # front wall collision: open at the doorway; a lintel box over it; back wall
    hull_slices(m, (fx + HT / 2, -hy + HT), (fx + HT / 2, hy - HT), HT, lambda u: wall_top(-hy + HT + u),
                skip=[(u_of(door_y) - dhw, u_of(door_y) + dhw)])
    if wall_top(door_y) > dh + 0.6:
        m.hull_box((fx + HT / 2, door_y, (dh + 0.3 + wall_top(door_y)) / 2), (HT, 2 * dhw, wall_top(door_y) - dh - 0.3))
    hull_slices(m, (bx - HT / 2, -hy + HT), (bx - HT / 2, hy - HT), HT, lambda u: wall_top(-hy + HT + u))
    # timber lintels over every opening, a stone sunshade (chhajja) on brackets over the door
    m.block((fx + HT / 2, door_y, dh + 0.13), (HT + 0.06, 2 * dhw + 0.5, 0.24), 0.0, "Wood", chips=1)
    for wy in wins:
        m.block((fx + HT / 2, wy, 2.13), (HT + 0.06, 1.3, 0.22), 0.0, "Wood", chips=1)
        m.block((fx - 0.05, wy, 0.95), (HT * 0.5, 1.1, 0.1), 0.0, "StoneTrim", chips=1)
    if storeys == 2:
        for wy in (door_y, hy - 1.4):
            if wall_top(wy) > 5.9:
                m.block((fx + HT / 2, wy, 5.53), (HT + 0.06, 1.35, 0.22), 0.0, "Wood", chips=1)
    if not (fallen and door_y > -0.2):
        m.block((fx - 0.45, door_y, dh + 0.55), (1.0, 2 * dhw + 1.0, 0.12), 0.0, "StoneTrim", chips=1, tilt=(0.0, 0.18))
        for sd in (-1, 1):
            m.block((fx - 0.22, door_y + sd * (dhw + 0.25), dh + 0.35), (0.45, 0.16, 0.28), 0.0, "StoneTrim", chips=1)
    # inner cross wall at the end of the front room, its doorway choked with rubble
    cx = fx + HT + room + HT / 2
    ctop = lambda y: min(wall_top(y), H) if not fallen else min(wall_top(y), H)   # noqa: E731
    wall(m, (cx, -hy + HT), (cx, hy - HT), 0.0, H, HT, "Stone", course=CRS, length=LEN,
         broken=lambda t: ctop(-hy + HT + t * Lf) / H, holes=[_rect_hole(u_of(door_y) - 0.6, u_of(door_y) + 0.6, -1.0, 2.36)],
         hull=False, core=False, missing=0.02, fall_ok=lambda x, y: False)
    hull_slices(m, (cx, -hy + HT), (cx, hy - HT), HT, lambda u: ctop(-hy + HT + u))
    heap(m, cx - 0.9, cx + 0.9, door_y - 0.8, door_y + 0.8, 1.5, hull=False)
    m.hull_box((cx - 0.1, door_y, 1.25), (HT + 0.2, 1.4, 2.5))
    paving(m, (fx + HT, -hy + HT), (cx - HT / 2, hy - HT), 0.0, size=(0.6, 1.0), missing=0.05)
    paving(m, (fx - 0.9, door_y - dhw - 0.2), (fx, door_y + dhw + 0.2), 0.0, size=(0.6, 1.0), keep=[(fx - 0.9, fx, door_y - 0.5, door_y + 0.5)])
    # plinth skirting: a low moulded course round the outside, open at the door
    for sd in (-1, 1):
        wall(m, (fx - 0.12, sd * (hy + 0.12)), (bx + 0.12, sd * (hy + 0.12)), 0.0, 0.3, 0.24, "StoneTrim", course=(0.3, 0.3),
             length=(0.7, 1.2), hull=False, core=False, missing=0.08)
    for (ya, yb) in ((-hy - 0.12, door_y - dhw - 0.05), (door_y + dhw + 0.05, hy + 0.12)):
        if yb - ya > 0.3:
            wall(m, (fx - 0.12, ya), (fx - 0.12, yb), 0.0, 0.3, 0.24, "StoneTrim", course=(0.3, 0.3), length=(0.7, 1.2),
                 hull=False, core=False, missing=0.08)
    # back rooms: never entered. Roofless and half fallen ones are full of rubble
    if roofless or fallen:
        y0 = -hy + HT + 0.1 if roofless else -0.1
        heap(m, cx + HT / 2 + 0.1, bx - HT - 0.1, y0, hy - HT - 0.1, 1.6 if roofless else 1.9, hull=fallen)
    if fallen:
        heap(m, fx + HT + 0.15, cx - HT / 2 - 0.1, 0.25, hy - HT - 0.1, 1.8)
        rubble(m, (0.0, hy + 1.4), 1.6, 12, 0.0)
        rubble(m, (fx - 1.4, hy - 1.0), 1.1, 7, 0.0)
    # upper floor beams: their ends show on the front face
    if storeys == 2:
        zf = 3.3
        y = -hy + HT + 0.35
        while y < hy - HT - 0.2:
            if not ((fallen and y > 0.0) or (roofless and m.rng.random() < 0.45)):
                broken_end = roofless and m.rng.random() < 0.3
                x_end = bx - HT * 0.5 if not broken_end else m.rng.uniform(fx + 1.0, bx - 1.0)
                m.block(((fx - 0.3 + x_end) / 2, y, zf), (x_end - fx + 0.3, 0.2, 0.22), 0.0, "Wood", chips=1, jitter=0.01)
            y += 0.8
        if not roofless:
            paving(m, (fx + HT, -hy + HT), (bx - HT, (hy - HT) if not fallen else -0.2), zf + 0.25, thick=0.14, size=(0.9, 1.3))
        if size == "L":    # timber balcony over the door on the beam ends
            if not roofless:
                tilt = (0.25, 0.0) if fallen else (0.0, 0.0)
                bx0, by = fx - 0.7, door_y
                m.block((bx0, by, zf + 0.18), (1.2, 2.6, 0.1), 0.0, "Wood", chips=1, tilt=tilt)
                for k in range(7):
                    m.block((bx0 - 0.52, by - 1.2 + k * 0.4, zf + 0.7), (0.07, 0.07, 0.95), 0.0, "Wood", chamfer=0.01, chips=0)
                m.block((bx0 - 0.52, by, zf + 1.2), (0.1, 2.6, 0.1), 0.0, "Wood", chamfer=0.01, chips=1, tilt=tilt)
    # roof
    if not roofless:
        rhy = hy - HT if not fallen else 0.0              # the half fallen roof stops near y = 0
        if roof == "flat":
            zr = H
            y = -hy + HT + 0.3
            while y < rhy - 0.1:
                m.block((0.0, y, zr - 0.12), (D - 0.4, 0.18, 0.22), 0.0, "Wood", chips=1)
                y += 0.7
            paving(m, (fx + HT * 0.5, -hy + HT * 0.5), (bx - HT * 0.5, rhy), zr + 0.18, thick=0.16, size=(0.8, 1.2), missing=0.04)
            for sd in (-1, 1):      # parapet on the roof edges
                if sd > 0 and fallen:
                    continue
                wall(m, (fx + 0.2, sd * (hy - 0.2)), (bx - 0.2, sd * (hy - 0.2)), zr + 0.18, 0.55, 0.3, "StoneTrim",
                     course=(0.27, 0.28), length=(0.6, 1.0), hull=False, core=False, missing=0.12, moss=0.5)
            wall(m, (fx + 0.2, -hy + 0.35), (fx + 0.2, rhy - 0.1), zr + 0.18, 0.55, 0.3, "StoneTrim", course=(0.27, 0.28),
                 length=(0.6, 1.0), hull=False, core=False, missing=0.12, moss=0.5)
            for k in range(4):
                moss_on(m, m.rng.uniform(fx + 1, bx - 1), m.rng.uniform(-hy + 1, rhy - 0.5), zr + 0.18, 1.2, 1.0)
            if fallen:   # a roof slab section hanging into the fallen half
                m.block((0.0, 0.9, H - 0.7), (D - 1.6, 1.8, 0.2), 0.0, "Stone", chips=3, tilt=(-0.55, 0.06))
        else:
            # slate gable: ridge along X at y = 0, slopes to +-Y; rafters (Wood) and slate rows (Rock)
            run = hy + 0.35
            ang = math.atan(ridge / hy)
            slen = run / math.cos(ang)
            for sd in (-1, 1):
                if sd > 0 and fallen:
                    continue
                x = fx - 0.3
                while x < bx + 0.3:
                    m.block((x, sd * run / 2, H + ridge / 2 - 0.12), (0.14, slen, 0.16), 0.0, "Wood", chips=1,
                            tilt=(-sd * ang, 0.0))
                    x += 0.9
                rows = int(slen / 0.42)
                for r in range(rows):
                    s = slen - (r + 0.5) * 0.42
                    yy = sd * s * math.cos(ang)
                    zz = H + ridge - s * math.sin(ang) + 0.04
                    x = fx - 0.35 + (0.0 if r % 2 else 0.3)
                    while x < bx + 0.3:
                        lx = m.rng.uniform(0.5, 0.75)
                        if m.rng.random() > 0.06:
                            m.block((x + lx / 2, yy, zz), (lx - 0.02, 0.5, 0.05), m.rng.uniform(-0.04, 0.04), "Rock", chamfer=0.0,
                                    chips=0, jitter=0.012, tilt=(-sd * ang + m.rng.uniform(-0.04, 0.04), 0.0))
                        x += lx
                for k in range(3):
                    s = m.rng.uniform(0.4, slen - 0.4)
                    moss_on(m, m.rng.uniform(fx, bx), sd * s * math.cos(ang), H + ridge - s * math.sin(ang) + 0.08, 0.9, 0.6)
            if fallen:
                for k in range(4):
                    m.block((m.rng.uniform(fx + 0.6, bx - 0.6), m.rng.uniform(0.3, 1.2), H - 0.4 - 0.5 * k), (0.14, 2.6, 0.16), 0.0,
                            "Wood", chips=2, tilt=(m.rng.uniform(-0.9, -0.4), m.rng.uniform(-0.3, 0.3)))
    else:
        for k in range(3):                       # beam stubs still in the wall tops
            m.block((fx + 1.0 + k * (D - 2) / 2, -hy + 0.4, H * 0.62), (0.18, 0.9, 0.2), 0.0, "Wood", chips=2, tilt=(0.3, 0.0))
    # XL: a pillared verandah with a slate lean-to in front
    if size == "XL" and not roofless:
        vx = fx - 1.9
        for k, py in enumerate((-hy + 0.6, -1.6, 1.6, hy - 0.6)):
            if fallen and py > 0:
                if py < hy - 1:
                    pillar(m, (vx, py, 0.0), 2.9, "bracket2", broken_at=0.4, width=0.34, gold=False, hull=False, fall_angle=math.pi)
                continue
            pillar(m, (vx, py, 0.0), 2.9, "bracket2", width=0.34, gold=False, hull=False)
            m.hull_box((vx, py, 1.45), (0.5, 0.5, 2.9))
        top_y = hy if not fallen else 0.3
        m.block((vx, (-hy + top_y) / 2, 3.0), (0.3, top_y + hy, 0.24), 0.0, "Wood", chips=1)
        ang = math.atan((3.5 - 3.05) / 1.9)
        y = -hy
        while y < top_y - 0.2:
            m.block((vx + 0.95, y + 0.25, 3.3), (2.3, 0.48, 0.05), 0.0, "Rock", chamfer=0.0, chips=0, jitter=0.012, tilt=(0.0, -ang))
            y += 0.5
        paving(m, (vx - 0.4, -hy), (fx, hy), 0.0, size=(0.7, 1.1), keep=[(vx - 0.4, fx, door_y - 0.8, door_y + 0.8)])
    # vines hanging from the front wall's top and moss on its tops
    for k in range(3 + storeys):
        y = m.rng.uniform(-hy + 0.4, hy - 0.4)
        if abs(y - door_y) < 1.0:
            continue
        t = wall_top(y)
        hang_vine(m, fx - 0.05, y, t - 0.05, m.rng.uniform(1.0, min(3.0, t - 0.5)), (-1.0, 0.0, 0.0))
    m.meta["poi_walkin"] = [[fx - 0.05, door_y, 0.0, 1.0, 0.0, 0]]
    if fallen:
        m.meta["poi_walkin"].append([fx - 0.6, hy - 1.0, 0.0, 1.0, 0.0, 1])
    m.meta["poi_footprint"] = [D + (1.9 if size == "XL" else 0.0), W]
    return m


# ====================================================================== market
def _posts(m, pts, height, r=0.09, hull=True):
    for (x, y), h in zip(pts, height if isinstance(height, (list, tuple)) else [height] * len(pts)):
        log(m, (x, y, 0.0), (x, y, h), r)
        m.block((x, y, 0.1), (0.36, 0.36, 0.2), 0.0, "Stone", chips=2)
        if hull:
            m.hull_box((x, y, h / 2), (0.3, 0.3, h))


def stall(name, variant):
    m = Model(name, seed={"A": 201, "B": 203, "C": 207}[variant])
    if variant in ("A", "B"):
        m.block((0.6, 0.0, 0.12), (2.4, 3.2, 0.24), 0.0, "Stone", chips=2)          # platform
        broken = variant == "B"
        # front counter of stacked blocks
        for k, (y, h) in enumerate(((-1.1, 0.85), (-0.3, 0.85), (0.5, 0.85), (1.2, 0.85))):
            if broken and k >= 2:
                m.block((-1.1, y + 0.3, 0.2), (0.6, 0.7, 0.4), 0.0, "Stone", chips=2, tilt=(0.4, 0.2))
                continue
            m.block((-0.35, y, 0.24 + h / 2), (0.55, 0.75, h), 0.0, "Stone", chips=1)
            m.block((-0.35, y, 0.24 + h + 0.06), (0.7, 0.8, 0.12), 0.0, "StoneTrim", chips=1)
        m.hull_box((-0.35, -0.05 if not broken else -0.7, 0.55), (0.6, 3.0 if not broken else 1.7, 1.1))
        m.hull_box((0.6, 0.0, 0.12), (2.4, 3.2, 0.24))
        if not broken:
            _posts(m, [(-0.5, -1.5), (-0.5, 1.5), (1.7, -1.5), (1.7, 1.5)], [2.5, 2.5, 2.9, 2.9])
            log(m, (-0.5, -1.65, 2.45), (-0.5, 1.65, 2.45), 0.08)
            log(m, (1.7, -1.65, 2.85), (1.7, 1.65, 2.85), 0.08)
            for y in (-1.5, 1.5):
                log(m, (-0.6, y, 2.5), (1.8, y, 2.9), 0.06)
            sheet(m, [(1.75, -1.6, 2.95), (1.75, 1.6, 2.95), (-0.8, 1.6, 2.1), (-0.8, -1.6, 2.1)], nu=8, nv=7, sag=0.12)
            for y in (-0.9, -0.3, 0.4, 1.0):        # rusted hooks on the front beam
                log(m, (-0.5, y, 2.4), (-0.5, y, 2.05), 0.012, "Rust", segments=6)
                log(m, (-0.5, y, 2.05), (-0.58, y, 2.12), 0.012, "Rust", segments=6)
        else:
            _posts(m, [(1.7, -1.5), (1.7, 1.5)], [2.9, 1.3])
            _posts(m, [(-0.5, -1.5)], 1.0)
            log(m, (1.7, -1.6, 2.85), (-1.6, 1.4, 0.15), 0.08)                      # the front beam fell across it
            log(m, (-1.9, -1.9, 0.12), (-0.5, 1.9, 0.12), 0.07)
            sheet(m, [(1.75, -1.6, 2.9), (1.75, -0.2, 2.9), (-1.6, 0.4, 0.06), (-1.8, -1.8, 0.06)], nu=6, nv=6, sag=0.3, missing=0.2)
            sheet(m, [(-1.2, 0.6, 0.04), (0.6, 1.9, 0.04), (0.2, 2.6, 0.03), (-1.8, 1.4, 0.03)], nu=4, nv=4, sag=-0.05, missing=0.15)
            rubble(m, (-1.2, 0.8), 0.7, 4, 0.0, size=(0.2, 0.4))
        moss_on(m, 0.6, 0.6, 0.24, 1.2, 1.4, 2)
        moss_on(m, -0.35, -0.6, 1.21, 0.5, 0.7)
    else:
        # C: a stone-built shop bay: back and side walls, a counter, a stone sunshade on brackets (cracked and tilted)
        wall(m, (1.3, -1.7), (1.3, 1.7), 0.0, 2.8, 0.45, "Stone", course=(0.34, 0.48), length=(0.5, 1.0), hull=False, moss=0.4,
             vines=0.3, vine_side=-1)
        for sd in (-1, 1):
            wall(m, (-0.9, sd * 1.7), (1.5, sd * 1.7), 0.0, 2.8 if sd < 0 else 2.2, 0.45, "Stone", course=(0.34, 0.48),
                 length=(0.5, 1.0), hull=False, moss=0.4, broken=(lambda t: 1.0 - 0.35 * t) if sd > 0 else None)
            m.hull_box((0.3, sd * 1.7, 1.1), (2.4, 0.45, 2.2))
        m.hull_box((1.3, 0.0, 1.4), (0.45, 3.4, 2.8))
        for y in (-0.9, 0.0, 0.9):
            m.block((-0.6, y, 0.45), (0.6, 0.85, 0.9), 0.0, "Stone", chips=1)
        m.block((-0.6, 0.0, 0.95), (0.8, 2.9, 0.1), 0.0, "StoneTrim", chips=2)
        m.hull_box((-0.6, 0.0, 0.5), (0.7, 2.7, 1.0))
        m.block((-0.6, -0.4, 3.0), (2.0, 2.9, 0.14), 0.0, "StoneTrim", chips=3, tilt=(0.12, 0.2))
        for sd in (-1, 1):
            m.block((-0.85, sd * 1.7, 2.62), (0.7, 0.2, 0.28), 0.0, "StoneTrim", chips=1)
        log(m, (1.05, -1.4, 2.2), (1.05, 1.4, 2.2), 0.05)
        for y in (-0.8, 0.0, 0.8):
            log(m, (1.0, y, 2.2), (1.0, y, 1.6), 0.012, "Rust", segments=6)
        sheet(m, [(1.08, -1.35, 2.2), (1.08, -0.2, 2.2), (1.08, -0.3, 1.2), (1.08, -1.3, 0.9)], nu=4, nv=5, sag=0.0, missing=0.18)
        moss_on(m, 0.2, 0.0, 0.02, 1.4, 2.0, 2)
        moss_on(m, -0.6, -0.4, 3.08, 1.4, 1.6)
        paving(m, (-1.1, -1.5), (1.1, 1.5), 0.0, size=(0.6, 0.9), missing=0.08)
    m.meta["poi_footprint"] = [3.4, 3.6]
    return m


def awning(name, variant):
    m = Model(name, seed={"A": 211, "B": 213}[variant])
    if variant == "A":
        _posts(m, [(1.4, -1.8), (1.4, 1.8)], 3.0)
        _posts(m, [(-1.4, -1.8), (-1.4, 1.8)], 2.2, r=0.07)
        log(m, (1.4, -1.95, 2.95), (1.4, 1.95, 2.95), 0.08)
        log(m, (-1.4, -1.95, 2.15), (-1.4, 1.95, 2.15), 0.06)
        sheet(m, [(1.45, -1.9, 3.0), (1.45, 1.9, 3.0), (-1.5, 1.9, 2.2), (-1.5, -1.9, 2.2)], nu=9, nv=7, sag=0.18, missing=0.15)
        for y in (-1.2, 0.3, 1.1):                       # torn strips hanging off the front edge
            sheet(m, [(-1.5, y, 2.2), (-1.5, y + 0.35, 2.2), (-1.55, y + 0.3, 1.2 + m.rng.uniform(0, 0.4)), (-1.55, y, 1.3)],
                  nu=2, nv=4, sag=0.0, missing=0.1)
    else:
        _posts(m, [(1.6, -2.0), (1.6, 2.0), (-1.6, -2.0)], 2.8)
        log(m, (-1.6, 2.0, 0.12), (0.6, 3.4, 0.14), 0.08)          # the fourth post lies on the ground
        m.block((-1.6, 2.0, 0.1), (0.36, 0.36, 0.2), 0.0, "Stone", chips=2)
        log(m, (1.6, -2.15, 2.75), (1.6, 2.15, 2.75), 0.08)
        log(m, (-1.6, -2.1, 2.75), (-1.0, 0.6, 1.5), 0.07)
        sheet(m, [(1.65, -2.1, 2.8), (1.65, 2.1, 2.8), (-1.7, 2.2, 0.05), (-1.65, -2.1, 2.75)], nu=9, nv=8, sag=0.3, missing=0.12)
    moss_on(m, 0.0, 0.0, 0.0, 1.0, 1.0, 2)
    m.meta["poi_footprint"] = [3.6, 4.4]
    return m


def _wheel(m, centre, r=0.62, flat=False):
    c = Vector(centre)
    axis = Vector((0, 0, 1)) if flat else Vector((0, 1, 0))
    rot = axis_rot(axis)
    m.lathe(c - axis * 0.06, [(r - 0.08, 0.0), (r, 0.0), (r, 0.12), (r - 0.08, 0.12), (r - 0.08, 0.0)], 20, "Wood", smooth=False,
            rot=rot)
    ring(m, c, axis, r + 0.015, w=0.09, t=0.02)
    m.lathe(c - axis * 0.11, [(0.09, 0.0), (0.13, 0.05), (0.13, 0.17), (0.09, 0.22)], 10, "Wood", rot=rot)
    for k in range(8):
        a = k * math.pi / 4
        if flat:
            d = Vector((math.cos(a), math.sin(a), 0.0))
        else:
            d = Vector((math.cos(a), 0.0, math.sin(a)))
        log(m, c + d * 0.12, c + d * (r - 0.07), 0.025, segments=6)


def cart(name, variant):
    m = Model(name, seed={"Whole": 221, "Broken": 223}[variant])
    whole = variant == "Whole"
    r = 0.62
    nv, nh = len(m.bm.verts), len(m.hulls)
    # bed of planks on two side beams, rails, the axle; shafts run forward (-X) and rest on the ground
    zb = r + 0.12
    for k in range(7):
        if not whole and k in (2, 5):
            continue
        m.block((0.2 + 0.0, -0.66 + k * 0.22, zb + 0.06), (2.4, 0.2, 0.06), 0.0, "Wood", chamfer=0.015, chips=1)
    for sd in (-1, 1):
        m.block((0.2, sd * 0.68, zb - 0.06), (2.6, 0.12, 0.14), 0.0, "Wood", chips=1)
        for k in range(5):
            m.block((-0.8 + k * 0.5, sd * 0.72, zb + 0.35), (0.06, 0.06, 0.55), 0.0, "Wood", chamfer=0.01, chips=0)
        m.block((0.2, sd * 0.72, zb + 0.64), (2.4, 0.08, 0.08), 0.0, "Wood", chips=1)
        m.block((-1.0, sd * 0.68, zb - 0.06), (0.08, 0.13, 0.15), 0.0, "Rust", chamfer=0.01, chips=0, jitter=0.0)
    log(m, (0.4, -0.95, r), (0.4, 0.95, r), 0.06)
    for sd in (-1, 1):
        a = Vector((-0.9, sd * 0.45, zb - 0.06))
        b = Vector((-2.9, sd * 0.32, 0.12))
        if not whole and sd > 0:
            b = a.lerp(b, 0.55)
        log(m, a, b, 0.055)
    m.hull_box((0.2, 0.0, (zb + 0.7) / 2 + 0.1), (2.6, 1.5, zb + 0.6))
    if whole:
        for sd in (-1, 1):
            _wheel(m, (0.4, sd * 0.88, r))
        # a pot and a sack in the bed
        m.lathe((0.6, 0.2, zb + 0.1), [(0.12, 0.0), (0.26, 0.15), (0.24, 0.38), (0.12, 0.48), (0.13, 0.54)], 14, "StoneTrim")
        ring(m, (0.6, 0.2, zb + 0.6), (0, 0, 1), 0.14, w=0.04, t=0.03)
    else:
        _wheel(m, (0.4, -0.88, r))
        # tipped onto its right side: the bed tilts down toward +Y
        xform_since(m, nv, nh, rot_about("X", math.radians(-14), (0.4, -0.88, 0.0)) @ Matrix.Translation((0.0, 0.0, 0.0)))
        _wheel(m, (1.6, 1.9, 0.08), flat=True)                     # the lost wheel lies flat beside it
        for k in range(3):
            m.block((m.rng.uniform(-1, 1.5), m.rng.uniform(1.0, 1.8), 0.04), (m.rng.uniform(0.6, 1.4), 0.2, 0.06),
                    m.rng.uniform(0, 3), "Wood", chips=2, tilt=(0.05, 0.03))
        m.hull_box((1.6, 1.9, 0.1), (1.3, 1.3, 0.2))
    moss_on(m, 0.2, 0.0, zb + 0.1, 0.8, 0.6)
    moss_on(m, -2.7, 0.0, 0.0, 0.8, 0.8)
    ground_clamp_z0(m)
    m.meta["poi_footprint"] = [4.0, 2.2]
    return m


def ground_clamp_z0(m):
    """Small props: nothing below z = -0.02 (a tipped cart's corner rests on the ground)."""
    for v in m.bm.verts:
        if v.co.z < -0.02:
            v.co.z = -0.02


def scale(name):
    """A merchant's balance: a timber gallows on a stone base, a rusted beam on chains, one pan fallen."""
    m = Model(name, seed=231)
    m.block((0.0, 0.0, 0.2), (1.2, 1.6, 0.4), 0.0, "Stone", chips=2)
    for y in (-0.55, 0.55):
        log(m, (0.3, y, 0.4), (0.3, y, 2.5), 0.07)
    log(m, (0.3, -0.7, 2.45), (0.3, 0.7, 2.45), 0.07)
    log(m, (0.3, 0.0, 2.45), (-0.55, 0.0, 2.45), 0.06)
    log(m, (-0.5, 0.0, 2.4), (-0.5, 0.0, 2.1), 0.012, "Rust", segments=6)
    nv, nh = len(m.bm.verts), len(m.hulls)
    log(m, (-0.5, -0.6, 2.08), (-0.5, 0.6, 2.08), 0.022, "Rust", segments=8)
    for sd, has in ((-1, True), (1, False)):
        y = sd * 0.58
        for k in range(3):
            a = k * 2 * math.pi / 3
            log(m, (-0.5, y, 2.06), (-0.5 + math.cos(a) * 0.2, y + math.sin(a) * 0.2, 1.45), 0.008, "Rust", segments=4)
        if has:
            m.lathe((-0.5, y, 1.38), [(0.0, 0.0), (0.18, 0.02), (0.24, 0.08), (0.25, 0.1)], 16, "Rust", smooth=False)
    xform_since(m, nv, nh, rot_about("X", math.radians(9), (-0.5, 0.0, 2.08)))
    m.lathe((-0.9, 0.9, 0.0), [(0.0, 0.0), (0.18, 0.02), (0.24, 0.08), (0.25, 0.1)], 16, "Rust", smooth=False,
            rot=Matrix.Rotation(0.5, 3, "X"))
    m.hull_box((0.0, 0.0, 0.2), (1.2, 1.6, 0.4))
    m.hull_box((0.3, 0.0, 1.45), (0.25, 1.3, 2.1))
    moss_on(m, 0.0, 0.0, 0.4, 0.9, 1.2)
    ground_clamp_z0(m)
    m.meta["poi_footprint"] = [1.4, 1.8]
    return m


def _pot(m, x, y, h, w, broken=False, tilt=None, z=0.0):
    prof = [(w * 0.35, 0.0), (w * 0.8, h * 0.25), (w, h * 0.5), (w * 0.75, h * 0.82), (w * 0.38, h * 0.92), (w * 0.45, h)]
    rot = Matrix.Rotation(tilt, 3, "Y") if tilt else None
    if broken:
        prof = prof[:3] + [(w * 0.95, h * 0.55)]
    m.lathe((x, y, z), prof, 16, "StoneTrim", rot=rot)
    if not broken:
        top = Vector((x, y, z)) + (rot @ Vector((0, 0, h)) if rot else Vector((0, 0, h)))
        ring(m, top, (rot @ Vector((0, 0, 1))) if rot else (0, 0, 1), w * 0.5, w=0.05, t=0.025)


def potset(name):
    m = Model(name, seed=241)
    m.block((0.3, 0.0, 0.15), (0.8, 2.2, 0.3), 0.0, "Stone", chips=2)          # a low stone shelf
    m.block((0.3, 0.0, 0.33), (0.9, 2.3, 0.06), 0.0, "StoneTrim", chips=1)
    _pot(m, 0.3, -0.7, 0.75, 0.33, z=0.36)
    _pot(m, 0.3, 0.05, 0.6, 0.3, z=0.36)
    _pot(m, 0.3, 0.75, 0.55, 0.28, broken=True, z=0.36)
    _pot(m, -0.5, -0.4, 1.2, 0.48)                                            # big storage jar
    _pot(m, -0.6, 0.6, 0.55, 0.3)
    _pot(m, -1.0, 0.1, 0.5, 0.28, tilt=1.45, z=0.27)                         # one on its side
    _pot(m, -0.2, 1.3, 0.45, 0.28, broken=True)
    for _ in range(9):
        m.block((m.rng.uniform(-1.2, 0.0), m.rng.uniform(0.6, 1.6), 0.02), (m.rng.uniform(0.1, 0.22), m.rng.uniform(0.08, 0.15), 0.02),
                m.rng.uniform(0, 3), "StoneTrim", chamfer=0.005, chips=0, tilt=(m.rng.uniform(-0.2, 0.2), 0.0))
    moss_on(m, 0.3, 0.0, 0.36, 0.6, 1.2)
    moss_on(m, -0.6, 0.0, 0.0, 1.4, 1.6)
    m.hull_box((0.3, 0.0, 0.5), (0.9, 2.3, 1.0))
    m.hull_box((-0.5, -0.4, 0.6), (0.9, 0.9, 1.2))
    m.hull_box((-0.7, 0.4, 0.27), (0.9, 1.0, 0.55))
    ground_clamp_z0(m)
    m.meta["poi_footprint"] = [2.0, 3.0]
    return m


def chains(name):
    """Hooks and chains hung from a timber beam on two posts."""
    m = Model(name, seed=251)
    _posts(m, [(0.0, -1.6), (0.0, 1.6)], 2.9)
    log(m, (0.0, -1.8, 2.8), (0.0, 1.8, 2.8), 0.09)
    for y, n in ((-1.1, 13), (-0.55, 9), (0.0, 15), (0.6, 7), (1.15, 11)):
        z = 2.72
        for k in range(n):
            a = Vector((0.0, y, z))
            m.lathe(a + Vector((0, 0, -0.06)), [(0.035, 0.0), (0.05, 0.03), (0.05, 0.09), (0.035, 0.12)], 6, "Rust",
                    rot=Matrix.Rotation(math.pi / 2, 3, "X") if k % 2 else Matrix.Rotation(math.pi / 2, 3, "Y"))
            z -= 0.1
        log(m, (0.0, y, z), (0.0, y, z - 0.18), 0.015, "Rust", segments=6)
        log(m, (0.0, y, z - 0.18), (-0.12, y, z - 0.06), 0.015, "Rust", segments=6)
    heap(m, 0.6, 1.6, -1.2, 0.2, 0.25, hull=False, count=3)
    m.meta["poi_footprint"] = [0.8, 3.8]
    return m


def fountain(name):
    """A dry octagonal stepped basin (5.6 m) with a broken lotus spout."""
    m = Model(name, seed=261)
    R = 2.8
    for k in range(8):
        a = k * math.pi / 4 + math.pi / 8
        face = 2 * R * math.tan(math.pi / 8)
        out = Vector((math.cos(a), math.sin(a), 0.0))
        c = out * (R - 0.3)
        m.block((c.x, c.y, 0.14), (0.7, face + 0.2, 0.28), a, "Stone", chips=2)          # outer step
        if k == 3:
            m.block((c.x * 0.9 - 0.4, c.y * 0.9, 0.4), (0.45, face * 0.6, 0.35), a + 0.4, "Stone", chips=3, tilt=(0.3, 0.2))
            continue
        c2 = out * (R - 0.75)
        m.block((c2.x, c2.y, 0.55), (0.45, face - 0.3, 0.55), a, "Stone", chips=1)        # basin wall
        if k != 6:
            m.block((c2.x, c2.y, 0.88), (0.6, face - 0.2, 0.12), a, "StoneTrim", chips=1)    # coping
    for k in range(8):
        a = k * math.pi / 4 + math.pi / 8
        m.hull_box((math.cos(a) * (R - 0.5), math.sin(a) * (R - 0.5), 0.45), (1.0, 2 * R * math.tan(math.pi / 8), 0.9), a)
    paving(m, (-R + 1.0, -R + 1.0), (R - 1.0, R - 1.0), 0.12, thick=0.12, size=(0.6, 0.9), missing=0.1)
    m.lathe((0.0, 0.0, 0.12), [(0.5, 0.0), (0.55, 0.2), (0.32, 0.35), (0.25, 1.2), (0.36, 1.4), (0.5, 1.5), (0.0, 1.55)], 16, "StoneTrim",
            flute=(8, 0.04))
    m.hull_box((0.0, 0.0, 0.8), (0.9, 0.9, 1.6))
    m.lathe((0.9, -0.5, 0.12), [(0.0, 0.0), (0.45, 0.05), (0.38, 0.22), (0.0, 0.25)], 12, "StoneTrim", rot=Matrix.Rotation(0.4, 3, "X"))
    for k in range(6):
        a = m.rng.uniform(0, 6.28)
        moss_on(m, math.cos(a) * 1.0, math.sin(a) * 1.0, 0.12, 1.0, 0.8)
        moss_on(m, math.cos(a) * (R - 0.75), math.sin(a) * (R - 0.75), 0.95, 0.5, 0.8)
    m.meta["poi_footprint"] = [2 * R, 2 * R]
    return m


# ====================================================================== street
def street_stair(name):
    m = Model(name, seed=301)
    line, s, z = stairs(m, (0.0, 0.0, 0.0), 0.0, 5.0, 8, landing_every=8, cheek=0.6, cheek_thick=0.6, vines=0.2, moss=0.4)
    platform(m, (s - 0.05, -3.1), (s + 1.6, 3.1), 0.0, z, vines=0.2)
    m.meta["poi_stairs"] = [line]
    m.meta["poi_footprint"] = [s + 1.6, 6.2]
    m.meta["poi_rise"] = z
    return m


def street_ramp(name):
    m = Model(name, seed=311)
    run, rise, W = 8.0, 1.0, 5.0
    sl = rise / run
    ang = math.atan(sl)
    # hidden core wedge under the slabs
    m.slab([(0.2, -0.2), (run, -0.2), (run, rise - 0.22), (0.2, 0.0 + 0.2 * sl - 0.22)], 2 * W / 2 - 0.2, (0.0, W / 2 - 0.1, 0.0),
           -math.pi / 2, "Stone")
    x = 0.0
    while x < run - 0.05:
        lx = min(m.rng.uniform(0.8, 1.1), run - x)
        y = -W / 2
        while y < W / 2 - 0.05:
            ly = min(m.rng.uniform(0.9, 1.4), W / 2 - y)
            if W / 2 - (y + ly) < 0.3:
                ly = W / 2 - y
            xm = x + lx / 2
            m.block((xm, y + ly / 2, sl * xm - 0.12), (lx - GAP, ly - GAP, 0.24), 0.0, "Stone", chamfer=0.02, chips=0,
                    tilt=(0.0, -ang), jitter=0.0)
            y += ly
        x += lx
    for sd in (-1, 1):            # kerbs and low edge walls following the slope
        wall(m, (0.0, sd * (W / 2 + 0.3)), (run, sd * (W / 2 + 0.3)), 0.0, rise + 0.5, 0.6, "StoneTrim", course=(0.3, 0.45),
             length=(0.7, 1.2), broken=lambda t: (0.45 + rise * t) / (rise + 0.5), hull=False, core=False, missing=0.04, moss=0.5,
             vines=0.2, fall_ok=lambda x, y: False)
        yy = sd * (W / 2 + 0.3)
        m.hull_points([(0.0, yy - 0.3, 0.0), (0.0, yy + 0.3, 0.0), (0.0, yy - 0.3, 0.4), (0.0, yy + 0.3, 0.4),
                       (run, yy - 0.3, 0.0), (run, yy + 0.3, 0.0), (run, yy - 0.3, rise + 0.4), (run, yy + 0.3, rise + 0.4)])
    m.hull_points([(0.0, -W / 2, 0.0), (0.0, W / 2, 0.0), (run, -W / 2, 0.0), (run, W / 2, 0.0), (run, -W / 2, rise),
                   (run, W / 2, rise)])
    for k in range(4):
        x = m.rng.uniform(0.5, run - 0.5)
        moss_on(m, x, m.rng.choice((-1, 1)) * 2.2, sl * x, 0.8, 0.5)
    m.meta["poi_walk"] = [[0.3, 0.0, 0.0, run - 0.3, 0.0, rise]]
    m.meta["poi_footprint"] = [run, W + 1.2]
    return m


def terrace_wall(name, variant):
    """A 2 m retaining wall (front face -X; the ground behind is up at z = 2), 10 m along Y."""
    m = Model(name, seed={"A": 321, "B": 323}[variant])
    if variant == "A":
        top = lambda y: 2.0                                    # noqa: E731
        holes = [_rect_hole(u, u + 0.16, 0.5, 0.66) for u in (1.6, 4.0, 6.4, 8.6)]   # weep holes
    else:
        top = lambda y: 2.0 - 0.75 * max(0.0, 1 - abs(y - 1.0) / 2.2)           # noqa: E731
        holes = []
    wall(m, (0.0, -5.0), (0.0, 5.0), 0.0, 1.85, 0.9, "Stone", course=(0.36, 0.5), length=(0.6, 1.2),
         broken=lambda t: (top(-5 + 10 * t) - 0.15) / 1.85, holes=holes, hull=False, core=not holes, missing=0.02, fall_side=1,
         fall_reach=(0.2, 1.4), vines=0.5, vine_len=(0.6, 1.6), vine_side=1, moss=0.5)
    y = -5.0
    while y < 4.95:            # coping
        ly = min(m.rng.uniform(0.7, 1.1), 5.0 - y)
        yc = y + ly / 2
        if not (variant == "B" and -0.2 < yc < 2.0):
            m.block((-0.05, yc, top(yc) - 0.07), (1.05, ly - GAP, 0.16), 0.0, "StoneTrim", chips=1)
        y += ly
    if variant == "B":
        heap(m, -2.0, -0.5, -0.5, 2.5, 0.7, hull=False)
        m.block((-0.85, -3.2, 0.7), (0.8, 0.9, 1.4), 0.0, "Stone", chips=2, tilt=(0.0, 0.12))    # a buttress
        m.hull_box((-0.85, -3.2, 0.7), (0.8, 0.9, 1.4))
    hull_slices(m, (0.0, -5.0), (0.0, 5.0), 0.9, lambda u: top(-5.0 + u) + 0.1, cut=0.05)
    m.meta["poi_footprint"] = [1.0, 10.0]
    return m


def street_paving(name, variant):
    m = Model(name, seed={"A": 331, "B": 337}[variant])
    if variant == "A":
        paving(m, (-2.5, -2.5), (2.5, -0.2), 0.0, missing=0.02)
        paving(m, (-2.5, 0.2), (2.5, 2.5), 0.0, missing=0.02)
        x = -2.5
        while x < 2.45:                                    # a central gutter of trim stones, 6 cm low
            m.block((x + 0.3, 0.0, -0.06 - 0.12), (0.6 - GAP, 0.4 - GAP, 0.24), 0.0, "StoneTrim", chamfer=0.02, chips=1)
            x += 0.6
        for k in range(5):
            moss_on(m, m.rng.uniform(-2.2, 2.2), m.rng.choice((-2.3, 2.3)), 0.0, 0.7, 0.4)
        moss_on(m, 0.0, 0.0, -0.06, 4.2, 0.25)
    else:
        paving(m, (-2.5, -2.5), (2.5, 2.5), 0.0, missing=0.16)
        for k in range(3):                                  # slabs heaved up by roots
            m.block((m.rng.uniform(-1.8, 1.8), m.rng.uniform(-1.8, 1.8), 0.04), (0.9, 0.7, 0.2), m.rng.uniform(0, 3), "Stone", chips=2,
                    tilt=(m.rng.uniform(0.12, 0.22), m.rng.uniform(-0.1, 0.1)))
        for k in range(9):
            moss_on(m, m.rng.uniform(-2.2, 2.2), m.rng.uniform(-2.2, 2.2), 0.0, 0.9, 0.7)
    m.hull_box((0.0, 0.0, -0.15), (5.0, 5.0, 0.3))
    m.meta["poi_footprint"] = [5.0, 5.0]
    return m


# ====================================================================== temple details (2026-12-01, plan task 2)
# Split out of the grand temple's main body so the game draws them cheaply; placed at the temple's SOCKET_Shrine_* and
# SOCKET_Niche_* sockets (Downloads/Blender/POI/SM_POI_GrandTemple_sockets.json). No deity anywhere: pedestals and niches
# stay EMPTY (owner rule).
def shrine(name, variant):
    """A small terrace shrine, 4.8 m square: stepped plinth, a cella whose open doorway shows an EMPTY lotus pedestal, then
    A: a curved tower (shikhara) with a small amalaka and pot; B: a stepped roof (phamsana); C: the tower broken to a stump,
    its stones fallen beside it. Front (doorway) faces -X; pivot at the plinth's foot centre."""
    m = Model(name, seed={"A": 601, "B": 607, "C": 613}[variant])
    m.block((0.0, 0.0, 0.2), (4.8, 4.8, 0.4), 0.0, "Stone", chips=2)
    m.block((0.0, 0.0, 0.55), (4.3, 4.3, 0.3), 0.0, "StoneTrim", chips=1)
    m.block((-2.6, 0.0, 0.17), (0.45, 1.5, 0.34), 0.0, "Stone", chips=1)          # a step up to the plinth
    m.hull_box((0.0, 0.0, 0.35), (4.8, 4.8, 0.7))
    z0, H, hw, T = 0.7, 3.0, 1.6, 0.45
    door = lambda u, z: abs(u - hw) < 0.57 and z < z0 + 1.92
    c = dict(missing=0.0, hull=False, vines=0.6, vine_len=(0.6, 2.0), moss=0.5)
    wall(m, (-hw + T / 2, -hw), (-hw + T / 2, hw), z0, H, T, holes=[door], **c)
    wall(m, (hw - T / 2, -hw), (hw - T / 2, hw), z0, H, T, **c)
    for sd in (-1, 1):
        wall(m, (-hw + T, sd * (hw - T / 2)), (hw - T, sd * (hw - T / 2)), z0, H, T, **c)
    m.hull_box((0.0, 0.0, z0 + H / 2), (2 * hw, 2 * hw, H))
    m.lathe((0.15, 0.0, z0), [(0.42, 0.0), (0.42, 0.12), (0.3, 0.2), (0.25, 0.42), (0.36, 0.52), (0.0, 0.54)], 20, "StoneTrim")
    zt = z0 + H
    m.block((0.0, 0.0, zt + 0.15), (3.7, 3.7, 0.3), 0.0, "StoneTrim", chips=1)
    if variant == "A":
        top = zt + 0.3 + 4.2
        shikhara(m, (0.0, 0.0, zt + 0.3), 1.45, 4.2, 9, finial=False, hull=True, bhumi=3)
        r = 1.45 * 0.42
        m.lathe((0.0, 0.0, top), [(r * 0.6, 0.0), (r, 0.12), (r * 1.05, 0.25), (r, 0.38), (r * 0.5, 0.48)], 24, "StoneTrim",
                flute=(16, -0.03))
        m.lathe((0.0, 0.0, top + 0.48), [(0.12, 0.0), (0.2, 0.15), (0.16, 0.32), (0.06, 0.45), (0.0, 0.75)], 12, "StoneTrim")
        m.prism((0.0, 0.0, top + 0.6), 12, 0.09, 0.09, 0.04, "Gold", smooth=True)
    elif variant == "B":
        phamsana(m, (0.0, 0.0), 1.8, 1.8, zt + 0.3, 4, tier_h=0.45, step=0.3)
    else:
        shikhara(m, (0.0, 0.0, zt + 0.3), 1.45, 1.6, 4, finial=False, hull=True)
        heap(m, 0.4, 2.6, 2.45, 3.2, 0.6, z=0.0, hull=False)
        rubble(m, (2.65, -2.5), 0.5, 5, 0.0, size=(0.2, 0.5))
    for k in range(4):
        moss_on(m, m.rng.uniform(-2.0, 2.0), m.rng.choice((-2.0, 2.0)), 0.7, 0.8, 0.5)
    hang_vine(m, hw + 0.05, -0.8, zt + 0.2, 2.4, (1.0, 0.0, 0.0))
    m.meta["poi_footprint"] = [5.3, 4.8]
    return m


def niche(name, variant):
    """A statue niche for the temple walls, EMPTY (no deity, no figure): two pilasters, a lintel with a crown, a sill; A: a lotus
    disc on its back panel; B: a small empty pedestal on the sill under a taller crown. Pivot: the bottom centre of its back plane,
    which sits on the wall face; the front faces -X (the socket's yaw turns it outward)."""
    m = Model(name, seed={"A": 701, "B": 709}[variant])
    o = Vector((0.0, 0.0, 1.65))
    m.slab([(-1.0, -1.4), (1.0, -1.4), (1.0, 1.3), (-1.0, 1.3)], 0.25, o, 0.0, "Stone", d0=0.0)           # back panel
    for sd in (-1, 1):
        m.slab([(sd * 0.75, -1.4), (sd * 1.0, -1.4), (sd * 1.0, 1.3), (sd * 0.75, 1.3)], 0.45, o, 0.0, "StoneTrim", d0=-0.2)
    m.slab([(-1.1, 1.3), (1.1, 1.3), (1.1, 1.62), (-1.1, 1.62)], 0.5, o, 0.0, "StoneTrim", d0=-0.25)
    crown = 2.3 if variant == "A" else 2.6
    m.slab([(-0.9, 1.62), (0.9, 1.62), (0.0, crown)], 0.35, o, 0.0, "StoneTrim", d0=-0.15)
    m.slab([(-1.1, -1.4), (1.1, -1.4), (1.1, -1.65), (-1.1, -1.65)], 0.5, o, 0.0, "StoneTrim", d0=-0.25)
    if variant == "A":
        ring = [(math.cos(i * math.pi / 8) * 0.5 * (1.0 if i % 2 == 0 else 0.68), 0.1 + math.sin(i * math.pi / 8) * 0.5 *
                 (1.0 if i % 2 == 0 else 0.68)) for i in range(16)]
        m.slab(ring, 0.12, o, 0.0, "StoneTrim", d0=-0.08)
    else:
        m.lathe((-0.05, 0.0, 0.25), [(0.26, 0.0), (0.26, 0.08), (0.18, 0.13), (0.15, 0.26), (0.24, 0.32), (0.0, 0.34)], 16,
                "StoneTrim")
    moss_on(m, -0.12, 0.45, 0.25, 0.45, 0.22)
    hang_vine(m, -0.27, -0.95 if variant == "A" else 0.95, 1.65 + 1.55, 1.6, (-1.0, 0.0, 0.0))
    m.hull_box((0.0, 0.0, (1.65 + crown) / 2), (0.5, 2.2, 1.65 + crown))
    m.meta["poi_footprint"] = [0.5, 2.2]
    return m


# ====================================================================== registry
def pieces():
    """(name, builder) for every kit piece, in lineup order."""
    out = []
    for size in ("S", "M", "L", "XL"):
        for state in ("Whole", "HalfFallen", "Roofless"):
            out.append((f"SM_City_House_{size}_{state}", lambda n, s=size, st=state: house(n, s, st)))
    for v in ("A", "B", "C"):
        out.append((f"SM_City_Stall_{v}", lambda n, v=v: stall(n, v)))
    for v in ("A", "B"):
        out.append((f"SM_City_Awning_{v}", lambda n, v=v: awning(n, v)))
    for v in ("Whole", "Broken"):
        out.append((f"SM_City_Cart_{v}", lambda n, v=v: cart(n, v)))
    out += [("SM_City_Scale_A", scale), ("SM_City_PotSet_A", potset), ("SM_City_Chains_A", chains),
            ("SM_City_Fountain_A", fountain), ("SM_City_StreetStair_A", street_stair), ("SM_City_StreetRamp_A", street_ramp)]
    for v in ("A", "B"):
        out.append((f"SM_City_TerraceWall_{v}", lambda n, v=v: terrace_wall(n, v)))
    for v in ("A", "B"):
        out.append((f"SM_City_Paving_{v}", lambda n, v=v: street_paving(n, v)))
    for v in ("Whole", "Stump", "Cracked", "Leaning"):
        out.append((f"SM_City_Wall_Straight_{v}", lambda n, v=v: wall_straight(n, v)))
    for v in ("A", "B"):
        out.append((f"SM_City_Wall_Slope_{v}", lambda n, v=v: wall_slope(n, v)))
    for v in ("A", "B"):
        out.append((f"SM_City_Wall_Breach_{v}", lambda n, v=v: wall_breach(n, v)))
    for v in ("A", "B"):
        out.append((f"SM_City_Wall_Tower_{v}", lambda n, v=v: wall_tower(n, v)))
    out += [("SM_City_Gate_Main_A", gate_main), ("SM_City_Gate_Back_A", gate_back)]
    for v in ("A", "B", "C"):
        out.append((f"SM_City_Shrine_{v}", lambda n, v=v: shrine(n, v)))
    for v in ("A", "B"):
        out.append((f"SM_City_Niche_{v}", lambda n, v=v: niche(n, v)))
    return out


def finish(m):
    ground_clamp(m)
    return m.to_object()
