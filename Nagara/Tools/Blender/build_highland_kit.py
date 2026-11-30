"""NAGARA - World 1 (Highland Valley) hand-made kit from the owner's concept sheets (2026-11-30).

Concept sheets (owner, 2026-11-30): "Highland boulder & rock kit", the cliff with the obsidian shrine, the waterfall cliff, and
the obsidian archway with the broken gold pillar. Names are PLACEHOLDERS, not lore.

  SM_HL_Boulder_Large      ~3.6 x 3.0 x 3.2 m  stacked stratified slabs, moss on the ledges     granite
  SM_HL_Boulder_Wedge      ~2.0 x 1.5 x 2.1 m  leaning split wedge                               granite
  SM_HL_Boulder_Small      ~1.7 x 1.4 x 0.9 m  flat stacked ledge stone                          granite
  SM_HL_Cliff_Tall         ~6.5 x 3.5 x 8.5 m  crag of stacked shelves with a vertical split     granite (cliff tones)
  SM_HL_Waterfall_Cliff    ~10 x 6 x 9 m       two columnar towers, a stepped channel between    wet basalt (water is added in Unreal)
  SM_HL_Obsidian_Arch      ~5.3 x 1.3 x 5.6 m  pillars, carved arch, entablature, gold filigree   obsidian + gold
  SM_HL_Pillar             ~1.1 x 1.1 x 4.0 m  whole octagonal column with a capital, gold bands  obsidian + gold
  SM_HL_Pillar_Broken      ~1.1 x 1.1 x 3.6 m  octagonal shaft snapped off, gold bands           obsidian + gold
  SM_HL_Shrine_Pedestal    ~5.6 x 5.0 x 1.5 m  round stepped dais with a stair, gold rims         obsidian + gold

Conventions (as nagara_kit.py / poi_kit.py): metres, +Z up, origin on the ground at the footprint centre, the arch and the
shrine's stair face -X. Materials come from build_nagara_materials.py; gold is the "GoldMask" colour attribute.

Run headless (Blender 5.2 here; 4.x works):
  blender.exe --background --factory-startup --python build_highland_kit.py -- --render   build, save the .blend, render a line-up
  blender.exe --background --factory-startup --python build_highland_kit.py -- --bake     build, bake 2K BC/N/ORM, export FBX
Output: D:/AI/Game/Downloads/Blender/HighlandKit/ (HighlandKit.blend, preview.png, Exports/Textures, Exports/Meshes)
"""
import importlib.util
import math
import os
import random
import sys

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = "D:/AI/Game/Downloads/Blender/HighlandKit"
BAKE_RES = 2048  # every piece: Unreal caps the import at 1-2K for the 4 GB GPU anyway


def load(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def log(msg):
    print("NAGARA_HLKIT:", msg, flush=True)


# ------------------------------------------------------------------------------------------------ mesh helpers

def apply_all(obj):
    bpy.context.view_layer.objects.active = obj
    for m in list(obj.modifiers):
        bpy.ops.object.modifier_apply(modifier=m.name)


def box(name, size, loc, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=[math.radians(a) for a in rot])
    o = bpy.context.object
    o.name = name
    o.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return o


_tex_cache = {}


def tex(kind, scale, seed):
    key = (kind, round(scale, 3), seed)
    if key not in _tex_cache:
        t = bpy.data.textures.new(f"{kind}_{len(_tex_cache)}", kind)
        t.noise_scale = scale
        if kind == "VORONOI":
            t.distance_metric = "DISTANCE"
            t.color_mode = "INTENSITY"
            t.noise_intensity = 1.0
        else:
            t.noise_depth = 2
        _tex_cache[key] = t
    return _tex_cache[key]


def slab(name, size, loc, rot=(0, 0, 0), seed=0, chip=0.32, cuts=None):
    """A rock slab: a box whose corners and edges are sheared off by random fracture planes, so it breaks into crisp
    planar facets like split stone (a displaced box reads as crumpled foil; seen 2026-11-30)."""
    o = box(name, size, loc, rot)
    rnd = random.Random(seed * 7919 + 13)
    m = min(size)
    bm = bmesh.new()
    bm.from_mesh(o.data)
    for _ in range(cuts or rnd.randint(9, 15)):
        n = Vector((rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-0.7, 1.0))).normalized()
        reach = max(v.co.dot(n) for v in bm.verts)
        depth = rnd.uniform(0.06, chip) * m
        res = bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=n * (reach - depth),
                                     plane_no=n, clear_outer=True)
        cut_edges = [e for e in res["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
        if cut_edges:
            bmesh.ops.holes_fill(bm, edges=cut_edges, sides=0)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(o.data)
    bm.free()
    return o


def fuse(name, parts, voxel, target_tris, lumpy=0.025):
    """Join the parts, voxel-remesh them into one closed shell, roughen the surface a little (cm-scale lumps, so the
    planes are not machined), decimate to the triangle budget, shade smooth."""
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    o = bpy.context.object
    o.name = o.data.name = name
    r = o.modifiers.new("remesh", "REMESH")
    r.mode = "VOXEL"
    r.voxel_size = voxel
    d = o.modifiers.new("lumps", "DISPLACE")
    d.texture = tex("CLOUDS", 0.35, 0)
    d.texture_coords = "GLOBAL"
    d.strength = lumpy
    apply_all(o)
    tris = sum(len(p.vertices) - 2 for p in o.data.polygons)
    if tris > target_tris:
        d = o.modifiers.new("dec", "DECIMATE")
        d.ratio = target_tris / tris
        apply_all(o)
    bpy.ops.object.shade_smooth()
    return ground(o)


def ground(o):
    """Origin at the footprint centre on the ground (lowest point at z = 0)."""
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    co = [v.co for v in o.data.vertices]
    lo = Vector((min(c.x for c in co), min(c.y for c in co), min(c.z for c in co)))
    hi = Vector((max(c.x for c in co), max(c.y for c in co), max(c.z for c in co)))
    o.data.transform(Matrix.Translation(-Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))))
    return o


def join(name, parts, bevel=0.0, density=0):
    for p in parts:
        if bevel > 0:
            b = p.modifiers.new("bev", "BEVEL")
            b.width = bevel
            b.segments = 2
            b.limit_method = "ANGLE"
        if density:
            s = p.modifiers.new("sub", "SUBSURF")
            s.subdivision_type = "SIMPLE"
            s.levels = density
        apply_all(p)
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    o = bpy.context.object
    o.name = o.data.name = name
    return ground(o)


def gold(o, value=1.0):
    """Paint the whole part's GoldMask (1 = gold band, 0 = obsidian)."""
    ca = o.data.color_attributes.get("GoldMask") or o.data.color_attributes.new("GoldMask", "FLOAT_COLOR", "POINT")
    for d in ca.data:
        d.color = (value, value, value, 1.0)
    return o


def stone(o):
    return gold(o, 0.0)


def ring(name, r_in, r_out, depth, steps, center, axis_y=True, start=0.0, end=math.pi):
    """A half (or partial) ring in the YZ plane, extruded along X: the arch."""
    bm = bmesh.new()
    cx, cy, cz = center
    layers = []
    for i in range(steps + 1):
        a = start + (end - start) * i / steps
        ca, sa = math.cos(a), math.sin(a)
        quad = []
        for r in (r_in, r_out):
            for x in (-depth / 2, depth / 2):
                quad.append(bm.verts.new((cx + x, cy + r * ca, cz + r * sa)))
        layers.append(quad)  # (in,-x) (in,+x) (out,-x) (out,+x)
    for a, b in zip(layers, layers[1:]):
        for i, j in ((0, 1), (1, 3), (3, 2), (2, 0)):
            bm.faces.new((a[i], a[j], b[j], b[i]))
    for q, flip in ((layers[0], False), (layers[-1], True)):
        f = bm.faces.new((q[0], q[1], q[3], q[2]))
        if flip:
            f.normal_flip()
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    return o


def spandrel(name, r, half_w, z0, z1, depth, steps):
    """The wall above an arch: the rectangle |y| <= half_w, z0..z1 minus the half disc of radius r (r < half_w), built as quad
    strips from the arch curve out to the frame (a boolean cut tangent to the sides left broken faces; seen 2026-11-30)."""
    H = z1 - z0
    corner = math.atan2(H, half_w)
    angles = sorted(set([math.pi * i / steps for i in range(steps + 1)] + [corner, math.pi - corner]))
    bm = bmesh.new()
    rows = []
    for a in angles:
        c, s = math.cos(a), math.sin(a)
        t = min(half_w / abs(c) if abs(c) > 1e-6 else 1e9, H / s if s > 1e-6 else 1e9)
        rows.append([bm.verts.new((x, y, z0 + zz)) for x in (-depth / 2, depth / 2)
                     for (y, zz) in ((r * c, r * s), (t * c, t * s))])  # (front arc, front frame, back arc, back frame)
    for a, b in zip(rows, rows[1:]):
        bm.faces.new((a[0], b[0], b[1], a[1]))      # front face
        bm.faces.new((a[2], a[3], b[3], b[2]))      # back face
        bm.faces.new((a[0], a[2], b[2], b[0]))      # arch soffit
        bm.faces.new((a[1], b[1], b[3], a[3]))      # frame (top and sides)
    for q in (rows[0], rows[-1]):                    # the two bottom ends beside the opening
        bm.faces.new((q[0], q[1], q[3], q[2]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    return o


def cylinder(name, r, h, loc, verts=32):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=h, location=(loc[0], loc[1], loc[2] + h / 2))
    o = bpy.context.object
    o.name = name
    return o


def cut(o, cutter):
    b = o.modifiers.new("cut", "BOOLEAN")
    b.operation = "DIFFERENCE"
    b.object = cutter
    try:
        b.solver = "EXACT"
    except TypeError:
        pass
    apply_all(o)
    bpy.data.objects.remove(cutter)
    return o


# ------------------------------------------------------------------------------------------------ rocks

def boulder_large():
    rnd = random.Random(11)
    P = []
    layers = [((3.6, 3.0, 1.15), 0.55), ((3.35, 2.8, 1.0), 1.55), ((3.05, 2.55, 0.95), 2.45), ((2.3, 1.9, 0.6), 3.05)]
    for i, (sz, z) in enumerate(layers):
        P.append(slab(f"bl{i}", sz, (rnd.uniform(-0.15, 0.15), rnd.uniform(-0.15, 0.15), z),
                      (rnd.uniform(-4, 4), rnd.uniform(-5, 5), rnd.uniform(-8, 8)), seed=i))
    # the vertical split down the front face (concept: one block cracked in two)
    P.append(slab("blsplit", (0.9, 1.4, 2.4), (-1.45, 0.55, 1.4), (0, 4, 10), seed=9, chip=0.3))
    return fuse("SM_HL_Boulder_Large", P, 0.035, 90000)


def boulder_wedge():
    P = [slab("bw0", (1.8, 1.3, 0.8), (0, 0, 0.45), (0, -18, 5), seed=21),
         slab("bw1", (1.6, 1.2, 0.75), (-0.15, 0.05, 1.15), (0, -22, -4), seed=22),
         slab("bw2", (1.2, 0.95, 0.6), (-0.35, 0.0, 1.75), (0, -26, 8), seed=23)]
    return fuse("SM_HL_Boulder_Wedge", P, 0.025, 50000)


def boulder_small():
    P = [slab("bs0", (1.7, 1.4, 0.4), (0, 0, 0.22), (0, 3, 0), seed=31),
         slab("bs1", (1.35, 1.1, 0.35), (0.08, -0.05, 0.55), (2, -3, 14), seed=32),
         slab("bs2", (0.85, 0.7, 0.28), (0.12, 0.05, 0.8), (-3, 2, -10), seed=33)]
    return fuse("SM_HL_Boulder_Small", P, 0.018, 30000)


def cliff_tall():
    rnd = random.Random(41)
    P = [slab("cbase", (5.5, 3.0, 2.5), (0, 0, 1.25), seed=40, chip=0.25)]
    z = 2.3
    i = 0
    while z < 8.2:
        h = rnd.uniform(0.7, 1.3)
        w = 5.8 - (z / 8.5) * 2.2 + rnd.uniform(-0.4, 0.4)
        d = 2.8 - (z / 8.5) * 1.1 + rnd.uniform(-0.3, 0.3)
        P.append(slab(f"cs{i}", (w, d, h), (rnd.uniform(-0.3, 0.3), rnd.uniform(-0.35, 0.35), z + h / 2),
                      (rnd.uniform(-3, 3), rnd.uniform(-6, 6), rnd.uniform(-6, 6)), seed=50 + i))
        z += h * 0.85
        i += 1
    # a leaning spire and a split block on one side
    P.append(slab("cspire", (1.6, 1.4, 3.0), (1.6, 0.3, 7.6), (0, 8, 4), seed=70))
    P.append(slab("csplit", (1.3, 2.0, 4.5), (-2.6, 0.2, 2.6), (0, -5, 3), seed=71))
    return fuse("SM_HL_Cliff_Tall", P, 0.05, 220000)


def waterfall_cliff():
    rnd = random.Random(81)
    P = []
    seed = 200
    # two towers of columnar blocks, not mirror images: the left one taller and wider, the right one stepped lower
    for side, y0, hmin, hmax, n in (("L", -3.4, 7.0, 9.6, 8), ("R", 3.6, 5.2, 8.2, 7)):
        for k in range(n):
            h = rnd.uniform(hmin, hmax) * (1.0 - 0.25 * (k % 3 == 2))
            w = rnd.uniform(0.9, 1.8)
            seed += 1
            P.append(slab(f"wt{side}{k}", (w, rnd.uniform(0.9, 1.5), h),
                          (rnd.uniform(-2.0, 1.8), y0 + rnd.uniform(-1.3, 1.3), h / 2 - rnd.uniform(0, 0.4)),
                          (rnd.uniform(-4, 4), rnd.uniform(-5, 5), rnd.uniform(-35, 35)), seed=seed, chip=0.35))
    # the stepped channel down toward the front (-X): each ledge is 2-3 overlapping broken slabs, propped on rubble
    steps = [(-0.2, 8.1, 3.0), (-1.3, 6.4, 3.5), (-2.3, 4.7, 3.9), (-3.1, 3.0, 4.3), (-3.8, 1.4, 4.8)]
    for k, (x, z, w) in enumerate(steps):
        for j in range(rnd.randint(2, 3)):
            seed += 1
            sw = w * rnd.uniform(0.45, 0.7)
            P.append(slab(f"wl{k}{j}", (rnd.uniform(1.8, 2.8), sw, rnd.uniform(0.8, 1.4)),
                          (x + rnd.uniform(-0.4, 0.3), (j - 1) * w * 0.3 + rnd.uniform(-0.3, 0.3), z - 0.6 + rnd.uniform(-0.25, 0.15)),
                          (rnd.uniform(-5, 5), rnd.uniform(-6, 6), rnd.uniform(-12, 12)), seed=seed, chip=0.4))
        for j in range(rnd.randint(2, 4)):   # rubble under the lip, never a full-height block
            seed += 1
            s = rnd.uniform(0.7, min(1.8, z))
            P.append(slab(f"wr{k}{j}", (s * rnd.uniform(0.8, 1.3), s * rnd.uniform(0.8, 1.4), s),
                          (x + rnd.uniform(0.2, 1.2), rnd.uniform(-w / 2, w / 2), z - 1.2 - rnd.uniform(0, z * 0.5)),
                          (rnd.uniform(-20, 20), rnd.uniform(-20, 20), rnd.uniform(0, 90)), seed=seed, chip=0.4))
    for j, (bx, by, bz, h) in enumerate(((1.8, -1.0, 4.6, 9.2), (2.2, 1.4, 4.0, 8.0))):
        P.append(slab(f"wback{j}", (2.6, 3.6, h), (bx, by, bz), (0, 0, rnd.uniform(-10, 10)), seed=300 + j, chip=0.3))
    return fuse("SM_HL_Waterfall_Cliff", P, 0.06, 240000)


# ------------------------------------------------------------------------------------------------ obsidian and gold

def obsidian_arch():
    """Sized to the generator's ruin-arch slot (the old SM_Kit_Arch is ~4 m wide, 5.8 m tall; gates scale it up to 1.4x)."""
    P = []
    for s in (-1, 1):
        y = s * 1.85
        P += [stone(box(f"plinth{s}", (1.15, 1.15, 0.4), (0, y, 0.2))),
              stone(box(f"shaft{s}", (0.85, 0.85, 3.85), (0, y, 2.325))),
              gold(box(f"panel{s}", (0.04, 0.42, 2.6), (-0.435, y, 2.25))),           # filigree panel on the front face
              stone(box(f"cap{s}", (1.05, 1.05, 0.3), (0, y, 4.4))),
              gold(box(f"capband{s}", (1.08, 1.08, 0.06), (0, y, 4.28)))]
    # spandrel wall with the arch opening, the carved arch ring and its gold band
    P.append(stone(spandrel("spandrel", 1.38, 1.6, 2.9, 4.6, 0.75, 40)))
    # the ring stands 4 cm proud of the pillars inner faces (flush faces z-fought) and its ends dip 3 degrees into them
    P.append(stone(ring("archring", 1.38, 1.6, 0.85, 40, (0, 0, 2.9), start=-0.05, end=math.pi + 0.05)))
    P.append(gold(ring("archgold", 1.6, 1.8, 0.79, 40, (-0.02, 0, 2.9), start=-0.05, end=math.pi + 0.05)))
    P += [stone(box("entab", (1.1, 4.9, 0.7), (0, 0, 4.95))),
          gold(box("entabband", (0.03, 4.6, 0.1), (-0.56, 0, 4.9))),
          stone(box("cornice", (1.3, 5.3, 0.25), (0, 0, 5.425)))]
    return join("SM_HL_Obsidian_Arch", P, bevel=0.025, density=2)


def obsidian_pillar(broken):
    """The octagonal obsidian column with two gold triple-bands: whole (with a capital) or snapped off with a jagged top."""
    rnd = random.Random(7)
    bm = bmesh.new()
    rings = []
    n, r = 8, 0.42
    zs = [0.5 + 0.2 * i for i in range(12 if broken else 16)]
    for i, z in enumerate(zs):
        top = broken and i == len(zs) - 1
        ring_v = []
        for k in range(n):
            a = 2 * math.pi * k / n + math.pi / n
            zz = z + (rnd.uniform(0.1, 0.65) + (0.5 if k in (1, 2) else 0.0) if top else 0.0)  # the snapped, jagged top
            ring_v.append(bm.verts.new((r * math.cos(a), r * math.sin(a), zz)))
        rings.append(ring_v)
    for a, b in zip(rings, rings[1:]):
        for k in range(n):
            bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    c = bm.verts.new((0, 0, zs[-1] + (0.05 if broken else 0.0)))
    for k in range(n):
        bm.faces.new((rings[-1][k], rings[-1][(k + 1) % n], c))
    cb = bm.verts.new((0, 0, zs[0]))
    for k in range(n):
        bm.faces.new((rings[0][(k + 1) % n], rings[0][k], cb))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("shaft")
    bm.to_mesh(me)
    bm.free()
    shaft = bpy.data.objects.new("shaft", me)
    bpy.context.collection.objects.link(shaft)
    ca = shaft.data.color_attributes.new("GoldMask", "FLOAT_COLOR", "POINT")
    for d in ca.data:
        d.color = (0, 0, 0, 1)
    # gold bands by height (two triple bands, as the concept)
    P = [shaft, stone(box("base", (1.1, 1.1, 0.5), (0, 0, 0.25))),
         gold(cylinder("band1", 0.445, 0.32, (0, 0, 0.75), 8)),
         gold(cylinder("band2", 0.445, 0.4, (0, 0, 1.7), 8))]
    if not broken:
        top = zs[-1]
        P += [gold(cylinder("band3", 0.445, 0.25, (0, 0, top - 0.55), 8)),
              stone(box("capital", (1.0, 1.0, 0.3), (0, 0, top + 0.15))),
              gold(box("capband", (1.03, 1.03, 0.06), (0, 0, top + 0.05)))]
    for p in P[2:]:
        if p.name.startswith("band"):
            p.rotation_euler = Euler((0, 0, math.pi / 8))
    return join("SM_HL_Pillar_Broken" if broken else "SM_HL_Pillar", P, bevel=0.015, density=2)


def pillar_broken():
    return obsidian_pillar(True)


def pillar_intact():
    return obsidian_pillar(False)


def shrine_pedestal():
    P = [stone(box("base", (5.0, 5.0, 0.35), (0, 0, 0.175)))]
    tiers = [(2.4, 0.35, 0.45), (1.95, 0.8, 0.4), (1.5, 1.2, 0.3)]
    for i, (r, z, h) in enumerate(tiers):
        P.append(stone(cylinder(f"tier{i}", r, h, (0, 0, z), 48)))
        P.append(gold(cylinder(f"rim{i}", r + 0.025, 0.07, (0, 0, z + h - 0.11), 48)))
    P.append(gold(cylinder("seal", 0.9, 0.03, (0, 0, 1.5), 48)))            # the inlaid disc on the top
    # the stair down toward -X with side walls
    top, steps = 1.5, 7
    for k in range(steps):
        z = top - (k + 1) * top / steps
        P.append(stone(box(f"step{k}", (0.36, 1.6, top / steps), (-1.55 - k * 0.36, 0, z + top / steps / 2))))
    for s in (-1, 1):
        P.append(stone(box(f"wall{s}", (2.7, 0.3, 0.9), (-2.55, s * 0.95, 0.45), (0, -24, 0))))
        P.append(gold(box(f"wallband{s}", (2.6, 0.32, 0.06), (-2.55, s * 0.95, 0.78), (0, -24, 0))))
    return join("SM_HL_Shrine_Pedestal", P, bevel=0.02, density=2)


BUILDERS = [boulder_large, boulder_wedge, boulder_small, cliff_tall, waterfall_cliff, obsidian_arch, pillar_intact, pillar_broken,
            shrine_pedestal]


# ------------------------------------------------------------------------------------------------ main

def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mats_mod = load("build_nagara_materials")
    mats = mats_mod.build_all()
    objs = []
    for b in BUILDERS:
        o = b()
        objs.append(o)
        o.data.materials.clear()
        o.data.materials.append(mats_mod.material_for(o.name, mats))
        if "Cliff" in o.name:
            o.data.materials[0] = mats["basalt"] if "Waterfall" in o.name else mats["granite"]
        o["nagara_bake_res"] = BAKE_RES
        tris = sum(len(p.vertices) - 2 for p in o.data.polygons)
        d = o.dimensions
        log(f"{o.name}: {tris} tris, {d.x:.2f} x {d.y:.2f} x {d.z:.2f} m, {o.data.materials[0].name}")
    # cliff tones for the tall cliff: a lighter weathered slate, more moss on its shelves
    return objs, mats


def lineup(objs):
    x = 0.0
    for o in objs:
        w = o.dimensions.y
        o.location = (0, x + w / 2, 0)
        x += w + 1.5
    return x


def render_preview(objs, width):
    scene = bpy.context.scene
    bpy.ops.object.light_add(type="SUN", rotation=(math.radians(55), math.radians(10), math.radians(-60)))
    bpy.context.object.data.energy = 4.0
    world = scene.world or bpy.data.worlds.new("W")
    scene.world = world
    world.use_nodes = True
    bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (0.10, 0.13, 0.15, 1)
    bg.inputs[1].default_value = 0.8
    bpy.ops.mesh.primitive_plane_add(size=300, location=(0, width / 2, 0))
    ground_mat = bpy.data.materials.new("PreviewGround")
    ground_mat.use_nodes = True
    gb = next(n for n in ground_mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    gb.inputs["Base Color"].default_value = (0.05, 0.055, 0.05, 1)
    bpy.context.object.data.materials.append(ground_mat)
    scene.render.engine = "CYCLES"
    try:
        load("bake_and_pack_ue5").setup_cycles(scene, True)
    except Exception as e:
        log(f"GPU setup skipped: {e}")
    scene.cycles.samples = 64
    scene.cycles.use_denoising = True
    # the whole line-up, then a close-up of the arch and broken pillar (gold filigree)
    arch = next(o for o in objs if "Arch" in o.name)
    shots = [("preview.png", (-32, width / 2, 5.0), (84, 0, -90), 20, (1800, 640)),
             ("preview_arch.png", (-6.5, arch.location.y - 2.0, 2.6), (88, 0, -75), 30, (1000, 800))]
    for fname, loc, rot, lens, (rx, ry) in shots:
        bpy.ops.object.camera_add(location=loc, rotation=[math.radians(a) for a in rot])
        scene.camera = bpy.context.object
        scene.camera.data.lens = lens
        scene.render.resolution_x, scene.render.resolution_y = rx, ry
        scene.render.filepath = os.path.join(OUT, fname)
        bpy.ops.render.render(write_still=True)
        log(f"preview {scene.render.filepath}")


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    os.makedirs(OUT, exist_ok=True)
    objs, mats = build()
    if "--bake" in argv:
        bk = load("bake_and_pack_ue5")
        # --only=Pillar_Broken,Shrine bakes just the pieces whose names contain one of these (resume an interrupted bake)
        only = next((a.split("=", 1)[1].split(",") for a in argv if a.startswith("--only=")), None)
        to_bake = [o for o in objs if not only or any(k in o.name for k in only)]
        bk.bake_objects(to_bake,{"all": False, "cpu": "--cpu" in argv, "fbx": True, "res": None, "out": None},
                        os.path.join(OUT, "Exports"))
    width = lineup(objs)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "HighlandKit.blend"))
    if "--render" in argv:
        render_preview(objs, width)


if __name__ == "__main__":
    main()
