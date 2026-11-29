"""NAGARA - Grand Temple (PLACEHOLDER name), world 1 place 5, on ridge 3's crest: ONE big Hindu temple the player walks through.

Owner, 2026-11-29: "one big temple where the player can walk" (the other places are the ruins that lead to dungeons), with moss and
leafy vines on the buildings. Nagara style after Kandariya Mahadeva (Khajuraho) - research: Docs/Research/2026-11-29-*. Mostly
standing, weathered and overgrown; no deity figures (niches hold lotus discs, the sanctum an empty lotus pedestal).
Route: a 36-step stair (lions at its foot) to a walled terrace and gateway; a 3 m moulded plinth (khura, kumbha, kalasha, recess,
kapota, pattika) with its own steps; an open porch of four tall pillars under a carved arch; a 7 m doorway standing open in a
carved frame (the place's gold band) into a pillared hall with balcony windows and a hanging ceiling; a passage into the sanctum.
Roofs rise like a mountain range: porch roof, hall roof, then the curved shikhara with storey discs, a cascade of smaller towers
and a front gable (sukanasa), about 32 m above the floor.
Model space: metres, entrance faces -X, z = 0 is the temple floor (plinth top) at the great doorway; the stair foot is z = -12.
Headless: Tools/Blender/run_poi.ps1 -Build build_poi_temple.py -Check SM_POI_GrandTemple -Render SM_POI_GrandTemple
"""
import importlib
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
STAIR_W, MAIN_STEPS, FLIGHT, LANDING = 8.0, 36, 12, 1.6
TERRACE = ((-10.0, -17.0), (34.5, 17.0))
ENCL_X, ENCL_Y, ENCL_H, ENCL_T, GATE_HALF = -8.5, 16.5, 3.8, 1.0, 3.0
PORCH, HALL, TRANSEPT, SANCTUM = (0.0, 5.5, -5.0, 5.0), (5.5, 19.5, -8.5, 8.5), (9.5, 15.5, -10.5, 10.5), (19.5, 32.5, -7.5, 7.5)
WALL_T, HALL_H, SANCTUM_H = 2.0, 8.5, 9.0
DOOR_HW, DOOR_H = 2.0, 7.0                # the great doorway (open)
PASSAGE_HW, PASSAGE_H = 1.5, 5.0          # hall back wall opening into the passage
SANCTUM_DOOR_HW, SANCTUM_DOOR_H = 1.3, 4.6
PILLAR_W = 0.9
SANCTUM_C = (25.5, 0.0)


def bump(t, at, width):
    return math.exp(-((t - at) / width) ** 2)


def enclosure(m):
    """A low enclosure round the terrace, crumbling in places; the front wall stops at the gateway piers."""
    ok = lambda x, y: ENCL_X + 1.2 < x < TERRACE[1][0] - 1.5 and GATE_HALF + 0.8 < abs(y) < ENCL_Y - 0.8 and not (
        -7.0 < x < 33.5 and abs(y) < 11.5)
    pier_out = GATE_HALF + 2.2
    c = dict(fall_z=TERRACE_Z, fall_ok=ok, fall_reach=(0.3, 2.0), vines=0.9, moss=0.35)
    wall(m, (ENCL_X, -ENCL_Y), (ENCL_X, -pier_out), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.45 * bump(t, 0.3, 0.12),
         fall_side=-1, **c)
    wall(m, (ENCL_X, pier_out), (ENCL_X, ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.5 * bump(t, 0.7, 0.1),
         fall_side=-1, **c)
    wall(m, (ENCL_X, -ENCL_Y), (TERRACE[1][0] - 0.5, -ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.6 * bump(t, 0.55, 0.08),
         fall_side=1, **c)
    wall(m, (ENCL_X, ENCL_Y), (TERRACE[1][0] - 0.5, ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.35 * bump(t, 0.3, 0.1),
         fall_side=-1, **c)
    wall(m, (TERRACE[1][0] - 0.5, -ENCL_Y), (TERRACE[1][0] - 0.5, ENCL_Y), TERRACE_Z, ENCL_H, ENCL_T,
         broken=lambda t: 1.0 - 0.5 * bump(t, 0.62, 0.12), fall_side=1, **c)
    for sd in (-1, 1):                     # the gateway: block piers, lintel, stepped crest
        yc = sd * (GATE_HALF + 1.1)
        wall(m, (ENCL_X - 1.2, yc), (ENCL_X + 1.2, yc), TERRACE_Z, 6.2, 2.2, missing=0.0, fall_ok=lambda x, y: False,
             vines=1.4, vine_len=(1.5, 4.5), moss=0.45)
    z = TERRACE_Z
    m.block((ENCL_X, 0.0, z + 6.65), (2.4, 2 * GATE_HALF + 4.6, 0.9), 0.0, "StoneTrim", chamfer=0.05, chips=2)
    m.block((ENCL_X, 0.0, z + 7.5), (2.0, 2 * GATE_HALF + 2.6, 0.8), 0.0, "Stone", chamfer=0.05, chips=2)
    m.block((ENCL_X, 0.0, z + 8.25), (1.6, 2 * GATE_HALF - 0.2, 0.7), 0.0, "StoneTrim", chamfer=0.05, chips=2)
    m.hull_box((ENCL_X, 0.0, z + 7.5), (2.4, 2 * GATE_HALF + 4.6, 2.6))


def door_frame(m, x0, hw, h, bands=4, gold=True, face=-1):
    """Stepped carved bands round a doorway on the wall face at x0 (face -1: the face looking toward -X); the outer band stands
    proudest. gold: the place's one gold band across the lintel."""
    yaw = 0.0 if face < 0 else math.pi
    for k in range(bands):
        width, proud = 0.3, 0.05 + 0.05 * k
        inner, outer = hw + 0.3 * k, hw + 0.3 * k + width
        top_in, top_out = h + 0.3 * k, h + 0.3 * k + width
        for sd in (-1, 1):
            m.slab([(sd * inner, 0.0), (sd * outer, 0.0), (sd * outer, top_out), (sd * inner, top_in)], proud + 0.3, (x0, 0.0, 0.0), yaw,
                   "StoneTrim", d0=-proud)
        m.slab([(-inner, top_in), (inner, top_in), (outer, top_out), (-outer, top_out)], proud + 0.3, (x0, 0.0, 0.0), yaw, "StoneTrim",
               d0=-proud)
    if gold:
        m.slab([(-hw - 0.6, h + 0.36), (hw + 0.6, h + 0.36), (hw + 0.6, h + 0.5), (-hw - 0.6, h + 0.5)], 0.03, (x0, 0.0, 0.0), yaw,
               "Gold", d0=-(0.06 + 0.05 * bands))


def niche(m, centre, yaw):
    """An empty wall niche on a projecting face: two pilasters, a lintel with a small crown, a lotus disc (no figure).
    centre = the face point at the niche's middle; yaw turns the -X-facing niche to face outward."""
    o = Vector(centre)
    for sd in (-1, 1):
        m.slab([(sd * 0.75, -1.4), (sd * 1.0, -1.4), (sd * 1.0, 1.3), (sd * 0.75, 1.3)], 0.45, o, yaw, "StoneTrim", d0=-0.2)
    m.slab([(-1.1, 1.3), (1.1, 1.3), (1.1, 1.62), (-1.1, 1.62)], 0.5, o, yaw, "StoneTrim", d0=-0.25)
    m.slab([(-0.9, 1.62), (0.9, 1.62), (0.0, 2.3)], 0.35, o, yaw, "StoneTrim", d0=-0.15)
    m.slab([(-1.1, -1.4), (1.1, -1.4), (1.1, -1.65), (-1.1, -1.65)], 0.5, o, yaw, "StoneTrim", d0=-0.25)
    ring = [(math.cos(i * math.pi / 8) * 0.5 * (1.0 if i % 2 == 0 else 0.68), 0.1 + math.sin(i * math.pi / 8) * 0.5 *
             (1.0 if i % 2 == 0 else 0.68)) for i in range(16)]
    m.slab(ring, 0.12, o, yaw, "StoneTrim", d0=-0.08)


def porch(m):
    xs, ys = (1.3, 4.5), (-2.75, 2.75)
    caps = ["bracket", "pot", "pot", "bracket"]
    k = 0
    for x in xs:
        for y in ys:
            pillar(m, (x, y, 0.0), 7.6, caps[k], width=PILLAR_W)
            k += 1
    for y in ys:
        m.block((3.0, y, 7.9), (5.4, 0.7, 0.6), 0.0, "StoneTrim", chamfer=0.03, chips=1)
    for x in xs:
        m.block((x, 0.0, 7.9), (0.7, 8.4, 0.6), 0.0, "StoneTrim", chamfer=0.03, chips=1)
    m.block((2.95, 0.0, 8.4), (5.5, 9.0, 0.4), 0.0, "Stone", chamfer=0.03, chips=1)
    pendant_ceiling(m, (2.9, 0.0), 7.6, 1.5, rings=3)
    phamsana(m, (2.95, 0.0), 2.9, 4.5, 8.6, 4, tier_h=0.55, step=0.45)
    m.hull_box((2.95, 0.0, 8.1), (5.6, 9.0, 1.0))
    # the carved arch (torana) between the front pillars, springing from their shafts
    gate_arch(m, (xs[0] - 0.25, 0.0, 0.0), 0.0, 2.25, 4.8, 1.7, 0.5, ring=0.4, jambs=False)
    pillar_vine(m, (xs[1], ys[0], 0.0), 5.5, PILLAR_W)
    pillar_vine(m, (xs[0], ys[1], 0.0), 4.0, PILLAR_W)


def hall(m):
    x0, x1, hy = HALL[0], HALL[1], HALL[3]
    ix0, ix1, ihy = x0 + WALL_T, x1 - WALL_T, hy - WALL_T
    clear = lambda x, y, z: not (x < x0 + 0.5 and abs(y) < DOOR_HW + 1.4 and z < DOOR_H + 1.4)
    door = lambda u, z: abs(u - hy) < DOOR_HW + 0.02 and z < DOOR_H + 0.02
    wall(m, (x0 + 1.0, -hy), (x0 + 1.0, hy), 0.0, HALL_H, WALL_T, holes=[door], hull=False, core=False, missing=0.0,
         vines=0.5, vine_len=(1.5, 5.0), vine_ok=clear, moss=0.3)
    passage = lambda u, z: abs(u - hy) < PASSAGE_HW + 0.02 and z < PASSAGE_H + 0.02
    wall(m, (x1 - 1.0, -hy), (x1 - 1.0, hy), 0.0, HALL_H, WALL_T, holes=[passage], hull=False, core=False, missing=0.0,
         vines=0.4, vine_len=(1.5, 4.0), vine_ok=lambda x, y, z: x > x1 - 0.5, moss=0.3)
    balcony = lambda u, z: 2.5 < u < 7.5 and 1.0 < z < 6.0
    for sd in (-1, 1):
        wall(m, (ix0, sd * (hy - 1.0)), (ix1, sd * (hy - 1.0)), 0.0, HALL_H, WALL_T, holes=[balcony], hull=False, core=False,
             missing=0.0, vines=0.6, vine_len=(1.5, 5.5), moss=0.35)
        # balcony window (kakshasana): sloping seat back, two dwarf pillars, an eave
        m.block((12.5, sd * (hy + 0.22), 1.45), (5.0, 0.18, 0.95), 0.0, "StoneTrim", chips=1, tilt=(-0.45 * sd, 0.0))
        for x in (11.2, 13.8):
            pillar(m, (x, sd * (hy - 1.0), 1.0), 5.0, "bracket2", width=0.5)
        m.block((12.5, sd * (hy + 0.55), 6.25), (6.2, 1.2, 0.14), 0.0, "StoneTrim", chips=1, tilt=(-0.3 * sd, 0.0))
        # collision round the opening
        m.hull_box(((ix0 + 10.0) / 2, sd * (hy - 1.0), HALL_H / 2), (10.0 - ix0, WALL_T, HALL_H))
        m.hull_box(((15.0 + ix1) / 2, sd * (hy - 1.0), HALL_H / 2), (ix1 - 15.0, WALL_T, HALL_H))
        m.hull_box((12.5, sd * (hy - 1.0), 0.5), (5.0, WALL_T, 1.0))
        m.hull_box((12.5, sd * (hy - 1.0), (6.0 + HALL_H) / 2), (5.0, WALL_T, HALL_H - 6.0))
    for xw, hw, h in ((x0 + 1.0, DOOR_HW, DOOR_H), (x1 - 1.0, PASSAGE_HW, PASSAGE_H)):
        for sd in (-1, 1):
            m.hull_box((xw, sd * (hy + hw) / 2, HALL_H / 2), (WALL_T, hy - hw, HALL_H))
        m.hull_box((xw, 0.0, (h + HALL_H) / 2), (WALL_T, 2 * hw, HALL_H - h))
    door_frame(m, x0, DOOR_HW, DOOR_H, bands=4, gold=True)
    door_frame(m, ix1, PASSAGE_HW, PASSAGE_H, bands=3, gold=False)
    for sd in (-1, 1):                    # the great door's bronze leaves, standing open against the inside of the front wall
        m.block((ix0 + 0.12, sd * (DOOR_HW + 1.0), DOOR_H / 2), (0.2, 2.0, DOOR_H - 0.05), 0.0, "Door", chamfer=0.01, chips=0, jitter=0.0)
        m.hull_box((ix0 + 0.12, sd * (DOOR_HW + 1.0), DOOR_H / 2), (0.2, 2.0, DOOR_H))
    caps = ["bracket", "cushion", "pot", "bracket2", "pot", "cushion"]
    k = 0
    for x in (9.5, 12.5, 15.5):
        for y in (-2.9, 2.9):
            pillar(m, (x, y, 0.0), 8.0, caps[k], width=PILLAR_W)
            k += 1
    pillar_vine(m, (15.5, 2.9, 0.0), 3.0, PILLAR_W)
    # ceiling and roof
    for xa in (ix0, ix0 + 3.4, ix0 + 6.6):
        m.block((xa + 1.7, 0.0, 8.25), (3.38, 2 * ihy, 0.5), 0.0, "Stone", chamfer=0.03, chips=1)
    pendant_ceiling(m, (12.5, 0.0), 8.0, 3.0, rings=6)
    m.hull_box(((ix0 + ix1) / 2, 0.0, 8.25), (ix1 - ix0, 2 * ihy, 0.5))
    band_ring(m, (x0, x1, -hy, hy), HALL_H - 0.5, 0.5, 0.45, "StoneTrim", 0.05)
    phamsana(m, (12.5, 0.0), 7.6, 9.1, HALL_H, 9, tier_h=0.6, step=0.6)


def sanctum(m):
    x0, x1 = HALL[1], SANCTUM[1] - 1.0
    hy = 6.0
    door = lambda u, z: abs(u - hy) < SANCTUM_DOOR_HW + 0.02 and z < SANCTUM_DOOR_H + 0.02
    wall(m, (x0 + 1.0, -hy), (x0 + 1.0, hy), 0.0, SANCTUM_H, WALL_T, holes=[door], hull=False, core=False, missing=0.0)
    for sd in (-1, 1):
        m.hull_box((x0 + 1.0, sd * (hy + SANCTUM_DOOR_HW) / 2, SANCTUM_H / 2), (WALL_T, hy - SANCTUM_DOOR_HW, SANCTUM_H))
        wall(m, (x0 + WALL_T, sd * (hy - 1.0)), (x1, sd * (hy - 1.0)), 0.0, SANCTUM_H, WALL_T, missing=0.0, vines=0.7,
             vine_len=(2.0, 6.5), moss=0.35)
    m.hull_box((x0 + 1.0, 0.0, (SANCTUM_DOOR_H + SANCTUM_H) / 2), (WALL_T, 2 * SANCTUM_DOOR_HW, SANCTUM_H - SANCTUM_DOOR_H))
    wall(m, (x1 - 1.0, -hy), (x1 - 1.0, hy), 0.0, SANCTUM_H, WALL_T, missing=0.0, vines=0.7, vine_len=(2.0, 6.5), moss=0.35)
    # projecting central bays (bhadra) with empty niches, on the back and both sides
    cx, cy = SANCTUM_C
    wall(m, (x1 + 0.5, -2.1), (x1 + 0.5, 2.1), 0.0, SANCTUM_H, 1.0, missing=0.0, vines=0.5, vine_len=(1.5, 4.0))
    niche(m, (x1 + 1.0, 0.0, 4.2), math.pi)
    for sd in (-1, 1):
        wall(m, (cx - 2.1, sd * (hy + 0.5)), (cx + 2.1, sd * (hy + 0.5)), 0.0, SANCTUM_H, 1.0, missing=0.0, vines=0.5,
             vine_len=(1.5, 4.0))
        niche(m, (cx, sd * (hy + 1.0), 4.2), -sd * math.pi / 2)
    # wall registers and the cornice under the tower
    rect = (x0, x1, -hy, hy)
    for z in (3.0, 6.2):
        band_ring(m, rect, z, 0.32, 0.22, "StoneTrim", 0.04)
    band_ring(m, rect, SANCTUM_H, 0.6, 0.6, "StoneTrim", 0.06)
    # inside: ceiling with a hanging lotus, an empty lotus pedestal
    m.block((cx, 0.0, SANCTUM_H - 0.2), (x1 - x0 - 2 * WALL_T + 0.2, 2 * (hy - WALL_T) + 0.2, 0.4), 0.0, "Stone", chamfer=0.0, chips=0)
    pendant_ceiling(m, (cx, 0.0), SANCTUM_H - 0.4, 2.6, rings=5)
    m.lathe((cx, 0.0, 0.0), [(1.3, 0.0), (1.3, 0.28), (1.0, 0.38), (0.82, 0.72), (1.08, 0.92), (1.12, 1.02), (0.0, 1.02)], 32,
            "StoneTrim")
    m.hull_box((cx, 0.0, 0.5), (2.6, 2.6, 1.0))
    door_frame(m, x0 + WALL_T, SANCTUM_DOOR_HW, SANCTUM_DOOR_H, bands=2, gold=False, face=1)   # on the inner face
    shikhara(m, (cx, 0.0, SANCTUM_H + 0.6), 6.2, 19.0, 17, minis=(0.0, math.pi / 2, -math.pi / 2), vines=12, bhumi=3,
             cascade=True, sukanasa=math.pi)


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
        lamp_pillar(m, (-4.5, sd * 6.0, TERRACE_Z))
    # porch: one big bell under the hanging ceiling; hall: two bells inside the great door (mouths 3.4 m up)
    bell(m, (2.9, 0.0, 7.05), 2.6, r=0.42)
    for sd in (-1, 1):
        bell(m, (8.4, sd * 1.5, 8.0), 4.6, r=0.26)
    # hall: four standing lamps, the floor lotus under the hanging ceiling, leaves and small rubble at the wall feet
    for x in (8.8, 16.3):
        for sd in (-1, 1):
            brass_lamp(m, (x, sd * 4.6, 0.0), 1.6)
    floor_lotus(m, (12.5, 0.0), 0.0)
    floor_leaves(m, [(7.8, -6.2), (8.9, -6.15), (10.0, -6.25), (10.6, -6.0)])
    floor_leaves(m, [(17.2, 6.2), (16.1, 6.25), (15.3, 6.1)])
    floor_leaves(m, [(17.2, -6.1), (17.1, -5.0), (17.25, -4.2)])
    floor_leaves(m, [(9.2, 2.4), (9.9, 2.2), (10.3, 2.5)])
    rubble(m, (17.0, -5.6), 0.7, 6, 0.0, size=(0.1, 0.3))
    rubble(m, (8.2, 5.8), 0.6, 5, 0.0, size=(0.1, 0.28))
    # sanctum: cold clay lamps round the empty pedestal (a gap where the walk arrives), offerings, two lamps, a fallen pot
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
        brass_lamp(m, (22.8, sd * 3.1, 0.0), 1.4)
    brass_lamp(m, (28.4, -3.1, 0.0), 1.4)
    incense_stand(m, (cx + 2.1, 0.6, 0.0))
    pot(m, (cx + 2.6, -2.4, 0.0), lying=0.7)
    floor_leaves(m, [(22.0, 3.7), (22.9, 3.8), (23.6, 3.6)])


def build():
    poi_kit.reset_scene()
    m = Model(NAME, seed=31)
    platform(m, TERRACE[0], TERRACE[1], TERRACE_Z - 2.0, TERRACE_Z, keep=[(TERRACE[0][0], -6.0, -4.6, 4.6)], vines=0.15,
             vine_ok=lambda x, y, z: not (x < TERRACE[0][0] + 1.0 and abs(y) < STAIR_W / 2 + 1.2))
    toe = TERRACE[0][0] - (MAIN_STEPS * 0.5 + (MAIN_STEPS // FLIGHT - 1) * LANDING)
    main_line, _, _ = stairs(m, (toe, 0.0, GROUND), 0.0, STAIR_W, MAIN_STEPS, landing_every=FLIGHT, landing_len=LANDING, cheek=0.8,
                             vines=0.3, moss=0.3)
    for sd in (-1, 1):
        lion(m, (toe + 0.7, sd * (STAIR_W / 2 + 1.75), GROUND), 0.0, scale=1.05)
    enclosure(m)
    keep = [(PORCH[0], SANCTUM[1], -2.6, 2.6)]
    moulded_plinth(m, (PORCH, HALL, TRANSEPT, SANCTUM), TERRACE_Z, 0.0, keep=keep)
    stairs(m, (-6.0, 0.0, TERRACE_Z), 0.0, 6.0, 12, landing_every=12, cheek=0.7, vines=0.2, moss=0.3)
    porch(m)
    hall(m)
    sanctum(m)
    furnish(m)
    rubble(m, (toe - 1.5, 6.5), 1.5, 7, GROUND)
    rubble(m, (-2.0, -13.0), 2.0, 9, TERRACE_Z)
    rubble(m, (30.0, 13.0), 1.8, 7, TERRACE_Z)
    walk = [-6.0 + 0.15, 0.0, TERRACE_Z + 0.25, SANCTUM_C[0] - 1.6, 0.0, 0.0]   # plinth steps, porch, doorway, hall, passage, sanctum
    m.meta["poi_stairs"] = [main_line, walk]
    m.meta["poi_doors"] = [[PORCH[1], 0.0, 0.0, 2 * DOOR_HW, DOOR_H, WALL_T]]      # the great doorway (open): figure + door camera
    m.meta["poi_footprint"] = [TERRACE[1][0] - toe, 34.0]
    m.meta["poi_roof_line"] = [2.95, 12.5, SANCTUM_C[0]]                           # porch, hall, sanctum: they must rise
    m.meta["poi_preview_ground"] = [[-90.0, -12.3], [toe - 1.0, -12.3], [TERRACE[0][0], TERRACE_Z - 2.05], [TERRACE[1][0] + 0.5,
                                    TERRACE_Z - 2.05], [50.0, -8.0], [90.0, -11.0]]
    m.meta["poi_door_cam"] = [-7.5, -2.2, TERRACE_Z + 1.7, PORCH[1] + 1.0, 0.0, 3.2]
    m.meta["poi_extra_cams"] = {"approach": [toe - 9.0, -7.0, GROUND + 1.6, 6.0, 0.0, 8.0],
                                "hall": [8.2, -1.0, 1.7, 19.5, 0.0, 3.2],
                                "sanctum": [28.9, 3.3, 2.0, 22.0, -0.6, 1.4],
                                "silhouette": [-25.0, -70.0, 4.0, 14.0, 0.0, 12.0]}
    m.meta["poi_preview_lights"] = {"hall": [12.5, 0.0, 5.5, 2500.0], "sanctum": [SANCTUM_C[0], 0.0, 4.5, 900.0],
                                    "porch": [3.0, 0.0, 6.0, 600.0]}
    obj = m.to_object()
    obj.data.calc_loop_triangles()
    print(f"POI_BUILD {NAME} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
    per = {}
    for p in obj.data.polygons:
        name = obj.material_slots[p.material_index].material.name
        per[name] = per.get(name, 0) + 1
    print("POI_BUILD faces per slot " + " ".join(f"{k}={v}" for k, v in sorted(per.items())))
    poi_kit.export_poi(obj)
    return obj


if __name__ == "__main__":
    build()
