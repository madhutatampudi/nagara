"""NAGARA - the Sacred Tree (PLACEHOLDER name from the owner's asset sheet), modelled by script.

An old, low-branching blossom tree about 14 m tall on a round stone terrace: a thick twisted trunk with buttress
roots, limbs that fork four times, and a broad crown of blossom and leaf sprays. It carries no deity, icon or
script. Nothing glows except the four small lamps on the terrace.

Origin: centre of the terrace, on the ground. Bark has real UVs (1.5 m per repeat); blossom and leaf sprays are
cards mapped to the two clean sprays on the scanned tree_small_02 leaf texture.

Run inside Blender:  exec(open(r"<this file>").read())
"""
import math
import os
import random
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = r"D:\AI\Game\Nagara\Tools\Blender"
if HERE not in sys.path:
    sys.path.append(HERE)
import importlib

import nagara_kit as kit

importlib.reload(kit)

OUT = r"D:\AI\Game\Downloads\Blender\SM_SacredTree.fbx"
rng = random.Random(20261114)
parts = []
TEX = 1.5          # metres of bark per texture repeat
SIDES = 14


def add(obj):
    parts.append(obj)
    return obj


# ------------------------------------------------------------------ wood: tapered, lumpy tubes with UVs
wood = bmesh.new()
uv_layer = wood.loops.layers.uv.new("UVMap")
tips = []          # (position, direction, radius) where sprays grow


def tube(points, radii, lump=0.12, sides=SIDES):
    """A branch through `points` with a radius at each; the surface is ridged and lumpy like old bark."""
    rings, lengths, travelled = [], [], 0.0
    ref = Vector((0.3, 0.9, 0.2)).normalized()
    phase = rng.uniform(0, 6.28)
    for i, p in enumerate(points):
        tangent = (points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]).normalized()
        side = tangent.cross(ref)
        if side.length < 0.1:
            side = tangent.cross(Vector((1, 0, 0)))
        side.normalize()
        up = side.cross(tangent).normalized()
        if i > 0:
            travelled += (p - points[i - 1]).length
        ring = []
        for k in range(sides):
            a = 2 * math.pi * k / sides
            # long ridges that twist slowly up the branch, plus small knots
            ridge = 1.0 + lump * (0.6 * math.sin(3 * a + phase + travelled * 0.7) + 0.4 * math.sin(7 * a - travelled * 1.9 + phase * 2)) + lump * 0.5 * rng.uniform(-1, 1)
            ring.append(wood.verts.new(p + (side * math.cos(a) + up * math.sin(a)) * radii[i] * ridge))
        rings.append(ring)
        lengths.append(travelled)
    repeat_u = max(1, round(2 * math.pi * max(radii) / TEX))
    for i in range(len(rings) - 1):
        for k in range(sides):
            j = (k + 1) % sides
            face = wood.faces.new((rings[i][k], rings[i][j], rings[i + 1][j], rings[i + 1][k]))
            u0, u1 = repeat_u * k / sides, repeat_u * (k + 1) / sides
            for loop, uv in zip(face.loops, ((u0, lengths[i] / TEX), (u1, lengths[i] / TEX), (u1, lengths[i + 1] / TEX), (u0, lengths[i + 1] / TEX))):
                loop[uv_layer].uv = uv
    wood.faces.new(rings[-1])
    return rings


def grow(start, direction, length, radius, depth, sag=0.0):
    """One limb: it wanders, tapers, droops a little at the end, and forks."""
    steps = max(4, int(length / 0.45))
    points, radii = [start.copy()], [radius]
    d = direction.normalized()
    p = start.copy()
    end_radius = radius * (0.62 if depth > 0 else 0.2)
    for s in range(1, steps + 1):
        t = s / steps
        wander = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.6, 0.9))) * 0.16
        d = (d + wander + Vector((0, 0, -sag * t))).normalized()
        p = p + d * (length / steps)
        points.append(p.copy())
        radii.append(radius + (end_radius - radius) * t ** 0.8)
    tube(points, radii, lump=0.10 if depth > 1 else 0.07, sides=SIDES if radius > 0.12 else 8)
    if depth <= 1:
        for k in range(1, len(points)):
            if depth == 0 or k > len(points) // 2:
                tips.append((points[k], d, radii[k]))
    if depth == 0:
        return
    forks = 3 if depth >= 3 else rng.choice((2, 3))
    turn = rng.uniform(0, 6.28)
    for f in range(forks):
        a = turn + 2 * math.pi * f / forks + rng.uniform(-0.4, 0.4)
        side = d.cross(Vector((0, 0, 1)))
        if side.length < 0.1:
            side = Vector((1, 0, 0))
        side.normalize()
        other = d.cross(side).normalized()
        spread = rng.uniform(0.55, 0.95)
        nd = (d * 0.75 + (side * math.cos(a) + other * math.sin(a)) * spread + Vector((0, 0, 0.18))).normalized()
        grow(p, nd, length * rng.uniform(0.62, 0.8), end_radius * rng.uniform(0.82, 0.95), depth - 1, sag + 0.05)
    # twigs along the outer half of the limb
    if depth <= 2:
        for k in range(len(points) // 2, len(points), 2):
            nd = (d + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.2, 0.7)))).normalized()
            grow(points[k], nd, length * 0.35, radii[k] * 0.45, 0, 0.1)


# trunk: thick, leaning slightly, twisting; it forks low, as old blossom trees do
TRUNK_H, TRUNK_R = 3.4, 0.78
trunk_points, trunk_radii = [], []
for s in range(13):
    t = s / 12
    lean = Vector((0.35 * math.sin(t * 2.1), 0.28 * math.sin(t * 1.4 + 1.0), 0.0))
    trunk_points.append(Vector((0, 0, 0.75 + TRUNK_H * t)) + lean * t)
    # flares out at the foot and again where the limbs leave
    trunk_radii.append(TRUNK_R * (1.0 + 0.55 * (1 - t) ** 3 + 0.18 * t ** 4))
tube(trunk_points, trunk_radii, lump=0.14, sides=22)
crown_foot = trunk_points[-1]
for f in range(5):
    a = 2 * math.pi * f / 5 + rng.uniform(-0.3, 0.3)
    out = Vector((math.cos(a), math.sin(a), 0.0))
    grow(crown_foot - Vector((0, 0, 0.5)), (out * rng.uniform(0.75, 1.05) + Vector((0, 0, 0.8))).normalized(), rng.uniform(4.2, 5.2), TRUNK_R * rng.uniform(0.42, 0.52), 3)
grow(crown_foot - Vector((0, 0, 0.3)), Vector((0.1, -0.05, 1.0)), 4.6, TRUNK_R * 0.5, 3)
# buttress roots spilling over the terrace
for f in range(7):
    a = 2 * math.pi * f / 7 + rng.uniform(-0.25, 0.25)
    out = Vector((math.cos(a), math.sin(a), 0.0))
    pts, rad = [], []
    reach = rng.uniform(2.2, 3.3)
    for s in range(9):
        t = s / 8
        pts.append(Vector((0, 0, 0.75)) + out * (0.35 + reach * t) + Vector((0, 0, 1.25 * (1 - t) ** 2.2 - 0.12 * t)) + out.cross(Vector((0, 0, 1))) * 0.35 * math.sin(t * 3.0 + f))
        rad.append(0.42 * (1 - t) ** 1.2 + 0.06)
    tube(pts, rad, lump=0.16, sides=12)
bmesh.ops.recalc_face_normals(wood, faces=wood.faces)
add(kit.obj_from_bmesh("Wood", wood, "Bark", smooth=True))

# ------------------------------------------------------------------ crown: sprays of blossom and leaf on cards


# The part of the scanned leaf texture (Poly Haven tree_small_02 leaves) that holds two clean sprays on their stems;
# the rest of that texture is loose leaves laid out for the scan's own mesh.
U0, U1, V0, V1 = 0.44, 0.82, 0.36, 0.95
UM = (U0 + U1) / 2


def sprays(name, mat, share, size_range, per_tip):
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    for position, direction, radius in tips:
        if rng.random() > share:
            continue
        for _ in range(per_tip):
            size = rng.uniform(*size_range)
            # the spray hangs off the twig, facing mostly outward and up
            normal = (direction + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.3, 1.0)))).normalized()
            a = normal.cross(Vector((0, 0, 1)))
            if a.length < 0.1:
                a = Vector((1, 0, 0))
            a.normalize()
            b = normal.cross(a).normalized()
            spin = rng.uniform(0, 6.28)
            a, b = a * math.cos(spin) + b * math.sin(spin), b * math.cos(spin) - a * math.sin(spin)
            centre = position + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.6, 0.6))) * size * 0.45
            # slightly cupped: a middle fold line keeps the card from reading as a flat plane
            fold = normal * size * 0.12
            a = a * 0.65   # the spray on the texture is taller than it is wide
            corners = [centre - a * size * 0.5 - b * size * 0.5, centre - b * size * 0.5 + fold, centre + a * size * 0.5 - b * size * 0.5,
                       centre + a * size * 0.5 + b * size * 0.5, centre + b * size * 0.5 + fold, centre - a * size * 0.5 + b * size * 0.5]
            v = [bm.verts.new(c) for c in corners]
            for quad, uvs in (((v[0], v[1], v[4], v[5]), ((U0, V0), (UM, V0), (UM, V1), (U0, V1))), ((v[1], v[2], v[3], v[4]), ((UM, V0), (U1, V0), (U1, V1), (UM, V1)))):
                face = bm.faces.new(quad)
                for loop, st in zip(face.loops, uvs):
                    loop[uv].uv = st
    return add(kit.obj_from_bmesh(name, bm, mat, smooth=True))


sprays("Blossom", "Blossom", 0.9, (1.3, 2.1), 4)
sprays("Leaves", "Leaf", 0.4, (1.1, 1.7), 2)

# ------------------------------------------------------------------ the terrace: a round stepped wall, coping, and four lamps
add(kit.lathe("TerraceLow", [(0.0, 0.0), (4.3, 0.0), (4.3, 0.34), (4.22, 0.4), (3.95, 0.4), (3.95, 0.36), (0.0, 0.36)], 64, "Stone", smooth=False))
add(kit.lathe("TerraceWall", [(3.7, 0.36), (3.72, 0.4), (3.66, 0.46), (3.66, 0.86), (3.74, 0.92), (3.74, 1.0), (3.2, 1.0), (3.2, 0.78), (0.0, 0.74), (0.0, 0.36)], 64, "Stone", smooth=False, flute=(32, 0.035, 0.47, 0.85)))
add(kit.lathe("Coping", [(3.14, 1.0), (3.8, 1.0), (3.83, 1.04), (3.8, 1.1), (3.14, 1.1)], 64, "StoneTrim", smooth=False))
for k in range(16):
    a = 2 * math.pi * (k + 0.5) / 16
    kit.turn(add(kit.prism("Lozenge", 4, 0.13, -0.02, 0.03, "StoneTrim", (math.cos(a) * 3.66, math.sin(a) * 3.66, 0.66))), (0, math.radians(90), a), (math.cos(a) * 3.66, math.sin(a) * 3.66, 0.66))
for k in range(4):
    a = math.pi / 4 + k * math.pi / 2
    at = (math.cos(a) * 3.48, math.sin(a) * 3.48, 1.1)
    add(kit.lathe("LampPost", [(0.0, 0.0), (0.2, 0.0), (0.2, 0.08), (0.13, 0.14), (0.1, 0.2), (0.09, 0.7), (0.14, 0.78), (0.17, 0.86), (0.0, 0.86)], 16, "StoneTrim", at))
    add(kit.prism("LampGlass", 6, 0.12, 0.86, 1.16, "Lamp", at, top_radius=0.14))
    add(kit.lathe("LampRoof", [(0.2, 1.16), (0.21, 1.19), (0.1, 1.32), (0.03, 1.36), (0.05, 1.42), (0.0, 1.5)], 6, "Copper", at, smooth=False))
# three steps up onto the terrace, toward -X
for s in range(3):
    add(kit.box(f"Step{s}", (-4.75 + s * 0.3, -0.9, 0.0), (-3.9, 0.9, 0.36 * (s + 1) / 3), "Stone", 0.02))

# ------------------------------------------------------------------ finish
os.makedirs(os.path.dirname(OUT), exist_ok=True)
tree, tris = kit.finish("SM_SacredTree", parts)
dims = tree.dimensions
print(f"SACRED_TREE {tris} triangles, {dims.x:.1f} x {dims.y:.1f} x {dims.z:.1f} m, {len(tips)} twig points, slots {[m.name for m in tree.data.materials]}")
kit.export_fbx(tree, OUT)
print("exported", OUT)
