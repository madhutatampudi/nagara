"""NAGARA - Grand Temple (PLACEHOLDER name): the great temple that crowns world 1's abandoned walled hill city. Its hall is the
boss arena (the boss is a separate design; this builds the arena only).

History: 2026-11-29 the owner asked for "one big temple where the player can walk", with moss and leafy vines; Nagara style after
Kandariya Mahadeva (research: Docs/Research/2026-11-29-*). 2026-12-01 (hill city plan task 2, design
Docs/Design/2026-12-01-world1-hill-city-temple-design.md section 6): bigger (tower top 40-45 m above the temple floor), the hall
becomes a 25 x 25 m clear arena with pillars only round its edge and 8 m+ headroom, a back door opening on the hall's back wall
(beside the sanctum) to the summit's far side, side porches (balcony wings), more carving bands, more small towers in the
shikhara cascade. The sanctum behind the hall keeps its EMPTY lotus pedestal: no deity, ever.

STAND-IN (owner, 2026-12-01): the final art is regenerated with Meshy under the same name. What is binding is the structure:
height, the arena (clear, level, headroom), the front route, the back door opening, the wings, the sanctum and pedestal, the
sockets, UCX collision (walkable stairs, clear doors) and <= 800k triangles. Statue niches (SM_City_Niche_*) and terrace shrines
(SM_City_Shrine_*) are separate kit pieces (poi_city_kit.py), placed at the SOCKET_Niche_* / SOCKET_Shrine_* sockets.

Route: a 36-step stair (lions at its foot) to a walled terrace and gateway; a 3 m moulded plinth with its own 12 steps; an open
porch of four tall pillars under a carved arch; the 7 m doorway (open, bronze leaves folded back) into the hall; then either the
passage to the sanctum, or the back door (an opening here; Unreal puts a door actor in it that blocks until Open()) onto a back
landing, 12 steps down to the terrace, and a gap in the back enclosure wall with 8 steps down to the summit ground.
Sockets (Unreal static mesh sockets, also written to Downloads/Blender/POI/SM_POI_GrandTemple_sockets.json for Task 4):
SOCKET_HallCentre (arena centre on the floor), SOCKET_BackDoor (back door threshold, wall centre), SOCKET_BossAdd_1..4 (boss
adds, on the arena floor), SOCKET_Niche_1..5 and SOCKET_Shrine_1..3 (kit pieces; their yaw is on the empty).
Model space: metres, entrance faces -X, z = 0 is the temple floor (plinth top); the stair foot is z = -12.
Headless: Tools/Blender/run_poi.ps1 -Build build_poi_temple.py -Check SM_POI_GrandTemple -Render SM_POI_GrandTemple
"""
import importlib
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import nagara_kit  # noqa: E402
import poi_kit  # noqa: E402

importlib.reload(nagara_kit)
importlib.reload(poi_kit)
from mathutils import Vector  # noqa: E402
from poi_kit import (Model, wall, platform, stairs, pillar, rubble, shikhara, lion, pillar_vine, gate_arch,  # noqa: E402
                     phamsana, band_ring, moulded_plinth, pendant_ceiling)

NAME = "SM_POI_GrandTemple"
GROUND, TERRACE_Z = -12.0, -3.0          # m: stair foot; terrace top (the plinth stands on it); temple floor is 0
STAIR_W, MAIN_STEPS, FLIGHT, LANDING = 10.0, 36, 12, 2.0
TERRACE = ((-14.0, -27.0), (68.0, 27.0))
ENCL_X, ENCL_Y, ENCL_H, ENCL_T, GATE_HALF = -12.5, 26.5, 4.2, 1.0, 3.6
PLINTH_STEPS_W = 8.0
# plinth rectangles (x0, x1, y0, y1); they abut, never overlap (each paves its own floor)
PORCH = (0.0, 7.0, -6.5, 6.5)
HALL = (7.0, 41.0, -17.0, 17.0)          # walls 2 m thick: the inside is 30 x 30 m round HALL_C
WINGS = [(19.0, 29.0, 17.0, 21.5), (19.0, 29.0, -21.5, -17.0)]   # side porches: balcony wings open to the hall
SANCTUM = (41.0, 62.5, -9.5, 9.5)
BACKP = (41.0, 45.0, 9.5, 16.0)          # the landing outside the back door
WALL_T = 2.0
HALL_H, CEIL_Z, PILLAR_H = 13.2, 12.6, 12.0
SANCTUM_H, SANCTUM_HY, SANCTUM_X1 = 13.5, 8.0, 61.0
DOOR_HW, DOOR_H = 2.5, 7.0               # the great doorway (open)
PASSAGE_HW, PASSAGE_H = 2.0, 6.0         # hall back wall into the sanctum passage
BACK_Y, BACK_HW, BACK_H = 12.75, 2.0, 6.0  # the back door opening (Unreal door actor goes in it)
WING_OPEN = (20.0, 28.0, 9.0)            # side wall opening into each wing: x0, x1, height
SANCTUM_DOOR_HW, SANCTUM_DOOR_H = 1.6, 5.5
PILLAR_W = 1.1
BIG = dict(course=(0.55, 0.8), length=(1.1, 2.0))   # bigger stones at the bigger scale (also halves the block count)
HALL_C = (24.0, 0.0)
ARENA = 25.0
SANCTUM_C = (51.0, 0.0)
RING_X, RING_Y = (10.1, 37.9), 13.9      # the pillar ring round the arena (pillar bases stay outside the 25 m square)
BACK_STEPS_TOE = (51.0, BACK_Y, TERRACE_Z)
GATE2_X, GATE2_HALF = TERRACE[1][0] - 0.5, 3.2   # back enclosure gap
GATE2_TOE = (TERRACE[1][0] + 4.0, BACK_Y, TERRACE_Z - 2.0)


def bump(t, at, width):
    return math.exp(-((t - at) / width) ** 2)


def walled(m, a, b, h, openings, thick=WALL_T, base=0.0, **kw):
    """A block wall from 2D a to b with rectangular openings [(u0, u1, z0, z1)] (u: metres from a) and its collision: one
    box per solid span, plus the sill and lintel parts round each opening."""
    holes = [lambda u, z, o=o: o[0] - 0.02 < u < o[1] + 0.02 and o[2] - 0.02 < z - base < o[3] + 0.02 for o in openings]
    wall(m, a, b, base, h, thick, holes=holes, hull=False, core=False, missing=0.0, **kw)
    A, B = Vector(a), Vector(b)
    length = (B - A).length
    d = (B - A) / length
    yaw = math.atan2(d.y, d.x)

    def box(u0, u1, z0, z1):
        c = A + d * ((u0 + u1) / 2)
        m.hull_box((c.x, c.y, base + (z0 + z1) / 2), (u1 - u0, thick, z1 - z0), yaw)
    u = 0.0
    for o in sorted(openings):
        if o[0] > u + 0.01:
            box(u, o[0], 0.0, h)
        if o[2] > 0.05:
            box(o[0], o[1], 0.0, o[2])
        if o[3] < h - 0.05:
            box(o[0], o[1], o[3], h)
        u = o[1]
    if u < length - 0.01:
        box(u, length, 0.0, h)


def enclosure(m):
    """A low enclosure round the terrace, crumbling in places: the front gateway (piers, lintel, crest) and a plain gap in the
    back wall at BACK_Y over the 8 steps down to the summit's far side."""
    x1 = TERRACE[1][0] - 0.5
    ok = lambda x, y: ENCL_X + 1.2 < x < x1 - 1.5 and GATE_HALF + 0.8 < abs(y) < ENCL_Y - 0.8 and not (
        -8.0 < x < 64.0 and abs(y) < 23.5) and not (x > 44.0 and 8.0 < y < 18.0)
    pier_out = GATE_HALF + 2.2
    c = dict(fall_z=TERRACE_Z, fall_ok=ok, fall_reach=(0.3, 2.0), vines=0.3, moss=0.3, **BIG)
    wall(m, (ENCL_X, -ENCL_Y), (ENCL_X, -pier_out), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.45 * bump(t, 0.3, 0.12),
         fall_side=-1, **c)
    wall(m, (ENCL_X, pier_out), (ENCL_X, ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.5 * bump(t, 0.7, 0.1),
         fall_side=-1, **c)
    wall(m, (ENCL_X, -ENCL_Y), (x1, -ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.6 * bump(t, 0.55, 0.06),
         fall_side=1, **c)
    wall(m, (ENCL_X, ENCL_Y), (x1, ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.35 * bump(t, 0.3, 0.06),
         fall_side=-1, **c)
    g0, g1 = BACK_Y - GATE2_HALF, BACK_Y + GATE2_HALF
    wall(m, (x1, -ENCL_Y), (x1, g0), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.5 * bump(t, 0.5, 0.1), fall_side=1, **c)
    wall(m, (x1, g1), (x1, ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.3 * bump(t, 0.2, 0.2), fall_side=1, **c)
    for sd in (-1, 1):                     # the front gateway: block piers, lintel, stepped crest
        yc = sd * (GATE_HALF + 1.1)
        wall(m, (ENCL_X - 1.2, yc), (ENCL_X + 1.2, yc), TERRACE_Z, 6.8, 2.2, missing=0.0, fall_ok=lambda x, y: False,
             vines=1.4, vine_len=(1.5, 4.5), moss=0.45)
    z = TERRACE_Z
    m.block((ENCL_X, 0.0, z + 7.25), (2.4, 2 * GATE_HALF + 4.6, 0.9), 0.0, "StoneTrim", chamfer=0.05, chips=2)
    m.block((ENCL_X, 0.0, z + 8.1), (2.0, 2 * GATE_HALF + 2.6, 0.8), 0.0, "Stone", chamfer=0.05, chips=2)
    m.block((ENCL_X, 0.0, z + 8.85), (1.6, 2 * GATE_HALF - 0.2, 0.7), 0.0, "StoneTrim", chamfer=0.05, chips=2)
    m.hull_box((ENCL_X, 0.0, z + 8.1), (2.4, 2 * GATE_HALF + 4.6, 2.6))
    for y in (g0 - 0.8, g1 + 0.8):        # the back gap's two piers
        wall(m, (x1 - 0.9, y), (x1 + 0.9, y), TERRACE_Z, 5.0, 1.6, missing=0.0, fall_ok=lambda x, y: False, vines=0.8, moss=0.4)


def door_frame(m, x0, hw, h, bands=4, gold=True, face=-1, y0=0.0):
    """Stepped carved bands round a doorway centred at y0 on the wall face at x0 (face -1: the face looking toward -X); the
    outer band stands proudest. gold: the place's one gold band across the lintel."""
    yaw = 0.0 if face < 0 else math.pi
    o = (x0, y0, 0.0)
    for k in range(bands):
        width, proud = 0.3, 0.05 + 0.05 * k
        inner, outer = hw + 0.3 * k, hw + 0.3 * k + width
        top_in, top_out = h + 0.3 * k, h + 0.3 * k + width
        for sd in (-1, 1):
            m.slab([(sd * inner, 0.0), (sd * outer, 0.0), (sd * outer, top_out), (sd * inner, top_in)], proud + 0.3, o, yaw,
                   "StoneTrim", d0=-proud)
        m.slab([(-inner, top_in), (inner, top_in), (outer, top_out), (-outer, top_out)], proud + 0.3, o, yaw, "StoneTrim",
               d0=-proud)
    if gold:
        m.slab([(-hw - 0.6, h + 0.36), (hw + 0.6, h + 0.36), (hw + 0.6, h + 0.5), (-hw - 0.6, h + 0.5)], 0.03, o, yaw,
               "Gold", d0=-(0.06 + 0.05 * bands))


def porch(m):
    xs, ys = (1.4, 5.6), (-4.4, 4.4)
    caps = ["bracket", "pot", "pot", "bracket"]
    k = 0
    for x in xs:
        for y in ys:
            pillar(m, (x, y, 0.0), 9.6, caps[k], width=1.0)
            k += 1
    for y in ys:
        m.block((3.5, y, 9.9), (6.6, 0.8, 0.6), 0.0, "StoneTrim", chamfer=0.03, chips=1)
    for x in xs:
        m.block((x, 0.0, 9.9), (0.8, 10.6, 0.6), 0.0, "StoneTrim", chamfer=0.03, chips=1)
    m.block((3.5, 0.0, 10.45), (7.0, 13.0, 0.5), 0.0, "Stone", chamfer=0.03, chips=1)
    pendant_ceiling(m, (3.5, 0.0), 9.6, 2.2, rings=4)
    band_ring(m, (0.0, 7.0, -6.5, 6.5), 10.2, 0.5, 0.3, "StoneTrim", 0.04, skip=(1,))
    phamsana(m, (3.5, 0.0), 3.5, 6.5, 10.7, 5, tier_h=0.6, step=0.5)
    m.hull_box((3.5, 0.0, 10.3), (7.0, 13.0, 1.0))
    # the carved arch (torana) between the front pillars, springing from their shafts
    gate_arch(m, (xs[0] - 0.25, 0.0, 0.0), 0.0, 3.4, 6.2, 2.2, 0.5, ring=0.45, jambs=False)
    pillar_vine(m, (xs[1], ys[0], 0.0), 6.0, 1.0)
    pillar_vine(m, (xs[0], ys[1], 0.0), 4.5, 1.0)


def hall(m):
    """The boss hall: 30 x 30 m inside, a ring of 12 m pillars round a clear 25 x 25 m floor, a coffered ceiling at 12.6 m with
    a hanging lotus (its tip about 10 m up), a stepped hall roof (phamsana) above."""
    x0, x1, hy = HALL[0], HALL[1], HALL[3]
    ix0, ix1, ihy = x0 + WALL_T, x1 - WALL_T, hy - WALL_T
    door_clear = lambda x, y, z: not (x < x0 + 0.5 and abs(y) < DOOR_HW + 1.4 and z < DOOR_H + 1.4)
    walled(m, (x0 + 1.0, -hy), (x0 + 1.0, hy), HALL_H, [(hy - DOOR_HW, hy + DOOR_HW, 0.0, DOOR_H)], vines=0.25,
           vine_len=(1.5, 5.0), vine_ok=door_clear, moss=0.3, **BIG)
    back_ok = lambda x, y, z: x > x1 - 0.5 and not (abs(y - BACK_Y) < BACK_HW + 1.0 and z < BACK_H + 1.0)
    walled(m, (x1 - 1.0, -hy), (x1 - 1.0, hy), HALL_H, [(hy - PASSAGE_HW, hy + PASSAGE_HW, 0.0, PASSAGE_H),
                                                       (hy + BACK_Y - BACK_HW, hy + BACK_Y + BACK_HW, 0.0, BACK_H)],
           vines=0.25, vine_len=(1.5, 4.0), vine_ok=back_ok, moss=0.3, **BIG)
    wx0, wx1, wh = WING_OPEN
    for sd in (-1, 1):
        walled(m, (ix0, sd * (hy - 1.0)), (ix1, sd * (hy - 1.0)), HALL_H, [(wx0 - ix0, wx1 - ix0, 0.0, wh)], vines=0.3,
               vine_len=(1.5, 5.5), moss=0.35, **BIG)
    door_frame(m, x0, DOOR_HW, DOOR_H, bands=5, gold=True)
    door_frame(m, ix1, PASSAGE_HW, PASSAGE_H, bands=3, gold=False)
    door_frame(m, ix1, BACK_HW, BACK_H, bands=3, gold=False, y0=BACK_Y)
    door_frame(m, x1, BACK_HW, BACK_H, bands=3, gold=False, face=1, y0=BACK_Y)
    for sd in (-1, 1):                    # the great door's bronze leaves, standing open against the inside of the front wall
        m.block((ix0 + 0.12, sd * (DOOR_HW + 1.25), DOOR_H / 2), (0.2, 2.5, DOOR_H - 0.05), 0.0, "Door", chamfer=0.01, chips=0,
                jitter=0.0)
        m.hull_box((ix0 + 0.12, sd * (DOOR_HW + 1.25), DOOR_H / 2), (0.2, 2.5, DOOR_H))
    # the pillar ring: only round the edge (the arena floor stays clear); none in front of the doors
    caps = ["bracket", "cushion", "pot", "bracket2"]
    ring = []
    for x in (RING_X[0], 14.5, 19.0, 24.0, 29.0, 33.5, RING_X[1]):
        for sd in (-1, 1):
            ring.append((x, sd * RING_Y))
    for y in (-10.2, -6.5, 6.5, 10.2):
        ring.append((RING_X[0], y))
    for y in (-10.2, -6.5, 6.5):
        ring.append((RING_X[1], y))
    ring = [p for p in ring if not (p[0] == RING_X[1] and p[1] > BACK_Y - BACK_HW - 1.5)]   # the back door's corner stays open
    for k, (x, y) in enumerate(ring):
        pillar(m, (x, y, 0.0), PILLAR_H, caps[k % 4], width=PILLAR_W)
    for x, y in ((14.5, RING_Y), (29.0, -RING_Y), (RING_X[0], -10.2)):
        pillar_vine(m, (x, y, 0.0), 5.0, PILLAR_W)
    # ring beam on the pillar tops, the coffered ceiling, the hanging lotus
    for (ax, ay), (bx, by) in (((RING_X[0], -RING_Y), (RING_X[1], -RING_Y)), ((RING_X[0], RING_Y), (RING_X[1], RING_Y)),
                               ((RING_X[0], -RING_Y), (RING_X[0], RING_Y)), ((RING_X[1], -RING_Y), (RING_X[1], RING_Y))):
        length = math.hypot(bx - ax, by - ay)
        n = max(1, int(length / 3.2))
        for i in range(n):
            t = (i + 0.5) / n
            m.block((ax + (bx - ax) * t, ay + (by - ay) * t, PILLAR_H + 0.3), (length / n - 0.02, 1.0, 0.6),
                    math.atan2(by - ay, bx - ax), "StoneTrim", chamfer=0.03, chips=1)
    strips = 9
    for i in range(strips):
        w = (ix1 - ix0) / strips
        m.block((ix0 + w * (i + 0.5), 0.0, CEIL_Z + 0.3), (w - 0.02, 2 * ihy, 0.6), 0.0, "Stone", chamfer=0.03, chips=1)
    pendant_ceiling(m, HALL_C, CEIL_Z, 9.0, rings=10, step=0.85)
    m.hull_box(((ix0 + ix1) / 2, 0.0, CEIL_Z + 0.3), (ix1 - ix0, 2 * ihy, 0.6))
    # outside: two carved bands and the cornice (all above the openings), then the stepped hall roof
    rect = (x0, x1, -hy, hy)
    band_ring(m, rect, 10.4, 0.35, 0.22, "StoneTrim", 0.04)
    band_ring(m, rect, 11.4, 0.3, 0.16, "Stone", 0.04)
    band_ring(m, rect, HALL_H - 0.6, 0.6, 0.5, "StoneTrim", 0.05)
    phamsana(m, HALL_C, 17.4, 17.4, HALL_H, 12, tier_h=0.85, step=1.05)


def wings(m):
    """The side porches: balcony wings open to the hall through the side wall openings, a sloping seat-back parapet, four
    pillars and a small stepped roof each. The parapet's collision stands 3 m tall (nobody leaves the arena this way)."""
    wx0, wx1, wh = WING_OPEN
    for x0, x1, y0, y1 in WINGS:
        sd = 1 if y0 > 0 else -1
        yo = y1 if sd > 0 else y0                     # outer edge
        yi = sd * 17.0                                # inner edge (the hall's side wall face)
        yc, dy = (yi + yo) / 2, abs(yo - yi)
        for x in (x0 + 0.5, x1 - 0.5):              # end walls
            wall(m, (x, yi), (x, yo), 0.0, wh + 0.6, 1.0, missing=0.0, vines=0.6, vine_len=(1.0, 3.5), moss=0.3)
        yp = yo - sd * 0.4
        wall(m, (x0 + 1.0, yp), (x1 - 1.0, yp), 0.0, 1.0, 0.8, hull=False, missing=0.0, moss=0.5)
        m.block(((x0 + x1) / 2, yp + sd * 0.25, 1.55), (x1 - x0 - 2.0, 0.2, 1.1), 0.0, "StoneTrim", chips=1,
                tilt=(-0.4 * sd, 0.0))
        m.hull_box(((x0 + x1) / 2, yp, 1.5), (x1 - x0 - 2.0, 0.9, 3.0))
        for x in (21.0, 24.0, 27.0):
            pillar(m, (x, yp, 1.0), wh - 1.0, "bracket2", width=0.6)
        m.block(((x0 + x1) / 2, yc, wh + 0.3), (x1 - x0, dy, 0.6), 0.0, "Stone", chamfer=0.03, chips=1)
        m.block(((x0 + x1) / 2, yo + sd * 0.3, wh + 0.1), (x1 - x0 + 0.6, 1.2, 0.18), 0.0, "StoneTrim", chips=1,
                tilt=(-0.3 * sd, 0.0))
        m.hull_box(((x0 + x1) / 2, yc, wh + 0.3), (x1 - x0, dy, 0.6))
        phamsana(m, ((x0 + x1) / 2, yc), (x1 - x0) / 2, dy / 2, wh + 0.6, 4, tier_h=0.55, step=0.4)


def sanctum(m):
    x0, x1, hy = HALL[1], SANCTUM_X1, SANCTUM_HY
    walled(m, (x0 + 1.0, -hy), (x0 + 1.0, hy), SANCTUM_H, [(hy - SANCTUM_DOOR_HW, hy + SANCTUM_DOOR_HW, 0.0, SANCTUM_DOOR_H)], **BIG)
    for sd in (-1, 1):
        wall(m, (x0 + WALL_T, sd * (hy - 1.0)), (x1, sd * (hy - 1.0)), 0.0, SANCTUM_H, WALL_T, missing=0.0, vines=0.35,
             vine_len=(2.0, 6.5), moss=0.35, **BIG)
    wall(m, (x1 - 1.0, -hy), (x1 - 1.0, hy), 0.0, SANCTUM_H, WALL_T, missing=0.0, vines=0.35, vine_len=(2.0, 6.5), moss=0.35, **BIG)
    # projecting central bays (bhadra) on the back and both sides: the statue niches (kit pieces) sit on their faces
    cx, cy = SANCTUM_C
    wall(m, (x1 + 0.5, -2.6), (x1 + 0.5, 2.6), 0.0, SANCTUM_H, 1.0, missing=0.0, vines=0.4, vine_len=(1.5, 4.0))
    for sd in (-1, 1):
        wall(m, (cx - 2.6, sd * (hy + 0.5)), (cx + 2.6, sd * (hy + 0.5)), 0.0, SANCTUM_H, 1.0, missing=0.0, vines=0.4,
             vine_len=(1.5, 4.0))
    # wall registers (carved bands) and the cornice under the tower; the front face stays bare (it is the passage)
    rect = (x0, x1, -hy, hy)
    for z in (3.0, 6.2, 9.4):
        band_ring(m, rect, z, 0.32, 0.22, "StoneTrim", 0.04, skip=(0,))
    band_ring(m, rect, SANCTUM_H, 0.6, 0.6, "StoneTrim", 0.06, skip=(0,))
    # inside: ceiling with a hanging lotus, an EMPTY lotus pedestal (no deity, ever)
    m.block((cx, 0.0, SANCTUM_H - 0.2), (x1 - x0 - 2 * WALL_T + 0.2, 2 * (hy - WALL_T) + 0.2, 0.4), 0.0, "Stone", chamfer=0.0, chips=0)
    pendant_ceiling(m, (cx, 0.0), SANCTUM_H - 0.4, 3.4, rings=6)
    m.lathe((cx, 0.0, 0.0), [(1.3, 0.0), (1.3, 0.28), (1.0, 0.38), (0.82, 0.72), (1.08, 0.92), (1.12, 1.02), (0.0, 1.02)], 32,
            "StoneTrim")
    m.hull_box((cx, 0.0, 0.5), (2.6, 2.6, 1.0))
    door_frame(m, x0 + WALL_T, SANCTUM_DOOR_HW, SANCTUM_DOOR_H, bands=2, gold=False, face=1)   # on the inner face
    # the tower: curved shikhara with storey discs, a cascade of smaller towers (two rings of them) and the front gable
    z0, half, height = SANCTUM_H + 0.6, 7.6, 26.5
    shikhara(m, (cx, 0.0, z0), half, height, 22, minis=(0.0, math.pi / 2, -math.pi / 2), vines=8, bhumi=3, cascade=True,
             sukanasa=math.pi)
    for ang in (0.0, math.pi / 2, -math.pi / 2):   # a third, higher row of small towers climbing the main one
        d = half * 0.36
        shikhara(m, (cx + math.cos(ang) * d, math.sin(ang) * d, z0 + height * 0.44), half * 0.17, height * 0.26, 6, finial=True,
                 hull=False, bhumi=2)
    for ang in (math.pi / 4, -math.pi / 4, 3 * math.pi / 4, -3 * math.pi / 4):   # half-height spirelets between the rows
        d = half * 0.62
        shikhara(m, (cx + math.cos(ang) * d, math.sin(ang) * d, z0 + height * 0.12), half * 0.14, height * 0.2, 5, finial=True,
                 hull=False)


def back_way(m):
    """The back door's landing (on the plinth), 12 steps down to the terrace, and 8 steps down through the back enclosure gap."""
    stairs(m, BACK_STEPS_TOE, math.pi, 2 * BACK_HW, 12, landing_every=12, cheek=0.7, vines=0.2, moss=0.3)
    stairs(m, GATE2_TOE, math.pi, 2 * BACK_HW + 0.5, 8, landing_every=8, cheek=0.6, vines=0.2, moss=0.3)


# ---------------------------------------------------------------- furnishing (owner, 2026-11-30: small items inside the temple)
# Lived-in, not dressed for a ceremony: brass lamps gone dull, cold clay lamps, a fallen pot, leaves blown in. No deity, no
# red (enemies), no emerald (Astras), gold-toned brass stays the only bright accent. Props are walk-through-free except the two
# terrace lamp pillars, which get hulls; nothing sits on the walk lines or below 2.2 m above them.
def diya(m, p, yaw=0.0, slot="StoneTrim"):
    """A small clay oil lamp (about 17 cm) with its pinched wick spout."""
    m.lathe(p, [(0.03, 0.0), (0.075, 0.02), (0.085, 0.045), (0.066, 0.05), (0.0, 0.034)], 8, slot, smooth=False)
    m.block((p[0] + math.cos(yaw) * 0.085, p[1] + math.sin(yaw) * 0.085, p[2] + 0.04), (0.06, 0.035, 0.018), yaw, slot,
            chamfer=0.004, chips=0, jitter=0.0)


def brass_lamp(m, base, h=1.6):
    """A tall standing brass lamp: round foot, knopped stem, an oil bowl with five wick spouts, a bud on top."""
    x, y, z = base
    s = h / 1.6
    prof = [(0.26, 0.0), (0.27, 0.03), (0.2, 0.08), (0.12, 0.16), (0.06, 0.2), (0.05, 0.5), (0.09, 0.53), (0.05, 0.56),
            (0.045, 0.85), (0.085, 0.88), (0.045, 0.91), (0.04, 1.1), (0.1, 1.14), (0.28, 1.22), (0.3, 1.26), (0.24, 1.25),
            (0.05, 1.23), (0.04, 1.36), (0.075, 1.39), (0.04, 1.42), (0.06, 1.5), (0.0, 1.6)]
    m.lathe((x, y, z), [(r * s, zz * s) for r, zz in prof], 20, "Gold")
    for k in range(5):
        a = k * 2 * math.pi / 5
        m.block((x + math.cos(a) * 0.31 * s, y + math.sin(a) * 0.31 * s, z + 1.25 * s), (0.1 * s, 0.04 * s, 0.03 * s), a, "Gold",
                chamfer=0.005, chips=0, jitter=0.0)


def bell(m, top, drop, r=0.3):
    """A brass temple bell on a chain hung from `top`; its mouth is `drop` below the hanging point."""
    x, y, zt = top
    zb = zt - drop
    k = r / 0.3
    m.lathe((x, y, zb), [(r, 0.0), (r * 1.06, 0.03 * k), (r * 0.9, 0.12 * k), (r * 0.74, 0.34 * k), (r * 0.62, 0.5 * k),
                         (r * 0.32, 0.58 * k), (0.06 * k, 0.62 * k), (0.0, 0.64 * k)], 20, "Gold")
    m.lathe((x, y, zb - 0.08 * k), [(0.0, 0.0), (0.05 * k, 0.02), (0.06 * k, 0.07 * k), (0.015, 0.11 * k), (0.012, 0.45 * k),
                                    (0.0, 0.46 * k)], 8, "Gold")
    z = zb + 0.64 * k
    i = 0
    while z < zt - 0.05:
        m.block((x, y, z + 0.055), (0.06, 0.014, 0.11), (i % 2) * math.pi / 2, "Gold", chamfer=0.004, chips=0, jitter=0.0)
        z += 0.09
        i += 1


def pot(m, p, lying=0.0):
    """A brass water pot (kalasha), standing or, with lying = an angle, on its side."""
    from mathutils import Matrix
    prof = [(0.08, 0.0), (0.13, 0.04), (0.17, 0.14), (0.15, 0.24), (0.07, 0.3), (0.06, 0.34), (0.1, 0.37), (0.09, 0.39), (0.0, 0.38)]
    rot = (Matrix.Rotation(lying, 3, "Z") @ Matrix.Rotation(math.pi / 2, 3, "Y")) if lying else None
    base = (p[0], p[1], p[2] + (0.16 if lying else 0.0))
    m.lathe(base, prof, 16, "Gold", rot=rot)


def plate(m, p):
    """A brass offering plate with a raised rim."""
    m.lathe(p, [(0.12, 0.0), (0.2, 0.012), (0.215, 0.032), (0.195, 0.028), (0.0, 0.012)], 20, "Gold", smooth=False)


def incense_stand(m, p):
    m.lathe(p, [(0.12, 0.0), (0.12, 0.03), (0.03, 0.06), (0.025, 0.7), (0.1, 0.72), (0.12, 0.78), (0.0, 0.76)], 12, "Gold")


def lamp_pillar(m, base, h=4.6):
    """A stone lamp pillar (deepa stambha): square base, eight-sided shaft, six shelves of clay lamps, a bud finial."""
    x, y, z = base
    m.block((x, y, z + 0.35), (1.3, 1.3, 0.7), 0.0, "Stone", chips=1)
    m.block((x, y, z + 0.8), (1.0, 1.0, 0.2), 0.0, "StoneTrim", chips=1)
    m.prism((x, y, z + 0.9), 8, 0.32, 0.24, h - 1.4, "Stone", turn=math.pi / 8)
    for i in range(6):
        zr = z + 1.5 + i * (h - 2.4) / 5
        rr = 0.72 - i * 0.07
        m.lathe((x, y, zr), [(0.25, 0.0), (rr, 0.06), (rr, 0.12), (0.25, 0.1)], 16, "StoneTrim", smooth=False)
        n = 10 - i
        for k in range(n):
            a = 2 * math.pi * k / n + i * 0.3
            diya(m, (x + math.cos(a) * (rr - 0.09), y + math.sin(a) * (rr - 0.09), zr + 0.12), a)
    m.lathe((x, y, z + h - 0.5), [(0.3, 0.0), (0.34, 0.08), (0.2, 0.2), (0.12, 0.35), (0.0, 0.5)], 12, "StoneTrim")
    m.hull_box((x, y, z + h / 2), (1.3, 1.3, h))


def floor_lotus(m, c, z, r=2.2):
    """A lotus inlaid flush in the floor (12 mm proud, so walkers never step on it): rings and two rows of petals."""
    for r0, r1 in ((r - 0.12, r), (0.55, 0.68), (0.0, 0.3)):
        m.lathe((c[0], c[1], z), [(r0, 0.0), (r1, 0.0), (r1, 0.012), (r0, 0.012), (r0, 0.0)] if r0 > 0 else
                [(r1, 0.0), (r1, 0.012), (0.0, 0.012)], 48, "StoneTrim", smooth=False)
    for n, rad, size in ((16, 1.45, (0.62, 0.2, 0.012)), (8, 1.0, (0.5, 0.3, 0.012))):
        for k in range(n):
            a = 2 * math.pi * k / n + (math.pi / n if n == 8 else 0.0)
            m.block((c[0] + math.cos(a) * rad, c[1] + math.sin(a) * rad, z + 0.006), size, a, "StoneTrim", chamfer=0.003,
                    chips=0, jitter=0.0)


def floor_leaves(m, pts):
    """Leaves blown in along a wall foot, lying flat."""
    poi_kit.vine(m, [(x, y, 0.025) for x, y in pts], (0.0, 0.0, 1.0), leaves_per_m=34, leaf=(0.12, 0.24), radius=0.006, cluster=18)




def furnish(m):
    cx = SANCTUM_C[0]
    # terrace: two lamp pillars beside the plinth steps
    for sd in (-1, 1):
        lamp_pillar(m, (-4.5, sd * 7.0, TERRACE_Z), 5.2)
    # porch: one big bell under the hanging ceiling; hall: two bells inside the great door (outside the arena square)
    bell(m, (3.5, 0.0, 8.7), 2.6, r=0.45)
    for sd in (-1, 1):
        bell(m, (10.0, sd * 1.8, CEIL_Z), 5.0, r=0.3)
    # hall: standing lamps between the edge pillars, the floor lotus under the hanging ceiling (12 mm proud), leaves and
    # small rubble at the wall feet: everything outside the 25 m arena square except the flush lotus
    for x in (16.75, 31.25):
        for sd in (-1, 1):
            brass_lamp(m, (x, sd * 13.6, 0.0), 1.7)
    floor_lotus(m, HALL_C, 0.0, r=3.0)
    floor_leaves(m, [(11.0, -14.6), (12.4, -14.55), (13.6, -14.7), (14.4, -14.5)])
    floor_leaves(m, [(36.8, 14.6), (35.6, 14.7), (34.6, 14.5)])
    floor_leaves(m, [(38.5, -14.0), (38.4, -12.6), (38.55, -11.4)])
    floor_leaves(m, [(22.0, 19.5), (23.2, 19.8), (24.5, 19.6)])
    rubble(m, (37.2, -14.4), 0.5, 6, 0.0, size=(0.1, 0.3))
    rubble(m, (12.4, 14.5), 0.45, 5, 0.0, size=(0.1, 0.28))
    # sanctum: cold clay lamps round the EMPTY pedestal (a gap where the walk arrives), offerings, lamps, a fallen pot
    n = 24
    for k in range(n):
        a = 2 * math.pi * k / n
        if abs(math.atan2(math.sin(a - math.pi), math.cos(a - math.pi))) < math.radians(38):
            continue
        diya(m, (cx + math.cos(a) * 1.62, math.sin(a) * 1.62, 0.0), a)
    for sd in (-1, 1):
        plate(m, (cx + 1.4, sd * 1.8, 0.0))
        diya(m, (cx + 1.4, sd * 1.8, 0.013), sd * 0.6)
        pot(m, (cx - 1.2, sd * 2.5, 0.0))
        brass_lamp(m, (cx - 5.5, sd * 4.0, 0.0), 1.5)
    brass_lamp(m, (cx + 5.5, -4.0, 0.0), 1.5)
    incense_stand(m, (cx + 2.1, 0.6, 0.0))
    pot(m, (cx + 2.6, -2.4, 0.0), lying=0.7)
    floor_leaves(m, [(45.0, 5.2), (45.9, 5.4), (46.6, 5.1)])


# sockets: positions in model space (metres), yaw turns a kit piece's -X front to face outward. PLACEHOLDER names.
ARENA_ADDS = [(-9.0, -9.0), (-9.0, 9.0), (9.0, -9.0), (9.0, 9.0)]
NICHE_SPOTS = [((PORCH[1] - 0.0, -11.5, 2.8), 0.0), ((PORCH[1] - 0.0, 11.5, 2.8), 0.0),           # hall front, beside the porch
               ((SANCTUM_X1 + 1.0, 0.0, 3.0), math.pi),                                           # sanctum back bay
               ((SANCTUM_C[0], SANCTUM_HY + 1.0, 3.0), -math.pi / 2), ((SANCTUM_C[0], -SANCTUM_HY - 1.0, 3.0), math.pi / 2)]
SHRINE_SPOTS = [((-8.0, -19.0, TERRACE_Z), 0.0), ((-8.0, 19.0, TERRACE_Z), 0.0), ((56.0, -18.5, TERRACE_Z), -math.pi / 2)]


def sockets():
    s = {"SOCKET_HallCentre": ((HALL_C[0], HALL_C[1], 0.0), 0.0),
         "SOCKET_BackDoor": ((HALL[1] - 1.0, BACK_Y, 0.0), 0.0)}
    for i, (dx, dy) in enumerate(ARENA_ADDS):
        s[f"SOCKET_BossAdd_{i + 1}"] = ((HALL_C[0] + dx, HALL_C[1] + dy, 0.0), math.atan2(-dy, -dx))   # facing the centre
    for i, (p, yaw) in enumerate(NICHE_SPOTS):
        s[f"SOCKET_Niche_{i + 1}"] = (p, yaw)
    for i, (p, yaw) in enumerate(SHRINE_SPOTS):
        s[f"SOCKET_Shrine_{i + 1}"] = (p, yaw)
    return s


_last = [0]


def stage(m, label):
    """Print the triangles a build stage added (the main body is held to 800k)."""
    m.bm.faces.ensure_lookup_table()
    tris = sum(len(f.verts) - 2 for f in m.bm.faces)
    print(f"POI_BUILD stage {label} +{tris - _last[0]} tris")
    _last[0] = tris


def build():
    poi_kit.reset_scene()
    _last[0] = 0
    m = Model(NAME, seed=31)
    toe = TERRACE[0][0] - (MAIN_STEPS * 0.5 + (MAIN_STEPS // FLIGHT - 1) * LANDING)
    terrace_keep = [(TERRACE[0][0], -6.0, -STAIR_W / 2 - 0.6, STAIR_W / 2 + 0.6), (44.0, TERRACE[1][0], BACK_Y - 3.0, BACK_Y + 3.0)]
    platform(m, TERRACE[0], TERRACE[1], TERRACE_Z - 2.0, TERRACE_Z, keep=terrace_keep, vines=0.1, pave=(1.8, 2.8),
             vine_ok=lambda x, y, z: not (x < TERRACE[0][0] + 1.0 and abs(y) < STAIR_W / 2 + 1.2) and
             not (x > TERRACE[1][0] - 1.0 and abs(y - BACK_Y) < GATE2_HALF + 1.0))
    stage(m, 'terrace')
    main_line, _, _ = stairs(m, (toe, 0.0, GROUND), 0.0, STAIR_W, MAIN_STEPS, landing_every=FLIGHT, landing_len=LANDING, cheek=0.8,
                             vines=0.25, moss=0.3)
    for sd in (-1, 1):
        lion(m, (toe + 0.7, sd * (STAIR_W / 2 + 1.75), GROUND), 0.0, scale=1.3)
    stage(m, 'main stair')
    enclosure(m)
    stage(m, 'enclosure')
    keep = [(PORCH[0], SANCTUM[1], -2.6, 2.6), (HALL[0] + WALL_T, HALL[1] - WALL_T, -15.0, 15.0), (HALL[1] - 2.0, BACKP[1], 10.5, 15.0)]
    moulded_plinth(m, (PORCH, HALL, WINGS[0], WINGS[1], SANCTUM, BACKP), TERRACE_Z, 0.0, keep=keep, pave=(1.4, 2.2))
    stairs(m, (-6.0, 0.0, TERRACE_Z), 0.0, PLINTH_STEPS_W, 12, landing_every=12, cheek=0.7, vines=0.2, moss=0.3)
    stage(m, 'plinth')
    porch(m)
    stage(m, 'porch')
    hall(m)
    stage(m, 'hall')
    wings(m)
    stage(m, 'wings')
    sanctum(m)
    stage(m, 'sanctum')
    back_way(m)
    furnish(m)
    stage(m, 'furnish')
    pillar(m, (60.0, 21.0, TERRACE_Z), 7.0, "bracket", broken_at=0.4, width=0.9)      # a fallen terrace pillar
    rubble(m, (toe - 1.5, 8.0), 1.8, 7, GROUND)
    rubble(m, (-2.0, -15.0), 2.2, 9, TERRACE_Z)
    rubble(m, (64.0, -20.0), 2.0, 8, TERRACE_Z)
    rubble(m, (34.0, 24.0), 1.8, 6, TERRACE_Z)
    walk = [-6.0 + 0.15, 0.0, TERRACE_Z + 0.25, SANCTUM_C[0] - 1.6, 0.0, 0.0]   # plinth steps, porch, doorway, hall, passage, sanctum
    m.meta["poi_stairs"] = [main_line, walk]
    m.meta["poi_doors"] = [[PORCH[1], 0.0, 0.0, 2 * DOOR_HW, DOOR_H, WALL_T]]      # the great doorway (open): figure + door camera
    # front door, through the arena, out of the back door, down to the terrace and through the back enclosure gap
    gx = TERRACE[1][0]
    m.meta["poi_back_walk"] = [[PORCH[1], 0.0, 0.0], [HALL_C[0], 0.0, 0.0], [HALL[1] - 5.0, BACK_Y, 0.0],
                               [BACKP[1] - 0.2, BACK_Y, 0.0], [BACK_STEPS_TOE[0] + 0.6, BACK_Y, TERRACE_Z],
                               [gx - 1.0, BACK_Y, TERRACE_Z], [GATE2_TOE[0] - 0.25, BACK_Y, TERRACE_Z - 2.0]]
    m.meta["poi_footprint"] = [GATE2_TOE[0] + 1.0 - toe, 2 * ENCL_Y + 1.0]
    m.meta["poi_roof_line"] = [3.5, HALL_C[0], SANCTUM_C[0]]                       # porch, hall, sanctum: they must rise
    m.meta["poi_preview_ground"] = [[-160.0, -12.3], [toe - 1.0, -12.3], [TERRACE[0][0], TERRACE_Z - 2.05],
                                    [GATE2_TOE[0] + 1.0, TERRACE_Z - 2.05], [95.0, -7.0], [160.0, -12.0]]
    m.meta["poi_preview_figures"] = [[HALL_C[0], 0.0, 0.0], [HALL[1] - 3.0, BACK_Y, 0.0], [GATE2_TOE[0] + 2.0, BACK_Y - 1.5,
                                                                                           TERRACE_Z - 2.0]]
    m.meta["poi_door_cam"] = [-9.0, -3.0, TERRACE_Z + 1.7, PORCH[1] + 1.0, 0.0, 3.6]
    m.meta["poi_extra_cams"] = {"hall": [RING_X[0] + 0.3, -RING_Y + 1.0, 3.0, 33.0, 8.0, 3.5],
                                "back": [86.0, 34.0, 4.0, HALL[1], BACK_Y, 1.0],
                                "sanctum": [SANCTUM_C[0] - 6.5, 4.5, 2.0, SANCTUM_C[0], -0.6, 1.4],
                                "silhouette": [-40.0, -110.0, 4.0, 20.0, 0.0, 16.0]}
    m.meta["poi_preview_lights"] = {"hall": [HALL_C[0], 0.0, 8.0, 9000.0], "hall2": [HALL_C[0] + 8.0, 8.0, 6.0, 3000.0],
                                    "sanctum": [SANCTUM_C[0], 0.0, 6.0, 1500.0], "porch": [3.5, 0.0, 7.0, 900.0]}
    obj = m.to_object()
    obj.data.calc_loop_triangles()
    print(f"POI_BUILD {NAME} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
    per = {}
    for p in obj.data.polygons:
        name = obj.material_slots[p.material_index].material.name
        per[name] = per.get(name, 0) + 1
    print("POI_BUILD faces per slot " + " ".join(f"{k}={v}" for k, v in sorted(per.items())))
    socks = poi_kit.add_sockets(obj, sockets())
    os.makedirs(poi_kit.EXPORT_DIR, exist_ok=True)
    path = os.path.join(poi_kit.EXPORT_DIR, f"{NAME}_sockets.json")
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(socks, fh, indent=1)
    print(f"POI_BUILD sockets {len(socks)} -> {path}")
    poi_kit.export_poi(obj)
    return obj


if __name__ == "__main__":
    build()
