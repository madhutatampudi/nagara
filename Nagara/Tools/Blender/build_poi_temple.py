"""NAGARA - Grand Temple (PLACEHOLDER name), world 1 place 5: a future dungeon door on ridge 3's crest, seen from the east valley.

Indian-inspired (Nagara temple): a 48-step processional stair in four flights with landings and lion statues at its foot climbs
12 m to a paved terrace inside a ruined enclosure wall with one central gateway; across the terrace an eight-pillar porch (each
capital different, its roof partly fallen) stands before the sanctum, whose deep-set 7 m sealed door has a carved stepped frame
with the place's one gold band and a small side door; over the intact sanctum rises a curved, tiered shikhara about 28 m tall.
Model space: metres, entrance faces -X, z = 0 is the great door's threshold (terrace top), the stair's foot is at z = -12.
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
from poi_kit import Model, wall, platform, stairs, pillar, door_panel, rubble, shikhara, lion, vine, pillar_vine  # noqa: E402
from mathutils import Vector  # noqa: E402

NAME = "SM_POI_GrandTemple"
GROUND = -12.0                       # m: the stair's foot
STAIR_W, STEPS, FLIGHT = 8.0, 48, 12  # stair width, steps (0.25 m rise each = 12 m), steps per flight
TERRACE = ((0.0, -17.0), (31.0, 17.0))
TERRACE_BOTTOM = -2.0               # the terrace stands this far above its hilltop
ENCL_X, ENCL_Y, ENCL_H, ENCL_T = 3.5, 16.5, 3.8, 1.0   # enclosure wall: front line, side lines, height, thickness
GATE_HALF = 3.0                      # gateway opening half width (6 m) and pier size
DOOR_X, DOOR_HW, DOOR_H, RECESS = 16.0, 2.0, 7.0, 1.6  # sanctum front face, great door half width, height, set-back
SANCTUM = (16.0, 26.5, 5.25)         # sanctum x0, x1, half width
SANCTUM_H, WALL_T = 8.5, 2.0
POSTERN_Y, POSTERN_HW, POSTERN_SPRING, POSTERN_RISE, POSTERN_RECESS = 4.3, 0.6, 2.0, 0.5, 0.45
PORCH_X = (8.5, 12.5)                # the two pillar rows
PORCH_Y = (-5.5, -2.5, 2.5, 5.5)
PILLAR_H, PILLAR_W = 8.0, 0.9


def bump(t, at, width):
    return math.exp(-((t - at) / width) ** 2)


def enclosure(m):
    """Ruined enclosure walls round the terrace; the front wall stops at the gateway piers."""
    inside = lambda x, y: ENCL_X + 1.2 < x < TERRACE[1][0] - 1.5 and GATE_HALF + 0.8 < abs(y) < ENCL_Y - 0.8 and not (
        PORCH_X[0] - 1.5 < x < SANCTUM[1] + 1.0 and abs(y) < 8.0)
    pier_out = GATE_HALF + 2.2
    common = dict(fall_z=0.0, fall_ok=inside, fall_reach=(0.3, 2.2), vines=0.9, moss=0.35)
    wall(m, (ENCL_X, -ENCL_Y), (ENCL_X, -pier_out), 0.0, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.55 * bump(t, 0.25, 0.12),
         fall_side=-1, **common)
    wall(m, (ENCL_X, pier_out), (ENCL_X, ENCL_Y), 0.0, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.7 * bump(t, 0.7, 0.1),
         fall_side=-1, **common)
    wall(m, (ENCL_X, -ENCL_Y), (TERRACE[1][0] - 0.5, -ENCL_Y), 0.0, ENCL_H, ENCL_T,
         broken=lambda t: 1.0 - 0.8 * bump(t, 0.45, 0.09) - 0.3 * bump(t, 0.85, 0.08), fall_side=1, **common)
    wall(m, (ENCL_X, ENCL_Y), (TERRACE[1][0] - 0.5, ENCL_Y), 0.0, ENCL_H, ENCL_T, broken=lambda t: 1.0 - 0.45 * bump(t, 0.3, 0.1),
         fall_side=-1, **common)
    wall(m, (TERRACE[1][0] - 0.5, -ENCL_Y), (TERRACE[1][0] - 0.5, ENCL_Y), 0.0, ENCL_H, ENCL_T,
         broken=lambda t: 1.0 - 0.6 * bump(t, 0.62, 0.12), fall_side=1, **common)


def gateway(m):
    """The central gateway: two block piers, a lintel and a stepped crest, 6 m clear."""
    for sd in (-1, 1):
        yc = sd * (GATE_HALF + 1.1)
        wall(m, (ENCL_X - 1.2, yc), (ENCL_X + 1.2, yc), 0.0, 6.2, 2.2, hull=True, missing=0.0, fall_ok=lambda x, y: False,
             vines=1.6, vine_len=(1.5, 4.5), moss=0.45)
    m.block((ENCL_X, 0.0, 6.65), (2.4, 2 * GATE_HALF + 4.6, 0.9), 0.0, "StoneTrim", chamfer=0.05, chips=2)
    m.block((ENCL_X, 0.0, 7.5), (2.0, 2 * GATE_HALF + 2.6, 0.8), 0.0, "Stone", chamfer=0.05, chips=2)
    m.block((ENCL_X, 0.0, 8.25), (1.6, 2 * GATE_HALF - 0.2, 0.7), 0.0, "StoneTrim", chamfer=0.05, chips=2)
    m.hull_box((ENCL_X, 0.0, 7.5), (2.4, 2 * GATE_HALF + 4.6, 2.6))


def porch(m):
    """Eight pillars, each capital different; beams and roof slabs, the front right corner fallen in."""
    caps = ["bracket", "cushion", "pot", "bracket2", "cushion", "bracket", "bracket2", "pot"]
    k = 0
    for x in PORCH_X:
        for y in PORCH_Y:
            broken = 0.62 if (x, y) == (PORCH_X[0], PORCH_Y[3]) else None
            pillar(m, (x, y, 0.0), PILLAR_H, caps[k], broken_at=broken, width=PILLAR_W, fall_angle=math.pi * 0.62)
            k += 1
    roof_z = PILLAR_H
    for y in PORCH_Y:
        x0 = PORCH_X[0] - 1.2
        if y == PORCH_Y[3]:
            x0 = PORCH_X[1] - 0.6          # this beam lost its front pillar; its front half lies on the floor
            m.block((PORCH_X[0] + 0.6, 6.6, 0.32), (3.4, 0.6, 0.6), 0.25, "StoneTrim", chips=2, tilt=(0.05, 0.08))
        m.block(((x0 + DOOR_X) / 2, y, roof_z + 0.3), (DOOR_X - x0, 0.6, 0.6), 0.0, "StoneTrim", chamfer=0.03, chips=1)
    x = PORCH_X[0] - 1.6
    while x < DOOR_X - 0.1:
        lx = min(1.5, DOOR_X - x)
        for sd in (-1, 1):
            fallen = sd > 0 and x < PORCH_X[1] - 1.0
            if fallen:
                if m.rng.random() < 0.6:
                    m.block((x + lx / 2 + m.rng.uniform(-0.5, 0.5), sd * m.rng.uniform(4.0, 6.4), 0.2), (lx - 0.1, 3.0, 0.32),
                            m.rng.uniform(-0.3, 0.3), "Stone", chips=2, tilt=(m.rng.uniform(-0.25, 0.25), m.rng.uniform(-0.15, 0.15)))
                continue
            m.block((x + lx / 2, sd * 3.6, roof_z + 0.78), (lx - 0.02, 7.2, 0.36), 0.0, "Stone", chamfer=0.03, chips=1)
        x += lx
    for sd in (-1, 1):                                       # sloped eaves (chhajja) along the porch sides
        if sd > 0:
            continue
        m.block(((PORCH_X[0] - 1.6 + DOOR_X) / 2, sd * 7.55, roof_z + 0.62), (DOOR_X - PORCH_X[0] + 1.6, 1.2, 0.14), 0.0, "StoneTrim",
                chamfer=0.02, chips=1, tilt=(sd * 0.35, 0.0))
    m.hull_box(((PORCH_X[0] - 1.6 + DOOR_X) / 2, 0.0, roof_z + 0.6), (DOOR_X - PORCH_X[0] + 1.6, 14.4, 1.2))
    # curtains of ivy hanging from the standing half of the roof: its front edge and its side eave
    front = PORCH_X[0] - 1.6
    for _ in range(16):
        y = m.rng.uniform(-7.0, -0.4)
        drop = m.rng.uniform(1.2, 4.0)
        pts = [Vector((front + 0.4, y, roof_z + 0.98)), Vector((front - 0.04, y, roof_z + 0.94))]
        z = roof_z + 0.94
        while z > roof_z + 0.94 - drop:
            z -= 0.14
            y += m.rng.uniform(-0.04, 0.04)
            pts.append(Vector((front - 0.05, y, z)))
        vine(m, pts, (-1.0, 0.0, 0.0))
    for _ in range(12):
        x = m.rng.uniform(front + 0.4, DOOR_X - 0.4)
        drop = m.rng.uniform(1.0, 3.2)
        pts = [Vector((x, -6.9, roof_z + 0.98)), Vector((x, -8.12, roof_z + 0.52))]
        z = roof_z + 0.52
        while z > roof_z + 0.52 - drop:
            z -= 0.14
            x += m.rng.uniform(-0.04, 0.04)
            pts.append(Vector((x, -8.16, z)))
        vine(m, pts, (0.0, -1.0, 0.0))
    for x, y in ((PORCH_X[0], PORCH_Y[0]), (PORCH_X[1], PORCH_Y[3]), (PORCH_X[1], PORCH_Y[0])):
        pillar_vine(m, (x, y, 0.0), m.rng.uniform(3.5, 6.5), PILLAR_W)


def sanctum(m):
    x0, x1, hw = SANCTUM
    cx = x0 + WALL_T / 2
    door_hole = lambda u, z: abs(u - hw) < DOOR_HW + 0.02 and z < DOOR_H + 0.02
    postern_hole = lambda u, z: abs(u - hw - POSTERN_Y) < POSTERN_HW + 0.03 and z < POSTERN_SPRING + POSTERN_RISE + 0.03
    clear_of_carving = lambda x, y, z: not (abs(y) < DOOR_HW + 1.3 and z < DOOR_H + 1.2) and not (abs(y - POSTERN_Y) < 1.0 and z < 3.3)
    wall(m, (cx, -hw), (cx, hw), 0.0, SANCTUM_H, WALL_T, holes=[door_hole, postern_hole], hull=False, core=False, missing=0.0,
         vines=0.6, vine_len=(1.5, 5.0), vine_ok=clear_of_carving, moss=0.3)
    # core of the front wall, with the two openings notched out
    out = [(-hw + 0.1, 0.0), (-DOOR_HW - 0.2, 0.0), (-DOOR_HW - 0.2, DOOR_H + 0.2), (DOOR_HW + 0.2, DOOR_H + 0.2),
           (DOOR_HW + 0.2, 0.0), (POSTERN_Y - POSTERN_HW - 0.15, 0.0), (POSTERN_Y - POSTERN_HW - 0.15, POSTERN_SPRING + POSTERN_RISE + 0.15),
           (POSTERN_Y + POSTERN_HW + 0.15, POSTERN_SPRING + POSTERN_RISE + 0.15), (POSTERN_Y + POSTERN_HW + 0.15, 0.0),
           (hw - 0.1, 0.0), (hw - 0.1, SANCTUM_H - 0.2), (-hw + 0.1, SANCTUM_H - 0.2)]
    m.slab(out, WALL_T - 0.3, (x0 + 0.15, 0.0, 0.0), 0.0, "Stone")
    for sd in (-1, 1):                     # side walls start behind the front wall, so the side door opens onto its own leaf
        wall(m, (x0 + WALL_T, sd * (hw - WALL_T / 2)), (x1, sd * (hw - WALL_T / 2)), 0.0, SANCTUM_H, WALL_T, missing=0.0,
             vines=0.8, vine_len=(2.0, 6.5), moss=0.35)
    wall(m, (x1 - WALL_T / 2, -hw), (x1 - WALL_T / 2, hw), 0.0, SANCTUM_H, WALL_T, missing=0.0, vines=0.8, vine_len=(2.0, 6.5),
         moss=0.35)
    m.block(((x0 + x1) / 2, 0.0, SANCTUM_H - 0.2), (x1 - x0 - 0.6, 2 * hw - 0.6, 0.4), 0.0, "Stone", chamfer=0.0, chips=0)
    m.block(((x0 + x1) / 2, 0.0, SANCTUM_H + 0.2), (x1 - x0 + 0.5, 2 * hw + 0.5, 0.4), 0.0, "StoneTrim", chamfer=0.04, chips=2)
    for sd in (-1, 1):                     # corner pilasters break the long flat faces
        for xx in (x0 - 0.15, x1 + 0.15):
            for yy in (sd * (hw + 0.15),):
                m.block((xx, yy, SANCTUM_H / 2), (0.7, 0.7, SANCTUM_H), 0.0, "StoneTrim", chamfer=0.04, chips=1)
    m.hull_box(((x0 + x1) / 2 + 0.6, 0.0, SANCTUM_H / 2), (x1 - x0 - 1.2, 2 * hw, SANCTUM_H))
    m.hull_box((x0 + 1.0, -(hw + DOOR_HW + 0.6) / 2 - 0.3, SANCTUM_H / 2), (2.0, hw - DOOR_HW - 0.6, SANCTUM_H))
    m.hull_box((x0 + 1.0, 0.0, (DOOR_H + SANCTUM_H) / 2), (2.0, 2 * DOOR_HW, SANCTUM_H - DOOR_H))
    door_frame(m)
    door_panel(m, (x0, 0.0, 0.0), 0.0, DOOR_HW, DOOR_H, 0.0, RECESS, thickness=0.24, arched=False)
    door_panel(m, (x0, POSTERN_Y, 0.0), 0.0, POSTERN_HW, POSTERN_SPRING, POSTERN_RISE, POSTERN_RECESS, thickness=0.15)
    # the tower over the sanctum, with smaller towers leaning on its sides and back
    shikhara(m, ((x0 + x1) / 2, 0.0, SANCTUM_H + 0.4), hw + 0.1, 17.6, 16, minis=(0.0, math.pi / 2, -math.pi / 2), vines=12)


def door_frame(m):
    """Three stepped carved bands round the great door (the outer one stands proudest), the gold band on the middle lintel."""
    x0 = SANCTUM[0]
    for k, (width, proud) in enumerate(((0.32, 0.06), (0.32, 0.12), (0.34, 0.18))):
        inner = DOOR_HW + 0.32 * k
        outer = inner + width
        top_in = DOOR_H + 0.32 * k
        top_out = top_in + width
        for sd in (-1, 1):
            m.slab([(sd * inner, 0.0), (sd * outer, 0.0), (sd * outer, top_out), (sd * inner, top_in)], proud + 0.3, (x0, 0.0, 0.0), 0.0,
                   "StoneTrim", d0=-proud)
        m.slab([(-inner, top_in), (inner, top_in), (outer, top_out), (-outer, top_out)], proud + 0.3, (x0, 0.0, 0.0), 0.0, "StoneTrim",
               d0=-proud)
    m.slab([(-DOOR_HW - 0.64, DOOR_H + 0.4), (DOOR_HW + 0.64, DOOR_H + 0.4), (DOOR_HW + 0.64, DOOR_H + 0.56),
            (-DOOR_HW - 0.64, DOOR_H + 0.56)], 0.03, (x0, 0.0, 0.0), 0.0, "Gold", d0=-0.15)


def build():
    poi_kit.reset_scene()
    m = Model(NAME, seed=29)
    keep = [(TERRACE[0][0], DOOR_X + 0.6, -2.6, 2.6), (TERRACE[0][0], DOOR_X + 0.6, POSTERN_Y - 0.9, POSTERN_Y + 0.9)]
    platform(m, TERRACE[0], TERRACE[1], TERRACE_BOTTOM, 0.0, keep=keep, vines=0.15,
             vine_ok=lambda x, y, z: not (x < 1.0 and abs(y) < STAIR_W / 2 + 1.2))
    line, _, _ = stairs(m, (-30.0, 0.0, GROUND), 0.0, STAIR_W, STEPS, landing_every=FLIGHT, landing_len=2.0, cheek=0.8,
                        vines=0.3, moss=0.3)
    for sd in (-1, 1):
        lion(m, (-29.3, sd * (STAIR_W / 2 + 1.75), GROUND), 0.0, scale=1.05)
    enclosure(m)
    gateway(m)
    porch(m)
    sanctum(m)
    rubble(m, (-31.5, 6.5), 1.6, 9, GROUND)
    rubble(m, (-30.5, -7.2), 1.2, 6, GROUND)
    rubble(m, (6.5, -11.5), 2.0, 10, 0.0)
    rubble(m, (24.0, 12.0), 2.0, 8, 0.0)
    m.meta["poi_doors"] = [[DOOR_X, 0.0, 0.0, 2 * DOOR_HW, DOOR_H, RECESS],
                           [DOOR_X, POSTERN_Y, 0.0, 2 * POSTERN_HW, POSTERN_SPRING, POSTERN_RECESS]]
    m.meta["poi_stairs"] = [line]
    m.meta["poi_footprint"] = [61.0, 34.0]
    # preview only: the ridge slope the stair climbs in the game (x, z), and a door view down the aisle from the gateway
    m.meta["poi_preview_ground"] = [[-70.0, -12.3], [-31.0, -12.3], [0.0, -2.05], [31.5, -2.05], [45.0, -5.0], [80.0, -9.0]]
    m.meta["poi_door_cam"] = [ENCL_X - 1.0, -1.1, 1.8, DOOR_X + 0.5, 0.0, 3.6]
    m.meta["poi_extra_cams"] = {"approach": [-40.0, -7.0, -10.4, 6.0, 0.0, 7.0]}   # the player's first view, from the stair foot
    obj = m.to_object()
    obj.data.calc_loop_triangles()
    print(f"POI_BUILD {NAME} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
    poi_kit.export_poi(obj)
    return obj


if __name__ == "__main__":
    build()
