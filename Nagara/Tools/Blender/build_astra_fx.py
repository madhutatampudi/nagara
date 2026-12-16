"""NAGARA - Astra effect meshes (our own). 1 m = scale 1, like the engine's basic shapes they replace.
blender -b --factory-startup -P build_astra_fx.py   -> Downloads/Blender/FX/*.fbx, imported by Tools/Python/astra_fx_import.py"""
import math, os, random
import bmesh, bpy
from mathutils import Matrix, Vector
OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "Downloads", "Blender", "FX")); os.makedirs(OUT, exist_ok=True)
random.seed(8)


def save(name, bm, smooth=False):
    bm.normal_update(); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for p in me.polygons: p.use_smooth = smooth
    me.materials.append(bpy.data.materials.get("FX") or bpy.data.materials.new("FX"))
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", bake_anim=False)
    print("OUT", name, len(me.vertices), [round(x, 2) for x in ob.dimensions])


def sheet(bm, rows, closed_u=1.0, flip=False):
    """Quads between rows of points; U along a row, V down the rows"""
    uv = bm.loops.layers.uv.verify(); V = [[bm.verts.new(p) for p in r] for r in rows]; n = len(rows[0]) - 1
    for j in range(len(rows) - 1):
        for i in range(n):
            q = [(j, i), (j, i + 1), (j + 1, i + 1), (j + 1, i)]
            if flip: q.reverse()
            f = bm.faces.new([V[a][b] for a, b in q])
            for l, (a, b) in zip(f.loops, q): l[uv].uv = (b / n * closed_u, 1 - a / (len(rows) - 1))   # 1 -: Unreal flips V
    return V


def crystal(bm, base, axis, length, width, sides=6):
    """A faceted point: a waisted hexagonal shaft and a long off-centre tip; Unreal V runs tip 0 -> base 1 (the light sits at the base)"""
    uv = bm.loops.layers.uv.verify(); rot = Vector((0, 0, 1)).rotation_difference(axis).to_matrix().to_4x4()
    prof = [(0.0, 0.55), (0.30, 0.5), (0.62, 0.36)]; j = [random.uniform(0.78, 1.2) for _ in range(sides)]; rows = []
    for h, r in prof:
        rows.append([bm.verts.new(base + rot @ Vector((math.cos(a) * r * width * j[i], math.sin(a) * r * width * j[i], h * length)))
                     for i, a in ((i, i * 2 * math.pi / sides) for i in range(sides))])
    tip = bm.verts.new(base + rot @ Vector((0.10 * width, -0.06 * width, length)))
    for k in range(2):
        for i in range(sides):
            f = bm.faces.new([rows[k][i], rows[k][(i + 1) % sides], rows[k + 1][(i + 1) % sides], rows[k + 1][i]])
            for l, (u, v) in zip(f.loops, ((i, k), (i + 1, k), (i + 1, k + 1), (i, k + 1))): l[uv].uv = (u / sides, prof[v][0])
    for i in range(sides):
        f = bm.faces.new([rows[2][i], rows[2][(i + 1) % sides], tip])
        for l, c in zip(f.loops, ((i / sides, prof[2][0]), ((i + 1) / sides, prof[2][0]), ((i + .5) / sides, 1.0))): l[uv].uv = c


bpy.ops.wm.read_factory_settings(use_empty=True)

bm = bmesh.new()                                             # one tall crystal with three broken children
crystal(bm, Vector((0, 0, -0.08)), Vector((0.05, 0, 1)), 1.08, 0.5)
for a, t, l, w in ((0.5, 0.45, 0.62, 0.36), (2.7, 0.6, 0.5, 0.3), (4.4, 0.38, 0.4, 0.28)):
    crystal(bm, Vector((math.cos(a) * 0.16, math.sin(a) * 0.16, -0.06)), Vector((math.cos(a) * t, math.sin(a) * t, 1)).normalized(), l, w, 5)
save("SM_FX_Spike", bm)

bm = bmesh.new()                                             # a spark: a thin four-sided needle, longest along X
p = [Vector(v) for v in ((0.5, 0, 0), (-0.5, 0, 0), (0.12, 0.5, 0), (0.12, -0.5, 0), (0.12, 0, 0.5), (0.12, 0, -0.5))]
v = [bm.verts.new(x) for x in p]
for a, b in ((2, 4), (4, 3), (3, 5), (5, 2)): bm.faces.new([v[0], v[a], v[b]]); bm.faces.new([v[1], v[b], v[a]])
save("SM_FX_Spark", bm)

bm = bmesh.new()                                             # split stone: a box cut by random planes
bmesh.ops.create_cube(bm, size=1.0)
for _ in range(9):
    n = Vector((random.gauss(0, 1), random.gauss(0, 1), random.gauss(0, 1))).normalized()
    r = bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=n * random.uniform(0.34, 0.5), plane_no=n, clear_outer=True)
    bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary])
uv = bm.loops.layers.uv.verify()
for f in bm.faces:
    f.normal_update(); ax = max(range(3), key=lambda i: abs(f.normal[i])); u, w = [i for i in range(3) if i != ax]
    for l in f.loops: l[uv].uv = (l.vert.co[u] + .5, l.vert.co[w] + .5)
save("SM_FX_Rock", bm)

bm = bmesh.new()                                             # shock wall: a flared, curling skirt, radius 1 m at the ground
N = 72; prof = [(1.0, 0.0), (1.02, 0.18), (1.07, 0.42), (1.16, 0.70), (1.32, 1.0)]
sheet(bm, [[Vector((math.cos(i * 2 * math.pi / N) * r, math.sin(i * 2 * math.pi / N) * r, h)) for i in range(N + 1)] for r, h in prof], 5.0)
save("SM_FX_Wall", bm, True)

bm = bmesh.new()                                             # the Breaker's front: a curved, forward-leaning blade of force (+X), 2 m wide
A = [math.radians(x) for x in [-62 + k * 124 / 28 for k in range(29)]]
sheet(bm, [[Vector((math.cos(a) * (1 + h * 0.55) - 1 + h * h * 0.5, math.sin(a) * 1.13, h * (0.35 + 0.65 * math.cos(a * 1.35)))) for a in A] for h in (0.0, 0.2, 0.45, 0.72, 1.0)], 2.0)
save("SM_FX_Front", bm, True)

bm = bmesh.new()                                             # a bolt, 1 m tall: two crossed jagged ribbons, forks off the main line
def ribbon(pts, w0, w1):
    for side in (Vector((1, 0, 0)), Vector((0, 1, 0))):
        n = len(pts) - 1; sheet(bm, [[p + side * s * (w0 + (w1 - w0) * i / n) for i, p in enumerate(pts)] for s in (-1, 1)], 1.0)
def jag(a, b, n, amp): return [a.lerp(b, i / n) + (Vector((random.uniform(-amp, amp), random.uniform(-amp, amp), 0)) if 0 < i < n else Vector()) for i in range(n + 1)]
main = jag(Vector((0, 0, 1)), Vector((0, 0, 0)), 15, 0.035); ribbon(main, 0.022, 0.013)
for k in (4, 7, 9, 12):
    d = Vector((random.uniform(-1, 1), random.uniform(-1, 1), 0)).normalized() * random.uniform(0.10, 0.2); ribbon(jag(main[k], main[k] + d - Vector((0, 0, random.uniform(0.12, 0.24))), 6, 0.018), 0.009, 0.002)
save("SM_FX_Bolt", bm)

bm = bmesh.new()                                             # one thorn petal of the Bastion's bud, on a 1 m sphere, hinge at (1, 0, 0)
rows = []
for j in range(15):
    t = j / 14; lat = math.radians(86 * t); half = math.radians(31) * (math.sin(math.pi * min(1, 0.30 + 0.70 * t)) ** 0.75) * (1.0 if t < 0.97 else 0.4)
    row = []
    for i in range(9):
        s = i / 8 * 2 - 1; lon = s * half / max(math.cos(lat), 0.16); lon = max(-math.radians(60), min(math.radians(60), lon)); r = 1.0 - 0.05 * (1 - s * s) * math.sin(math.pi * t) + 0.04 * t
        row.append(Vector((math.cos(lat) * math.cos(lon) * r, math.cos(lat) * math.sin(lon) * r, math.sin(lat) * r * 1.08)))
    rows.append(row)
sheet(bm, rows[::-1], 1.0); save("SM_FX_Petal", bm, True)


def loft(bm, secs, sides=10, lit=()):
    """Closed tube through sections (x, z, half width, half height, flat-bottom amount)"""
    uv = bm.loops.layers.uv.verify(); rings = []
    for x, z, w, h, f in secs:
        ring = []
        for i in range(sides):
            a = i * 2 * math.pi / sides + math.pi / sides; c, s = math.cos(a), math.sin(a); ring.append(bm.verts.new((x, c * w, z + (s * h if s > 0 else s * h * (1 - f)))))
        rings.append(ring)
    for j in range(len(rings) - 1):
        for i in range(sides):
            f = bm.faces.new([rings[j][i], rings[j][(i + 1) % sides], rings[j + 1][(i + 1) % sides], rings[j + 1][i]])
            for l, (u, v) in zip(f.loops, ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))): l[uv].uv = (u / sides, 0.0 if v in lit else 0.9)   # light only at these rings
    for cap in (bm.faces.new(rings[0][::-1]), bm.faces.new(rings[-1])):
        for l in cap.loops: l[uv].uv = (0.5, 0.9)           # dark: from behind, a link shows its end


bm = bmesh.new()                                             # serpent head, 1 m long toward +X: wedge skull, dropped jaw, swept thorn crown
loft(bm, [(-0.46, 0.02, 0.17, 0.15, 0), (-0.28, 0.05, 0.25, 0.19, .2), (-0.08, 0.06, 0.30, 0.19, .5), (0.14, 0.05, 0.22, 0.15, .7), (0.36, 0.02, 0.15, 0.10, .7), (0.50, -0.01, 0.07, 0.045, .6)])
loft(bm, [(-0.30, -0.10, 0.17, 0.07, 0), (-0.05, -0.17, 0.19, 0.05, 0), (0.18, -0.22, 0.12, 0.04, 0), (0.37, -0.25, 0.05, 0.025, 0)], 8)
for s in (-1, 1):
    for x, y, z, d, l, w in ((-0.16, .20, .16, (-1, .55, .75), .46, .13), (-0.30, .17, .10, (-1, .75, .30), .38, .11), (-0.02, .17, .19, (-1, .3, .8), .24, .08),
                             (-0.26, .20, -.02, (-1, .85, -.2), .30, .10), (0.36, .075, -.04, (.25, 0, -1), .15, .035), (0.28, .10, -.04, (.1, 0, -1), .08, .03)):
        crystal(bm, Vector((x, y * s, z)), Vector((d[0], d[1] * s, d[2])).normalized(), l, w, 5)
crystal(bm, Vector((-0.1, 0, 0.2)), Vector((-1, 0, .75)).normalized(), .4, .1, 5)
loft(bm, [(-0.02, -0.10, 0.17, 0.05, 0), (0.22, -0.13, 0.11, 0.05, 0)], 8, (0, 1))           # ember throat between the jaws
for s in (-1, 1):                                            # slit eyes, all light
    g = bmesh.ops.create_icosphere(bm, subdivisions=1, radius=1.0, matrix=Matrix.Translation((0.10, .215 * s, .115)) @ Matrix.Rotation(-.35, 4, "Y") @ Matrix.Diagonal((.075, .035, .028, 1)))
    for f in {f for v in g["verts"] for f in v.link_faces}:
        for l in f.loops: l[bm.loops.layers.uv.verify()].uv = (0.5, 0.0)
bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); save("SM_FX_SerpentHead", bm)

bm = bmesh.new()                                             # one body link, 1 m long, 1 m thick: a flared collar of plates with a back thorn
loft(bm, [(0.55, 0, 0.36, 0.36, .25), (0.1, 0, 0.46, 0.46, .3), (-0.28, 0, 0.55, 0.55, .35), (-0.35, 0, 0.57, 0.57, .35), (-0.45, 0, 0.40, 0.40, .3)], 10, (3, 4))
crystal(bm, Vector((-0.05, 0, 0.36)), Vector((-1, 0, .9)).normalized(), .62, .24, 5)
for s in (-1, 1): crystal(bm, Vector((-0.2, .42 * s, .1)), Vector((-1, .8 * s, .25)).normalized(), .36, .16, 5)
bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); save("SM_FX_SerpentLink", bm)

bm = bmesh.new(); L_ = 8                                      # a dry leaf, 1 m long, folded along its rib and curled
for side in (False, True): sheet(bm, [[Vector((i / L_ - .5, s * 0.21 * math.sin(math.pi * (i / L_) ** 0.8), abs(s) * 0.10 + 0.22 * (i / L_ - .5) ** 2)) for i in range(L_ + 1)] for s in (-1, -0.5, 0, 0.5, 1)], flip=side)
save("SM_FX_Leaf", bm)

bm = bmesh.new()                                             # a loose gold thread, 1 m: pulled straight at one end, still curled at the other
ribbon([Vector((0.16 * (1 - t) ** 1.3 * math.sin(t * 19), 0.16 * (1 - t) ** 1.3 * math.cos(t * 19) + 0.05 * math.sin(t * 5), t)) for t in [i / 47 for i in range(48)]], 0.0035, 0.002); save("SM_FX_Strand", bm, True)

# the Breaker's hoop, radius 1 m, axis Z: slot 0 = brass (rims and a raised double braid), slot 1 = the light inside
bm = bmesh.new(); N = 96; arc = lambda r, z, f=lambda a: 0.0: [Vector((math.cos(i * 2 * math.pi / N) * (r + f(i * 2 * math.pi / N)), math.sin(i * 2 * math.pi / N) * (r + f(i * 2 * math.pi / N)), z)) for i in range(N + 1)]
sheet(bm, [arc(0.93, -.15), arc(1.04, -.15), arc(1.04, -.12), arc(0.99, -.11), arc(0.99, .11), arc(1.04, .12), arc(1.04, .15), arc(0.93, .15)], 8.0)
for ph in (0, math.pi):                                      # two strands that cross nine times round the band
    row = []
    for i in range(N * 2 + 1):
        a = i * math.pi / N; z = 0.085 * math.sin(a * 9 + ph); row.append((a, z))
    sheet(bm, [[Vector((math.cos(a) * r, math.sin(a) * r, z + w)) for a, z in row] for w, r in ((-.028, .985), (0, 1.035), (.028, .985))], 8.0)
uv_ = bm.loops.layers.uv.verify()
for f in bm.faces:                                           # gold light only on the two rims and the braid; the band between stays dark
    rim = max(v.co.xy.length for v in f.verts) > 1.01 and min(v.co.xy.length for v in f.verts) > 0.97
    for l in f.loops: l[uv_].uv = (l[uv_].uv[0], 0.12 if rim else 0.9)
outer = len(bm.faces); sheet(bm, [arc(0.925, -.145), arc(0.925, .145)], 8.0); bm.faces.ensure_lookup_table()
for f in bm.faces[outer:]:
    f.material_index = 1
    for l in f.loops: l[bm.loops.layers.uv.verify()].uv = (0.5, 0.0)   # all light in M_FX_Obsidian
for n in ("FX", "FX_Light"): bpy.data.materials.get(n) or bpy.data.materials.new(n)
bpy.ops.object.select_all(action="DESELECT"); bm.normal_update(); me = bpy.data.meshes.new("SM_FX_Hoop"); bm.to_mesh(me); bm.free()
me.materials.append(bpy.data.materials["FX"]); me.materials.append(bpy.data.materials["FX_Light"]); ob = bpy.data.objects.new("SM_FX_Hoop", me); bpy.context.scene.collection.objects.link(ob)
ob.select_set(True); bpy.context.view_layer.objects.active = ob; bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SM_FX_Hoop.fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", bake_anim=False)
print("OUT SM_FX_Hoop", len(me.vertices), [round(x, 2) for x in ob.dimensions])

bm = bmesh.new(); N = 20                                      # the Breaker's dart, 1 m long toward +X: two brass blades closed over a light. Slot 0 brass, slot 1 the light
def hull(r, x0, x1, gap, v): return [[Vector((x0 + (x1 - x0) * i / N, math.cos(a) * r * math.sin(math.pi * (i / N) ** 1.35) ** 0.8, math.sin(a) * r * 0.62 * math.sin(math.pi * (i / N) ** 1.35) ** 0.8)) for i in range(N + 1)] for a in [gap + (math.pi - 2 * gap) * k / 8 + v for k in range(9)]]
for v in (0, math.pi): sheet(bm, hull(0.062, -0.5, 0.5, 0.42, v))
uv_ = bm.loops.layers.uv.verify()
for f in bm.faces:
    for l in f.loops: e = abs(l[uv_].uv[1] - 0.5) * 2; l[uv_].uv = (l[uv_].uv[0], 0.55 - 0.45 * e)   # gold along the open edges
outer = len(bm.faces); sheet(bm, hull(0.050, -0.36, 0.40, -0.02, 0)); sheet(bm, hull(0.050, -0.36, 0.40, -0.02, math.pi)); bm.faces.ensure_lookup_table()
for f in bm.faces[outer:]:
    f.material_index = 1
    for l in f.loops: l[uv_].uv = (0.5, 0.0)
bpy.ops.object.select_all(action="DESELECT"); bm.normal_update(); me = bpy.data.meshes.new("SM_FX_Dart"); bm.to_mesh(me); bm.free()
me.materials.append(bpy.data.materials["FX"]); me.materials.append(bpy.data.materials["FX_Light"]); ob = bpy.data.objects.new("SM_FX_Dart", me); bpy.context.scene.collection.objects.link(ob)
ob.select_set(True); bpy.context.view_layer.objects.active = ob; bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SM_FX_Dart.fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", bake_anim=False)
print("OUT SM_FX_Dart", len(me.vertices), [round(x, 2) for x in ob.dimensions])

# the Bastion's coat, worn over the hero: real size in metres, +X = his front. Cloth picture T_FX_P_CoatCloth: U 0 side seam, 1 front edge or back seam; V = height in
# the painting (y .035 collar .. .915 hem). Chest and skirt hang from the hips (z 0 = pelvis), so each can follow its own bones
COAT = [(.035, .60, .19, .20), (.062, .575, .165, .18), (.085, .55, .17, .18), (.105, .535, .30, .24), (.125, .50, .43, .29), (.17, .44, .43, .32), (.23, .30, .38, .32), (.29, .14, .34, .30), (.335, 0, .33, .30),
        (.40, -.12, .37, .34), (.48, -.27, .45, .42), (.56, -.42, .55, .52), (.64, -.57, .65, .62), (.72, -.71, .75, .72), (.80, -.84, .84, .81), (.915, -1.0, .92, .90)]   # painting height, z, half width, half depth
def coat(name, rows):
    bm = bmesh.new(); uv = bm.loops.layers.uv.verify(); n = 14
    for side in (1, -1):
        for half in (0, 1):                                  # front: from the side seam to the open front edge; back: from the side seam to the back seam
            grid = []
            for y, z, w, d in rows:
                r = []; fold = max(0.0, -z) * 0.055
                for i in range(n + 1):
                    u = i / n; gap = 0.16 if half == 0 else 0.0; a = math.pi / 2 - u * (math.pi / 2 - gap) if half == 0 else math.pi / 2 + u * math.pi / 2
                    k = 1 + fold * math.cos(u * math.pi * 5) / max(w, .1)
                    r.append((bm.verts.new((math.cos(a) * d * k, side * math.sin(a) * w * k, z)), u, 1 - (y - .035) / .88))
                grid.append(r)
            for j in range(len(rows) - 1):
                for i in range(n):
                    q = [grid[j][i], grid[j][i + 1], grid[j + 1][i + 1], grid[j + 1][i]]; f = bm.faces.new([c[0] for c in q])
                    for l, c in zip(f.loops, q): l[uv].uv = (c[1], c[2])
    save(name, bm, True)
def sleeve(name, rows):
    """A tube along +X, 1 long; rows of (x, radius, V)"""
    bm = bmesh.new(); uv = bm.loops.layers.uv.verify(); n = 20; grid = [[(bm.verts.new((x, math.cos(2 * math.pi * i / n) * r, math.sin(2 * math.pi * i / n) * r)), 1 - abs(i / n * 2 - 1), 1 - v) for i in range(n + 1)] for x, r, v in rows]
    for j in range(len(rows) - 1):
        for i in range(n):
            q = [grid[j][i], grid[j][i + 1], grid[j + 1][i + 1], grid[j + 1][i]]; f = bm.faces.new([c[0] for c in q])
            for l, c in zip(f.loops, q): l[uv].uv = (c[1], c[2])
    save(name, bm, True)
coat("SM_FX_CoatChest", COAT[:9]); coat("SM_FX_CoatSkirt", COAT[8:])
# radius in metres; the code stretches the length to the arm and leaves the radius
sleeve("SM_FX_SleeveUpper", [(-.08, .15, 0), (.25, .155, .13), (.6, .145, .28), (1.0, .14, .45), (1.1, .145, .5)]); sleeve("SM_FX_SleeveLower", [(-.1, .14, .42), (.25, .155, .58), (.6, .19, .75), (.9, .235, .9), (1.12, .27, 1.0)])

# a contact sheet of everything, so the shapes can be judged before they reach the engine
sc = bpy.context.scene; sc.render.engine = "BLENDER_WORKBENCH"; sc.display.shading.show_cavity = True; sc.display.shading.light = "MATCAP"; sc.render.resolution_x, sc.render.resolution_y = 1400, 800
for i, ob in enumerate([o for o in sc.objects if o.type == "MESH"]): ob.location = ((i % 5) * 2.6, 0, -(i // 5) * 2.4); ob.rotation_euler = (math.radians(0), 0, math.radians(-35))
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = "ORTHO"; cam.data.ortho_scale = 15.5
cam.location = (5.2, -12, 1.4); cam.rotation_euler = (Vector((5.2, 0, -2.7)) - cam.location).to_track_quat("-Z", "Y").to_euler()
sc.render.filepath = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Saved", "Review", "fx_meshes.png")); bpy.ops.render.render(write_still=True)
