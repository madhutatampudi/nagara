"""NAGARA - shared helpers for the placeholder "swarm" models (boss body, shield, looter pack): a tiny mesh accumulator
with per-vertex bone weights, a swept-tube primitive, materials, Workbench preview renders and checks. Meters, Z up,
characters face -Y, character's left = +X. Used by build_scuttler.py and build_swarm_props.py (headless: blender -b)."""
import math
import os
import random
import sys

import bpy
from mathutils import Vector
V = Vector

Y = Vector((0, 1, 0))
Z = Vector((0, 0, 1))
X = Vector((1, 0, 0))

# name: (rgb, roughness, metallic, emission rgb or None)
PALETTE = {
    "skin": ((0.074, 0.093, 0.130), 0.75, 0.0, None),       # #4A5868 (linear approx)
    "skin_dark": ((0.027, 0.041, 0.065), 0.8, 0.0, None),
    "rope": ((0.25, 0.20, 0.10), 0.95, 0.0, None),
    "iron": ((0.020, 0.020, 0.023), 0.55, 0.8, None),
    "rust": ((0.15, 0.045, 0.016), 0.8, 0.5, None),
    "cloth": ((0.045, 0.038, 0.030), 0.95, 0.0, None),
    "leather": ((0.040, 0.022, 0.013), 0.8, 0.0, None),
    "wood": ((0.050, 0.037, 0.026), 0.9, 0.0, None),
    "fungus_cap": ((0.21, 0.78, 0.70), 0.5, 0.0, (0.05, 0.5, 0.45)),
    "fungus_stem": ((0.024, 0.39, 0.33), 0.6, 0.0, None),
    "fungus_mat": ((0.012, 0.07, 0.065), 0.9, 0.0, None),
    "mask": ((0.69, 0.67, 0.60), 0.6, 0.0, None),
    "mask_crack": ((0.05, 0.045, 0.04), 0.9, 0.0, None),
    "plank": ((0.12, 0.075, 0.04), 0.9, 0.0, None),
    "plank_dark": ((0.05, 0.035, 0.022), 0.9, 0.0, None),
    "char": ((0.008, 0.007, 0.006), 0.95, 0.0, None),
    "sack": ((0.30, 0.25, 0.16), 0.95, 0.0, None),
    "hood": ((0.07, 0.057, 0.045), 0.95, 0.0, None),
    "sackpatch": ((0.12, 0.08, 0.05), 0.95, 0.0, None),
}
_MATS = {}


def material(name):
    if name in _MATS:
        return _MATS[name]
    rgb, rough, metal, emit = PALETTE[name]
    m = bpy.data.materials.new("M_Swarm_" + name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    if emit:
        b.inputs["Emission Color"].default_value = (*emit, 1)
        b.inputs["Emission Strength"].default_value = 0.4
    m.diffuse_color = (*[min(1, c ** 0.45) for c in rgb], 1)   # viewport/Workbench colour (roughly sRGB)
    _MATS[name] = m
    return m


def frame(t, ref):
    """u, v perpendicular to unit t; u follows ref, v = t x u"""
    u = ref - t * ref.dot(t)
    if u.length < 1e-4:
        u = (Z if abs(t.z) < 0.9 else X) - t * (Z if abs(t.z) < 0.9 else X).dot(t)
    u.normalize()
    return u, t.cross(u)


def smooth(a, b, f):
    f = f * f * (3 - 2 * f)
    return a + (b - a) * f


class Mesh:
    def __init__(self, name):
        self.name = name
        self.v, self.w, self.f, self.fm, self.fx = [], [], [], [], []
        self.mats = []

    def mi(self, mat):
        if mat not in self.mats:
            self.mats.append(mat)
        return self.mats.index(mat)

    def vert(self, p, w=None):
        self.v.append((p[0], p[1], p[2]))
        self.w.append(w or {})
        return len(self.v) - 1

    def face(self, idx, mat, fixed=False):
        """fixed=True: the winding is right as given (open sheets); others get their normals recalculated"""
        self.f.append(tuple(idx))
        self.fm.append(self.mi(mat))
        self.fx.append(fixed)

    def tris(self):
        return sum(len(f) - 2 for f in self.f)

    def tube(self, pts, ru, rv=None, ws=None, sides=8, mat="skin", ref=Y, caps=(True, True), closed=False):
        """swept ellipse (ru along ref, rv the other way) through pts; ru/rv/ws are one value or one per point"""
        n = len(pts)
        rv = ru if rv is None else rv
        ru = ru if isinstance(ru, (list, tuple)) else [ru] * n
        rv = rv if isinstance(rv, (list, tuple)) else [rv] * n
        ws = ws if isinstance(ws, list) else [ws] * n
        ring = []
        for i in range(n):
            if closed:
                t = pts[(i + 1) % n] - pts[i - 1]
            else:
                t = pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]
            t = t.normalized() if t.length > 1e-9 else Z
            r = ref(i) if callable(ref) else ref
            u, v = frame(t, r)
            ring.append([self.vert(pts[i] + u * (ru[i] * math.cos(a)) + v * (rv[i] * math.sin(a)), ws[i])
                         for a in (2 * math.pi * k / sides for k in range(sides))])
        for i in range(n if closed else n - 1):
            a, b = ring[i], ring[(i + 1) % n]
            for k in range(sides):
                k2 = (k + 1) % sides
                self.face((a[k], a[k2], b[k2], b[k]), mat)
        if not closed:
            for end, rg, i in ((0, ring[0], 0), (1, ring[-1], n - 1)):
                c = self.vert(pts[i], ws[i])
                for k in range(sides):
                    k2 = (k + 1) % sides
                    if caps[end]:
                        self.face((c, rg[k], rg[k2]) if end else (c, rg[k2], rg[k]), mat)

    def loft(self, rings, ws=None, mat="skin", caps=(True, True), closed=True, fixed=False, seam=None):
        """faces between consecutive rings (lists of points, equal length); ws one dict or a list per ring"""
        ws = ws if isinstance(ws, list) else [ws] * len(rings)
        ids = [[self.vert(p, ws[i]) for p in r] for i, r in enumerate(rings)]
        n = len(ids[0])
        for i in range(len(ids) - 1):
            for k in range(n if closed else n - 1):
                k2 = (k + 1) % n
                if k == n - 1 and seam is not None and not seam[i]:
                    continue
                self.face((ids[i][k], ids[i][k2], ids[i + 1][k2], ids[i + 1][k]), mat, fixed)
        for end, i in ((0, 0), (1, len(ids) - 1)):
            if caps[end] and closed:
                c = self.vert(sum((V(p) for p in rings[i]), V((0, 0, 0))) / n, ws[i])
                for k in range(n):
                    k2 = (k + 1) % n
                    self.face((c, ids[i][k], ids[i][k2]) if end else (c, ids[i][k2], ids[i][k]), mat, fixed)

    def box(self, c, ax, ay, az, ws=None, mat="iron"):
        """cuboid, centre c, half-extent vectors ax, ay, az"""
        vs = [self.vert(c + ax * sx + ay * sy + az * sz, ws) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
        for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
            self.face([vs[i] for i in q], mat)
        # winding is fixed by recalc_normals at build time

    def build(self, parent=None, arm=None, parent_bone=None):
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.v, [], self.f)
        me.update()
        for m in self.mats:
            me.materials.append(material(m))
        me.polygons.foreach_set("material_index", self.fm)
        try:
            me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
        except Exception:
            pass
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(me)
        bm.faces.ensure_lookup_table()
        bmesh.ops.recalc_face_normals(bm, faces=[f for f in bm.faces if not self.fx[f.index]])
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        groups = {}
        for i, w in enumerate(self.w):
            top = sorted(w.items(), key=lambda kv: -kv[1])[:4]
            s = sum(x for _, x in top)
            for bone, x in top:
                if x / s < 1e-4:
                    continue
                g = groups.get(bone) or groups.setdefault(bone, ob.vertex_groups.new(name=bone))
                g.add([i], x / s, "REPLACE")
        if arm is not None:
            ob.parent = arm
            md = ob.modifiers.new("Armature", "ARMATURE")
            md.object = arm
        return ob


def solidify(ob, thickness):
    bpy.context.view_layer.objects.active = ob
    md = ob.modifiers.new("Solid", "SOLIDIFY")
    md.thickness = thickness
    md.offset = -1
    bpy.ops.object.modifier_apply(modifier=md.name)


def scene_stats(objs):
    """triangles, bounding box in world space"""
    dg = bpy.context.evaluated_depsgraph_get()
    tris, lo, hi = 0, Vector((1e9,) * 3), Vector((-1e9,) * 3)
    for ob in objs:
        me = ob.data
        me.calc_loop_triangles()
        tris += len(me.loop_triangles)
        for v in me.vertices:
            p = ob.matrix_world @ v.co
            lo = Vector(map(min, lo, p))
            hi = Vector(map(max, hi, p))
    return tris, lo, hi


# ------------------------------------------------------------------ previews (Workbench: cheap on memory)
def render_setup(res):
    sc = bpy.context.scene
    try:
        sc.render.engine = "BLENDER_WORKBENCH"
    except TypeError:
        sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.film_transparent = False
    sc.display.shading.light = "STUDIO"
    sc.display.shading.color_type = "MATERIAL"
    sc.display.shading.show_cavity = True
    sc.display.shading.show_specular_highlight = False
    sc.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("W")
    w.color = (0.12, 0.14, 0.16)
    sc.world = w
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
    bpy.context.scene.collection.objects.link(cam)
    cam.data.type = "ORTHO"
    sc.camera = cam
    return cam


def shoot(cam, path, centre, ortho, direction):
    """direction = unit vector from the target to the camera"""
    d = Vector(direction).normalized()
    cam.location = Vector(centre) + d * 8
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.ortho_scale = ortho
    cam.data.clip_end = 50
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def sheet(paths, out):
    """paste renders side by side (system PIL is not in Blender: use Blender's own image API)"""
    imgs = [bpy.data.images.load(p) for p in paths]
    w, h = imgs[0].size
    buf = [0.0] * (w * h * 4 * len(imgs))
    for i, im in enumerate(imgs):
        px = list(im.pixels)
        for row in range(h):
            dst = (row * w * len(imgs) + i * w) * 4
            buf[dst:dst + w * 4] = px[row * w * 4:(row + 1) * w * 4]
    res = bpy.data.images.new("sheet", w * len(imgs), h)
    res.pixels = buf
    res.filepath_raw = out
    res.file_format = "PNG"
    res.save()
    for im in imgs:
        bpy.data.images.remove(im)
    bpy.data.images.remove(res)
