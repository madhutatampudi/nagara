"""NAGARA - the Grand Temple (PLACEHOLDER name from the owner's asset sheet), modelled by script.

An original building for the forest kingdom: a colonnaded hall on a stepped plinth, pointed arches, leaf capitals,
a tiered copper roof and a tall spire whose finial is a bud. No real temple is copied and it carries no deity,
icon or script; its only emblem is a stylised tree.

Footprint 9 m deep (X) by 13 m wide (Y), about 22 m to the tip. The entrance faces -X. Origin: centre of the
footprint, on the ground.

Run inside Blender:  exec(open(r"<this file>").read())
"""
import math
import os
import sys

import bpy

HERE = r"D:\AI\Game\Nagara\Tools\Blender"
if HERE not in sys.path:
    sys.path.append(HERE)
import importlib

import nagara_kit as kit

importlib.reload(kit)

OUT = r"D:\AI\Game\Downloads\Blender\SM_GrandTemple.fbx"
parts = []


def add(obj):
    parts.append(obj)
    return obj


# ------------------------------------------------------------------ dimensions (metres)
HX, HY = 4.5, 6.5            # half footprint of the plinth
PLINTH = 1.2                 # top of the plinth: the floor of the colonnade
COL_H = 4.6                  # column height
BEAM = PLINTH + COL_H        # underside of the entablature
HALL_X0, HALL_X1, HALL_Y = -1.9, 3.3, 4.3   # the closed hall behind the porch

# ------------------------------------------------------------------ plinth: three steps, each with a moulded lip
for i, (inset, z0, z1) in enumerate(((0.0, 0.0, 0.42), (0.35, 0.42, 0.82), (0.7, 0.82, PLINTH))):
    add(kit.box(f"Plinth{i}", (-HX + inset, -HY + inset, z0), (HX - inset, HY - inset, z1), "Stone", 0.03))
    add(kit.box(f"PlinthLip{i}", (-HX + inset - 0.06, -HY + inset - 0.06, z1 - 0.09), (HX - inset + 0.06, HY - inset + 0.06, z1), "StoneTrim", 0.025))
# carved band of leaf-shaped lozenges around the middle step
for side in range(4):
    along = HY - 0.35 if side % 2 == 0 else HX - 0.35
    count = int(along * 2 / 0.55)
    for k in range(count):
        t = -along + (k + 0.5) * (2 * along / count)
        if side == 0:
            p, q = (-HX + 0.35 - 0.03, t), (-HX + 0.35 + 0.02, t)
        elif side == 2:
            p, q = (HX - 0.35 - 0.02, t), (HX - 0.35 + 0.03, t)
        elif side == 1:
            p, q = (t, -HY + 0.35 - 0.03), (t, -HY + 0.35 + 0.02)
        else:
            p, q = (t, HY - 0.35 - 0.02), (t, HY - 0.35 + 0.03)
        cx, cy = (p[0] + q[0]) / 2, (p[1] + q[1]) / 2
        kit.turn(add(kit.prism(f"Lozenge{side}_{k}", 4, 0.13, -0.025, 0.025, "StoneTrim", (cx, cy, 0.62))),
                 (0, math.radians(90), 0) if side % 2 == 0 else (math.radians(90), 0, 0), (cx, cy, 0.62))

# front stairs, with low cheek walls ending in bud posts
STEPS = 6
for s in range(STEPS):
    z1 = PLINTH * (s + 1) / STEPS
    x0 = -HX - 1.5 + s * 0.3
    add(kit.box(f"Stair{s}", (x0, -2.0, 0.0), (-HX + 0.72, 2.0, z1), "Stone", 0.02))
for y in (-2.25, 2.25):
    add(kit.box("Cheek", (-HX - 1.55, y - 0.25, 0.0), (-HX + 0.4, y + 0.25, 0.75), "Stone", 0.03))
    add(kit.box("CheekCap", (-HX - 1.6, y - 0.3, 0.75), (-HX + 0.45, y + 0.3, 0.86), "StoneTrim", 0.025))
    add(kit.lathe("BudPost", [(0.0, 0.0), (0.16, 0.0), (0.16, 0.25), (0.11, 0.3), (0.2, 0.42), (0.24, 0.6), (0.18, 0.82), (0.07, 0.98), (0.0, 1.05)], 20, "StoneTrim", (-HX - 1.3, y, 0.86)))

# ------------------------------------------------------------------ columns: plinth block, torus base, fluted shaft, leaf capital


def column(x, y, name):
    z = PLINTH
    add(kit.box(name + "Block", (x - 0.34, y - 0.34, z), (x + 0.34, y + 0.34, z + 0.22), "StoneTrim", 0.025))
    shaft = [(0.31, 0.22), (0.33, 0.27), (0.33, 0.33), (0.27, 0.37), (0.30, 0.43), (0.30, 0.47), (0.255, 0.52)]
    # gentle swelling of the shaft (entasis), narrowing toward the top
    for k in range(13):
        t = k / 12
        shaft.append((0.255 - 0.045 * t ** 1.6, 0.55 + (COL_H - 1.45) * t))
    top = COL_H - 0.9
    shaft += [(0.225, top + 0.03), (0.255, top + 0.07), (0.225, top + 0.11), (0.215, top + 0.16), (0.24, top + 0.55), (0.30, top + 0.66)]
    add(kit.lathe(name + "Shaft", shaft, 48, "Stone", (x, y, z), flute=(16, 0.022, 0.56, top)))
    add(kit.leaf_ring(name + "LeavesA", 8, 0.20, 0.42, 0.20, 0.17, 1.0, "StoneTrim", (x, y, z + top + 0.16)))
    add(kit.leaf_ring(name + "LeavesB", 8, 0.21, 0.60, 0.26, 0.15, 1.0, "StoneTrim", (x, y, z + top + 0.16), turn=math.pi / 8))
    add(kit.box(name + "Abacus", (x - 0.38, y - 0.38, z + top + 0.66), (x + 0.38, y + 0.38, z + COL_H), "StoneTrim", 0.03))


FRONT_X, SIDE_Y = -HX + 1.25, HY - 1.25
column_spots = [(FRONT_X, y) for y in (-SIDE_Y, -3.15, -1.2, 1.2, 3.15, SIDE_Y)]
column_spots += [(x, s * SIDE_Y) for x in (-1.3, 0.65, 2.6) for s in (-1, 1)]
column_spots += [(HX - 1.25, y) for y in (-SIDE_Y, -2.6, 0.0, 2.6, SIDE_Y)]
for n, (x, y) in enumerate(column_spots):
    column(x, y, f"Col{n}")

# ------------------------------------------------------------------ the hall: walls, pilasters, blind arches and windows
add(kit.box("Hall", (HALL_X0, -HALL_Y, PLINTH), (HALL_X1, HALL_Y, BEAM + 0.1), "Stone", 0.02))
add(kit.box("HallBase", (HALL_X0 - 0.1, -HALL_Y - 0.1, PLINTH), (HALL_X1 + 0.1, HALL_Y + 0.1, PLINTH + 0.5), "StoneTrim", 0.04))
add(kit.box("HallBand", (HALL_X0 - 0.06, -HALL_Y - 0.06, PLINTH + 3.3), (HALL_X1 + 0.06, HALL_Y + 0.06, PLINTH + 3.45), "StoneTrim", 0.03))


def sorted_box(name, a, b, mat, bev=0.0):
    return kit.box(name, tuple(min(p, q) for p, q in zip(a, b)), tuple(max(p, q) for p, q in zip(a, b)), mat, bev)


def window(origin, facing, out, name, half=0.48, spring=1.5, rise=0.85):
    """A blind pointed arch on a wall face: stepped frame, dark glazing, a lattice of thin gold bars and a sill.
    origin is on the wall face; out is +1 or -1, the way the wall looks along its facing axis."""
    add(kit.arch_frame(name + "FrameA", half + 0.12, spring, rise + 0.1, 0.16, out * 0.10, "StoneTrim", origin, facing, 0.015))
    add(kit.arch_frame(name + "FrameB", half, spring, rise, 0.12, out * 0.16, "Stone", origin, facing, 0.012))

    def at(u, v, d):
        return (origin[0] + out * d, origin[1] + u, origin[2] + v) if facing == "x" else (origin[0] + u, origin[1] + out * d, origin[2] + v)

    add(kit.arch_panel(name + "Glass", half, spring, rise, out * 0.03, "Glass", at(0, 0, 0.02), facing))
    for k in range(-1, 2):
        u = k * half * 0.5
        add(sorted_box(name + "Bar", at(u - 0.012, 0.0, 0.06), at(u + 0.012, spring + rise * (0.95 - 0.5 * abs(k)), 0.09), "Gold"))
    for v in (spring * 0.4, spring * 0.8, spring + rise * 0.35):
        w = half if v <= spring else half * 0.72
        add(sorted_box(name + "Rail", at(-w, v - 0.012, 0.06), at(w, v + 0.012, 0.09), "Gold"))
    add(sorted_box(name + "Sill", at(-half - 0.3, -0.12, -0.05), at(half + 0.3, 0.0, 0.22), "StoneTrim", 0.02))


def pilaster(x, y, name):
    add(kit.box(name, (x - 0.2, y - 0.2, PLINTH + 0.5), (x + 0.2, y + 0.2, BEAM - 0.35), "Stone", 0.025))
    add(kit.box(name + "Cap", (x - 0.26, y - 0.26, BEAM - 0.35), (x + 0.26, y + 0.26, BEAM + 0.02), "StoneTrim", 0.03))
    add(kit.box(name + "Foot", (x - 0.25, y - 0.25, PLINTH + 0.5), (x + 0.25, y + 0.25, PLINTH + 0.72), "StoneTrim", 0.03))


WINDOW_Z = PLINTH + 1.15
for s in (-1, 1):
    for k, x in enumerate((-1.05, 0.7, 2.45)):
        window((x, s * HALL_Y, WINDOW_Z), "y", s, f"WinSide{s}_{k}")
    for k, x in enumerate((HALL_X0, -0.18, 1.58, HALL_X1)):
        pilaster(x, s * HALL_Y, f"Pil{s}_{k}")
for k, y in enumerate((-2.6, 0.0, 2.6)):
    window((HALL_X1, y, WINDOW_Z), "x", 1, f"WinBack{k}")
for k, y in enumerate((-1.45, 1.45)):
    pilaster(HALL_X1, y, f"PilBack{k}")
for k, y in enumerate((-3.0, 3.0)):
    window((HALL_X0, y, WINDOW_Z), "x", -1, f"WinFront{k}", half=0.42, spring=1.3, rise=0.75)

# ------------------------------------------------------------------ the doorway: three stepped arches, a panelled double door, lamps
DOOR = (HALL_X0 - 0.02, 0.0, PLINTH)
for k, (grow, depth, mat) in enumerate(((0.0, 0.34, "Stone"), (0.22, 0.24, "StoneTrim"), (0.44, 0.14, "Stone"))):
    add(kit.arch_frame(f"Portal{k}", 1.0 + grow, 2.45 + grow * 0.3, 1.5 + grow * 0.6, 0.22, depth, mat, (DOOR[0] - depth + 0.05, 0.0, PLINTH), "x", 0.02))
add(kit.arch_panel("DoorLeaves", 1.0, 2.45, 1.5, 0.08, "Wood", (DOOR[0] - 0.02, 0.0, PLINTH), "x"))
add(kit.box("DoorSplit", (DOOR[0] - 0.05, -0.03, PLINTH), (DOOR[0] - 0.01, 0.03, PLINTH + 3.85), "Gold"))
for s in (-1, 1):
    for row in range(4):
        z = PLINTH + 0.25 + row * 0.6
        add(kit.box("DoorPanel", (DOOR[0] - 0.045, s * 0.16, z), (DOOR[0] - 0.015, s * 0.86, z + 0.46), "Wood", 0.02))
        for a in (0.2, 0.82):
            for b in (0.04, 0.42):
                kit.turn(add(kit.lathe("Stud", [(0.0, 0.0), (0.028, 0.0), (0.02, 0.02), (0.0, 0.028)], 10, "Gold", (DOOR[0] - 0.05, s * a, z + b))), (0, math.radians(-90), 0), (DOOR[0] - 0.05, s * a, z + b))
    kit.turn(add(kit.lathe("DoorRing", [(0.07, -0.012), (0.085, 0.0), (0.07, 0.012), (0.055, 0.0), (0.07, -0.012)], 20, "Gold", (DOOR[0] - 0.07, s * 0.2, PLINTH + 1.45))), (0, math.radians(90), 0), (DOOR[0] - 0.07, s * 0.2, PLINTH + 1.45))
    # hanging lamp on a bracket beside the door
    y = s * 2.05
    add(kit.box("LampArm", (DOOR[0] - 0.55, y - 0.03, PLINTH + 2.9), (DOOR[0], y + 0.03, PLINTH + 2.96), "Gold"))
    add(kit.lathe("LampChain", [(0.012, 0.0), (0.012, 0.3)], 8, "Gold", (DOOR[0] - 0.5, y, PLINTH + 2.6)))
    add(kit.lathe("LampCap", [(0.0, 0.3), (0.05, 0.27), (0.16, 0.2), (0.17, 0.17), (0.12, 0.17)], 8, "Gold", (DOOR[0] - 0.5, y, PLINTH + 2.35)))
    add(kit.prism("LampGlass", 8, 0.115, 0.0, 0.34, "Lamp", (DOOR[0] - 0.5, y, PLINTH + 2.18), top_radius=0.125))
    add(kit.lathe("LampFoot", [(0.0, -0.12), (0.03, -0.1), (0.05, -0.04), (0.14, 0.0), (0.12, 0.02)], 8, "Gold", (DOOR[0] - 0.5, y, PLINTH + 2.17)))

# ------------------------------------------------------------------ entablature: beam, frieze with medallions, dentils, cornice
EX, EY = HX - 0.75, HY - 0.75
add(kit.box("Architrave", (-EX, -EY, BEAM), (EX, EY, BEAM + 0.38), "Stone", 0.025))
add(kit.box("ArchitraveLip", (-EX - 0.05, -EY - 0.05, BEAM + 0.38), (EX + 0.05, EY + 0.05, BEAM + 0.46), "StoneTrim", 0.02))
add(kit.box("Frieze", (-EX + 0.03, -EY + 0.03, BEAM + 0.46), (EX - 0.03, EY - 0.03, BEAM + 0.98), "Stone", 0.02))
add(kit.box("Cornice", (-EX - 0.32, -EY - 0.32, BEAM + 1.12), (EX + 0.32, EY + 0.32, BEAM + 1.3), "StoneTrim", 0.04))
add(kit.box("CorniceBed", (-EX - 0.16, -EY - 0.16, BEAM + 0.98), (EX + 0.16, EY + 0.16, BEAM + 1.12), "StoneTrim", 0.03))
for side in range(4):
    length = EY if side % 2 == 0 else EX
    count = int(length * 2 / 0.3)
    for k in range(count):
        t = -length + (k + 0.5) * (2 * length / count)
        cx, cy = ((-EX - 0.2 if side == 0 else EX + 0.2), t) if side % 2 == 0 else (t, (-EY - 0.2 if side == 1 else EY + 0.2))
        add(kit.box("Dentil", (cx - 0.07, cy - 0.07, BEAM + 0.92), (cx + 0.07, cy + 0.07, BEAM + 1.1), "StoneTrim"))
    medals = int(length * 2 / 1.5)
    for k in range(medals):
        t = -length + (k + 0.5) * (2 * length / medals)
        cx, cy = ((-EX + 0.01 if side == 0 else EX - 0.01), t) if side % 2 == 0 else (t, (-EY + 0.01 if side == 1 else EY - 0.01))
        disc = add(kit.lathe("Medallion", [(0.0, 0.0), (0.2, 0.0), (0.2, 0.025), (0.16, 0.045), (0.12, 0.03), (0.05, 0.05), (0.0, 0.05)], 20, "Gold", (cx, cy, BEAM + 0.72)))
        kit.turn(disc, (0, math.radians(-90 if side == 0 else 90), 0) if side % 2 == 0 else (math.radians(90 if side == 1 else -90), 0, 0), (cx, cy, BEAM + 0.72))

# gable over the entrance, carrying the tree emblem
GX = -EX - 0.1
add(kit.arch_frame("Gable", 2.6, 0.0, 2.1, 0.3, 0.5, "StoneTrim", (GX, 0.0, BEAM + 1.3), "x", 0.03))
add(kit.arch_panel("GableField", 2.6, 0.0, 2.1, 0.3, "Stone", (GX + 0.14, 0.0, BEAM + 1.3), "x"))
EM = (GX + 0.1, 0.0, BEAM + 1.45)
add(kit.box("EmblemTrunk", (EM[0], -0.07, EM[2]), (EM[0] + 0.06, 0.07, EM[2] + 0.75), "Gold", 0.015))
for (dy, dz, r) in ((0.0, 1.05, 0.36), (-0.36, 0.8, 0.27), (0.36, 0.8, 0.27), (-0.2, 1.3, 0.2), (0.2, 1.3, 0.2)):
    crown = add(kit.lathe("EmblemCrown", [(0.0, 0.0), (r, 0.0), (r * 0.92, 0.035), (0.0, 0.06)], 24, "Gold", (EM[0] + 0.06, dy, EM[2] + dz)))
    kit.turn(crown, (0, math.radians(-90), 0), (EM[0] + 0.06, dy, EM[2] + dz))
for lean in (-52, 52):
    kit.turn(add(kit.box("EmblemRoot", (EM[0], -0.03, EM[2] - 0.02), (EM[0] + 0.05, 0.03, EM[2] + 0.4), "Gold", 0.01)), (math.radians(lean), 0, 0), (EM[0], 0.0, EM[2] + 0.38))

# ------------------------------------------------------------------ roof: tiled lower roof with flared eaves, drum, spire, corner turrets
ROOF0 = BEAM + 1.3


def tiled_roof(name, hx, hy, top_hx, top_hy, z0, height, courses, mat="Copper"):
    """A hipped roof laid in overlapping courses; the slope is shallow at the eaves and steepens: flared eaves."""
    for c in range(courses):
        t0, t1 = c / courses, (c + 1) / courses
        za, zb = z0 + height * t0 ** 1.55, z0 + height * t1 ** 1.55
        ax, ay = hx + (top_hx - hx) * t0, hy + (top_hy - hy) * t0
        bx, by = hx + (top_hx - hx) * t1, hy + (top_hy - hy) * t1
        bm = kit.bmesh.new()
        lip = 0.07
        lower = [bm.verts.new((sx * (ax + lip), sy * (ay + lip), za - 0.05)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        upper = [bm.verts.new((sx * bx, sy * by, zb)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        under = [bm.verts.new((sx * ax, sy * ay, za - 0.05)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for i in range(4):
            j = (i + 1) % 4
            bm.faces.new((lower[i], lower[j], upper[j], upper[i]))
            bm.faces.new((under[j], under[i], lower[i], lower[j]))
        bm.faces.new(upper)
        add(kit.obj_from_bmesh(f"{name}{c}", bm, mat))
    # ridges down the four hips
    for sx in (-1, 1):
        for sy in (-1, 1):
            pts = []
            for c in range(courses + 1):
                t = c / courses
                pts.append((sx * (hx + (top_hx - hx) * t), sy * (hy + (top_hy - hy) * t), z0 + height * t ** 1.55 + 0.03))
            for a, b in zip(pts, pts[1:]):
                seg = add(kit.box(name + "Hip", (-0.07, -0.07, 0.0), (0.07, 0.07, 1.0), "Gold"))
                d = kit.Vector(b) - kit.Vector(a)
                seg.scale = (1, 1, d.length)
                seg.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
                seg.location = a
            add(kit.lathe(name + "EaveBud", [(0.0, -0.1), (0.08, -0.04), (0.11, 0.08), (0.06, 0.22), (0.0, 0.3)], 12, "Gold", pts[0]))


tiled_roof("RoofLow", EX + 0.55, EY + 0.55, 2.2, 3.2, ROOF0, 2.3, 9)
DRUM0 = ROOF0 + 2.3
add(kit.box("DrumBase", (-2.3, -3.3, DRUM0 - 0.05), (2.3, 3.3, DRUM0 + 0.25), "StoneTrim", 0.04))
add(kit.prism("Drum", 8, 2.05, 0.25, 2.6, "Stone", (0, 0, DRUM0), turn=math.pi / 8, bev=0.03))
for k in range(8):
    a = k * math.pi / 4
    face = (math.cos(a) * 1.9, math.sin(a) * 1.9, DRUM0 + 0.55)
    win = kit.arch_panel("DrumGlass", 0.3, 0.9, 0.5, 0.06, "Glass", (0, 0, 0), "x")
    frame = kit.arch_frame("DrumFrame", 0.3, 0.9, 0.5, 0.1, 0.12, "StoneTrim", (-0.03, 0, 0), "x", 0.012)
    for o in (win, frame):
        o.rotation_euler = (0, 0, a + math.pi)
        o.location = face
        add(o)
    post = (math.cos(a + math.pi / 8) * 2.07, math.sin(a + math.pi / 8) * 2.07, DRUM0 + 0.25)
    add(kit.lathe("DrumPost", [(0.0, 0.0), (0.13, 0.0), (0.13, 0.12), (0.1, 0.16), (0.09, 2.1), (0.13, 2.2), (0.13, 2.35), (0.0, 2.35)], 12, "StoneTrim", post))
add(kit.prism("DrumCornice", 8, 2.35, 2.6, 2.82, "StoneTrim", (0, 0, DRUM0), turn=math.pi / 8, bev=0.04))
tiled_roof("RoofMid", 2.25, 2.25, 1.15, 1.15, DRUM0 + 2.82, 1.5, 6)
SPIRE0 = DRUM0 + 2.82 + 1.5
# the spire: a swelling bud shape with raised ribs, a collar, then the finial
add(kit.lathe("SpireCollar", [(0.0, 0.0), (1.25, 0.0), (1.3, 0.1), (1.18, 0.22), (1.05, 0.26), (0.0, 0.26)], 32, "StoneTrim", (0, 0, SPIRE0)))
spire = [(1.02, 0.26)]
for k in range(1, 25):
    t = k / 24
    spire.append((1.02 * (1 - t) ** 0.62 * (1 + 0.35 * math.sin(math.pi * t) * (1 - t)) + 0.08 * (1 - t), 0.26 + 5.4 * t))
add(kit.lathe("Spire", spire, 48, "Copper", (0, 0, SPIRE0), flute=(12, -0.05, 0.3, 5.5)))
FIN0 = SPIRE0 + 5.66
add(kit.lathe("Finial", [(0.0, 0.0), (0.12, 0.0), (0.2, 0.08), (0.12, 0.18), (0.07, 0.3), (0.16, 0.42), (0.26, 0.6), (0.24, 0.8), (0.13, 1.0), (0.06, 1.18), (0.1, 1.3), (0.04, 1.5), (0.0, 1.75)], 24, "Gold", (0, 0, FIN0)))
add(kit.leaf_ring("FinialLeaves", 6, 0.1, 0.55, 0.3, 0.2, 1.0, "Gold", (0, 0, FIN0 + 0.2)))

# corner turrets rising from the cornice
for sx in (-1, 1):
    for sy in (-1, 1):
        at = (sx * (EX - 0.25), sy * (EY - 0.25), ROOF0 - 0.05)
        add(kit.prism("TurretBase", 8, 0.62, 0.0, 0.3, "StoneTrim", at, bev=0.03))
        add(kit.prism("Turret", 8, 0.46, 0.3, 2.9, "Stone", at, bev=0.025))
        for k in range(8):
            a = k * math.pi / 4 + math.pi / 8
            slit = kit.arch_panel("TurretSlit", 0.07, 0.55, 0.18, 0.04, "Glass", (0, 0, 0), "x")
            slit.rotation_euler = (0, 0, a + math.pi)
            slit.location = (at[0] + math.cos(a) * 0.435, at[1] + math.sin(a) * 0.435, at[2] + 1.6)
            add(slit)
        add(kit.prism("TurretCornice", 8, 0.62, 2.9, 3.08, "StoneTrim", at, bev=0.03))
        cone = [(0.66, 3.05)] + [(0.66 * (1 - k / 10) ** 0.75 + 0.03, 3.05 + 2.3 * (k / 10)) for k in range(1, 11)]
        add(kit.lathe("TurretRoof", cone, 24, "Copper", at, flute=(8, -0.03, 3.1, 5.2)))
        add(kit.lathe("TurretFinial", [(0.0, 0.0), (0.05, 0.0), (0.1, 0.1), (0.13, 0.22), (0.07, 0.38), (0.03, 0.5), (0.0, 0.62)], 12, "Gold", (at[0], at[1], at[2] + 5.3)))

# ------------------------------------------------------------------ finish
os.makedirs(os.path.dirname(OUT), exist_ok=True)
temple, tris = kit.finish("SM_GrandTemple", parts)
dims = temple.dimensions
print(f"GRAND_TEMPLE {tris} triangles, {dims.x:.1f} x {dims.y:.1f} x {dims.z:.1f} m, slots {[m.name for m in temple.data.materials]}")
kit.export_fbx(temple, OUT)
print("exported", OUT)
