"""NAGARA - world 1 boss hall dressing kit (2026-12-08; all names PLACEHOLDER, STAND-IN meshes, original abstract ornament only).
The arena inside the grand temple on the summit: ancient, abandoned, forest-reclaimed obsidian-and-gold. Pieces are
SM_Boss_<Family>_<Variant>; same conventions as the hill city kit (poi_city_kit): metres, +Z up, the front faces -X, UCX_ hulls,
role slots from poi_kit (Stone StoneTrim Rock Gold Wood Cloth Ivy Rust; "Rust" is the iron). The extra slot "Flame" is only on the flame card.

PIVOT / MOUNT CONVENTION (placement code):
  Ground pieces (Brazier_Tall, Column_Fallen, Rubble, Dais_Altar, Grate_BackDoor): origin on the ground, z = 0.
  Wall pieces face -X with the wall surface at x = 0 (the model reaches toward -X): turn the piece's yaw so -X points into the hall.
    Torch_Wall: origin = the wall-mount point (centre of the back plate); place it ~2.3 m above the floor. The stick leans out.
    Banner_Torn: origin = centre of the rod at the wall (rod z = 0 and hangs DOWN to z = -4): place the origin ~5.2 m up the wall.
    WallRelief: origin = bottom centre of the back plane (like Niche_*): on the floor, 3 m wide (Y) x 4 m tall.
  Chain_Hang: origin = the ceiling attach point, hangs DOWN (z to -5.5 / -4.5): place at the ceiling height.
  Grate_BackDoor: origin = bottom centre of the doorway plane; 3 m wide (Y) x 4 m tall, 0.2 m deep.
Sockets (empties SOCKET_*): Torch_Wall and Brazier_Tall carry SOCKET_Flame (where SM_Boss_FlameCard's origin goes) and
SOCKET_Light (a point light a little off the flame so it does not sit inside the card).
"""
import math

import bmesh
import bpy
from mathutils import Matrix, Vector

import poi_kit
from poi_kit import Model
from poi_city_kit import axis_rot, log, ring, moss_on

HEX = 6
poi_kit.PREVIEW.setdefault("Fungus", dict(color=(0.08, 0.75, 0.55), rough=0.4, emit=2.0))


# ---------------------------------------------------------------- helpers
def stadium(a, b, r_end, n=5):
    """Outline points of an oval chain link in the plane (u along, v across): length a, width b."""
    pts = []
    hl = a / 2 - r_end
    for i in range(n + 1):
        t = math.pi * (-0.5 + i / n)
        pts.append((hl + math.cos(t) * r_end, math.sin(t) * b / 2))
    for i in range(n + 1):
        t = math.pi * (0.5 + i / n)
        pts.append((-hl + math.cos(t) * r_end, math.sin(t) * b / 2))
    return pts


def link(m, centre, along, across, length=0.16, width=0.10, tube=0.02, slot="Rust", sides=5, gap=None):
    """One chain link: a tube swept round an oval lying in the plane spanned by unit vectors along/across.
    gap=(i0, i1) leaves the path open between those outline indices (a broken link)."""
    along, across = Vector(along).normalized(), Vector(across).normalized()
    ctr = Vector(centre)
    path = stadium(length - tube * 2, width - tube * 2, (width - tube * 2) / 2, 4)
    n = len(path)
    tmp = bmesh.new()
    rings = []
    for i, (u, v) in enumerate(path):
        p = ctr + along * u + across * v
        j, k = (i + 1) % n, (i - 1) % n
        pu, pv = path[j], path[k]
        tang = along * (pu[0] - pv[0]) + across * (pu[1] - pv[1])
        tang.normalize()
        nrm = along.cross(across)
        side = tang.cross(nrm).normalized()
        ringv = []
        for s in range(sides):
            a = 2 * math.pi * s / sides
            ringv.append(tmp.verts.new(p + (nrm * math.cos(a) + side * math.sin(a)) * tube))
        rings.append(ringv)
    for i in range(n):
        j = (i + 1) % n
        if gap and gap[0] <= i < gap[1]:
            continue
        for s in range(sides):
            t = (s + 1) % sides
            tmp.faces.new((rings[i][s], rings[i][t], rings[j][t], rings[j][s]))
    m.merge(tmp, slot, smooth=False)


def poly_ngon(cx, cz, pts):
    return [(cx + u, cz + v) for u, v in pts]


def lens(w, h, cx=0.0, cz=0.0, n=6):
    """A leaf (lens) outline, w wide, h tall, pointed top and bottom."""
    left = [(-w / 2 * math.sin(math.pi * k / n), h / 2 - h * k / n) for k in range(n + 1)]
    right = [(w / 2 * math.sin(math.pi * k / n), -h / 2 + h * k / n) for k in range(n + 1)]
    pts = left[:-1] + right[:-1]
    return [(cx + u, cz + v) for u, v in pts]


def diamond(w, h, cx=0.0, cz=0.0):
    return [(cx, cz - h / 2), (cx + w / 2, cz), (cx, cz + h / 2), (cx - w / 2, cz)]


def flat_hull(m, pts_xy, z0, z1, shrink=0.0):
    c = Vector((sum(p[0] for p in pts_xy) / len(pts_xy), sum(p[1] for p in pts_xy) / len(pts_xy)))
    pts = []
    for x, y in pts_xy:
        d = Vector((x, y)) - c
        d = c + d * (1 - shrink) if shrink else Vector((x, y))
        pts += [(d.x, d.y, z0), (d.x, d.y, z1)]
    m.hull_points(pts)


def finish_mount(m):
    return m


def block_ring(m, half, z0, h, slot="Stone", seg=(0.9, 1.4), front_only=False, skip_front=False):
    """A ring of blocks round a square of half-width `half` (a dais course)."""
    thick = 0.5
    for side in range(4):
        rot = side * math.pi / 2
        c, s = math.cos(rot), math.sin(rot)
        L = 2 * half
        u = -half
        while u < half - 0.05:
            ln = min(m.rng.uniform(*seg), half - u)
            if half - (u + ln) < 0.4:
                ln = half - u
            mid = u + ln / 2
            # side normal is +X rotated by rot; blocks sit just inside the edge
            px, py = half - thick / 2, mid
            x, y = px * c - py * s, px * s + py * c
            m.block((x, y, z0 + h / 2), (thick, ln - poi_kit.GAP, h), rot, slot, chips=1, chamfer=0.04)
            u += ln


# ================================================================ 1. Torch_Wall
def torch_wall(name):
    """Iron wall bracket and a ~0.9 m wooden stick leaning out, a cloth-wrapped charred head. Wall at x = 0, faces -X; origin
    at the centre of the back plate. SOCKET_Flame at the stick tip (flame card origin), SOCKET_Light a little above and out."""
    m = Model(name, seed=801)
    m.block((-0.025, 0.0, 0.0), (0.05, 0.2, 0.34), 0.0, "Rust", chips=1, chamfer=0.012, jitter=0.004)       # back plate
    for z in (-0.12, 0.12):
        m.lathe((-0.07, 0.07, z), [(0.0, 0.0), (0.022, 0.0), (0.022, 0.015), (0.0, 0.02)], 6, "Rust", rot=Matrix.Rotation(math.pi / 2, 3, "Y"))
    tilt = math.radians(14)
    d = Vector((-math.sin(tilt), 0.0, math.cos(tilt)))
    base = Vector((-0.24, 0.0, -0.30))
    top = base + d * 0.9
    log(m, base, top, 0.030, "Wood", segments=8)                                    # the stick
    # bracket: lower arm to the cup under the stick, an upper strap ring higher up
    cup_c = base + d * 0.22
    log(m, (-0.03, 0.0, -0.10), (cup_c.x + 0.01, 0.0, cup_c.z - 0.05), 0.016, "Rust", segments=6)
    ring(m, cup_c, d, 0.050, w=0.05, t=0.016, slot="Rust", segments=10)
    strap_c = base + d * 0.50
    log(m, (-0.03, 0.0, 0.11), (strap_c.x + 0.02, 0.0, strap_c.z), 0.013, "Rust", segments=6)
    ring(m, strap_c, d, 0.048, w=0.035, t=0.012, slot="Rust", segments=10)
    # the head: a charred bulge wrapped in cloth strips, an iron cap ring round the top
    rot = axis_rot(d)
    hb = top - d * 0.22
    m.lathe(hb, [(0.032, 0.0), (0.055, 0.04), (0.075, 0.11), (0.080, 0.17), (0.062, 0.22), (0.035, 0.235)], 10, "Wood", rot=rot)
    for k, z in enumerate((0.05, 0.095, 0.14)):
        m.lathe(hb + d * z, [(0.062 + 0.012 * k, -0.018), (0.07 + 0.01 * k, 0.0), (0.062 + 0.012 * k, 0.018)],
                10, "Cloth", rot=rot, smooth=False)
    ring(m, hb + d * 0.215, d, 0.062, w=0.03, t=0.012, slot="Rust", segments=10)
    tip = top + d * 0.015
    m.meta["poi_sockets"] = {"SOCKET_Flame": (tuple(tip + d * 0.02), 0.0), "SOCKET_Light": (tuple(tip + Vector((-0.12, 0.0, 0.2))), 0.0)}
    m.meta["poi_mount"] = "wall"
    m.meta["poi_footprint"] = [0.45, 0.2]
    return m


# ================================================================ 2. Brazier_Tall
def brazier(name):
    """A 1.4 m iron fire bowl on three splayed legs standing on a stone foot ring; a heavy rim, a heap of cold coals inside.
    SOCKET_Flame at the heap, bowl centre."""
    m = Model(name, seed=811)
    m.lathe((0, 0, 0), [(0.62, 0.0), (0.66, 0.03), (0.64, 0.12), (0.40, 0.16), (0.36, 0.17), (0.0, 0.17)], 20, "StoneTrim")   # foot plinth
    zrim, rim_r = 1.35, 0.46
    for k in range(3):
        a = k * 2 * math.pi / 3 + 0.4
        o = Vector((math.cos(a), math.sin(a), 0))
        log(m, o * 0.50 + Vector((0, 0, 0.16)), o * 0.30 + Vector((0, 0, zrim - 0.06)), 0.032, "Rust", segments=HEX)
        m.block(tuple(o * 0.50 + Vector((0, 0, 0.19))), (0.15, 0.15, 0.06), a, "Rust", chips=0, chamfer=0.015, jitter=0)   # foot
    # cross-bracing ring half way up
    ring(m, (0, 0, 0.62), (0, 0, 1), 0.37, w=0.035, t=0.025, slot="Rust", segments=18)
    # the bowl: deep, with a rolled rim and a belly band
    m.lathe((0, 0, 0), [(0.0, zrim - 0.30), (0.20, zrim - 0.29), (0.34, zrim - 0.20), (0.43, zrim - 0.08), (0.46, zrim),
                        (0.45, zrim + 0.05), (0.39, zrim + 0.04), (0.38, zrim - 0.04), (0.30, zrim - 0.14), (0.0, zrim - 0.20)],
            20, "Rust")
    ring(m, (0, 0, zrim + 0.03), (0, 0, 1), 0.48, w=0.05, t=0.03, slot="Rust", segments=20)
    ring(m, (0, 0, zrim - 0.14), (0, 0, 1), 0.405, w=0.035, t=0.025, slot="Rust", segments=20)
    for k in range(4):            # carry handles
        a = k * math.pi / 2 + 0.8
        o = Vector((math.cos(a), math.sin(a), 0))
        m.block(tuple(o * 0.49 + Vector((0, 0, zrim - 0.02))), (0.08, 0.05, 0.05), a, "Rust", chips=0, chamfer=0.01, jitter=0)
    for _ in range(11):           # charred coals and a few ash stones
        a, r = m.rng.uniform(0, 6.28), 0.3 * math.sqrt(m.rng.random())
        m.block((math.cos(a) * r, math.sin(a) * r, zrim - 0.16 + m.rng.uniform(0, 0.07)),
                (m.rng.uniform(0.07, 0.14),) * 3, m.rng.uniform(0, 3), "Rock", chips=1, chamfer=0.02,
                tilt=(m.rng.uniform(-0.4, 0.4), m.rng.uniform(-0.4, 0.4)))
    moss_on(m, 0.0, 0.0, 0.17, 0.45, 0.45, 2)
    pts = []
    for k in range(10):
        a = k * 2 * math.pi / 10
        pts += [(math.cos(a) * 0.62, math.sin(a) * 0.62, 0.0), (math.cos(a) * 0.48, math.sin(a) * 0.48, zrim + 0.07)]
    m.hull_points(pts)
    m.meta["poi_sockets"] = {"SOCKET_Flame": ((0.0, 0.0, zrim - 0.08), 0.0), "SOCKET_Light": ((0.0, 0.0, zrim + 0.45), 0.0)}
    m.meta["poi_footprint"] = [1.3, 1.3]
    return m


# ================================================================ 3. Banner_Torn A/B
def banner(name, variant):
    """A tattered cloth banner 1.2 x ~4 m on a rod (plain cloth, NO symbols). Wall at x = 0, faces -X. Origin: centre of the rod
    (z = 0); the cloth hangs down to about z = -4. A: long, ragged teeth at the bottom; B: shorter, torn in half down one side."""
    m = Model(name, seed={"A": 821, "B": 823}[variant])
    W = 1.2
    xr = -0.14                                       # rod stands off the wall
    log(m, (xr, -0.78, 0.0), (xr, 0.78, 0.0), 0.028, "Wood", segments=8)
    for sd in (-1, 1):
        m.lathe((xr, sd * 0.78, 0.0), [(0.0, 0.0), (0.042, 0.02), (0.05, 0.05), (0.034, 0.09), (0.0, 0.1)], 8, "Rust",
                rot=Matrix.Rotation(-sd * math.pi / 2, 3, "X"))
        # wall arm
        log(m, (0.0, sd * 0.55, 0.0), (xr, sd * 0.55, 0.0), 0.016, "Rust", segments=6)
        m.block((-0.015, sd * 0.55, 0.0), (0.03, 0.1, 0.1), 0.0, "Rust", chips=0, chamfer=0.008, jitter=0)
    nu, nv = 10, 22
    length = 4.0 if variant == "A" else 3.2
    tmp = bmesh.new()
    grid = {}
    cols = []
    for i in range(nu):                              # per-column drop length: a ragged hem
        u = i / (nu - 1)
        edge = 1.0 - 0.18 * abs(u - 0.5) * 2
        tooth = m.rng.uniform(0.62, 1.0) if i % 2 == 0 else m.rng.uniform(0.80, 1.0)
        cols.append(length * tooth * (0.85 + 0.15 * edge))
    if variant == "B":
        for i in range(0, 4):
            cols[i] *= 0.62                          # the torn-off left strip is much shorter
    for i in range(nu + 1):
        u = i / nu
        for j in range(nv + 1):
            v = j / nv
            z = -0.05 - v * length
            x = xr - 0.03 - 0.07 * math.sin(math.pi * u * 2.2 + v * 3.0) * min(1.0, v * 3.0) - 0.05 * v * (1 if variant == "B" else 0.5)
            if variant == "B":
                x -= 0.18 * max(0.0, 0.5 - u) * v * v    # the loose half hangs out
            grid[i, j] = tmp.verts.new((x, (u - 0.5) * W, z))
    for i in range(nu):
        cl = min(cols[min(i, nu - 1)], cols[min(i + 1, nu - 1)])
        for j in range(nv):
            zmid = (j + 0.5) / nv * length + 0.05
            if zmid > cl:
                continue
            if variant == "B" and i in (3, 4) and zmid > 0.6:
                continue                            # the tear
            tmp.faces.new((grid[i, j], grid[i + 1, j], grid[i + 1, j + 1], grid[i, j + 1]))
    # hem round the rod
    loose = [v for v in tmp.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(tmp, geom=loose, context="VERTS")
    m.merge(tmp, "Cloth", smooth=True)
    # a rolled hem over the rod
    m.lathe((xr, -W / 2, 0.0), [(0.045, 0.0), (0.045, W)], 8, "Cloth", rot=Matrix.Rotation(-math.pi / 2, 3, "X"), smooth=True)
    m.meta["poi_mount"] = "wall"
    m.meta["poi_footprint"] = [0.4, 1.6]
    return m


# ================================================================ 4. Chain_Hang
def chain_hang(name, variant):
    """A heavy chain hanging from the ceiling: a ceiling plate and ring at z = 0, links alternate in two planes, down to about
    z = -5.5 (A: ends in a hook) or -4.5 (B: the last link snapped open and the end swings a little off true)."""
    m = Model(name, seed={"A": 831, "B": 833}[variant])
    m.block((0.0, 0.0, 0.0), (0.5, 0.5, 0.10), 0.0, "Rust", chips=1, chamfer=0.02)
    ring(m, (0.0, 0.0, -0.05), (0, 0, 1), 0.16, w=0.05, t=0.04, slot="Rust", segments=14)
    for sx in (-1, 1):
        for sy in (-1, 1):
            m.lathe((sx * 0.19, sy * 0.19, 0.05), [(0.0, 0.0), (0.03, 0.0), (0.03, 0.03), (0.0, 0.04)], 6, "Rust")
    pitch = 0.135
    total = 5.2 if variant == "A" else 4.3
    n = int(total / pitch)
    z = -0.14
    sway = math.radians(4) if variant == "B" else 0.0
    for k in range(n):
        f = k / n
        off = math.sin(f * 2.2) * 0.04 * f if variant == "B" else 0.0
        c = Vector((off * 4, 0.0, z - pitch / 2))
        lean = Vector((math.sin(sway * f), 0.0, -math.cos(sway * f)))
        across = Vector((0, 1, 0)) if k % 2 == 0 else Vector((1, 0, 0))
        broken = variant == "B" and k == n - 1
        link(m, c, lean, across, length=0.19, width=0.105, tube=0.024, gap=(5, 9) if broken else None)
        z -= pitch
    if variant == "A":
        zz = z - 0.12
        m.lathe((0, 0, zz), [(0.05, 0.0), (0.06, 0.06), (0.04, 0.14)], 8, "Rust")
        # a curved hook: arc of short segments
        prev = Vector((0.0, 0.0, zz - 0.04))
        for s in range(1, 9):
            a = math.pi * 1.35 * s / 8
            p = Vector((0.0, -0.11 + 0.11 * math.cos(a) * -1 - 0.0, zz - 0.12 - 0.12 * math.sin(a * 0.9)))
            log(m, prev, p, 0.026 - 0.0012 * s, "Rust", segments=6)
            prev = p
    else:
        zz = z - 0.05
        log(m, (0, 0, zz + 0.1), (0.05, 0.02, zz - 0.2), 0.03, "Rust", segments=6)
    m.meta["poi_mount"] = "ceiling"
    m.meta["poi_footprint"] = [0.5, 0.5]
    return m


# ================================================================ 5. WallRelief A/B
def wall_relief(name, variant):
    """A carved stone wall panel 3 m (Y) x 4 m (Z), shallow geometric and leaf relief (no figures, no symbols, no text). Back
    plane on the wall at x = 0, relief reaching -X (about 0.25 m). Origin: bottom centre. A: whole, thin gold inlay; B: cracked,
    the upper right corner broken away, a seam of broken stone and fallen chunks at the foot."""
    m = Model(name, seed={"A": 841, "B": 849}[variant])
    o = Vector((0.0, 0.0, 0.0))
    broken = variant == "B"
    W2, H = 1.5, 4.0
    # plinth strip and base slab (shapes in u across, v up)
    base_outline = [(-W2, 0.0), (W2, 0.0), (W2, H), (-W2, H)]
    if broken:
        base_outline = [(-W2, 0.0), (W2, 0.0), (W2, 2.3), (1.1, 2.7), (1.25, 3.1), (0.6, 3.35), (0.75, 3.7), (0.1, 3.85), (-0.3, H),
                        (-W2, H)]
    m.slab(base_outline, 0.14, o, 0.0, "Stone", d0=-0.14)
    # frame: sill, side posts, header (StoneTrim); broken corner has no right post above 2.3 and no header on the right
    m.slab([(-W2 - 0.1, 0.0), (W2 + 0.1, 0.0), (W2 + 0.1, 0.22), (-W2 - 0.1, 0.22)], 0.26, o, 0.0, "StoneTrim", d0=-0.26)
    m.slab([(-W2, 0.22), (-W2 + 0.2, 0.22), (-W2 + 0.2, H), (-W2, H)], 0.22, o, 0.0, "StoneTrim", d0=-0.22)
    rpost_top = 2.3 if broken else H
    m.slab([(W2 - 0.2, 0.22), (W2, 0.22), (W2, rpost_top), (W2 - 0.2, rpost_top)], 0.22, o, 0.0, "StoneTrim", d0=-0.22)
    hdr_r = -0.3 if broken else W2
    m.slab([(-W2, H - 0.25), (hdr_r, H - 0.25), (hdr_r, H), (-W2, H)], 0.22, o, 0.0, "StoneTrim", d0=-0.22)
    # pattern: 3 columns x 4 rows of diamond-bar cells each holding a leaf; rows of small notches along the top
    cw, ch = 0.82, 0.82
    for ci in range(3):
        for ri in range(4):
            cx = (ci - 1) * 0.88
            cz = 0.78 + ri * 0.88
            if broken and ((ci == 2 and ri >= 2) or (ci == 1 and ri == 3 and True)):
                if ci == 2 and ri == 2 and False:
                    pass
                continue
            outer = diamond(cw, ch, cx, cz)
            inner = diamond(cw - 0.22, ch - 0.22, cx, cz)
            # the diamond as four bars (a ring): outer minus inner, built as 4 trapezoids
            for s in range(4):
                a0, a1 = outer[s], outer[(s + 1) % 4]
                b1, b0 = inner[(s + 1) % 4], inner[s]
                m.slab([a0, a1, b1, b0], 0.065, o, 0.0, "StoneTrim", d0=-0.205)
            leaf_slot = "Gold" if (not broken and ci == 1 and ri in (1, 2)) else "Stone"
            m.slab(lens(0.16, 0.42, cx, cz), 0.06 if leaf_slot == "Stone" else 0.045, o, 0.0, leaf_slot, d0=-0.20)
    # fallen/cracked details
    if broken:
        # a crack: dark seam (Rock) along a zig-zag from the break down to the floor on the left of centre
        zz = [(0.55, 3.35), (0.42, 3.0), (0.58, 2.6), (0.35, 2.15), (0.5, 1.7), (0.3, 1.2), (0.45, 0.8), (0.32, 0.22)]
        for (u0, v0), (u1, v1) in zip(zz, zz[1:]):
            m.slab([(u0 - 0.018, v0), (u0 + 0.018, v0), (u1 + 0.018, v1), (u1 - 0.018, v1)], 0.03, o, 0.0, "Rock", d0=-0.23)
        for _ in range(7):                         # chunks at the foot
            m.block((-0.35 - m.rng.uniform(0, 0.8), m.rng.uniform(0.2, 1.4), 0.0), (0.5, 0.6, 0.35), m.rng.uniform(0, 3), "Stone",
                    chips=2)
        for blk in range(3):
            m.block((-0.55 - blk * 0.4, 0.6 + 0.35 * blk, 0.22), (m.rng.uniform(0.3, 0.55), m.rng.uniform(0.3, 0.5), 0.32), m.rng.uniform(0, 3),
                    "StoneTrim", chips=2, tilt=(m.rng.uniform(-0.3, 0.3), m.rng.uniform(-0.2, 0.2)))
    # moss at the foot and a hanging vine
    moss_on(m, -0.2, -0.8, 0.0, 0.7, 0.4, 2)
    moss_on(m, -0.2, 0.9, 0.0, 0.6, 0.4, 1)
    poi_kit_hang = __import__("poi_city_kit").hang_vine
    poi_kit_hang(m, -0.26, 1.1 if not broken else -0.9, H - 0.3, 1.8, (-1.0, 0.0, 0.0))
    m.hull_box((-0.13, 0.0, H / 2), (0.26, 3.0, H))
    m.meta["poi_mount"] = "wall"
    m.meta["poi_footprint"] = [0.3, 3.2]
    return m


# ================================================================ 6. Column_Fallen, Rubble
def _drum(m, centre, length, radius, yaw, flutes=12, tilt=0.0, slot="Stone"):
    """A column drum lying on its side along (cos yaw, sin yaw): fluted lathe + collision hull points."""
    axis = Vector((math.cos(yaw), math.sin(yaw), math.sin(tilt)))
    axis.normalize()
    rot = axis_rot(axis)
    c = Vector(centre)
    a = c - axis * (length / 2)
    prof = [(radius * 0.96, 0.0), (radius, 0.03), (radius, length - 0.03), (radius * 0.96, length)]
    m.lathe(a, prof, 24, slot, flute=(flutes, 0.035), smooth=False, rot=rot)
    # collision: 10-sided prism
    pts = []
    for k in range(10):
        ang = 2 * math.pi * k / 10
        for t in (0.0, length):
            pts.append(a + axis * t + rot @ Vector((math.cos(ang) * radius * 0.97, math.sin(ang) * radius * 0.97, 0.0)))
    m.hull_points([(p.x, p.y, max(p.z, 0.0)) for p in pts])


def column_fallen(name):
    """A fallen fluted column of five drums, broken apart in a line along X (about 6.5 m): the base block at one end, a capital
    block at the other, two drums rolled off, a broken drum stump standing at the base."""
    m = Model(name, seed=851)
    R = 0.55
    x = -3.0
    m.block((x - 0.5, 0.0, 0.25), (1.3, 1.3, 0.5), 0.1, "StoneTrim", chips=3, tilt=(0.0, 0.05))              # base block
    m.hull_box((x - 0.5, 0.0, 0.25), (1.3, 1.3, 0.5), 0.1)
    x += 0.4
    drums = [(1.15, 0.12, 0.0, 0.0), (1.1, -0.2, 0.18, 0.02), (1.2, 0.35, -0.12, 0.0), (0.9, -0.6, 0.5, 0.0)]
    for ln, yaw, dy, tl in drums:
        cx = x + ln / 2
        _drum(m, (cx, dy, R * 0.98), ln, R, yaw * 0.6)
        x += ln + 0.04
    # two drums rolled aside
    _drum(m, (-0.5, -1.7, R), 1.05, R, 1.25)
    _drum(m, (1.6, 1.9, R), 1.0, R, -0.35)
    # the capital: a splayed leaf-ornament block at the end
    m.lathe((x + 0.9, 0.2, R * 0.85), [(0.50, 0.0), (0.62, 0.08), (0.78, 0.22), (0.88, 0.38), (0.9, 0.5)], 16, "StoneTrim",
            rot=axis_rot((1.0, 0.1, 0.0)))
    cap = [Vector((x + 0.9 + t, 0.2, R * 0.85)) for t in (0.0, 0.5)]
    m.hull_points([(cap[0].x + dx, cap[0].y + dy, max(0.0, cap[0].z + dz)) for dx in (0, 0.55) for dy in (-0.8, 0.8) for dz in (-0.8, 0.8)])
    # broken stump standing at the base
    m.lathe((-3.7, 1.5, 0.0), [(0.58, 0.0), (0.55, 0.3), (0.55, 0.62), (0.52, 0.8), (0.44, 0.9), (0.0, 0.9)], 20, "Stone",
            flute=(12, 0.035), smooth=False)
    m.hull_points([(-3.7 + math.cos(k * 0.628) * 0.55, 1.5 + math.sin(k * 0.628) * 0.55, z) for k in range(10) for z in (0.0, 0.88)])
    rubble(m, (0.0, 0.0), 3.2, 12, 0.0)
    for i in range(3):
        moss_on(m, -2 + i * 2, m.rng.uniform(-0.3, 0.3), R * 1.7, 0.7, 0.4, 1)
    moss_on(m, 0.0, 0.0, 0.0, 2.0, 1.2, 3)
    m.meta["poi_footprint"] = [7.5, 5.0]
    return m


def rubble(m, centre, radius, count, ground_z, size=(0.2, 0.6)):
    poi_kit.rubble(m, (centre[0], centre[1]), radius, count, ground_z, size)


def rubble_pile(name, variant):
    """Stone-chunk piles for the arena edge and wall bases. A: a 3.4 m heap with big slabs (wall base, peak 0.7 m). B: three
    loose clusters scattered over about 5 x 2.5 m (arena edge, nothing over 0.4 m)."""
    m = Model(name, seed={"A": 861, "B": 863}[variant])
    if variant == "A":
        for ring_r, n, z in ((1.5, 9, 0.0), (1.0, 8, 0.22), (0.5, 5, 0.42)):
            for k in range(n):
                a = 2 * math.pi * k / n + m.rng.uniform(-0.3, 0.3)
                r = ring_r * m.rng.uniform(0.6, 1.0)
                s = m.rng.uniform(0.5, 0.95) * (1.15 - ring_r * 0.3)
                m.block((math.cos(a) * r, math.sin(a) * r * 0.85, z + s * 0.25), (s, s * m.rng.uniform(0.6, 1.1), s * 0.5),
                        m.rng.uniform(0, 3), m.rng.choice(("Stone", "Stone", "StoneTrim")), chips=2,
                        tilt=(m.rng.uniform(-0.3, 0.3), m.rng.uniform(-0.3, 0.3)))
        poi_kit.rubble(m, (0.0, 0.0), 2.0, 14, 0.0, (0.15, 0.4))
        m.hull_points([(math.cos(k * math.pi / 6) * 1.8, math.sin(k * math.pi / 6) * 1.55, 0.0) for k in range(12)] +
                      [(math.cos(k * math.pi / 6) * 0.9, math.sin(k * math.pi / 6) * 0.8, 0.62) for k in range(12)])
        moss_on(m, 0.0, 0.0, 0.55, 1.2, 1.0, 3)
        m.meta["poi_footprint"] = [3.8, 3.4]
    else:
        spots = [(-1.5, -0.3, 1.0), (0.2, 0.5, 0.8), (1.6, -0.4, 0.9)]
        for cx, cy, rr in spots:
            for k in range(7):
                a = m.rng.uniform(0, 6.28)
                r = rr * math.sqrt(m.rng.random()) * 0.8
                s = m.rng.uniform(0.25, 0.55)
                m.block((cx + math.cos(a) * r, cy + math.sin(a) * r, s * 0.2), (s, s * 0.9, s * 0.45), m.rng.uniform(0, 3), "Stone",
                        chips=2, tilt=(m.rng.uniform(-0.35, 0.35), m.rng.uniform(-0.3, 0.3)))
            m.hull_points([(cx + math.cos(k * math.pi / 4) * rr * 0.85, cy + math.sin(k * math.pi / 4) * rr * 0.85, 0.0) for k in range(8)] +
                          [(cx + math.cos(k * math.pi / 4) * rr * 0.4, cy + math.sin(k * math.pi / 4) * rr * 0.4, 0.34) for k in range(8)])
        poi_kit.rubble(m, (0.0, 0.0), 2.6, 12, 0.0, (0.1, 0.3))
        for cx, cy, rr in spots[:2]:
            moss_on(m, cx, cy, 0.35, 0.5, 0.5, 1)
        m.meta["poi_footprint"] = [3.0, 5.0]
    return m


# ================================================================ 7. Dais_Altar
def dais(name):
    """A low stepped stone dais about 4.8 m wide for the far end of the hall: three tiers of blocks (0.22 m each, 0.66 m high), the top
    tier 2.8 m square and EMPTY (SM_Boss_Throne stands on it: place the throne's origin on the top, z = 0.66, about 0.3 m toward +X
    of the centre). No altar, no idol. Origin centre on the floor; steps on every side (the front, -X, is the one the hero faces)."""
    m = Model(name, seed=871)
    halves = (2.4, 1.9, 1.4)
    for t, h in enumerate(halves):
        block_ring(m, h, t * 0.22, 0.22, "Stone" if t != 1 else "StoneTrim")
        m.block((0, 0, t * 0.22 + 0.09), (2 * h - 0.6, 2 * h - 0.6, 0.18), 0.0, "Stone", chips=0, chamfer=0.01, jitter=0)
        m.hull_box((0, 0, t * 0.22 + 0.11), (2 * h, 2 * h, 0.22))
    ztop = 0.66
    m.block((0, 0, ztop - 0.03), (2.0, 2.0, 0.06), 0.0, "StoneTrim", chips=0, chamfer=0.01, jitter=0)
    # a worn path of cracked paving on the top and rubble where the steps broke
    for k in range(5):
        m.block((m.rng.uniform(-1.1, 1.1), m.rng.uniform(-1.1, 1.1), ztop + 0.01), (0.5, 0.45, 0.03), m.rng.uniform(0, 3), "StoneTrim",
                chips=1, chamfer=0.01, jitter=0.004)
    rubble(m, (-0.5, 0.0), 3.2, 8, 0.0, (0.15, 0.4))
    moss_on(m, -2.0, 0.5, 0.01, 0.8, 0.5, 2)
    moss_on(m, 1.5, -2.1, 0.01, 0.6, 0.4, 2)
    m.meta["poi_footprint"] = [4.8, 4.8]
    return m


# ================================================================ 8. Grate_BackDoor
def grate(name):
    """An iron portcullis 3 m (Y) x 4 m (Z), 0.2 m deep, standing in the doorway plane (origin bottom centre, floor z = 0):
    a heavy frame, 12 vertical bars with pointed feet, four cross bars with riveted knuckles, two chain eyes on top; one bar bent,
    one snapped half way. Blocks the doorway."""
    m = Model(name, seed=881)
    t = 0.045
    for sd in (-1, 1):
        m.block((0.0, sd * 1.5, 2.0), (0.16, 0.12, 4.0), 0.0, "Rust", chips=1, chamfer=0.02)
    m.block((0.0, 0.0, 3.94), (0.18, 3.0, 0.14), 0.0, "Rust", chips=1, chamfer=0.02)
    nb = 12
    for i in range(nb):
        y = -1.375 + i * (2.75 / (nb - 1))
        top = 3.9
        if i == 8:
            # snapped half way, stub only
            top = 2.35
        if i == 4:
            m.bm.verts.ensure_lookup_table()
            nv0 = len(m.bm.verts)
            log(m, (-0.02, y, 0.0), (-0.02, y, top), t, "Rust", segments=HEX)
            m.bm.verts.ensure_lookup_table()
            for vi in range(nv0, len(m.bm.verts)):     # bend this bar outwards in the middle
                v = m.bm.verts[vi]
                v.co.x -= 0.22 * math.sin(math.pi * max(0.0, min(1.0, (v.co.z - 0.4) / 3.4))) ** 2 * 1.0
        else:
            log(m, (0.0, y, 0.0), (0.0, y, top), t, "Rust", segments=HEX)
        m.lathe((0.0, y, 0.0), [(0.0, 0.0), (t * 1.25, 0.26)], 6, "Rust",
                rot=Matrix.Identity(3), smooth=False)
    for z in (0.55, 1.65, 2.75, 3.7):
        log(m, (-0.07, -1.45, z), (-0.07, 1.45, z), 0.035, "Rust", segments=HEX)
        for i in range(nb):
            y = -1.375 + i * (2.75 / (nb - 1))
            m.block((-0.07, y, z), (0.06, 0.1, 0.1), 0.0, "Rust", chips=0, chamfer=0.012, jitter=0)
    for y in (-0.75, 0.75):
        ring(m, (0.0, y, 4.08), (1, 0, 0), 0.09, w=0.05, t=0.03, slot="Rust", segments=12)
    m.hull_box((0.0, 0.0, 2.0), (0.2, 3.1, 4.0))
    moss_on(m, 0.0, -0.8, 0.0, 0.5, 0.35, 1)
    m.meta["poi_footprint"] = [0.3, 3.2]
    return m


# ================================================================ 9. Flame card
def flame_card(name):
    """Three crossed vertical cards 0.35 x 0.6 m, origin at the bottom centre, slot "Flame" (M_BossFlame: flipbook, unlit). No
    collision, no Nanite. The pointed top is narrower than the base. UVs 0..1 per card."""
    bm = bmesh.new()
    uv_data = []
    verts_uv = []
    w0, w1, h = 0.35, 0.20, 0.6
    for k in range(3):
        a = k * math.pi / 3
        d = Vector((math.cos(a), math.sin(a), 0.0))
        pts = [(-w0 / 2, 0.0, 0.0, 0.0), (w0 / 2, 0.0, 1.0, 0.0), (w1 / 2, h, 1.0 - (w0 - w1) / 2 / w0, 1.0), (-w1 / 2, h, (w0 - w1) / 2 / w0, 1.0)]
        vs = [bm.verts.new(d * px + Vector((0, 0, pz))) for px, pz, _, _ in pts]
        bm.faces.new(vs)
        verts_uv.append([(u, v) for _, _, u, v in pts])
    uvl = bm.loops.layers.uv.new("UVMap")
    for fi, f in enumerate(bm.faces):
        for li, loop in enumerate(f.loops):
            loop[uvl].uv = verts_uv[fi][li]
    for f in bm.faces:
        f.material_index = 0
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(_flame_preview())
    for o in list(bpy.data.objects):
        if o.name == name:
            bpy.data.objects.remove(o, do_unlink=True)
    obj = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(obj)
    obj["poi_mount"] = "flame"
    return obj


def _flame_preview():
    mat = bpy.data.materials.get("Flame")
    if mat is None:
        mat = bpy.data.materials.new("Flame")
        mat.use_nodes = True
        b = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        b.inputs["Base Color"].default_value = (1.0, 0.55, 0.15, 1.0)
        for key in ("Emission Color", "Emission"):
            if key in b.inputs:
                b.inputs[key].default_value = (1.0, 0.5, 0.12, 1.0)
                break
        b.inputs["Emission Strength"].default_value = 1.0
        b.inputs["Alpha"].default_value = 0.45
        if hasattr(mat, "surface_render_method"):
            mat.surface_render_method = "BLENDED"
    return mat


# ================================================================ boss theme (Grave-Claw Scuttler reference): chains, bones, fungus
def chain_path(m, pts, pitch=0.13, length=0.17, width=0.095, tube=0.021, up=(0, 0, 1), end_open=False):
    """Links along a polyline (Vectors), alternating planes; the last link left open when end_open (a snapped chain)."""
    pts = [Vector(p) for p in pts]
    seg = []
    dist = 0.0
    out = []
    for p0, p1 in zip(pts, pts[1:]):
        L = (p1 - p0).length
        t = pitch - dist if dist else 0.0
        while t <= L:
            out.append((p0 + (p1 - p0) * (t / L), (p1 - p0).normalized()))
            t += pitch
        dist = L - (t - pitch)
    for k, (c, tang) in enumerate(out):
        a1 = tang.cross(Vector(up))
        if a1.length < 1e-3:
            a1 = Vector((0, 1, 0))
        a1.normalize()
        a2 = tang.cross(a1).normalized()
        across = a1 if k % 2 == 0 else a2
        last = end_open and k == len(out) - 1
        link(m, c, tang, across, length=length, width=width, tube=tube, gap=(4, 9) if last else None)
    return out


def bezier(p0, p1, p2, p3, n=14):
    p0, p1, p2, p3 = (Vector(p) for p in (p0, p1, p2, p3))
    return [((1 - t) ** 3) * p0 + 3 * ((1 - t) ** 2) * t * p1 + 3 * (1 - t) * t * t * p2 + t ** 3 * p3 for t in (i / n for i in range(n + 1))]


def helix(c0, c1, r, turns, n=26, y0=0.0, z0=0.0, phase=0.0):
    """Points winding round an axis from c0 to c1 (x along) through (y0, z0)."""
    return [Vector((c0 + (c1 - c0) * i / n, y0 + r * math.cos(phase + turns * 2 * math.pi * i / n), z0 + r * math.sin(phase + turns * 2 * math.pi * i / n)))
            for i in range(n + 1)]


def bone(m, a, b, r=0.026, knob=1.7):
    a, b = Vector(a), Vector(b)
    log(m, a, b, r, "StoneTrim", segments=6)
    for e in (a, b):
        m.lathe(e, [(0.0, -r * knob * 0.9), (r * knob, -r * 0.2), (r * knob, r * 0.3), (0.0, r * knob * 0.9)], 6, "StoneTrim", smooth=False)


def skull(m, c, yaw, s=1.0, tilt=0.0):
    """A small stylized skull: cranium, jaw block, two dark eye sockets (no gore)."""
    c = Vector(c)
    rot = Matrix.Rotation(yaw, 3, "Z") @ Matrix.Rotation(tilt, 3, "Y")
    m.lathe(c, [(0.0, -0.085 * s), (0.07 * s, -0.07 * s), (0.105 * s, 0.0), (0.095 * s, 0.07 * s), (0.05 * s, 0.115 * s), (0.0, 0.125 * s)],
            8, "StoneTrim", smooth=True, rot=rot)
    m.block(tuple(c + rot @ Vector((-0.075 * s, 0.0, -0.075 * s))), (0.09 * s, 0.1 * s, 0.05 * s), yaw, "StoneTrim", chips=0, chamfer=0.01, jitter=0)
    for sd in (-1, 1):
        m.block(tuple(c + rot @ Vector((-0.095 * s, sd * 0.038 * s, 0.005 * s))), (0.03 * s, 0.04 * s, 0.04 * s), yaw, "Wood", chips=0,
                chamfer=0.005, jitter=0)


def ribcage(m, base, yaw, count=7, s=1.0, broken=2):
    """A lying ribcage: a spine of knobs and arched rib pairs (two on one side snapped)."""
    base = Vector(base)
    rot = Matrix.Rotation(yaw, 3, "Z")
    for i in range(count):
        x = i * 0.11 * s
        m.block(tuple(base + rot @ Vector((x, 0.0, 0.04 * s))), (0.07 * s, 0.05 * s, 0.05 * s), yaw, "StoneTrim", chips=0, chamfer=0.01, jitter=0)
        R = 0.24 * s * (1.0 - 0.5 * ((i - count / 2) / (count / 2)) ** 2)
        for sd in (-1, 1):
            segs = 6
            lim = math.pi * (0.9 if not (sd == 1 and i in range(broken)) else 0.45)
            pts = [base + rot @ Vector((x + 0.02 * s * math.sin(t), sd * R * math.sin(t), 0.04 * s + R * 0.9 * (1 - math.cos(t)) * 0.85))
                   for t in (lim * k / segs for k in range(segs + 1))]
            for p0, p1 in zip(pts, pts[1:]):
                log(m, p0, p1, 0.013 * s, "StoneTrim", segments=5)


def bones_pile(name, variant):
    """Stylized bones, nothing gory. A: a heap of long bones and two skulls (about 1.8 m, wall bases); B: scattered long bones and loose
    ribs over about 3.6 x 2.6 m (arena edges); C: a ribcage with a skull and arm bones beside it (about 2.2 m)."""
    m = Model(name, seed={"A": 901, "B": 903, "C": 905}[variant])
    rng = m.rng
    if variant == "A":
        for k in range(16):
            a, r = rng.uniform(0, 6.28), 0.7 * math.sqrt(rng.random())
            L = rng.uniform(0.35, 0.6)
            d = Vector((math.cos(rng.uniform(0, 6.28)), math.sin(rng.uniform(0, 6.28)), rng.uniform(-0.1, 0.25))).normalized()
            c = Vector((math.cos(a) * r, math.sin(a) * r * 0.8, 0.04 + 0.12 * (1 - r / 0.7) + rng.uniform(0, 0.08)))
            bone(m, c - d * L / 2, c + d * L / 2, rng.uniform(0.02, 0.03))
        skull(m, (0.1, 0.1, 0.14), 0.5, 1.0, 0.1)
        skull(m, (-0.4, -0.45, 0.1), -1.2, 0.9, -0.3)
        ribcage(m, (-0.3, 0.55, 0.0), 2.2, 5, 0.8, 1)
        m.meta["poi_footprint"] = [1.8, 1.8]
    elif variant == "B":
        for k in range(11):
            c = Vector((rng.uniform(-1.6, 1.6), rng.uniform(-1.1, 1.1), 0.03))
            yaw = rng.uniform(0, 6.28)
            L = rng.uniform(0.35, 0.65)
            d = Vector((math.cos(yaw), math.sin(yaw), 0.0))
            bone(m, c - d * L / 2, c + d * L / 2, rng.uniform(0.02, 0.028))
        for k in range(5):
            c = Vector((rng.uniform(-1.5, 1.5), rng.uniform(-1.0, 1.0), 0.0))
            yaw = rng.uniform(0, 6.28)
            R = rng.uniform(0.18, 0.26)
            pts = [c + Vector((math.cos(yaw) * math.sin(t) * R, math.sin(yaw) * math.sin(t) * R, 0.02 + R * 0.35 * (1 - math.cos(t)))) for t in
                   (math.pi * 0.75 * i / 5 for i in range(6))]
            for p0, p1 in zip(pts, pts[1:]):
                log(m, p0, p1, 0.014, "StoneTrim", segments=5)
        skull(m, (0.8, -0.5, 0.1), 2.0, 1.0, 0.2)
        m.meta["poi_footprint"] = [3.6, 2.6]
    else:
        ribcage(m, (-0.6, 0.0, 0.0), 0.3, 8, 1.2, 2)
        skull(m, (-0.9, 0.15, 0.1), 0.8, 1.15, 0.25)
        bone(m, (0.5, -0.7, 0.04), (0.95, -0.35, 0.05), 0.026)
        bone(m, (0.7, 0.55, 0.04), (0.3, 0.8, 0.04), 0.024)
        bone(m, (0.2, -0.6, 0.04), (-0.2, -0.95, 0.04), 0.022)
        m.meta["poi_footprint"] = [2.2, 2.0]
    return m


def mushroom(m, base, up, h, rc, bend=0.25):
    base, up = Vector(base), Vector(up).normalized()
    side = up.cross(Vector((0.3, 0.7, 0.2))).normalized()
    mid = base + up * h * 0.55 + side * bend * h * 0.3
    top = base + up * h + side * bend * h * 0.5
    log(m, base, mid, rc * 0.2, "Wood", segments=5)
    log(m, mid, top, rc * 0.17, "Wood", segments=5)
    d = (top - mid).normalized()
    m.lathe(top - d * rc * 0.3, [(0.0, -rc * 0.35), (rc * 0.8, -rc * 0.2), (rc, rc * 0.15), (rc * 0.75, rc * 0.6), (0.0, rc * 0.78)], 8, "Fungus",
            rot=axis_rot(d))


def fungus_cluster(m, base, up, count, scale=1.0, spread=0.22):
    base, up = Vector(base), Vector(up).normalized()
    t1 = up.cross(Vector((0.3, 0.7, 0.2))).normalized()
    t2 = up.cross(t1).normalized()
    for k in range(count):
        a, r = m.rng.uniform(0, 6.28), spread * scale * math.sqrt(m.rng.random())
        p = base + t1 * math.cos(a) * r + t2 * math.sin(a) * r
        h = m.rng.uniform(0.12, 0.42) * scale * (1.2 - r / (spread * scale + 1e-6) * 0.4)
        mushroom(m, p, up + t1 * m.rng.uniform(-0.2, 0.2) + t2 * m.rng.uniform(-0.2, 0.2), h, m.rng.uniform(0.035, 0.075) * scale * (1.1 - 0.3 * h))


def fungus(name, variant):
    """Clusters of glowing teal mushrooms: round caps on dark curved stems (Fungus = M_BossFungusGlow, stems Wood). A: 9 caps on a
    low 0.6 m cluster (wall base), B: 16 caps, 1.0 m, the big one (SOCKET_Light above it), C: 3 tall thin stalks with small ones
    (floor edge). Origin at the root of the cluster on the ground. Grows along +Z; tilt it onto walls (a wall: yaw it so -X is out and pitch 90)."""
    m = Model(name, seed={"A": 911, "B": 913, "C": 915}[variant])
    if variant == "A":
        fungus_cluster(m, (0, 0, 0), (0, 0, 1), 9, 1.0)
        m.meta["poi_footprint"] = [0.5, 0.5]
    elif variant == "B":
        fungus_cluster(m, (0, 0, 0), (0, 0, 1), 16, 1.5, 0.2)
        m.block((0.0, 0.0, 0.03), (0.28, 0.3, 0.08), 0.4, "Wood", chips=1, chamfer=0.02)           # a stump the colony grows from
        m.meta["poi_sockets"] = {"SOCKET_Light": ((0.0, 0.0, 0.7), 0.0)}
        m.meta["poi_footprint"] = [0.8, 0.8]
    else:
        for k, (x, y, h, rc) in enumerate(((0, 0, 0.7, 0.07), (0.12, 0.08, 0.5, 0.06), (-0.1, 0.1, 0.4, 0.05))):
            mushroom(m, (x, y, 0), (0.05 * k, 0.04, 1), h, rc, 0.5)
        fungus_cluster(m, (0.0, 0.0, 0.0), (0, 0, 1), 4, 0.5, 0.18)
        m.meta["poi_footprint"] = [0.4, 0.4]
    return m


def chain_anchor(name):
    """An iron ring anchor: a riveted floor plate with a heavy ring and a broken, rusted chain lying on the floor (about 4 m). Origin on
    the ground at the plate centre. Also fine bolted to a wall base: rotate it with the piece."""
    m = Model(name, seed=921)
    m.block((0.0, 0.0, 0.03), (0.55, 0.55, 0.06), 0.3, "Rust", chips=1, chamfer=0.015)
    for sx in (-1, 1):
        for sy in (-1, 1):
            m.lathe((sx * 0.2, sy * 0.2, 0.06), [(0.0, 0.0), (0.03, 0.0), (0.03, 0.025), (0.0, 0.035)], 6, "Rust")
    link(m, (0.0, 0.0, 0.17), (1, 0, 0), (0, 0, 1), length=0.34, width=0.26, tube=0.04, sides=6)
    link(m, (-0.02, 0.0, 0.07), (0, 1, 0), (0, 0, 1), length=0.2, width=0.12, tube=0.03, sides=5)
    path = [Vector((-0.2, 0.0, 0.03))]
    x, y = -0.2, 0.0
    for k in range(1, 30):
        x -= 0.13 * math.cos(0.5 * math.sin(k * 0.26))
        y += 0.13 * math.sin(0.5 * math.sin(k * 0.26)) + 0.03 * math.sin(k * 0.8)
        path.append(Vector((x, y, 0.03)))
    chain_path(m, path, end_open=True)
    moss_on(m, 0.0, 0.0, 0.03, 0.5, 0.5, 1)
    m.meta["poi_footprint"] = [4.2, 1.6]
    return m


def mask_relief(name):
    """The boss's motif, 2.2 x 3.2 m (Y x Z): a stone wall relief panel with a plain pale oval mask, two eye holes and one crack; no other
    features. Wall at x = 0, faces -X, origin bottom centre; mask centre about z = 1.9. Cracked and moss-grown. A couple can hang on the walls."""
    m = Model(name, seed=931)
    o = Vector((0.0, 0.0, 0.0))
    W2, H = 1.1, 3.2
    m.slab([(-W2, 0.0), (W2, 0.0), (W2, H), (-W2, H)], 0.14, o, 0.0, "Stone", d0=-0.14)
    m.slab([(-W2 - 0.08, 0.0), (W2 + 0.08, 0.0), (W2 + 0.08, 0.2), (-W2 - 0.08, 0.2)], 0.24, o, 0.0, "StoneTrim", d0=-0.24)
    for sd in (-1, 1):
        m.slab([(sd * W2 - 0.08 * (sd > 0), 0.2), (sd * W2 + 0.08 * (sd < 0), 0.2), (sd * W2 + 0.08 * (sd < 0), H), (sd * W2 - 0.08 * (sd > 0), H)],
               0.2, o, 0.0, "Stone", d0=-0.2)
    m.slab([(-W2, H - 0.18), (W2, H - 0.18), (W2, H), (-W2, H)], 0.2, o, 0.0, "StoneTrim", d0=-0.2)
    cz = 1.85
    mask = []
    for k in range(22):                           # an oval, pointed at the chin
        t = 2 * math.pi * k / 22
        ry = 0.68 if math.sin(t) > 0 else 0.78
        mask.append((0.42 * math.cos(t) * (1 - 0.18 * max(0.0, -math.sin(t))), cz + ry * math.sin(t)))
    m.slab(mask, 0.12, o, 0.0, "StoneTrim", d0=-0.27)
    for sd in (-1, 1):                            # two slanted eye holes
        eye = [(sd * 0.17 + 0.1 * math.cos(2 * math.pi * k / 10) * (1 if k % 2 == 0 else 0.95), cz + 0.14 + 0.055 * math.sin(2 * math.pi * k / 10) - sd * 0.03 *
                math.cos(2 * math.pi * k / 10)) for k in range(10)]
        m.slab(eye, 0.03, o, 0.0, "Wood", d0=-0.285)
    zz = [(0.12, cz + 0.62), (0.02, cz + 0.32), (0.16, cz + 0.1), (0.05, cz - 0.2), (0.17, cz - 0.45), (0.04, cz - 0.7)]     # the crack
    for (u0, v0), (u1, v1) in zip(zz, zz[1:]):
        m.slab([(u0 - 0.014, v0), (u0 + 0.014, v0), (u1 + 0.014, v1), (u1 - 0.014, v1)], 0.03, o, 0.0, "Wood", d0=-0.292)
    moss_on(m, -0.2, -0.6, 0.0, 0.6, 0.3, 2)
    hang_vine_ = __import__("poi_city_kit").hang_vine
    hang_vine_(m, -0.25, 0.9, H - 0.2, 1.2, (-1.0, 0.0, 0.0))
    m.hull_box((-0.13, 0.0, H / 2), (0.26, 2.3, H))
    m.meta["poi_mount"] = "wall"
    m.meta["poi_footprint"] = [0.3, 2.4]
    return m


def throne(name):
    """A large stylized empty throne: worn stone seat, thick arms capped in rusted iron, a 3 m jagged back, iron bands, chains wound round
    the arms and draped to the floor, bones heaped at its base, glowing fungus on the back and arms, twisted roots out of the back. About
    2.9 deep x 2.6 wide x 3.4 tall with the roots. Origin: on the ground at the centre of the seat; the front is -X. It is meant for the top
    of SM_Boss_Dais_Altar: place the origin on the dais top (z = 0.66), about 0.3 m toward +X of the dais centre."""
    m = Model(name, seed=941)
    rng = m.rng
    m.block((0.0, 0.0, 0.225), (2.0, 2.5, 0.45), 0.0, "Stone", chips=3, chamfer=0.06)                       # base
    m.block((0.0, 0.0, 0.54), (1.7, 2.2, 0.2), 0.0, "StoneTrim", chips=2, chamfer=0.05)
    m.block((0.1, 0.0, 0.83), (1.4, 1.55, 0.4), 0.0, "Stone", chips=2, chamfer=0.07)                        # seat
    for sd in (-1, 1):
        y = sd * 0.95
        m.block((0.0, y, 0.95), (1.7, 0.42, 1.0), 0.0, "Stone", chips=3, chamfer=0.05)                      # arms
        m.block((0.0, y, 1.47), (1.8, 0.52, 0.09), 0.0, "Rust", chips=1, chamfer=0.02, jitter=0.006)       # iron cap
        m.lathe((-0.95, y, 1.43), [(0.0, -0.17), (0.12, -0.1), (0.17, 0.0), (0.12, 0.1), (0.0, 0.17)], 8, "Rust")   # knob end
    o = Vector((0.5, 0.0, 0.0))
    outline = [(-1.05, 0.9), (1.05, 0.9), (1.1, 2.2), (0.9, 2.45), (0.95, 2.95), (0.6, 2.72), (0.38, 3.1), (0.0, 2.78), (-0.32, 3.15),
               (-0.62, 2.68), (-0.9, 3.0), (-0.95, 2.4), (-1.1, 2.2)]
    m.slab(outline, 0.55, o, 0.0, "Stone")                                                                  # the back
    for z in (1.35, 2.0, 2.55):
        m.slab([(-1.07, z), (1.07, z), (1.07, z + 0.13), (-1.07, z + 0.13)], 0.65, o, 0.0, "Rust", d0=-0.05)     # iron bands
        for u in (-0.9, -0.3, 0.3, 0.9):
            m.lathe((0.45, u, z + 0.065), [(0.0, 0.0), (0.04, 0.0), (0.04, 0.02), (0.0, 0.03)], 6, "Rust", rot=Matrix.Rotation(math.pi / 2, 3, "Y") @
                    Matrix.Rotation(math.pi, 3, "Y"))
    for sd in (-1, 1):                                                                                      # side pylons
        m.block((0.7, sd * 1.2, 1.2), (0.5, 0.4, 2.0), 0.0, "Stone", chips=3, chamfer=0.05)
        m.block((0.7, sd * 1.2, 2.25), (0.6, 0.5, 0.1), 0.0, "StoneTrim", chips=1)
    # chains wound round both arms and draped to the floor
    for sd in (-1, 1):
        y = sd * 0.95
        for ph in (0.0, math.pi):
            chain_path(m, helix(-0.75, 0.35, 0.34, 2.2, 30, y, 1.05, ph), pitch=0.11, length=0.15, width=0.085, tube=0.018)
        drape = bezier((-0.75, y, 1.0), (-1.0, y * 1.05, 0.75), (-1.4, y * 1.2, 0.4), (-1.75, y * 1.35, 0.03), 14)
        floor = [Vector((-1.75 - k * 0.12, y * 1.35 + sd * 0.07 * k + 0.05 * math.sin(k), 0.03)) for k in range(1, 12)]
        chain_path(m, drape + floor, pitch=0.12, length=0.16, width=0.09, tube=0.02, end_open=True)
    # twisted roots out of the back
    for k in range(9):
        u = -0.9 + 0.225 * k + rng.uniform(-0.05, 0.05)
        z = 2.6 + (0.3 if k % 2 else 0.0) + rng.uniform(0, 0.25)
        p = Vector((0.95, u, z))
        d = Vector((rng.uniform(0.1, 0.5), u * 0.18 + rng.uniform(-0.3, 0.3), 1.0)).normalized()
        r = 0.07
        for seg in range(9):
            d = (d + Vector((rng.uniform(-0.35, 0.35), rng.uniform(-0.35, 0.35), 0.0))).normalized()
            q = p + d * rng.uniform(0.14, 0.2)
            log(m, p, q, r, "Wood", segments=5)
            p, r = q, max(0.012, r * 0.82)
    # bones heaped at the base (front corners), fungus on the back and arms
    for k in range(14):
        a = rng.uniform(0, 6.28)
        c = Vector((-1.35 + rng.uniform(-0.5, 0.4), rng.uniform(-1.4, 1.4), 0.05 + rng.uniform(0, 0.12)))
        d = Vector((math.cos(a), math.sin(a), rng.uniform(-0.05, 0.2))).normalized()
        L = rng.uniform(0.3, 0.55)
        bone(m, c - d * L / 2, c + d * L / 2, 0.025)
    skull(m, (-1.3, 0.55, 0.12), 0.4, 1.0, 0.15)
    skull(m, (-1.2, -0.7, 0.1), -2.4, 0.9, 0.0)
    ribcage(m, (-1.25, -1.2, 0.0), 0.9, 6, 0.9, 2)
    for pos, up, n, sc in (((0.55, 0.9, 1.4), (-0.4, 0, 1), 6, 0.7), ((1.05, -0.6, 2.2), (1.0, 0, 0.6), 8, 0.9), ((1.05, 0.7, 1.7), (1.0, 0, 0.7), 7, 0.8),
                           ((0.0, -0.95, 1.52), (0, 0, 1), 5, 0.6), ((0.0, 1.2, 0.46), (0, 0.3, 1), 5, 0.6), ((-1.0, -1.05, 0.48), (-0.5, 0, 1), 5, 0.6)):
        fungus_cluster(m, pos, up, n, sc)
    moss_on(m, 0.0, 0.0, 0.46, 1.0, 1.0, 2)
    m.hull_box((0.0, 0.0, 0.55), (2.0, 2.5, 1.1))
    m.hull_box((-0.05, 0.0, 0.75), (1.6, 1.7, 1.5))
    for sd in (-1, 1):
        m.hull_box((0.0, sd * 0.95, 0.75), (1.7, 0.42, 1.5))
    m.hull_box((0.75, 0.0, 1.75), (0.55, 2.2, 2.7))
    m.meta["poi_sockets"] = {"SOCKET_Light": ((-0.3, 0.0, 1.9), 0.0)}
    m.meta["poi_footprint"] = [2.9, 2.6]
    return m


# ================================================================ registry
def pieces():
    """(name, builder, kind) in lineup order. kind: 'ground' or 'mount' (wall / ceiling pivots, low point not at z = 0)."""
    out = [("SM_Boss_Torch_Wall_A", torch_wall, "mount"), ("SM_Boss_Brazier_Tall_A", brazier, "ground")]
    out += [(f"SM_Boss_Banner_Torn_{v}", lambda n, v=v: banner(n, v), "mount") for v in "AB"]
    out += [(f"SM_Boss_Chain_Hang_{v}", lambda n, v=v: chain_hang(n, v), "mount") for v in "AB"]
    out += [(f"SM_Boss_WallRelief_{v}", lambda n, v=v: wall_relief(n, v), "ground") for v in "AB"]
    out += [("SM_Boss_Column_Fallen_A", column_fallen, "ground")]
    out += [(f"SM_Boss_Rubble_{v}", lambda n, v=v: rubble_pile(n, v), "ground") for v in "AB"]
    out += [("SM_Boss_Dais_Altar_A", dais, "ground"), ("SM_Boss_Grate_BackDoor_A", grate, "ground")]
    out += [("SM_Boss_Throne", throne, "ground"), ("SM_Boss_Chain_Anchor", chain_anchor, "ground"), ("SM_Boss_MaskRelief", mask_relief, "ground")]
    out += [(f"SM_Boss_Bones_{v}", lambda n, v=v: bones_pile(n, v), "ground") for v in "ABC"]
    out += [(f"SM_Boss_Fungus_{v}", lambda n, v=v: fungus(n, v), "ground") for v in "ABC"]
    return out
