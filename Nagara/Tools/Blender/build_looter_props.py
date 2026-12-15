"""NAGARA - looter hood and sack (stand-in props, PLACEHOLDER look until the Meshy pass).

Headless:  blender.exe -b --factory-startup --python build_looter_props.py -- <out_dir> [hood|sack|both] [--render]
Writes SM_Looter_Hood.fbx and SM_Looter_Sack.fbx (cm, Z up) to <out_dir>, and with --render
<out_dir>/preview/<name>_<view>.png (<= 1024 px). One mesh each, two material slots: 0 cloth, 1 rope.

Hood: a head-hugging cowl with a pointed, back-swept peak, an oval face opening with a rolled rim, a shoulder mantle
and a tie cord that starts at the rim, ends in a knot and two tails (nothing floats).
Sack: a loot sack with lumps from what is inside, a gathered and ruffled mouth, a rope tie with a knot and tails,
a seam with stitches, and a closed carry loop of thick rope that is knotted into the tie.
Units while building are metres; the export scales by 100 (cm).
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector, noise

CLOTH, ROPE = 0, 1


# ------------------------------------------------------------------ helpers

def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


def keyed(keys, x):
    """Catmull-Rom interpolation through (x, value) keys: smooth, no plateaus between keys"""
    if x <= keys[0][0]:
        return keys[0][1]
    for i in range(len(keys) - 1):
        x0, v1 = keys[i]
        x1, v2 = keys[i + 1]
        if x <= x1:
            v0 = keys[max(i - 1, 0)][1]
            v3 = keys[min(i + 2, len(keys) - 1)][1]
            t = (x - x0) / (x1 - x0)
            return 0.5 * ((2 * v1) + (-v0 + v2) * t + (2 * v0 - 5 * v1 + 4 * v2 - v3) * t * t + (-v0 + 3 * v1 - 3 * v2 + v3) * t ** 3)
    return keys[-1][1]


def tube(bm, pts, radius, sides=7, mat=ROPE, cap=True, taper=None):
    """A round tube along a polyline (parallel-transported frame); radius may vary along it via taper(i/(n-1))"""
    n = len(pts)
    rings = []
    tans = []
    for i in range(n):
        a = pts[max(i - 1, 0)]
        b = pts[min(i + 1, n - 1)]
        tans.append((b - a).normalized())
    ref = Vector((0, 0, 1)) if abs(tans[0].z) < 0.9 else Vector((1, 0, 0))
    nrm = tans[0].cross(ref).normalized()
    for i in range(n):
        t = tans[i]
        nrm = (nrm - t * nrm.dot(t)).normalized()
        bin_ = t.cross(nrm).normalized()
        r = radius * (taper(i / (n - 1)) if taper else 1.0)
        ring = []
        for k in range(sides):
            ang = 2 * math.pi * k / sides
            ring.append(bm.verts.new(pts[i] + (nrm * math.cos(ang) + bin_ * math.sin(ang)) * r))
        rings.append(ring)
    for i in range(n - 1):
        for k in range(sides):
            f = bm.faces.new((rings[i][k], rings[i][(k + 1) % sides], rings[i + 1][(k + 1) % sides], rings[i + 1][k]))
            f.material_index = mat
            f.smooth = True
    if cap:
        for ring in (rings[0], rings[-1]):
            f = bm.faces.new(ring if ring is rings[-1] else list(reversed(ring)))
            f.material_index = mat
            f.smooth = True


def blob(bm, centre, radii, mat=ROPE, seg=10, rings=6, rot=None):
    """A small ellipsoid (knots, wraps)"""
    verts = []
    for j in range(rings + 1):
        v = math.pi * j / rings
        ring = []
        count = 1 if j in (0, rings) else seg
        for k in range(count):
            u = 2 * math.pi * k / seg
            p = Vector((radii[0] * math.sin(v) * math.cos(u), radii[1] * math.sin(v) * math.sin(u), radii[2] * math.cos(v)))
            if rot:
                p = rot @ p
            ring.append(bm.verts.new(centre + p))
        verts.append(ring)
    for j in range(rings):
        a, b = verts[j], verts[j + 1]
        for k in range(seg):
            if len(a) == 1:
                f = bm.faces.new((a[0], b[(k + 1) % seg], b[k]))
            elif len(b) == 1:
                f = bm.faces.new((a[k], a[(k + 1) % seg], b[0]))
            else:
                f = bm.faces.new((a[k], a[(k + 1) % seg], b[(k + 1) % seg], b[k]))
            f.material_index = mat
            f.smooth = True


def grid_surface(bm, rows, mat=CLOTH):
    """rows: list of rings, each a list of Vector (all the same count, open: not wrapped). Returns the verts"""
    vs = [[bm.verts.new(p) for p in row] for row in rows]
    for j in range(len(vs) - 1):
        for k in range(len(vs[j]) - 1):
            f = bm.faces.new((vs[j][k], vs[j][k + 1], vs[j + 1][k + 1], vs[j + 1][k]))
            f.material_index = mat
            f.smooth = True
    return vs


def new_mesh_object(name, bm):
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0004)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def make_materials():
    def mat(name, colour, rough):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        bsdf.inputs["Base Color"].default_value = colour
        bsdf.inputs["Roughness"].default_value = rough
        m.diffuse_color = colour
        return m
    return [mat("MI_Looter_Cloth", (0.36, 0.30, 0.22, 1.0), 0.95), mat("MI_Looter_Rope", (0.55, 0.45, 0.30, 1.0), 0.9)]


# ------------------------------------------------------------------ hood

def build_hood():
    H = 0.46                      # height, hem to peak
    rows, cols = 56, 80
    rx_keys = [(0.0, 0.2), (0.12, 0.15), (0.26, 0.118), (0.42, 0.126), (0.6, 0.12), (0.76, 0.092), (0.88, 0.056), (0.96, 0.024), (1.0, 0.003)]
    ry_keys = [(0.0, 0.185), (0.12, 0.15), (0.26, 0.12), (0.42, 0.145), (0.6, 0.155), (0.76, 0.125), (0.88, 0.082), (0.96, 0.036), (1.0, 0.004)]
    gap_keys = [(0.0, 0.50), (0.2, 0.62), (0.45, 1.00), (0.64, 1.04), (0.78, 0.86), (0.9, 0.5), (0.97, 0.12), (1.0, 0.0)]

    def point(s, u):
        """s 0..1 up the hood, u 0..1 round from one face edge to the other"""
        g = keyed(gap_keys, s)
        a = g + (2 * math.pi - 2 * g) * u            # angle from the front (-Y)
        rx, ry = keyed(rx_keys, s), keyed(ry_keys, s)
        z = s * H
        # the mantle hem sits lower at the back and sides than at the front, so it drapes
        z -= 0.05 * (1 - smooth(s / 0.22)) * (0.5 - 0.5 * math.cos(a))
        x = rx * math.sin(a)
        y = -ry * math.cos(a)
        # peak swept back and a little down, like a worn cowl
        y += 0.13 * s ** 2.6
        z -= 0.02 * s ** 4
        # folds: vertical pleats stronger at the hem, plus a slow cloth wobble
        pleat = (0.016 * math.sin(6.0 * a + 2.0 * s) * (1 - smooth(s / 0.5)) + 0.007 * math.sin(11.0 * a + 5 * s) * (1 - smooth(s / 0.4))
                 + 0.006 * math.sin(4.0 * a - 3 * s) * smooth(s / 0.3) * (1 - smooth((s - 0.5) / 0.4)))
        wob = 0.011 * noise.noise(Vector((x * 7, y * 7, z * 7))) + 0.004 * noise.noise(Vector((x * 22, y * 22, z * 22)))
        # a centre seam down the back, a pinch of cloth
        wob += 0.006 * math.exp(-((a - math.pi) / 0.07) ** 2) * (0.4 + s)
        d = pleat + wob
        r = math.hypot(x, y) + 1e-6
        x += x / r * d
        y += y / r * d
        # the neck tucks in under the head and the hem kicks out at the back
        return Vector((x, y, z))

    bm = bmesh.new()
    verts = grid_surface(bm, [[point(j / (rows - 1), k / (cols - 1)) for k in range(cols)] for j in range(rows)])
    # thicken: duplicate inward, so the cloth has an edge you can see at the face opening and the hem
    inner = []
    for j in range(rows):
        row = []
        for k in range(cols):
            v = verts[j][k].co
            n = Vector((v.x, v.y, 0.0))
            n = n.normalized() if n.length > 1e-5 else Vector((0, 0, 1))
            thick = 0.010 * (1 - 0.6 * smooth((j / (rows - 1) - 0.8) / 0.2))
            row.append(bm.verts.new(v - n * thick - Vector((0, 0, 0.0))))
        inner.append(row)
    for j in range(rows - 1):
        for k in range(cols - 1):
            f = bm.faces.new((inner[j][k], inner[j + 1][k], inner[j + 1][k + 1], inner[j][k + 1]))
            f.material_index = CLOTH
            f.smooth = True
    for k in (0, cols - 1):           # close the side edges (the face opening)
        for j in range(rows - 1):
            f = bm.faces.new((verts[j][k], verts[j + 1][k], inner[j + 1][k], inner[j][k]))
            f.material_index = CLOTH
    for j in (0,):                     # and the hem
        for k in range(cols - 1):
            f = bm.faces.new((verts[j][k], inner[j][k], inner[j][k + 1], verts[j][k + 1]))
            f.material_index = CLOTH

    # rolled rim round the face opening: a fat tube of the same cloth, following both edges and the brow
    rim = []
    for k in (0, cols - 1):
        side = [verts[j][k].co.copy() for j in range(2, rows - 6)]
        rim.append(side)
    for side in rim:
        tube(bm, [p for p in side[::2]], 0.0115, sides=7, mat=CLOTH, taper=lambda t: 0.8 + 0.5 * math.sin(math.pi * t))
    # hem trim: a thin rope hem all round, visible at the mantle edge
    hem = [verts[0][k].co + Vector((0, 0, 0.004)) for k in range(0, cols, 2)]
    tube(bm, hem, 0.0065, sides=5, mat=ROPE, cap=True)

    # tie cord: from the rim at neck height, down the chest to a knot, two tails
    left = verts[7][0].co.copy()
    right = verts[7][cols - 1].co.copy()
    knot = Vector((0.0, -0.2, -0.015))
    for p0 in (left, right):
        sgn = 1 if p0.x > 0 else -1
        mid = Vector((p0.x * 0.55, p0.y - 0.035, (p0.z + knot.z) * 0.5 + 0.01))
        pts = [p0 - Vector((0, 0, 0.004)), p0 + Vector((sgn * 0.004, -0.018, -0.02)), mid, knot + Vector((sgn * 0.014, 0.004, 0.006)), knot]
        curve = []
        for i in range(24):
            t = i / 23
            # quadratic through three, then into the knot
            a = pts[0].lerp(pts[2], t)
            b = pts[2].lerp(pts[4], t)
            curve.append(a.lerp(b, t) + Vector((0, 0, 0)))
        tube(bm, curve, 0.0065, sides=6)
    blob(bm, knot, (0.022, 0.016, 0.017))
    for sgn, drop in ((-1, 0.075), (1, 0.055)):
        tail = [knot + Vector((sgn * 0.004 * t * 4, -0.004 * t * 3, -drop * t)) + Vector((sgn * 0.012 * math.sin(t * 2.5), 0, 0))
                for t in [i / 10 for i in range(11)]]
        tube(bm, tail, 0.0058, sides=6, taper=lambda t: 1.0 - 0.25 * t)
        blob(bm, tail[-1], (0.011, 0.011, 0.016))    # a tied-off end
    return new_mesh_object("SM_Looter_Hood", bm)


# ------------------------------------------------------------------ sack

def build_sack():
    rows, cols = 64, 72
    body_keys = [(0.0, 0.0), (0.012, 0.09), (0.06, 0.145), (0.13, 0.172), (0.2, 0.15), (0.245, 0.1), (0.275, 0.058), (0.292, 0.04)]
    NECK_Z = 0.292
    lumps = [(0.9, 0.12, 0.030, 0.55), (2.7, 0.19, 0.026, 0.5), (4.3, 0.08, 0.034, 0.6), (5.4, 0.22, 0.022, 0.45), (1.8, 0.05, 0.024, 0.5)]

    def body_point(s, phi):
        z = keyed([(0, 0.0), (1, NECK_Z)], s) if False else s * NECK_Z
        r = keyed(body_keys, z)
        # items inside push the cloth out; gaussian lumps in angle and height
        bump = 0.0
        for (a0, z0, amp, wid) in lumps:
            da = math.atan2(math.sin(phi - a0), math.cos(phi - a0))
            bump += amp * math.exp(-(da / wid) ** 2 - ((z - z0) / 0.07) ** 2)
        bump += 0.012 * noise.noise(Vector((math.cos(phi) * 4, math.sin(phi) * 4, z * 14)))
        # wrinkles run toward the neck
        wr = 0.006 * math.sin(7 * phi + 9 * z) * smooth((z - 0.12) / 0.15) + 0.007 * math.sin(9 * phi + 2 * noise.noise(Vector((phi, z * 8, 1.0)))) * smooth((z - 0.17) / 0.1)
        # seam ridge at phi = 0.5 rad
        ds = phi - 0.5
        seam = 0.006 * math.exp(-(ds / 0.035) ** 2) if z > 0.015 else 0.0
        rr = max(r + (bump + wr + seam) * smooth(z / 0.05) * (1 - smooth((z - 0.2) / 0.09)), 0.0)
        sag = 1.0 + 0.14 * (1 - smooth(z / 0.14))           # sits flat: wider at the bottom
        return Vector((rr * sag * math.cos(phi) * 1.0 + 0.05 * (z / NECK_Z) ** 2, rr * sag * math.sin(phi) * 0.86, z + (0.012 * (1 - smooth(z / 0.03)) if rr > 0 else 0)))

    bm = bmesh.new()
    body = []
    for j in range(rows):
        s = j / (rows - 1)
        body.append([body_point(s, 2 * math.pi * k / cols) for k in range(cols)])
    vs = [[bm.verts.new(p) for p in row] for row in body]
    for j in range(rows - 1):
        for k in range(cols):
            f = bm.faces.new((vs[j][k], vs[j][(k + 1) % cols], vs[j + 1][(k + 1) % cols], vs[j + 1][k]))
            f.material_index = CLOTH
            f.smooth = True

    # gathered mouth: a frilled collar above the tie, ragged on top, with raw fibres hanging off the edge
    mrows = 22
    top_ring = [vs[-1][k].co.copy() for k in range(cols)]
    mv = [[bm.verts.new(p) for p in top_ring]]
    for j in range(1, mrows):
        t = j / (mrows - 1)
        row = []
        for k in range(cols):
            phi = 2 * math.pi * k / cols
            flare = 0.04 + (0.03 + 0.012 * math.sin(5 * phi + 0.8)) * smooth(t) ** 1.2
            ruffle = 1.0 + 0.14 * math.sin(9 * phi + 3 * t) * smooth(t) + 0.05 * math.sin(14 * phi)
            r = flare * ruffle
            top = NECK_Z + 0.012 + 0.075 * t + 0.014 * noise.noise(Vector((phi * 2.0, t * 2.0, 3.1))) * t
            lean = 0.02 * t * t
            row.append(bm.verts.new(Vector((r * math.cos(phi) + lean, r * math.sin(phi) * 0.9, top - 0.012 * smooth(t - 0.5) * (0.5 + 0.5 * math.sin(5 * phi))))))
        mv.append(row)
    for j in range(mrows - 1):
        for k in range(cols):
            f = bm.faces.new((mv[j][k], mv[j][(k + 1) % cols], mv[j + 1][(k + 1) % cols], mv[j + 1][k]))
            f.material_index = CLOTH
            f.smooth = True
    # inside of the open mouth: a dark funnel down into the sack so it is not a hollow shell
    rim = [mv[-1][k] for k in range(cols)]
    inner = [bm.verts.new(Vector((v.co.x * 0.88, v.co.y * 0.88, v.co.z - 0.0))) for v in rim]
    for k in range(cols):
        f = bm.faces.new((rim[k], inner[k], inner[(k + 1) % cols], rim[(k + 1) % cols]))
        f.material_index = CLOTH
    centre_low = bm.verts.new(Vector((0.0, 0.0, NECK_Z + 0.03)))
    for k in range(cols):
        f = bm.faces.new((inner[k], centre_low, inner[(k + 1) % cols]))
        f.material_index = CLOTH

    # rope tie: three wraps of a helix round the neck, a knot and two tails
    wraps = []
    for i in range(110):
        t = i / 109
        phi = 2 * math.pi * 3.0 * t + 0.3
        z = NECK_Z - 0.012 + 0.030 * t
        r = keyed(body_keys, min(z, NECK_Z)) + 0.0065 if z < NECK_Z else 0.0415
        wraps.append(Vector((r * math.cos(phi), r * math.sin(phi) * 0.9, z)))
    tube(bm, wraps, 0.0068, sides=6)
    knot = wraps[-1] + Vector((0.0, 0.0, 0.002))
    blob(bm, knot, (0.020, 0.018, 0.016))
    dirn = Vector((knot.x, knot.y, 0)).normalized()
    side = Vector((-dirn.y, dirn.x, 0))
    for sgn, ln in ((-1, 0.115), (1, 0.085)):
        pts = []
        for i in range(12):
            t = i / 11
            pts.append(knot + dirn * (0.012 + 0.03 * t) + side * (sgn * 0.02 * t) + Vector((0, 0, -ln * t * 0.9 + 0.006)))
        tube(bm, pts, 0.0058, sides=6, taper=lambda t: 1.0 - 0.3 * t)
        blob(bm, pts[-1], (0.010, 0.010, 0.014))

    # carry loop: thick rope in a teardrop leaning away from the mouth, whipped to the tie at both ends so it is held, not floating
    loop = []
    for i in range(41):
        t = i / 40
        ang = math.pi * t
        loop.append(-side * 0.04 * math.cos(ang) - dirn * (0.045 + 0.09 * math.sin(ang) ** 1.5) + Vector((0, 0, NECK_Z - 0.012 + 0.2 * math.sin(ang) ** 0.8)))
    tube(bm, loop, 0.0125, sides=8)
    for e in (loop[0], loop[-1]):
        blob(bm, e + Vector((0, 0, -0.002)), (0.017, 0.017, 0.013))

    # seam stitches: short crossings along the seam, from the hem to the tie
    for i in range(14):
        z = 0.03 + i * 0.0165
        r = keyed(body_keys, z) * (1.0 + 0.14 * (1 - smooth(z / 0.14)))
        for dphi in (-0.05, 0.05):
            pass
        p0 = Vector((math.cos(0.5 - 0.07) * (r + 0.007), math.sin(0.5 - 0.07) * (r + 0.007) * 0.86, z - 0.004))
        p1 = Vector((math.cos(0.5 + 0.07) * (r + 0.007), math.sin(0.5 + 0.07) * (r + 0.007) * 0.86, z + 0.004))
        tube(bm, [p0, p0.lerp(p1, 0.5) + Vector((math.cos(0.5), math.sin(0.5), 0)) * 0.003, p1], 0.0024, sides=4, cap=True)

    return new_mesh_object("SM_Looter_Sack", bm)


# ------------------------------------------------------------------ export + render

def finish(ob, mats):
    for m in mats:
        ob.data.materials.append(m)
    ob.data.polygons.foreach_set("use_smooth", [True] * len(ob.data.polygons))
    ob.data.update()
    return ob


def export(ob, path):
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, global_scale=100.0, apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE",
                             axis_forward="-Y", axis_up="Z", object_types={"MESH"}, mesh_smooth_type="FACE", add_leaf_bones=False)


def render(ob, out_dir, name, views, centre_z, dist):
    sc = bpy.context.scene
    try:
        sc.render.engine = "BLENDER_WORKBENCH"
    except TypeError:
        pass
    sc.render.resolution_x = sc.render.resolution_y = 512
    sc.render.film_transparent = False
    sc.display.shading.light = "STUDIO"
    sc.display.shading.color_type = "MATERIAL"
    sc.display.shading.show_cavity = True
    sc.display.shading.cavity_type = "BOTH"
    sc.display.shading.show_shadows = True
    w = bpy.data.worlds.new("w")
    w.color = (0.32, 0.36, 0.42)
    sc.world = w
    cam_data = bpy.data.cameras.new("cam")
    cam_data.lens = 70
    cam = bpy.data.objects.new("cam", cam_data)
    sc.collection.objects.link(cam)
    sc.camera = cam
    os.makedirs(os.path.join(out_dir, "preview"), exist_ok=True)
    paths = []
    for vname, az, el in views:
        a, e = math.radians(az), math.radians(el)
        cam.location = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))) * dist + Vector((0, 0, centre_z))
        direction = Vector((0, 0, centre_z)) - cam.location
        cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
        p = os.path.join(out_dir, "preview", "%s_%s.png" % (name, vname))
        sc.render.filepath = p
        bpy.ops.render.render(write_still=True)
        paths.append(p)
    return paths


def montage(paths, out):
    try:
        from PIL import Image
    except ImportError:
        return
    ims = [Image.open(p) for p in paths]
    W = sum(i.width for i in ims)
    m = Image.new("RGB", (W, ims[0].height))
    x = 0
    for i in ims:
        m.paste(i, (x, 0))
        x += i.width
    m.save(out)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    out_dir = os.path.abspath(argv[0] if argv else os.getcwd())
    which = argv[1] if len(argv) > 1 and not argv[1].startswith("--") else "both"
    do_render = "--render" in argv
    os.makedirs(out_dir, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mats = make_materials()
    jobs = []
    if which in ("hood", "both"):
        jobs.append(("SM_Looter_Hood", build_hood, 0.14, 1.3, [("front", 0, 8), ("side", 90, 8), ("three", 40, 20), ("back", 180, 8)]))
    if which in ("sack", "both"):
        jobs.append(("SM_Looter_Sack", build_sack, 0.24, 1.45, [("front", 0, 8), ("side", 90, 8), ("three", 40, 20), ("top", 20, 55)]))
    for name, fn, cz, dist, views in jobs:
        for ob in list(bpy.data.objects):
            bpy.data.objects.remove(ob)
        ob = finish(fn(), mats)
        ob.name = name
        bb = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
        print("LOOTER %s bbox cm: %.1f x %.1f x %.1f, %d tris-ish faces" % (name, 100 * (max(v.x for v in bb) - min(v.x for v in bb)),
              100 * (max(v.y for v in bb) - min(v.y for v in bb)), 100 * (max(v.z for v in bb) - min(v.z for v in bb)), len(ob.data.polygons)))
        export(ob, os.path.join(out_dir, name + ".fbx"))
        if do_render:
            paths = render(ob, out_dir, name, views, cz, dist)
            montage(paths, os.path.join(out_dir, "preview", name + "_sheet.png"))


main()
