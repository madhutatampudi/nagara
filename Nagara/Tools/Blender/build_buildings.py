"""NAGARA - buildings and the modular kit from the owner's asset sheet, modelled by script.

Buildings (entrance toward -X, origin at the centre of the footprint on the ground):
  SM_GreatHall     the sheet's "Royal Hall". The kingdom has no royal line (approved canon), so the model is named
                   for the existing placeholder "Great Assembly Hall". PLACEHOLDER name, not lore.
  SM_Marketplace   an open market hall with stalls
  SM_Watchtower    a lookout tower
  SM_Bridge        a single pointed-arch stone bridge, running along X
Kit (each piece stands on the ground at its origin; walls and arches run along Y and are seen from -X/+X):
  SM_Kit_Column, SM_Kit_ColumnBroken, SM_Kit_Arch, SM_Kit_ArchBroken, SM_Kit_Wall, SM_Kit_WallBroken,
  SM_Kit_Stairs, SM_Kit_Pavilion, SM_Kit_Banner, SM_Kit_BannerRed

All original designs in the temple's style; none copies a real building, and the only emblem is the stylised tree.

Run inside Blender:  exec(open(r"<this file>").read())
"""
import math
import os
import random
import sys

import bpy

HERE = r"D:\AI\Game\Nagara\Tools\Blender"
if HERE not in sys.path:
    sys.path.append(HERE)
import importlib

import nagara_kit as kit

importlib.reload(kit)
import nagara_arch as arch

importlib.reload(arch)

OUT_DIR = r"D:\AI\Game\Downloads\Blender"
kit.PREVIEW.update({"Cloth": (0.10, 0.36, 0.20), "ClothRed": (0.55, 0.10, 0.08)})
rng = random.Random(7)


# ------------------------------------------------------------------ Great Hall
def great_hall():
    B = []
    HX, HY, FLOOR, WALL = 4.4, 6.0, 0.8, 6.4          # half footprint, floor height, wall height above the floor
    top = FLOOR + WALL
    for i, (inset, z0, z1) in enumerate(((0.0, 0.0, 0.4), (0.35, 0.4, FLOOR))):
        B.append(kit.box(f"Plinth{i}", (-HX + inset, -HY + inset, z0), (HX - inset, HY - inset, z1), "Stone", 0.03))
        B.append(kit.box(f"PlinthLip{i}", (-HX + inset - 0.06, -HY + inset - 0.06, z1 - 0.09), (HX - inset + 0.06, HY - inset + 0.06, z1), "StoneTrim", 0.025))
    X0, X1, WY = -2.6, 3.6, 5.0
    B.append(kit.box("Walls", (X0, -WY, FLOOR), (X1, WY, top), "Stone", 0.02))
    B.append(kit.box("Base", (X0 - 0.1, -WY - 0.1, FLOOR), (X1 + 0.1, WY + 0.1, FLOOR + 0.55), "StoneTrim", 0.04))
    B.append(kit.box("Band", (X0 - 0.06, -WY - 0.06, FLOOR + 4.3), (X1 + 0.06, WY + 0.06, FLOOR + 4.45), "StoneTrim", 0.03))
    # tall windows between buttresses on the long sides and the back
    for s in (-1, 1):
        for k, x in enumerate((-1.55, 0.5, 2.55)):
            arch.window(B, (x, s * WY, FLOOR + 1.2), "y", s, f"Side{s}{k}", half=0.5, spring=2.3, rise=1.0)
        for k, x in enumerate((X0 + 0.1, -0.52, 1.52, X1 - 0.1)):
            arch.buttress(B, x, s * WY, FLOOR, WALL - 0.3, "y", s, f"Butt{s}{k}")
    for k, y in enumerate((-3.2, 0.0, 3.2)):
        arch.window(B, (X1, y, FLOOR + 1.2), "x", 1, f"Back{k}", half=0.5, spring=2.3, rise=1.0)
    for k, y in enumerate((-1.6, 1.6, -4.8, 4.8)):
        arch.buttress(B, X1, y, FLOOR, WALL - 0.3, "x", 1, f"ButtBack{k}")
    for k, y in enumerate((-3.6, 3.6)):
        arch.window(B, (X0, y, FLOOR + 1.2), "x", -1, f"Front{k}", half=0.48, spring=2.0, rise=0.9)
    cornice = arch.entablature(B, (0.5, 0.0), 3.25, 5.15, top - 0.2, "Ent")
    # steep roof with a gilded ridge crest
    arch.tiled_roof(B, "Roof", (0.5, 0.0), 3.7, 5.6, 0.25, 3.4, cornice, 4.6, 12, power=1.25)
    ridge = cornice + 4.6
    B.append(kit.box("Ridge", (0.38, -3.45, ridge - 0.05), (0.62, 3.45, ridge + 0.12), "Gold", 0.03))
    for k in range(13):
        y = -3.3 + k * 0.55
        B.append(kit.lathe("Crest", [(0.0, 0.0), (0.07, 0.0), (0.1, 0.1), (0.05, 0.25), (0.0, 0.34)], 8, "Gold", (0.5, y, ridge + 0.1)))
    # the entrance tower: porch below, a belfry-like lantern above (no bell: an open lookout), a spire
    TX, TH = -3.0, 1.75                                 # tower centre and half width
    B.append(kit.box("Tower", (TX - TH, -TH, FLOOR), (TX + TH, TH, 11.0), "Stone", 0.03))
    for z in (FLOOR + 5.2, 8.6, 10.8):
        B.append(kit.box("TowerBand", (TX - TH - 0.08, -TH - 0.08, z), (TX + TH + 0.08, TH + 0.08, z + 0.2), "StoneTrim", 0.03))
    arch.portal(B, (TX - TH, 0.0, FLOOR), -1, half=0.95, spring=2.5, rise=1.5)
    arch.tree_emblem(B, TX - TH - 0.02, 0.0, FLOOR + 5.7, -1, 0.9)
    for s in (-1, 1):
        arch.window(B, (TX, s * TH, FLOOR + 5.6), "y", s, f"TowerSide{s}", half=0.36, spring=1.3, rise=0.7)
        arch.hanging_lamp(B, TX - TH - 0.5, s * 1.45, FLOOR + 2.4, arm_from=TX - TH)
        for sx in (-1, 1):
            at = (TX + sx * TH, s * TH, 0.0)
            B.append(kit.prism("Pinnacle", 8, 0.3, 11.0, 12.4, "Stone", at, bev=0.02))
            arch.cone_roof(B, at, 0.4, 12.4, 1.5, sides=16, name="PinnacleRoof")
    # open lantern stage: four arches
    for facing, sign, origin in (("x", -1, (TX - TH, 0.0, 9.0)), ("x", 1, (TX + TH, 0.0, 9.0)), ("y", -1, (TX, -TH, 9.0)), ("y", 1, (TX, TH, 9.0))):
        B.append(kit.arch_frame("Lantern", 0.6, 0.8, 0.75, 0.14, sign * 0.14, "StoneTrim", origin, facing, 0.015))
        B.append(kit.arch_panel("LanternDark", 0.6, 0.8, 0.75, sign * 0.04, "Glass", origin, facing))
    arch.tiled_roof(B, "TowerRoof", (TX, 0.0), TH + 0.35, TH + 0.35, 0.9, 0.9, 11.0, 1.0, 4)
    arch.cone_roof(B, (TX, 0.0, 0.0), 1.0, 12.0, 5.2, sides=32, ribs=12, name="Spire")
    arch.steps(B, -HX + 0.4, -1.5, 1.5, FLOOR, 4)
    return B


# ------------------------------------------------------------------ Marketplace
def marketplace():
    B = []
    HX, HY, FLOOR, POST = 4.2, 5.6, 0.4, 3.4
    B.append(kit.box("Floor", (-HX, -HY, 0.0), (HX, HY, FLOOR), "Stone", 0.03))
    B.append(kit.box("FloorLip", (-HX - 0.06, -HY - 0.06, FLOOR - 0.09), (HX + 0.06, HY + 0.06, FLOOR), "StoneTrim", 0.025))
    xs, ys = (-3.5, 0.0, 3.5), (-4.9, -1.65, 1.65, 4.9)
    for i, x in enumerate(xs):
        for j, y in enumerate(ys):
            if i in (0, 2) or j in (0, 3):
                arch.column(B, x, y, FLOOR, POST, radius=0.2, name=f"Post{i}{j}")
    beam = FLOOR + POST
    # pointed arches between the posts on the two long faces
    for x, out in ((-3.5, -1), (3.5, 1)):
        for j in range(3):
            y = (ys[j] + ys[j + 1]) / 2
            half = (ys[j + 1] - ys[j]) / 2 - 0.3
            B.append(kit.arch_frame("Arcade", half, 0.0, 1.0, 0.16, 0.24, "StoneTrim", (x - 0.12, y, beam - 1.0), "x", 0.02))
    B.append(kit.box("Beam", (-3.85, -5.25, beam), (3.85, 5.25, beam + 0.3), "Wood", 0.03))
    arch.dentils(B, (0.0, 0.0), 3.95, 5.35, beam + 0.3, "Bracket")
    arch.tiled_roof(B, "Roof", (0.0, 0.0), 4.9, 6.3, 1.5, 2.6, beam + 0.45, 1.9, 8)
    lantern = beam + 0.45 + 1.9
    B.append(kit.box("LanternWall", (-1.4, -2.5, lantern - 0.05), (1.4, 2.5, lantern + 0.8), "Wood", 0.03))
    for y in (-1.5, 0.0, 1.5):
        for x, out in ((-1.4, -1), (1.4, 1)):
            B.append(kit.arch_panel("LanternLight", 0.3, 0.3, 0.3, out * 0.04, "Lamp", (x, y, lantern + 0.1), "x"))
    arch.tiled_roof(B, "RoofTop", (0.0, 0.0), 1.9, 3.0, 0.15, 1.6, lantern + 0.8, 1.3, 5)
    B.append(kit.lathe("TopFinial", [(0.0, 0.0), (0.08, 0.0), (0.14, 0.12), (0.08, 0.3), (0.03, 0.42), (0.0, 0.55)], 12, "Gold", (0.0, 0.0, lantern + 2.1)))
    # stalls: counters, awnings, crates, barrels, sacks and pots
    for k, (x, y, cloth) in enumerate(((-1.9, -3.3, "ClothRed"), (-1.9, 3.3, "Cloth"), (1.9, -3.3, "Cloth"), (1.9, 3.3, "ClothRed"), (0.0, 0.0, "Cloth"))):
        B.append(kit.box("Counter", (x - 0.9, y - 0.55, FLOOR), (x + 0.9, y + 0.55, FLOOR + 0.85), "Wood", 0.03))
        B.append(kit.box("CounterTop", (x - 1.0, y - 0.65, FLOOR + 0.85), (x + 1.0, y + 0.65, FLOOR + 0.93), "Wood", 0.02))
        for px in (-0.95, 0.95):
            for py in (-0.6, 0.6):
                B.append(kit.box("AwningPost", (x + px - 0.04, y + py - 0.04, FLOOR), (x + px + 0.04, y + py + 0.04, FLOOR + 2.1 + (0.25 if py > 0 else 0.0)), "Wood"))
        awning = kit.box("Awning", (x - 1.15, y - 0.85, -0.02), (x + 1.15, y + 0.85, 0.02), cloth)
        B.append(kit.turn(awning, (math.radians(-9), 0, 0), (x, y, 0.0)))
        awning.location.z += FLOOR + 2.25
        for n in range(3):
            gx = x - 0.6 + n * 0.6
            B.append(kit.lathe("Pot", [(0.0, 0.0), (0.09, 0.0), (0.15, 0.1), (0.16, 0.2), (0.1, 0.3), (0.08, 0.34), (0.1, 0.37), (0.0, 0.37)], 14, "Clay" if n % 2 else "Gold", (gx, y, FLOOR + 0.93)))
        for n in range(2):
            cx, cy = x + (1.35 if k % 2 else -1.35), y - 0.3 + n * 0.62
            if abs(cx) < 3.2 and abs(cy) < 4.6:
                B.append(kit.box("Crate", (cx - 0.28, cy - 0.28, FLOOR), (cx + 0.28, cy + 0.28, FLOOR + 0.56), "Wood", 0.02))
                for edge in (-0.26, 0.26):
                    B.append(kit.box("CrateSlat", (cx - 0.3, cy + edge - 0.03, FLOOR + 0.02), (cx + 0.3, cy + edge + 0.03, FLOOR + 0.58), "Wood"))
    for x, y in ((-2.9, 0.9), (-2.9, -0.9), (2.9, 0.6), (0.9, 4.3), (-0.9, -4.3)):
        B.append(kit.lathe("Barrel", [(0.0, 0.0), (0.26, 0.0), (0.31, 0.2), (0.33, 0.42), (0.31, 0.64), (0.26, 0.84), (0.0, 0.84)], 18, "Wood", (x, y, FLOOR)))
        for z in (0.12, 0.42, 0.72):
            B.append(kit.lathe("Hoop", [(0.325, z - 0.02), (0.34, z - 0.02), (0.34, z + 0.02), (0.325, z + 0.02)], 18, "Gold", (x, y, FLOOR)))
    for y in (-3.3, 0.0, 3.3):
        arch.hanging_lamp(B, 0.0 if y else 1.9, y, beam - 0.9)
    arch.steps(B, -HX + 0.05, -1.6, 1.6, FLOOR, 2, cheeks=False)
    return B


# ------------------------------------------------------------------ Watchtower
def watchtower():
    B = []
    B.append(kit.prism("Base", 4, 3.3, 0.0, 3.2, "Stone", turn=math.pi / 4, bev=0.04, top_radius=2.75))
    B.append(kit.prism("BaseCap", 4, 2.95, 3.2, 3.45, "StoneTrim", turn=math.pi / 4, bev=0.04))
    B.append(kit.prism("Shaft", 8, 1.85, 3.45, 11.2, "Stone", turn=math.pi / 8, bev=0.03, top_radius=1.7))
    for z in (5.6, 8.4):
        B.append(kit.prism("ShaftBand", 8, 1.92, z, z + 0.18, "StoneTrim", turn=math.pi / 8, bev=0.03))
    for level, z in enumerate((4.3, 6.5, 9.2)):
        for k in range(8):
            if (k + level) % 2:
                continue
            a = k * math.pi / 4
            slit = kit.arch_panel("Slit", 0.11, 0.7, 0.22, 0.06, "Glass", (0, 0, 0), "x")
            frame = kit.arch_frame("SlitFrame", 0.11, 0.7, 0.22, 0.08, 0.1, "StoneTrim", (-0.03, 0, 0), "x", 0.01)
            for o in (slit, frame):
                o.rotation_euler = (0, 0, a + math.pi)
                o.location = (math.cos(a) * 1.7, math.sin(a) * 1.7, z)
                B.append(o)
    # corbelled lookout: brackets carry a wider floor, a parapet of leaf-topped posts, an open arcade and a roof
    for k in range(16):
        a = k * math.pi / 8
        B.append(kit.box("Corbel", (-0.1, -0.1, 0.0), (0.1, 0.1, 1.0), "StoneTrim", 0.02))
        c = B[-1]
        c.scale = (1, 1, 0.9)
        c.rotation_euler = (0, math.radians(38), a)
        c.location = (math.cos(a) * 1.72, math.sin(a) * 1.72, 10.45)
    B.append(kit.prism("Gallery", 8, 2.55, 11.2, 11.5, "StoneTrim", turn=math.pi / 8, bev=0.04))
    for k in range(8):
        a = k * math.pi / 4 + math.pi / 8
        at = (math.cos(a) * 2.4, math.sin(a) * 2.4, 11.5)
        arch.column(B, at[0], at[1], 11.5, 2.6, radius=0.14, name=f"GalleryPost{k}")
        mid = k * math.pi / 4 + math.pi / 4
        rail = kit.box("Rail", (-0.07, -0.86, 0.0), (0.07, 0.86, 0.85), "Stone", 0.02)
        rail.rotation_euler = (0, 0, mid)
        rail.location = (math.cos(mid) * 2.22, math.sin(mid) * 2.22, 11.5)
        B.append(rail)
        cap = kit.box("RailCap", (-0.1, -0.9, 0.85), (0.1, 0.9, 0.95), "StoneTrim", 0.02)
        cap.rotation_euler = (0, 0, mid)
        cap.location = (math.cos(mid) * 2.22, math.sin(mid) * 2.22, 11.5)
        B.append(cap)
    B.append(kit.prism("Core", 8, 1.05, 11.5, 14.1, "Stone", turn=math.pi / 8, bev=0.02))
    B.append(kit.prism("Eave", 8, 2.75, 14.1, 14.32, "StoneTrim", turn=math.pi / 8, bev=0.04))
    arch.cone_roof(B, (0, 0, 0), 2.95, 14.3, 4.2, sides=32, ribs=8, name="Roof")
    arch.hanging_lamp(B, 0.0, 1.6, 13.0)
    arch.hanging_lamp(B, 0.0, -1.6, 13.0)
    # door at the foot, up a few steps
    arch.portal(B, (-2.02, 0.0, 0.75), -1, half=0.6, spring=1.6, rise=0.9)
    arch.steps(B, -2.0, -0.85, 0.85, 0.75, 4, cheeks=False)
    arch.hanging_lamp(B, -2.45, 1.05, 2.3, arm_from=-2.0)
    return B


# ------------------------------------------------------------------ Bridge
def bridge():
    B = []
    SPAN, WIDTH, DECK, THICK, RISE = 4.6, 2.1, 3.0, 0.55, 2.1      # half span, half width, deck height, ring thickness, arch rise
    ring = kit.arch_frame("Ring", SPAN, 0.25, RISE, THICK, WIDTH * 2, "StoneTrim", (0.0, -WIDTH, 0.0), "y", 0.03)
    B.append(ring)
    outline = kit.arch_outline(SPAN + THICK, 0.25, RISE + THICK)
    # fill between the arch and the deck with courses of stone
    slices = 24
    for i in range(slices):
        u0, u1 = -7.2 + i * 14.4 / slices, -7.2 + (i + 1) * 14.4 / slices
        mid = (u0 + u1) / 2
        under = 0.0
        if abs(mid) < SPAN + THICK:
            best = min(outline, key=lambda p: abs(p[0] - mid) if p[1] > 0.2 else 99)
            under = best[1] - 0.05
        if under < DECK - 0.05:
            B.append(kit.box("Fill", (u0, -WIDTH + 0.06, under), (u1, WIDTH - 0.06, DECK), "Stone"))
    B.append(kit.box("Deck", (-7.3, -WIDTH - 0.12, DECK), (7.3, WIDTH + 0.12, DECK + 0.22), "StoneTrim", 0.03))
    for s in (-1, 1):
        B.append(kit.box("Parapet", (-7.3, s * WIDTH - 0.16, DECK + 0.22), (7.3, s * WIDTH + 0.16, DECK + 1.0), "Stone", 0.03))
        B.append(kit.box("ParapetCap", (-7.35, s * WIDTH - 0.22, DECK + 1.0), (7.35, s * WIDTH + 0.22, DECK + 1.12), "StoneTrim", 0.03))
        for k in range(15):
            x = -7.0 + k * 1.0
            B.append(kit.arch_panel("ParapetNiche", 0.22, 0.3, 0.22, s * 0.05, "StoneDark", (x, s * WIDTH + s * 0.13, DECK + 0.32), "y"))
        for x in (-7.1, -3.55, 0.0, 3.55, 7.1):
            B.append(kit.box("Pier", (x - 0.26, s * WIDTH - 0.26, DECK + 0.22), (x + 0.26, s * WIDTH + 0.26, DECK + 1.5), "Stone", 0.03))
            B.append(kit.lathe("PierBud", [(0.0, 0.0), (0.2, 0.0), (0.2, 0.06), (0.12, 0.12), (0.2, 0.26), (0.22, 0.4), (0.14, 0.6), (0.05, 0.72), (0.0, 0.78)], 16, "StoneTrim", (x, s * WIDTH, DECK + 1.5)))
        for x in (-3.55, 3.55):
            B.append(kit.lathe("LampPost", [(0.05, 0.0), (0.05, 1.2), (0.09, 1.25), (0.0, 1.25)], 10, "Gold", (x, s * WIDTH, DECK + 2.2)))
            B.append(kit.prism("LampGlass", 6, 0.13, 0.0, 0.32, "Lamp", (x, s * WIDTH, DECK + 3.45), top_radius=0.15))
            B.append(kit.lathe("LampRoof", [(0.2, 0.0), (0.1, 0.14), (0.03, 0.2), (0.0, 0.3)], 6, "Copper", (x, s * WIDTH, DECK + 3.77), smooth=False))
        # cutwaters: pointed piers standing in the stream at each foot of the arch
        for x in (-SPAN - 0.9, SPAN + 0.9):
            B.append(kit.prism("Cutwater", 3, 1.0, 0.0, 2.3, "Stone", (x, s * (WIDTH + 0.35), 0.0), turn=s * math.pi / 2, bev=0.04, top_radius=0.7))
            B.append(kit.prism("CutwaterCap", 3, 0.75, 2.3, 2.9, "StoneTrim", (x, s * (WIDTH + 0.35), 0.0), turn=s * math.pi / 2, bev=0.03, top_radius=0.05))
    # stairs down at both ends
    for end in (-1, 1):
        for st in range(10):
            z1 = DECK * (10 - st) / 10
            x0, x1 = end * (7.3 + st * 0.32), end * (7.3 + (st + 1) * 0.32)
            arch.sorted_box(B, "EndStep", (x0, -WIDTH, 0.0), (x1, WIDTH, z1), "Stone", 0.02)
    return B


# ------------------------------------------------------------------ the kit
def kit_column():
    B = []
    arch.column(B, 0.0, 0.0, 0.0, 4.6)
    return B


def kit_column_broken():
    B = []
    arch.column(B, 0.0, 0.0, 0.0, 4.6, broken_at=rng.uniform(1.6, 2.4))
    drum = kit.lathe("Drum", [(0.0, 0.0), (0.24, 0.0), (0.235, 0.9), (0.0, 0.9)], 32, "Stone", (0.0, 0.0, 0.0), flute=(16, 0.02, 0.02, 0.88))
    B.append(kit.turn(drum, (math.radians(90), 0, math.radians(35)), (0, 0, 0)))
    drum.location = (0.85, 0.5, 0.23)
    return B


def kit_arch(broken=False):
    B = []
    for y in (-1.5, 1.5):
        arch.column(B, 0.0, y, 0.0, 3.6, name=f"C{y}", broken_at=(1.9 if broken and y > 0 else None))
    if not broken:
        B.append(kit.arch_frame("Arch", 1.28, 0.0, 1.5, 0.34, 0.5, "Stone", (-0.25, 0.0, 3.6), "x", 0.03))
        B.append(kit.arch_frame("ArchTrim", 1.2, 0.0, 1.42, 0.12, 0.6, "StoneTrim", (-0.3, 0.0, 3.6), "x", 0.02))
        B.append(kit.lathe("Key", [(0.0, 0.0), (0.16, 0.0), (0.2, 0.12), (0.1, 0.3), (0.0, 0.38)], 12, "StoneTrim", (0.0, 0.0, 5.42)))
    else:
        # half the arch still springs from the standing column; a fallen block lies by the stump
        B.append(kit.box("Springer", (-0.25, -1.75, 3.6), (0.25, -1.1, 4.3), "Stone", 0.04))
        block = kit.box("Fallen", (-0.25, -0.4, 0.0), (0.25, 0.4, 0.45), "Stone", 0.04)
        B.append(kit.turn(block, (0, math.radians(14), math.radians(40)), (0, 0, 0)))
        block.location = (0.9, 0.7, 0.0)
    return B


def kit_wall(broken=False):
    B = []
    H = 4.2
    if not broken:
        B.append(kit.box("Wall", (-0.3, -2.0, 0.0), (0.3, 2.0, H), "Stone", 0.03))
        B.append(kit.box("Coping", (-0.38, -2.06, H), (0.38, 2.06, H + 0.18), "StoneTrim", 0.03))
        for out in (-1, 1):
            arch.window(B, (out * 0.3, 0.0, 0.95), "x", out, f"W{out}", half=0.5, spring=1.6, rise=0.9)
    else:
        # the wall steps down to rubble at one end, its window opening torn through
        for k, (y0, y1, top) in enumerate(((-2.0, -1.2, 4.2), (-1.2, -0.55, 3.3), (0.55, 1.1, 2.4), (1.1, 1.6, 1.5), (1.6, 2.0, 0.8))):
            B.append(kit.box(f"Wall{k}", (-0.3, y0, 0.0), (0.3, y1, top), "Stone", 0.04))
        B.append(kit.box("Sill", (-0.3, -0.55, 0.0), (0.3, 0.55, 0.95), "Stone", 0.04))
        B.append(kit.box("SillCap", (-0.36, -0.6, 0.95), (0.36, 0.6, 1.07), "StoneTrim", 0.03))
        for k in range(7):
            a, d = rng.uniform(0, 6.28), rng.uniform(0.5, 1.6)
            s = rng.uniform(0.18, 0.42)
            block = kit.box("Rubble", (-s, -s * 0.7, 0.0), (s, s * 0.7, s * 0.9), "Stone", 0.04)
            B.append(kit.turn(block, (math.radians(rng.uniform(-18, 18)), math.radians(rng.uniform(-18, 18)), a), (0, 0, 0)))
            block.location = (math.cos(a) * d * 0.8, 1.0 + math.sin(a) * d * 0.6, 0.0)
    B.append(kit.box("Base", (-0.4, -2.05, 0.0), (0.4, (-0.5 if broken else 2.05), 0.45), "StoneTrim", 0.04))
    for y in ((-2.0,) if broken else (-2.0, 2.0)):
        arch.pilaster(B, 0.0, y, 0.0, H + 0.02, f"P{y}", half=0.36)
    return B


def kit_stairs():
    B = []
    arch.steps(B, 1.2, -1.5, 1.5, 1.6, 8, tread=0.3)
    B.append(kit.box("Landing", (1.2, -2.0, 0.0), (2.6, 2.0, 1.6), "Stone", 0.03))
    B.append(kit.box("LandingLip", (1.15, -2.06, 1.5), (2.66, 2.06, 1.6), "StoneTrim", 0.025))
    for y in (-1.75, 1.75):
        B.append(kit.lathe("Bud", [(0.0, 0.0), (0.16, 0.0), (0.16, 0.25), (0.11, 0.3), (0.2, 0.42), (0.24, 0.6), (0.18, 0.82), (0.07, 0.98), (0.0, 1.05)], 20, "StoneTrim", (-1.1, y, 1.1)))
    return B


def kit_pavilion():
    B = []
    B.append(kit.box("Floor", (-1.9, -1.9, 0.0), (1.9, 1.9, 0.35), "Stone", 0.03))
    B.append(kit.box("FloorLip", (-1.96, -1.96, 0.26), (1.96, 1.96, 0.35), "StoneTrim", 0.025))
    for x in (-1.45, 1.45):
        for y in (-1.45, 1.45):
            arch.column(B, x, y, 0.35, 3.0, radius=0.19, name=f"C{x}{y}")
    for facing, sign, origin in (("x", -1, (-1.45, 0.0, 2.45)), ("x", 1, (1.45, 0.0, 2.45)), ("y", -1, (0.0, -1.45, 2.45)), ("y", 1, (0.0, 1.45, 2.45))):
        B.append(kit.arch_frame("Arch", 1.18, 0.0, 0.85, 0.16, sign * 0.2, "StoneTrim", origin, facing, 0.02))
    B.append(kit.box("Beam", (-1.75, -1.75, 3.35), (1.75, 1.75, 3.6), "Stone", 0.03))
    arch.dentils(B, (0.0, 0.0), 1.82, 1.82, 3.42, "D")
    arch.tiled_roof(B, "Roof", (0.0, 0.0), 2.35, 2.35, 0.5, 0.5, 3.6, 1.5, 6)
    arch.cone_roof(B, (0, 0, 0), 0.5, 5.1, 1.5, sides=16, ribs=8, name="Top")
    B.append(kit.lathe("Seat", [(0.0, 0.35), (0.7, 0.35), (0.72, 0.42), (0.6, 0.5), (0.6, 0.78), (0.72, 0.86), (0.72, 0.95), (0.0, 0.95)], 24, "StoneTrim"))
    arch.hanging_lamp(B, 0.0, 0.0, 2.4)
    return B


def kit_banner(cloth):
    B = []
    B.append(kit.lathe("Foot", [(0.0, 0.0), (0.28, 0.0), (0.28, 0.1), (0.14, 0.2), (0.08, 0.3), (0.0, 0.3)], 16, "StoneTrim"))
    B.append(kit.lathe("Pole", [(0.045, 0.2), (0.04, 5.0), (0.07, 5.05), (0.09, 5.2), (0.04, 5.38), (0.0, 5.5)], 12, "Gold"))
    B.append(kit.box("Yard", (-0.03, -0.75, 4.72), (0.03, 0.75, 4.78), "Gold"))
    # the cloth hangs in soft folds and ends in two tails
    bm = kit.bmesh.new()
    cols, rows = 12, 16
    grid = []
    for r in range(rows + 1):
        t = r / rows
        row = []
        for c in range(cols + 1):
            u = c / cols
            y = -0.68 + 1.36 * u
            tail = 0.45 * abs(u - 0.5) * 2 if t > 0.85 else 0.0
            z = 4.72 - 3.2 * t * (0.86 + 0.14 * (abs(u - 0.5) * 2)) - (tail if t >= 1.0 else 0.0)
            x = 0.06 * math.sin(u * math.pi * 3 + t * 2.0) * t + 0.03 * math.sin(t * 9.0)
            row.append(bm.verts.new((x, y, z)))
        grid.append(row)
    for r in range(rows):
        for c in range(cols):
            bm.faces.new((grid[r][c], grid[r][c + 1], grid[r + 1][c + 1], grid[r + 1][c]))
    obj = kit.obj_from_bmesh("Cloth", bm, cloth, smooth=True)
    solid = obj.modifiers.new("Solid", "SOLIDIFY")
    solid.thickness = 0.012
    B.append(obj)
    for side in (-1, 1):
        arch.tree_emblem(B, side * 0.07, 0.0, 2.75, side, 0.55, f"E{side}")
        B.append(kit.box("Border", (side * 0.065 - 0.005, -0.66, 4.55), (side * 0.065 + 0.005, 0.66, 4.62), "Gold"))
    return B


MODELS = [
    ("SM_GreatHall", great_hall), ("SM_Marketplace", marketplace), ("SM_Watchtower", watchtower), ("SM_Bridge", bridge),
    ("SM_Kit_Column", kit_column), ("SM_Kit_ColumnBroken", kit_column_broken), ("SM_Kit_Arch", kit_arch), ("SM_Kit_ArchBroken", lambda: kit_arch(True)),
    ("SM_Kit_Wall", kit_wall), ("SM_Kit_WallBroken", lambda: kit_wall(True)), ("SM_Kit_Stairs", kit_stairs), ("SM_Kit_Pavilion", kit_pavilion),
    ("SM_Kit_Banner", lambda: kit_banner("Cloth")), ("SM_Kit_BannerRed", lambda: kit_banner("ClothRed")),
]
ONLY = globals().get("ONLY")       # set ONLY = ["SM_Bridge"] before exec to rebuild a few
os.makedirs(OUT_DIR, exist_ok=True)
cursor = 0.0
for name, build in MODELS:
    if ONLY and name not in ONLY:
        continue
    old = bpy.data.objects.get(name)
    if old:
        bpy.data.objects.remove(old, do_unlink=True)
    obj, tris = kit.finish(name, build())
    d = obj.dimensions
    print(f"BUILT {name}: {tris} triangles, {d.x:.1f} x {d.y:.1f} x {d.z:.1f} m, slots {[m.name for m in obj.data.materials]}")
    kit.export_fbx(obj, os.path.join(OUT_DIR, name + ".fbx"))
    # line the models up along Y for viewing; the exported files keep their own origins
    obj.location.y = cursor + d.y / 2
    cursor += d.y + 3.0
