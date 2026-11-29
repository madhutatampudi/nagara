"""NAGARA - Raiders' Keep (PLACEHOLDER name), world 1 place 1: a ruined fort gate the raiders hold; its sealed door leads to a
dungeon later. Design: Docs/Design/2026-11-29-world1-dungeon-places-design.md (owner picture 2, in Rajput fort form).

Two battered octagonal bastions about 12 m tall with moulded bases flank a gate block. A cusped arch (gold keystone, a gold-
rimmed medallion each side) opens into a walkable vaulted passage 4 m wide, 5.6 m to the springing and 10 m deep, ending at a
sealed bronze door with iron hinge straps; a half-raised iron portcullis hangs in the vault. Above the gate a half-collapsed
balcony window; broken merlons; a cracked domed pavilion on one bastion; wall stubs that end broken; fallen blocks in front;
moss and vines (owner, gate A). The raiders' timber, banners, braziers and racks are separate prop meshes.
Model space: metres, entrance faces -X, z = 0 is the gate's threshold (the forecourt floor). Names are PLACEHOLDERS.
Headless: Tools/Blender/run_poi.ps1 -Build build_poi_keep.py -Check SM_POI_RaidersKeep -Render SM_POI_RaidersKeep
"""
import importlib
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import poi_kit  # noqa: E402
import poi_fort  # noqa: E402

importlib.reload(poi_kit)
importlib.reload(poi_fort)
from poi_kit import Model, wall, gate_arch, door_panel, rubble, paving  # noqa: E402
from poi_fort import bastion, merlons, medallion, chhatri, jharokha  # noqa: E402

NAME = "SM_POI_RaidersKeep"
HW, SPRING, RISE, RING = 2.0, 5.6, 1.4, 0.7       # gate: half width, springing, arch rise (7 m to the apex), front ring
FRONT_T = 1.2                                     # front wall thickness; its face is the threshold line x = 0
PASS_D, RECESS = 10.2, 9.6                        # passage depth (front face to back wall); sealed door set-back
GB, GATE_H = 5.0, 11.0                            # gate block half width and height
VAULT_Z = SPRING + RISE + 0.55                    # top of the passage rings
BAST_X, BAST_Y, R0, R1, BAST_H = 3.6, 8.4, 4.3, 3.7, 12.0
STUB, STUB_H, STUB_T = 9.0, 8.0, 2.2              # wall stubs either side: length, height, thickness (spec width <= 45 m)


def stub_top(t):
    """Wall stub height along its length (0 at the bastion): whole, then breaking down over its outer half."""
    return 1.0 if t < 0.5 else max(0.25, 1.0 - (t - 0.5) * 1.6)


def gate(m):
    inside, _ = gate_arch(m, (0.0, 0.0, 0.0), 0.0, HW, SPRING, RISE, FRONT_T, ring=RING)
    wall(m, (FRONT_T / 2, -GB), (FRONT_T / 2, GB), 0.0, GATE_H, FRONT_T, holes=[lambda u, z: inside(u - GB, z)], hull=False,
         core=False, missing=0.01, vines=0.35, vine_len=(2.0, 5.0), vine_ok=lambda x, y, z: abs(y) > HW + RING + 0.3, moss=0.3)
    # the vaulted passage: plain pointed rings, their jambs the passage walls
    k = 0
    x = FRONT_T
    while x < PASS_D - 0.1:
        d = min(0.9, PASS_D - x)
        gate_arch(m, (x, 0.0, 0.0), 0.0, HW, SPRING, RISE, d, ring=0.55, voussoirs=9, cusps=1, cusp_depth=0.0, gold_key=False,
                  key_slot="Stone")
        x += d
        k += 1
    for sd in (-1, 1):
        wall(m, (FRONT_T, sd * (HW + 1.65)), (PASS_D, sd * (HW + 1.65)), 0.0, GATE_H, 2.0, missing=0.0)
    m.block(((FRONT_T + PASS_D) / 2, 0.0, (VAULT_Z + GATE_H) / 2), (PASS_D - FRONT_T, 2 * GB, GATE_H - VAULT_Z), 0.0, "Stone",
            chips=1)
    wall(m, (PASS_D + 0.6, -GB), (PASS_D + 0.6, GB), 0.0, GATE_H, 1.2, missing=0.0)
    merlons(m, (0.3, -GB + 0.4), (0.3, GB - 0.4), GATE_H, missing=0.3)
    merlons(m, (PASS_D + 0.9, -GB + 0.4), (PASS_D + 0.9, GB - 0.4), GATE_H, missing=0.4)
    # collision: the front wall beside and above the arch, the vault, the passage walls (from wall()), the back wall (wall())
    for sd in (-1, 1):
        m.hull_box((FRONT_T / 2, sd * (HW + RING + GB) / 2, GATE_H / 2), (FRONT_T, GB - HW - RING, GATE_H))
    m.hull_box((FRONT_T / 2, 0.0, (SPRING + RISE + RING + GATE_H) / 2), (FRONT_T, 2 * (HW + RING), GATE_H - SPRING - RISE - RING))
    m.hull_box(((FRONT_T + PASS_D) / 2, 0.0, (VAULT_Z + GATE_H) / 2), (PASS_D - FRONT_T, 2 * GB, GATE_H - VAULT_Z))
    # the sealed door at the passage's end, iron hinge straps at its edges (clear of the middle, where the door rays look)
    door_panel(m, (0.0, 0.0, 0.0), 0.0, HW, SPRING, RISE, RECESS)
    for sd in (-1, 1):
        m.block((RECESS - 0.03, sd * (HW - 0.12), SPRING / 2), (0.05, 0.16, SPRING - 0.3), 0.0, "Iron", chamfer=0.01, chips=0, jitter=0.0)
        for zz in (0.9, SPRING / 2, SPRING - 0.9):
            m.block((RECESS - 0.05, sd * (HW - 0.1), zz), (0.08, 0.2, 0.14), 0.0, "Iron", chamfer=0.01, chips=0, jitter=0.0)
    # a half-raised iron portcullis hanging in the vault behind the front arch
    for i in range(7):
        y = -1.5 + i * 0.5
        m.block((FRONT_T + 0.25, y, 6.9), (0.07, 0.07, 1.8), 0.0, "Iron", chamfer=0.01, chips=0, jitter=0.0)
        m.block((FRONT_T + 0.25, y, 5.95), (0.09, 0.09, 0.12), 0.0, "Iron", chamfer=0.02, chips=0, jitter=0.0)
    for zz in (6.35, 7.2):
        m.block((FRONT_T + 0.25, 0.0, zz), (0.06, 3.3, 0.08), 0.0, "Iron", chamfer=0.01, chips=0, jitter=0.0)
    # gold-rimmed medallions either side of the arch, iron torch brackets lower down
    for sd in (-1, 1):
        medallion(m, (-0.04, sd * (HW + RING + 1.05), 6.1), 0.55)
        m.block((-0.18, sd * (HW + RING + 0.9), 3.3), (0.36, 0.06, 0.06), 0.0, "Iron", chamfer=0.01, chips=0, jitter=0.0)
        m.lathe((-0.38, sd * (HW + RING + 0.9), 3.3), [(0.05, 0.0), (0.12, 0.1), (0.13, 0.22), (0.11, 0.22), (0.0, 0.12)], 10, "Iron")
    # the half-collapsed balcony window over the gate (its fallen blocks land beside the gate path)
    jharokha(m, (0.0, 0.0, SPRING + RISE + RING + 0.65), width=3.8, depth=1.1, collapsed=0.4,
             fall_ok=lambda x, y: abs(y) > HW + 0.6)


def towers(m):
    for sd in (-1, 1):
        # faces turned into the gate block are buried: leave them out
        bastion(m, (BAST_X, sd * BAST_Y, 0.0), R0, R1, BAST_H, broken=0.35, vines=6,
                skip=lambda a, sd=sd: math.sin(a) * sd < -0.85)
    chhatri(m, (BAST_X, BAST_Y, BAST_H - 0.25), half=1.1, height=2.2, cracked=True)
    for sd in (-1, 1):
        y0 = sd * (BAST_Y + R0 - 0.3)
        y1 = sd * (BAST_Y + R0 - 0.3 + STUB)
        wall(m, (BAST_X, y0), (BAST_X, y1), 0.0, STUB_H, STUB_T, broken=stub_top, fall_side=0, fall_reach=(0.4, 2.0),
             fall_ok=lambda x, y: abs(y) < BAST_Y + R0 + STUB - 0.5, vines=0.35, vine_len=(1.5, 4.5), moss=0.35)
        merlons(m, (BAST_X, y0), (BAST_X, y0 + (y1 - y0) * 0.5), STUB_H, missing=0.35)


def build():
    poi_kit.reset_scene()
    m = Model(NAME, seed=47)
    paving(m, (-7.0, -12.0), (0.0, 12.0), 0.0, keep=[(-7.0, 0.0, -HW - 0.5, HW + 0.5)])
    paving(m, (0.0, -HW), (PASS_D, HW), 0.0, keep=[(0.0, PASS_D, -HW, HW)])
    gate(m)
    towers(m)
    rubble(m, (-3.6, 4.3), 1.6, 8, 0.0)
    rubble(m, (-4.2, -7.5), 2.0, 10, 0.0)
    rubble(m, (-1.8, 10.5), 1.4, 6, 0.0)
    m.meta["poi_doors"] = [[0.0, 0.0, 0.0, 2 * HW, SPRING, RECESS]]
    m.meta["poi_footprint"] = [PASS_D + 1.2 + 7.0, 2 * (BAST_Y + R0 + STUB)]
    m.meta["poi_door_cam"] = [-9.0, -3.2, 1.7, PASS_D, 0.0, 2.6]
    m.meta["poi_extra_cams"] = {"passage": [-1.5, 0.8, 1.7, RECESS, 0.0, 2.6],
                                "bastion": [-14.0, 16.0, 2.0, BAST_X, BAST_Y, 9.0],
                                "silhouette": [-60.0, -22.0, 3.0, BAST_X, 0.0, 7.0]}
    obj = m.to_object()
    obj.data.calc_loop_triangles()
    print(f"POI_BUILD {NAME} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
    per = {}
    for p in obj.data.polygons:
        per[obj.material_slots[p.material_index].material.name] = per.get(obj.material_slots[p.material_index].material.name, 0) + 1
    print("POI_BUILD faces per slot " + " ".join(f"{k}={v}" for k, v in sorted(per.items())))
    poi_kit.export_poi(obj)
    return obj


if __name__ == "__main__":
    build()
