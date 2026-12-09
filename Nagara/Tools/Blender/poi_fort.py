"""NAGARA - fort pieces for the world 1 places (Raiders' Keep, later the Watchtower; names are PLACEHOLDERS), 2026-11-30.

Builds on poi_kit (same conventions: metres, +Z up, entrances face -X, separate chipped blocks, role slots, UCX hulls):
bastion (battered polygonal tower of block courses), merlons, medallion (gold-rimmed disc), chhatri (domed pavilion, may be
cracked), jharokha (projecting balcony window, may be half collapsed).
"""
import math

from mathutils import Matrix, Vector

from poi_kit import GAP, pillar, vine


def bastion(m, centre, r0, r1, height, sides=8, slot="Stone", trim="StoneTrim", course=(0.45, 0.65), length=(0.8, 1.6),
            broken=0.0, crown=True, vines=0, hull=True, skip=None):
    """A battered tower of separate block courses: `sides` faces whose midpoints stand r0 from the axis at the foot and r1 at
    the top (each course steps in). A moulded base band, corner quoins, a rubble core so joints never show daylight, and a
    crown of merlons. broken (0..1): share of faces whose top crumbles up to 1.8 m lower. vines: strands hung from the top.
    skip(a) -> True leaves out faces at outward angle a (where a wall meets the tower)."""
    cx, cy, cz = centre
    half_angle = math.pi / sides
    turn = half_angle
    for z0, h, dr in ((0.0, 0.38, 0.38), (0.38, 0.26, 0.16), (0.64, 0.24, 0.3)):
        r = r0 + dr
        m.prism((cx, cy, cz + z0), sides, r / math.cos(half_angle), r / math.cos(half_angle), h, trim, turn=turn)
    m.prism((cx, cy, cz), sides, (r0 - 0.55) / math.cos(half_angle), (r1 - 0.55) / math.cos(half_angle), height - 0.25, slot,
            turn=turn)
    tops = [height - (m.rng.uniform(0.6, 1.8) if m.rng.random() < broken else 0.0) for _ in range(sides)]
    z, row = cz + 0.88, 0
    while z < cz + height - 0.12:
        h = min(m.rng.uniform(*course), cz + height - z)
        if h < 0.15:
            break
        t = (z - cz) / height
        r = r0 + (r1 - r0) * t
        face_len = 2.0 * r * math.tan(half_angle)
        for i in range(sides):
            a = 2 * math.pi * i / sides
            if skip and skip(a):
                continue
            if z + h > cz + tops[i] + 0.02:
                continue
            out = Vector((math.cos(a), math.sin(a), 0.0))
            along = Vector((-math.sin(a), math.cos(a), 0.0))
            u = -face_len / 2 + (0.0 if row % 2 == 0 else m.rng.uniform(0.2, 0.5))
            while u < face_len / 2 - 0.1:
                seg = m.rng.uniform(*length)
                u0, u1 = max(u, -face_len / 2 + 0.3), min(u + seg, face_len / 2 - 0.3)
                if u1 - u0 > 0.2:
                    c = Vector((cx, cy, z + h / 2)) + out * (r - 0.3) + along * ((u0 + u1) / 2)
                    m.block(c, (0.6, u1 - u0 - GAP, h - GAP), a, slot, chips=1)
                u += seg
            ca = a + half_angle          # quoin at the corner between face i and face i + 1
            if z + h <= cz + min(tops[i], tops[(i + 1) % sides]) + 0.02:
                corner = Vector((cx, cy, z + h / 2)) + Vector((math.cos(ca), math.sin(ca), 0.0)) * (r / math.cos(half_angle) - 0.34)
                m.block(corner, (0.66, 0.66, h - GAP), ca, slot, chips=1)
        z += h
        row += 1
    if crown:
        face_len = 2.0 * r1 * math.tan(half_angle)
        for i in range(sides):
            a = 2 * math.pi * i / sides
            if tops[i] < height - 0.01 or (skip and skip(a)):
                continue
            out = Vector((math.cos(a), math.sin(a), 0.0))
            along = Vector((-math.sin(a), math.cos(a), 0.0))
            for k in (-1, 1):
                if m.rng.random() < 0.3:
                    continue
                c = Vector((cx, cy, cz + height + 0.5)) + out * (r1 - 0.3) + along * (k * face_len * 0.25)
                m.block(c, (0.55, face_len * 0.32, 1.0), a, slot, chips=2, tilt=(m.rng.uniform(-0.05, 0.05), 0.0))
    for _ in range(vines):
        a = m.rng.uniform(0, 2 * math.pi)
        if skip and skip(a):
            continue
        top = cz + height - 0.2
        drop = m.rng.uniform(2.0, 5.5)
        pts = []
        for j in range(8):
            zz = top - drop * j / 7
            rr = r0 + (r1 - r0) * ((zz - cz) / height) + 0.06
            aa = a + 0.04 * math.sin(j * 1.3)
            pts.append((cx + math.cos(aa) * rr, cy + math.sin(aa) * rr, zz))
        vine(m, pts, lambda p, cx=cx, cy=cy: Vector((p[0] - cx, p[1] - cy, 0.0)).normalized(), leaves_per_m=34, cluster=16)
    if hull:
        pts = []
        for i in range(sides):
            a = 2 * math.pi * i / sides + half_angle
            for r, zz in ((r0 / math.cos(half_angle), cz), (r1 / math.cos(half_angle), cz + height)):
                pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r, zz))
        m.hull_points(pts)


def merlons(m, a, b, z, width=0.8, height=1.0, thick=0.6, spacing=1.45, missing=0.25, slot="Stone"):
    """A crown of merlons on a wall top from 2D point a to b at height z; some are missing and some lean."""
    a, b = Vector((a[0], a[1])), Vector((b[0], b[1]))
    d = b - a
    yaw = math.atan2(d.y, d.x)
    n = max(1, int(d.length / spacing))
    for i in range(n):
        if m.rng.random() < missing:
            continue
        p = a + d * ((i + 0.5) / n)
        m.block((p.x, p.y, z + height / 2), (width, thick, height), yaw, slot, chips=2,
                tilt=(m.rng.uniform(-0.06, 0.06), m.rng.uniform(-0.04, 0.04)))


def medallion(m, centre, radius=0.55, facing=math.pi):
    """A carved disc with a gold rim on a wall face; facing = the yaw of its outward normal (pi faces -X)."""
    rot = Matrix.Rotation(facing, 3, "Z") @ Matrix.Rotation(math.pi / 2, 3, "Y")
    m.lathe(centre, [(radius * 0.86, 0.0), (radius * 0.86, 0.08), (radius * 0.5, 0.12), (radius * 0.2, 0.16), (0.0, 0.17)], 24,
            "StoneTrim", rot=rot)
    m.lathe(centre, [(radius * 0.86, 0.0), (radius, 0.0), (radius, 0.1), (radius * 0.86, 0.1), (radius * 0.86, 0.0)], 32,
            "Gold", smooth=False, rot=rot)


def chhatri(m, base, half=1.1, height=2.2, cracked=False):
    """A small domed pavilion: a plinth, four slim pillars, a wide eave and a ribbed dome with a finial. cracked: one pillar
    broken off, the dome tilted and a piece of it fallen beside the plinth."""
    x, y, z = base
    m.block((x, y, z + 0.15), (2 * half + 0.6, 2 * half + 0.6, 0.3), 0.0, "StoneTrim", chips=1)
    for sx in (-1, 1):
        for sy in (-1, 1):
            br = 0.45 if (cracked and sx == 1 and sy == 1) else None
            pillar(m, (x + sx * half, y + sy * half, z + 0.3), height, "cushion", broken_at=br, width=0.28, hull=False, gold=False)
    zt = z + 0.3 + height
    m.block((x, y, zt + 0.1), (2 * half + 0.9, 2 * half + 0.9, 0.2), 0.0, "StoneTrim", chips=1)
    tilt = Matrix.Rotation(0.12 if cracked else 0.0, 3, "X")
    r = half + 0.2
    m.lathe((x, y, zt + 0.2), [(r, 0.0), (r * 1.02, 0.12), (r * 0.95, 0.55), (r * 0.72, 0.95), (r * 0.35, 1.25), (r * 0.12, 1.35),
                               (0.0, 1.38)], 24, "Stone", flute=(12, 0.05), rot=tilt)
    m.lathe((x, y, zt + 1.55), [(0.16, 0.0), (0.22, 0.12), (0.1, 0.3), (0.14, 0.4), (0.0, 0.62)], 12, "StoneTrim", rot=tilt)
    if cracked:
        m.block((x + half + 0.9, y + 0.4, z + 0.35), (0.9, 0.7, 0.5), 0.6, "Stone", chips=2, tilt=(0.4, 0.2))


def jharokha(m, centre, width=3.6, depth=1.1, collapsed=0.0, slot="Stone", trim="StoneTrim", fall_z=0.0, fall_ok=None):
    """A projecting balcony window on a wall facing -X: stepped corbels, a floor slab, a low parapet, slim pillars, a wide
    eave and a stepped roof. centre = the wall-face point under its middle. collapsed (0..1) drops that share from the +Y end:
    no corbels, pillars, eave or roof there, and its blocks lie at the wall foot (fall_z)."""
    x, y, z = centre
    cut = y + width / 2 - collapsed * width
    for u in (-width / 2 + 0.35, 0.0, width / 2 - 0.35):
        if y + u > cut:
            continue
        for j in range(3):
            m.block((x - 0.12 - 0.17 * j, y + u, z - 0.55 + 0.19 * j), (0.26 + 0.34 * j, 0.34, 0.19), 0.0, trim, chamfer=0.02,
                    chips=1)
    keep_w = max(0.6, cut - (y - width / 2))
    yc = y - width / 2 + keep_w / 2
    m.block((x - depth / 2, yc, z + 0.1), (depth, keep_w, 0.2), 0.0, trim, chips=1)
    m.block((x - depth + 0.1, yc, z + 0.55), (0.18, keep_w, 0.7), 0.0, slot, chips=1)
    for u in (-width / 2 + 0.25, -width / 6, width / 6, width / 2 - 0.25):
        if y + u < cut - 0.2:
            pillar(m, (x - depth + 0.22, y + u, z + 0.2), 1.9, "bracket2", width=0.22, hull=False, gold=False)
    if collapsed < 0.95:
        m.block((x - depth / 2 - 0.15, yc, z + 2.2), (depth + 0.55, keep_w + 0.35, 0.14), 0.0, trim, chips=1, tilt=(0.0, -0.18))
        for k in range(3):
            m.block((x - depth / 2 + 0.1, yc, z + 2.36 + 0.16 * k), (depth - 0.2 - 0.25 * k, max(0.3, keep_w - 0.3 - 0.35 * k), 0.16),
                    0.0, trim if k % 2 else slot, chips=1)
    for _ in range(int(4 + 8 * collapsed) if collapsed > 0 else 0):
        px, py = x - m.rng.uniform(0.8, 2.8), cut + m.rng.uniform(-0.6, 1.6)
        if fall_ok is not None and not fall_ok(px, py):
            continue
        m.block((px, py, fall_z + m.rng.uniform(0.15, 0.3)),
                (m.rng.uniform(0.3, 0.7), m.rng.uniform(0.3, 0.8), m.rng.uniform(0.15, 0.35)), m.rng.uniform(0, math.pi), slot,
                chips=2, tilt=(m.rng.uniform(-0.3, 0.3), m.rng.uniform(-0.3, 0.3)))
