"""NAGARA - the raiders' marks at the Raiders' Keep (PLACEHOLDER names), separate meshes that Part B places at the gate:
a spiked timber barricade (half the gate's width), a red cloth banner on a pole, an iron brazier, a weapon rack.
Slots Wood, Iron, Cloth (red is the raiders' colour: enemies, per the art direction). Model space: metres, +Z up, the front
faces -X, the origin on the ground at the footprint centre.
Headless: Tools/Blender/run_poi.ps1 -Build build_poi_raider_props.py -Check SM_POI_Raider_Barricade ... -Render ...
"""
import importlib
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import poi_kit  # noqa: E402

importlib.reload(poi_kit)
from mathutils import Matrix, Vector  # noqa: E402
from poi_kit import Model  # noqa: E402


def axis_rot(d):
    """A rotation taking +Z onto direction d (for lathes laid along d)."""
    d = Vector(d).normalized()
    z = Vector((0.0, 0.0, 1.0))
    if (d - z).length < 1e-6:
        return Matrix.Identity(3)
    if (d + z).length < 1e-6:
        return Matrix.Rotation(math.pi, 3, "X")
    return z.rotation_difference(d).to_matrix()


def log(m, a, b, r, slot="Wood", sharp=(False, False), segments=10):
    """A round timber from a to b (radius r), optionally sharpened at either end."""
    a, b = Vector(a), Vector(b)
    length = (b - a).length
    tip = min(0.3, length * 0.2)
    prof = [((0.0 if sharp[0] else r * 0.9), 0.0), (r, tip if sharp[0] else 0.03), (r * 0.97, length * 0.5),
            (r, length - (tip if sharp[1] else 0.03)), ((0.0 if sharp[1] else r * 0.9), length)]
    m.lathe(a, prof, segments, slot, rot=axis_rot(b - a))


def band(m, at, d, r, slot="Iron"):
    """An iron band round a timber at point `at`, the timber running along d."""
    m.lathe(Vector(at) - Vector(d).normalized() * 0.03, [(r + 0.005, 0.0), (r + 0.025, 0.0), (r + 0.025, 0.06), (r + 0.005, 0.06),
                                                      (r + 0.005, 0.0)], 12, slot, smooth=False, rot=axis_rot(d))


def barricade(name="SM_POI_Raider_Barricade"):
    m = Model(name, seed=71)
    z = 0.55
    log(m, (0.0, -1.5, z), (0.0, 1.5, z), 0.13)
    for y in (-1.2, -0.6, 0.0, 0.6, 1.2):
        for a in (math.radians(45), math.radians(135)):
            d = Vector((math.cos(a), 0.0, math.sin(a)))
            jit = Vector((0.0, m.rng.uniform(-0.05, 0.05), 0.0))
            c = Vector((0.0, y, z)) + jit
            log(m, c - d * 0.85, c + d * 0.85, 0.06, sharp=(True, True), segments=8)
        band(m, (0.0, y, z), (0.0, 1.0, 0.0), 0.13)
    m.hull_box((0.0, 0.0, 0.6), (1.3, 3.1, 1.2))
    return m.to_object()


def banner(name="SM_POI_Raider_Banner"):
    m = Model(name, seed=73)
    log(m, (0.0, 0.0, 0.0), (0.0, 0.0, 4.2), 0.05)
    log(m, (0.0, -0.75, 3.95), (0.0, 0.75, 3.95), 0.035)
    m.lathe((0.0, 0.0, 4.2), [(0.06, 0.0), (0.07, 0.05), (0.0, 0.28)], 8, "Iron")
    for k in range(3):                                   # an iron foot of three splayed legs
        a = k * 2 * math.pi / 3
        m.block((math.cos(a) * 0.22, math.sin(a) * 0.22, 0.12), (0.5, 0.05, 0.05), a, "Iron", chamfer=0.01, chips=0, jitter=0.0,
                tilt=(0.0, 0.35))
    # the cloth: hung from the bar, its bottom torn
    top, length, half = 3.9, 2.3, 0.62
    bottom = []
    n = 9
    for i in range(n + 1):
        u = half - i * 2 * half / n
        bottom.append((u, m.rng.uniform(0.0, 0.42) if 0 < i < n else 0.2))
    outline = [(-half, length), (half, length)] + [(u, v) for u, v in bottom]
    m.slab(outline, 0.02, (0.04, 0.0, top - length), 0.0, "Cloth")
    m.hull_box((0.0, 0.0, 2.1), (0.2, 0.2, 4.2))
    return m.to_object()


def brazier(name="SM_POI_Raider_Brazier"):
    m = Model(name, seed=79)
    m.lathe((0.0, 0.0, 0.8), [(0.18, 0.0), (0.42, 0.18), (0.48, 0.34), (0.44, 0.36), (0.38, 0.22), (0.0, 0.12)], 20, "Iron",
            smooth=False)
    for k in range(3):
        a = k * 2 * math.pi / 3
        top = Vector((math.cos(a) * 0.3, math.sin(a) * 0.3, 0.86))
        foot = Vector((math.cos(a) * 0.5, math.sin(a) * 0.5, 0.0))
        log(m, foot, top, 0.03, slot="Iron", segments=6)
    m.lathe((0.0, 0.0, 0.42), [(0.33, 0.0), (0.36, 0.0), (0.36, 0.04), (0.33, 0.04), (0.33, 0.0)], 18, "Iron", smooth=False)
    for _ in range(9):                                   # charred wood in the bowl
        a = m.rng.uniform(0, 2 * math.pi)
        r = m.rng.uniform(0.0, 0.26)
        m.block((math.cos(a) * r, math.sin(a) * r, 1.02), (m.rng.uniform(0.2, 0.36), 0.08, 0.07), m.rng.uniform(0, math.pi), "Wood",
                chips=1, tilt=(m.rng.uniform(-0.3, 0.3), 0.0))
    m.hull_box((0.0, 0.0, 0.58), (1.0, 1.0, 1.16))
    return m.to_object()


def rack(name="SM_POI_Raider_Rack"):
    m = Model(name, seed=83)
    for y in (-1.05, 1.05):                              # A-frame ends
        for sx in (-1, 1):
            log(m, (sx * 0.4, y, 0.0), (0.0, y, 1.8), 0.05)
    log(m, (0.0, -1.15, 1.72), (0.0, 1.15, 1.72), 0.045)
    log(m, (0.0, -1.1, 0.55), (0.0, 1.1, 0.55), 0.04)
    for k, y in enumerate((-0.75, -0.4, -0.05)):         # spears leaning on the top bar
        foot = Vector((0.35, y + 0.05 * k, 0.0))
        tip = Vector((-0.12, y, 2.15))
        log(m, foot, tip, 0.022, segments=6)
        d = (tip - foot).normalized()
        m.lathe(tip, [(0.03, 0.0), (0.045, 0.06), (0.0, 0.3)], 6, "Iron", rot=axis_rot(d))
    for y in (0.35, 0.6):                                # swords resting point down, hilts on the top bar
        m.block((-0.08, y, 1.0), (0.012, 0.06, 1.05), 0.0, "Iron", chamfer=0.004, chips=0, jitter=0.0, tilt=(0.0, 0.12))
        m.block((-0.16, y, 1.62), (0.04, 0.2, 0.04), 0.0, "Iron", chamfer=0.006, chips=0, jitter=0.0)
        log(m, (-0.17, y, 1.62), (-0.2, y, 1.85), 0.022, segments=6)
    rot = Matrix.Rotation(math.radians(-14), 3, "Y") @ Matrix.Rotation(math.pi / 2, 3, "Y")
    m.lathe((0.3, 0.98, 0.45), [(0.0, 0.0), (0.42, 0.0), (0.44, 0.05), (0.0, 0.07)], 20, "Wood", rot=rot)       # a round shield
    m.lathe((0.3, 0.98, 0.45), [(0.4, 0.0), (0.45, 0.0), (0.45, 0.06), (0.4, 0.06), (0.4, 0.0)], 20, "Iron", smooth=False, rot=rot)
    m.hull_box((0.05, 0.0, 0.95), (0.9, 2.3, 1.9))
    return m.to_object()


def build():
    poi_kit.reset_scene()
    out = []
    for fn in (barricade, banner, brazier, rack):
        obj = fn()
        obj.data.calc_loop_triangles()
        print(f"POI_BUILD {obj.name} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]}")
        poi_kit.export_poi(obj)
        out.append(obj)
    # after export, spread them out so each preview render frames one prop (their hulls stay hidden at the origin)
    for i, obj in enumerate(out):
        obj.location.y += (i - 1.5) * 12.0
    return out


if __name__ == "__main__":
    build()
