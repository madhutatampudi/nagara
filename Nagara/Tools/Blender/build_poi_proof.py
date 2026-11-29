"""NAGARA - POI kit proof piece (PLACEHOLDER): proves the kit, the checker and the export before the Grand Temple.

A 7 m gate wall of separate blocks with a cusped arch (gold-plated keystone) and a sealed bronze door, standing on a paved
terrace reached by a 10-step stair; two Indian pillars (one broken, its top lying beside it), a broken wall end and rubble.
The wall's front faces -X; the threshold (z = 0) is the terrace top; the ground is 2.5 m below.
Headless: Tools/Blender/run_poi.ps1 -Build build_poi_proof.py -Check SM_POI_Proof -Render SM_POI_Proof
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import nagara_kit  # noqa: E402
import poi_kit  # noqa: E402

importlib.reload(nagara_kit)
importlib.reload(poi_kit)
from nagara_kit import arch_outline  # noqa: E402

NAME = "SM_POI_Proof"
GROUND = -2.5                       # m: the stair's foot, below the terrace (threshold) at 0
HW, SPRING, RISE, RING, RECESS = 1.75, 4.2, 1.4, 0.55, 0.5   # gateway half width, springing, arch rise, ring, door set-back
WALL_X0, WALL_T, WALL_H, WALL_Y = -0.6, 1.2, 7.0, 3.6        # wall front face x, thickness, height, half length


def broken(t):
    """Top height along the wall (0 at -Y, 1 at +Y): whole, then crumbling over its last fifth."""
    return 1.0 if t < 0.8 else max(0.35, 1.0 - (t - 0.8) * 3.2)


def core(m):
    """Rubble core inside the gate wall, notched round the arch, so joints and missing blocks never show daylight."""
    notch = arch_outline(HW + 0.18, SPRING, RISE + 0.18, 24)[1:-1]
    top = []
    for i in range(29):
        u = WALL_Y - 0.05 - i * (2 * WALL_Y - 0.1) / 28
        top.append((u, WALL_H * broken((u + WALL_Y) / (2 * WALL_Y)) - 0.2))
    outline = [(-WALL_Y + 0.05, 0.0), (-(HW + 0.18), 0.0)] + notch + [(HW + 0.18, 0.0), (WALL_Y - 0.05, 0.0)] + top
    m.slab(outline, WALL_T - 0.2, (WALL_X0 + 0.1, 0.0, 0.0), 0.0, "Stone")


def build():
    poi_kit.reset_scene()
    m = poi_kit.Model(NAME, seed=11)
    poi_kit.platform(m, (-3.0, -WALL_Y), (WALL_X0 + WALL_T, WALL_Y), GROUND, 0.0, keep=[(-3.0, WALL_X0 + WALL_T, -HW, HW)])
    line, _, _ = poi_kit.stairs(m, (-8.0, 0.0, GROUND), 0.0, 3.0, 10)
    inside, _ = poi_kit.gate_arch(m, (WALL_X0, 0.0, 0.0), 0.0, HW, SPRING, RISE, WALL_T, ring=RING)
    # fallen blocks land on the terrace in front (+1 = the -X side of this -Y to +Y wall), clear of the door path
    poi_kit.wall(m, (0.0, -WALL_Y), (0.0, WALL_Y), 0.0, WALL_H, WALL_T, holes=[lambda u, z: inside(u - WALL_Y, z)],
                 broken=broken, hull=False, core=False, fall_side=1, fall_reach=(0.3, 1.6),
                 fall_ok=lambda x, y: -2.8 < x < -0.9 and HW + 0.8 < abs(y) < WALL_Y - 0.3)
    core(m)
    poi_kit.door_panel(m, (WALL_X0, 0.0, 0.0), 0.0, HW, SPRING, RISE, RECESS)
    m.hull_box((0.0, -(WALL_Y + HW) / 2, WALL_H / 2), (WALL_T, WALL_Y - HW, WALL_H))
    m.hull_box((0.0, (WALL_Y + HW) / 2, 2.6), (WALL_T, WALL_Y - HW, 5.2))
    m.hull_box((0.0, 0.0, (SPRING + RISE + WALL_H) / 2), (WALL_T, 2 * HW, WALL_H - SPRING - RISE))
    poi_kit.pillar(m, (-2.3, -2.9, 0.0), 4.2, "bracket")
    poi_kit.pillar(m, (-2.3, 2.9, 0.0), 4.2, "cushion", broken_at=0.55, fall_angle=0.15)
    poi_kit.rubble(m, (-1.6, 3.0), 0.6, 6, 0.0)
    poi_kit.rubble(m, (-7.0, 2.6), 1.1, 6, GROUND)
    m.meta["poi_doors"] = [[WALL_X0, 0.0, 0.0, 2 * HW, SPRING, RECESS]]
    m.meta["poi_stairs"] = [line]
    m.meta["poi_footprint"] = [8.6, 7.2]
    obj = m.to_object()
    obj.data.calc_loop_triangles()
    print(f"POI_BUILD {NAME} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
    poi_kit.export_poi(obj)
    return obj


if __name__ == "__main__":
    build()
