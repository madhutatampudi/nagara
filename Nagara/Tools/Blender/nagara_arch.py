"""NAGARA - architectural parts shared by the building scripts: columns, windows, roofs, steps, lamps.

Every function appends the objects it makes to the list `B` it is given; kit.finish(name, B) then joins them.
Buildings face -X. All sizes in metres.
"""
import math

import bmesh
from mathutils import Vector

import nagara_kit as kit


def sorted_box(B, name, a, b, mat, bev=0.0):
    obj = kit.box(name, tuple(min(p, q) for p, q in zip(a, b)), tuple(max(p, q) for p, q in zip(a, b)), mat, bev)
    B.append(obj)
    return obj


def column(B, x, y, z, height, radius=0.255, name="Col", broken_at=None):
    """Block, torus base, fluted shaft with a slight swelling, two rings of leaves, abacus.
    broken_at (a height) snaps the shaft off there and leaves a jagged stump."""
    k = radius / 0.255
    B.append(kit.box(name + "Block", (x - 0.34 * k, y - 0.34 * k, z), (x + 0.34 * k, y + 0.34 * k, z + 0.22 * k), "StoneTrim", 0.025))
    shaft = [(0.31 * k, 0.22 * k), (0.33 * k, 0.27 * k), (0.33 * k, 0.33 * k), (0.27 * k, 0.37 * k), (0.30 * k, 0.43 * k), (0.30 * k, 0.47 * k), (radius, 0.52 * k)]
    top = height - 0.9 * k
    stop = top if broken_at is None else min(top, broken_at)
    for i in range(13):
        t = i / 12
        h = 0.55 * k + (top - 0.6 * k) * t
        if h > stop:
            break
        shaft.append((radius - 0.045 * k * t ** 1.6, h))
    if broken_at is not None:
        r = shaft[-1][0]
        shaft += [(r, stop), (r * 0.8, stop + 0.10 * k), (r * 0.45, stop + 0.04 * k), (0.0, stop + 0.16 * k)]
        B.append(kit.lathe(name + "Shaft", shaft, 40, "Stone", (x, y, z), flute=(16, 0.022 * k, 0.56 * k, stop), squash=(1.0, 0.97)))
        return
    shaft += [(0.225 * k, top + 0.03 * k), (0.255 * k, top + 0.07 * k), (0.225 * k, top + 0.11 * k), (0.215 * k, top + 0.16 * k), (0.24 * k, top + 0.55 * k), (0.30 * k, top + 0.66 * k)]
    B.append(kit.lathe(name + "Shaft", shaft, 40, "Stone", (x, y, z), flute=(16, 0.022 * k, 0.56 * k, top)))
    B.append(kit.leaf_ring(name + "LeavesA", 8, 0.20 * k, 0.42 * k, 0.20 * k, 0.17 * k, 1.0, "StoneTrim", (x, y, z + top + 0.16 * k)))
    B.append(kit.leaf_ring(name + "LeavesB", 8, 0.21 * k, 0.60 * k, 0.26 * k, 0.15 * k, 1.0, "StoneTrim", (x, y, z + top + 0.16 * k), turn=math.pi / 8))
    B.append(kit.box(name + "Abacus", (x - 0.38 * k, y - 0.38 * k, z + top + 0.66 * k), (x + 0.38 * k, y + 0.38 * k, z + height), "StoneTrim", 0.03))


def window(B, origin, facing, out, name="Win", half=0.48, spring=1.5, rise=0.85):
    """A blind pointed arch on a wall face: stepped frame, dark glazing, gold lattice, sill.
    origin is on the wall face; facing 'x' or 'y' is the axis the wall looks along; out is +1 or -1."""
    B.append(kit.arch_frame(name + "FrameA", half + 0.12, spring, rise + 0.1, 0.16, out * 0.10, "StoneTrim", origin, facing, 0.015))
    B.append(kit.arch_frame(name + "FrameB", half, spring, rise, 0.12, out * 0.16, "Stone", origin, facing, 0.012))

    def at(u, v, d):
        return (origin[0] + out * d, origin[1] + u, origin[2] + v) if facing == "x" else (origin[0] + u, origin[1] + out * d, origin[2] + v)

    B.append(kit.arch_panel(name + "Glass", half, spring, rise, out * 0.03, "Glass", at(0, 0, 0.02), facing))
    for i in range(-1, 2):
        u = i * half * 0.5
        sorted_box(B, name + "Bar", at(u - 0.012, 0.0, 0.06), at(u + 0.012, spring + rise * (0.95 - 0.5 * abs(i)), 0.09), "Gold")
    for v in (spring * 0.4, spring * 0.8, spring + rise * 0.35):
        w = half if v <= spring else half * 0.72
        sorted_box(B, name + "Rail", at(-w, v - 0.012, 0.06), at(w, v + 0.012, 0.09), "Gold")
    sorted_box(B, name + "Sill", at(-half - 0.3, -0.12, -0.05), at(half + 0.3, 0.0, 0.22), "StoneTrim", 0.02)


def portal(B, origin, out, half=1.0, spring=2.45, rise=1.5, name="Portal"):
    """Three stepped arches around a panelled double door with gold studs. The wall looks along X; out is +1 or -1."""
    for i, (grow, depth, mat) in enumerate(((0.0, 0.34, "Stone"), (0.22, 0.24, "StoneTrim"), (0.44, 0.14, "Stone"))):
        B.append(kit.arch_frame(f"{name}{i}", half + grow, spring + grow * 0.3, rise + grow * 0.6, 0.22, out * depth, mat, (origin[0] - out * 0.05, origin[1], origin[2]), "x", 0.02))
    B.append(kit.arch_panel(name + "Door", half, spring, rise, out * 0.08, "Wood", origin, "x"))
    x = origin[0]
    sorted_box(B, name + "Split", (x + out * 0.08, origin[1] - 0.03, origin[2]), (x + out * 0.12, origin[1] + 0.03, origin[2] + spring + rise * 0.93), "Gold")
    rows = max(2, int(spring / 0.6))
    for s in (-1, 1):
        for row in range(rows):
            z = origin[2] + 0.25 + row * (spring - 0.3) / rows
            sorted_box(B, name + "Panel", (x + out * 0.08, origin[1] + s * 0.16, z), (x + out * 0.11, origin[1] + s * (half - 0.14), z + (spring - 0.3) / rows - 0.14), "Wood", 0.02)
            for a in (0.2, half - 0.18):
                at = (x + out * 0.11, origin[1] + s * a, z + 0.04)
                kit.turn(B.append(kit.lathe("Stud", [(0.0, 0.0), (0.028, 0.0), (0.02, 0.02), (0.0, 0.028)], 10, "Gold", at)) or B[-1], (0, math.radians(90 * out), 0), at)


def pilaster(B, x, y, z0, z1, name="Pil", half=0.2):
    B.append(kit.box(name, (x - half, y - half, z0), (x + half, y + half, z1 - 0.35), "Stone", 0.025))
    B.append(kit.box(name + "Cap", (x - half - 0.06, y - half - 0.06, z1 - 0.35), (x + half + 0.06, y + half + 0.06, z1), "StoneTrim", 0.03))
    B.append(kit.box(name + "Foot", (x - half - 0.05, y - half - 0.05, z0), (x + half + 0.05, y + half + 0.05, z0 + 0.22), "StoneTrim", 0.03))


def buttress(B, x, y, z0, height, out_axis, out, name="Butt"):
    """A stepped pier leaning against a wall: three setbacks, each capped."""
    for i, (reach, top) in enumerate(((0.9, 0.45), (0.65, 0.75), (0.4, 1.0))):
        lo, hi = z0 + (0 if i == 0 else height * (0.45, 0.75)[i - 1]), z0 + height * top
        a = (x - 0.28, y, lo) if out_axis == "y" else (x, y - 0.28, lo)
        b = (x + 0.28, y + out * reach, hi) if out_axis == "y" else (x + out * reach, y + 0.28, hi)
        sorted_box(B, f"{name}{i}", a, b, "Stone", 0.03)
        ca = (x - 0.33, y, hi - 0.1) if out_axis == "y" else (x, y - 0.33, hi - 0.1)
        cb = (x + 0.33, y + out * (reach + 0.06), hi) if out_axis == "y" else (x + out * (reach + 0.06), y + 0.33, hi)
        sorted_box(B, f"{name}Cap{i}", ca, cb, "StoneTrim", 0.03)


def tiled_roof(B, name, centre, hx, hy, top_hx, top_hy, z0, height, courses, mat="Copper", hips=True, power=1.55):
    """A hipped roof in overlapping courses; shallow at the eaves and steepening, so the eaves flare."""
    cx, cy = centre
    corners = ((-1, -1), (1, -1), (1, 1), (-1, 1))
    for c in range(courses):
        t0, t1 = c / courses, (c + 1) / courses
        za, zb = z0 + height * t0 ** power, z0 + height * t1 ** power
        ax, ay = hx + (top_hx - hx) * t0, hy + (top_hy - hy) * t0
        bx, by = hx + (top_hx - hx) * t1, hy + (top_hy - hy) * t1
        bm = bmesh.new()
        lower = [bm.verts.new((cx + sx * (ax + 0.07), cy + sy * (ay + 0.07), za - 0.05)) for sx, sy in corners]
        upper = [bm.verts.new((cx + sx * bx, cy + sy * by, zb)) for sx, sy in corners]
        under = [bm.verts.new((cx + sx * ax, cy + sy * ay, za - 0.05)) for sx, sy in corners]
        for i in range(4):
            j = (i + 1) % 4
            bm.faces.new((lower[i], lower[j], upper[j], upper[i]))
            bm.faces.new((under[j], under[i], lower[i], lower[j]))
        bm.faces.new(upper)
        B.append(kit.obj_from_bmesh(f"{name}{c}", bm, mat))
    if not hips:
        return
    for sx, sy in corners:
        pts = []
        for c in range(courses + 1):
            t = c / courses
            pts.append((cx + sx * (hx + (top_hx - hx) * t), cy + sy * (hy + (top_hy - hy) * t), z0 + height * t ** power + 0.03))
        for a, b in zip(pts, pts[1:]):
            seg = kit.box(name + "Hip", (-0.07, -0.07, 0.0), (0.07, 0.07, 1.0), "Gold")
            d = Vector(b) - Vector(a)
            seg.scale = (1, 1, d.length)
            seg.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
            seg.location = a
            B.append(seg)
        B.append(kit.lathe(name + "EaveBud", [(0.0, -0.1), (0.08, -0.04), (0.11, 0.08), (0.06, 0.22), (0.0, 0.3)], 12, "Gold", pts[0]))


def dentils(B, centre, ex, ey, z, name="Dentil"):
    cx, cy = centre
    for side in range(4):
        length = ey if side % 2 == 0 else ex
        count = max(1, int(length * 2 / 0.3))
        for i in range(count):
            t = -length + (i + 0.5) * (2 * length / count)
            px, py = ((cx - ex if side == 0 else cx + ex), cy + t) if side % 2 == 0 else (cx + t, (cy - ey if side == 1 else cy + ey))
            B.append(kit.box(name, (px - 0.07, py - 0.07, z), (px + 0.07, py + 0.07, z + 0.18), "StoneTrim"))


def entablature(B, centre, ex, ey, z, name="Ent"):
    """Beam, frieze, dentils and an overhanging cornice around a rectangle. Returns the height of its top."""
    cx, cy = centre
    B.append(kit.box(name + "Beam", (cx - ex, cy - ey, z), (cx + ex, cy + ey, z + 0.38), "Stone", 0.025))
    B.append(kit.box(name + "Lip", (cx - ex - 0.05, cy - ey - 0.05, z + 0.38), (cx + ex + 0.05, cy + ey + 0.05, z + 0.46), "StoneTrim", 0.02))
    B.append(kit.box(name + "Frieze", (cx - ex + 0.03, cy - ey + 0.03, z + 0.46), (cx + ex - 0.03, cy + ey - 0.03, z + 0.98), "Stone", 0.02))
    B.append(kit.box(name + "Bed", (cx - ex - 0.16, cy - ey - 0.16, z + 0.98), (cx + ex + 0.16, cy + ey + 0.16, z + 1.12), "StoneTrim", 0.03))
    B.append(kit.box(name + "Cornice", (cx - ex - 0.32, cy - ey - 0.32, z + 1.12), (cx + ex + 0.32, cy + ey + 0.32, z + 1.3), "StoneTrim", 0.04))
    dentils(B, centre, ex + 0.2, ey + 0.2, z + 0.92, name + "Dentil")
    return z + 1.3


def steps(B, x_top, y0, y1, z_top, count, tread=0.3, z_base=0.0, name="Step", cheeks=True):
    """Stairs descending toward -X from x_top (where they meet the floor at z_top)."""
    for s in range(count):
        z1 = z_base + (z_top - z_base) * (s + 1) / count
        B.append(kit.box(f"{name}{s}", (x_top - (count - s) * tread, y0, z_base), (x_top + 0.05, y1, z1), "Stone", 0.02))
    if cheeks:
        for y in (y0 - 0.25, y1 + 0.25):
            B.append(kit.box(name + "Cheek", (x_top - count * tread - 0.05, y - 0.25, z_base), (x_top + 0.05, y + 0.25, z_base + (z_top - z_base) * 0.62), "Stone", 0.03))
            B.append(kit.box(name + "CheekCap", (x_top - count * tread - 0.1, y - 0.3, z_base + (z_top - z_base) * 0.62), (x_top + 0.1, y + 0.3, z_base + (z_top - z_base) * 0.62 + 0.11), "StoneTrim", 0.025))


def cone_roof(B, at, radius, z0, height, sides=24, ribs=8, name="Cone", mat="Copper", finial=True):
    profile = [(radius, z0)] + [(radius * (1 - i / 10) ** 0.75 + 0.03, z0 + height * (i / 10)) for i in range(1, 11)]
    B.append(kit.lathe(name, profile, sides, mat, at, flute=(ribs, -0.03 * radius / 0.66, z0 + 0.05, z0 + height * 0.95)))
    if finial:
        k = radius / 0.66
        B.append(kit.lathe(name + "Finial", [(0.0, 0.0), (0.05 * k, 0.0), (0.1 * k, 0.1 * k), (0.13 * k, 0.22 * k), (0.07 * k, 0.38 * k), (0.03 * k, 0.5 * k), (0.0, 0.62 * k)], 12, "Gold",
                           (at[0], at[1], at[2] + z0 + height - 0.02)))


def hanging_lamp(B, x, y, z, arm_from=None, name="Lamp"):
    """A lantern on a chain; arm_from (x) adds a bracket back to a wall."""
    if arm_from is not None:
        sorted_box(B, name + "Arm", (arm_from, y - 0.03, z + 0.72), (x, y + 0.03, z + 0.78), "Gold")
    B.append(kit.lathe(name + "Chain", [(0.012, 0.0), (0.012, 0.3)], 8, "Gold", (x, y, z + 0.42)))
    B.append(kit.lathe(name + "Cap", [(0.0, 0.3), (0.05, 0.27), (0.16, 0.2), (0.17, 0.17), (0.12, 0.17)], 8, "Gold", (x, y, z + 0.17)))
    B.append(kit.prism(name + "Glass", 8, 0.115, 0.0, 0.34, "Lamp", (x, y, z), top_radius=0.125))
    B.append(kit.lathe(name + "Foot", [(0.0, -0.12), (0.03, -0.1), (0.05, -0.04), (0.14, 0.0), (0.12, 0.02)], 8, "Gold", (x, y, z - 0.01)))


def tree_emblem(B, x, y, z, out, size=1.0, name="Emblem"):
    """The kingdom's only emblem: a stylised tree. On a wall that looks along X; out is +1 or -1."""
    sorted_box(B, name + "Trunk", (x, y - 0.07 * size, z), (x + out * 0.06, y + 0.07 * size, z + 0.75 * size), "Gold", 0.015)
    for dy, dz, r in ((0.0, 1.05, 0.36), (-0.36, 0.8, 0.27), (0.36, 0.8, 0.27), (-0.2, 1.3, 0.2), (0.2, 1.3, 0.2)):
        at = (x + out * 0.06, y + dy * size, z + dz * size)
        crown = kit.lathe(name + "Crown", [(0.0, 0.0), (r * size, 0.0), (r * size * 0.92, 0.035), (0.0, 0.06)], 24, "Gold", at)
        B.append(kit.turn(crown, (0, math.radians(90 * out), 0), at))
    for lean in (-52, 52):
        root = kit.box(name + "Root", (min(x, x + out * 0.05), y - 0.03 * size, z - 0.02), (max(x, x + out * 0.05), y + 0.03 * size, z + 0.4 * size), "Gold", 0.01)
        B.append(kit.turn(root, (math.radians(lean), 0, 0), (x, y, z + 0.38 * size)))
