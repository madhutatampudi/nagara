"""NAGARA Handcrafted Environment Kit Builder in Blender.

Builds modular Nanite-ready cliff, cave, walkway, and cathedral-trunk assets matching the reference
visuals (stratified moss-capped cliff shelves, rock grotto caves & overhangs, sunken stone & root
walkways, giant buttressed ancient trees), textured strictly with 100% Fab materials in UE5 (zero PH).

Outputs FBXs to: D:/AI/Game/Downloads/Fab/_prepared/Models/Handcraft/*.fbx
Run headless:
  D:/AI/Blender/blender.exe --background --python D:/AI/Game/Nagara/Tools/Blender/build_handcraft_kit.py
"""
import math
import os
import random

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector, noise

OUT_DIR = r"D:\AI\Game\Downloads\Fab\_prepared\Models\Handcraft"
os.makedirs(OUT_DIR, exist_ok=True)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def get_mat(name, preview_rgb=(0.35, 0.35, 0.35)):
    m = bpy.data.materials.get(name)
    if m is None:
        m = bpy.data.materials.new(name)
        m.diffuse_color = (*preview_rgb, 1.0)
    return m


def make_obj(name, bm, mats, smooth=False):
    bm.normal_update()
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for m in mats:
        mesh.materials.append(m)
    if smooth:
        for p in mesh.polygons:
            p.use_smooth = True
    return obj


def assign_planar_uv(mesh, scale=0.25):
    if not mesh.uv_layers:
        mesh.uv_layers.new(name="UVMap")
    uv = mesh.uv_layers.active.data
    verts = mesh.vertices
    for poly in mesh.polygons:
        n = poly.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for li in poly.loop_indices:
            co = verts[mesh.loops[li].vertex_index].co
            if az >= ax and az >= ay:
                uv[li].uv = (co.x * scale, co.y * scale)
            elif ax >= ay:
                uv[li].uv = (co.y * scale, co.z * scale)
            else:
                uv[li].uv = (co.x * scale, co.z * scale)


def export_fbx(obj, name):
    assign_planar_uv(obj.data)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out,
        use_selection=True,
        apply_scale_options="FBX_SCALE_UNITS",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        bake_anim=False,
    )
    obj.data.calc_loop_triangles()
    tris = len(obj.data.loop_triangles)
    d = obj.dimensions
    print(f"HANDCRAFT_BUILT {name}: tris={tris} size={d.x:.1f}x{d.y:.1f}x{d.z:.1f}m -> {out}")


def add_strata_slab(bm, center, sx, sy, sz, seed, mat_rock_idx=0, mat_moss_idx=1, twist=0.0):
    """Create a rugged angular sedimentary cliff shelf with crisp flat top terrace and stepped rock strata."""
    sub_bm = bmesh.new()
    bmesh.ops.create_cube(sub_bm, size=1.0)
    bmesh.ops.subdivide_edges(sub_bm, edges=list(sub_bm.edges), cuts=4, use_grid_fill=True)
    rng = random.Random(seed)
    off = Vector((rng.uniform(-50, 50), rng.uniform(-50, 50), rng.uniform(-50, 50)))
    rot_m = Matrix.Rotation(twist, 3, "Z")

    for v in sub_bm.verts:
        p = v.co.copy()
        # Slightly battered trapezoidal slope: wider base (-Z), sharper rim (+Z)
        slope_taper = 1.10 - max(-0.5, min(0.5, p.z)) * 0.22
        p.x *= sx * slope_taper
        p.y *= sy * slope_taper
        p.z *= sz
        n1 = noise.noise(p * 0.42 + off)
        n2 = noise.noise(p * 1.25 + off * 1.9)
        strata = math.sin(p.z * 6.5 + n1 * 1.2) * 0.16
        # Carve angular cliff fracture faces horizontally while keeping walkable flat mossy top
        p.x += (n1 * 0.60 + strata) * (sx * 0.18)
        p.y += (n2 * 0.55 + strata) * (sy * 0.18)
        if p.z > sz * 0.28:
            p.z = sz * 0.46 + n1 * 0.08 * sz
        else:
            p.z += n2 * 0.06 * sz
        v.co = Vector(center) + (rot_m @ p)

    # Copy vertices & faces into combined bmesh with material tags by face normal
    sub_bm.normal_update()
    vmap = {}
    for v in sub_bm.verts:
        vmap[v.index] = bm.verts.new(v.co)
    for f in sub_bm.faces:
        nf = bm.faces.new([vmap[v.index] for v in f.verts])
        nf.material_index = mat_moss_idx if f.normal.z > 0.62 else mat_rock_idx
        nf.smooth = False
    sub_bm.free()


def build_stratified_cliff(name, tiers, base_seed):
    """Create rugged blocky horizontal sedimentary basalt cliff wall with overlapping mossy terraces (no pancake buns)."""
    bm = bmesh.new()
    rng = random.Random(base_seed + 999)
    for i, (cx, cy, cz, sx, sy, sz, tw) in enumerate(tiers):
        # Overlap Z & broaden horizontal ledges into interlocking rock shelves
        add_strata_slab(bm, (cx, cy, cz * 0.86), sx * 1.12, sy * 1.08, sz * 1.24, base_seed + i * 37, 0, 1, tw)
        # Flanking buttress rock shoulder locking adjacent tiers together
        add_strata_slab(
            bm,
            (cx + rng.uniform(-0.8, 0.8), cy + rng.uniform(-0.6, 0.6), cz * 0.86 - sz * 0.28),
            sx * 0.82,
            sy * 0.88,
            sz * 1.18,
            base_seed + i * 53 + 11,
            0, 1, tw + rng.uniform(-0.4, 0.4),
        )
    for k in range(5):
        ang = rng.uniform(0, math.pi * 2)
        dist = rng.uniform(1.8, 3.8)
        add_strata_slab(
            bm,
            (math.cos(ang) * dist, math.sin(ang) * dist * 0.7, 0.35),
            rng.uniform(1.6, 2.8),
            rng.uniform(1.4, 2.4),
            rng.uniform(0.9, 1.5),
            base_seed + 500 + k,
            0, 1, rng.uniform(-0.8, 0.8),
        )
    bm.normal_update()
    obj = make_obj(name, bm, [get_mat("Rock", (0.28, 0.29, 0.30)), get_mat("MossCap", (0.14, 0.32, 0.14))])
    export_fbx(obj, name)


def build_cave_grotto(name, width, depth, height, seed, with_arch_trim=False):
    """Build a solid walk-through cave grotto / rocky overhang tunnel along local X axis (open +/-X).
    Enforces strict minimum inner bore clearance (|Y| >= 2.6m, roof Z >= 4.2m) so player + camera pass freely.
    """
    bm = bmesh.new()
    rng = random.Random(seed)
    n_ribs = 7
    for r in range(n_ribs):
        x = -depth * 0.5 + depth * (r / max(n_ribs - 1, 1))
        cy_bend = math.sin(r * 0.7 + seed) * 0.18
        half_span = max(3.35, width * 0.58)
        for side in (-1.0, 1.0):
            for tier_z, tier_h, tier_w in ((0.9, 2.8, 2.4), (3.0, 2.3, 2.7)):
                add_strata_slab(
                    bm,
                    (x + rng.uniform(-0.18, 0.18), cy_bend + side * (half_span + 0.95), tier_z),
                    depth / n_ribs * 1.50,
                    tier_w,
                    tier_h,
                    seed + r * 31 + (10 if side > 0 else 20) + int(tier_z * 10),
                    0, 1, rng.uniform(-0.18, 0.18),
                )
        add_strata_slab(
            bm,
            (x, cy_bend, height + 0.85 + rng.uniform(-0.1, 0.15)),
            depth / n_ribs * 1.60,
            width + 5.2,
            1.65,
            seed + 400 + r * 19,
            0, 1, rng.uniform(-0.08, 0.08),
        )
        if r in (0, n_ribs - 1):
            add_strata_slab(
                bm,
                (x + (0.45 if r == n_ribs - 1 else -0.45), cy_bend, height + 1.25),
                2.2,
                width + 5.4,
                1.1,
                seed + 700 + r,
                0, 1, 0.0,
            )

    # Hard guarantee: push any displaced rock vertices strictly out of the 5.2m wide x 4.1m tall walkthrough tunnel bore
    for v in bm.verts:
        if -depth * 0.65 <= v.co.x <= depth * 0.65:
            if abs(v.co.y) < 2.62 and 0.0 <= v.co.z < 4.15:
                if v.co.z > 3.10:
                    v.co.z = max(v.co.z, 4.18)
                else:
                    v.co.y = (2.65 if v.co.y >= 0.0 else -2.65) + rng.uniform(0.0, 0.15)

    if with_arch_trim:
        # Carved dark basalt + gold ancient stone lintel threshold on cave entrance (-X & +X)
        for end_x in (-depth * 0.52, depth * 0.52):
            for side in (-1.0, 1.0):
                bmesh.ops.create_cube(
                    bm, size=1.0,
                    matrix=Matrix.Translation((end_x, side * (width * 0.52), 2.1)) @ Matrix.Diagonal((0.75, 0.70, 4.4, 1.0)),
                )
            for f in bm.faces[-12:]:
                f.material_index = 2  # Stone
            # Gold inlaid arch trim keystones overhead
            bmesh.ops.create_cube(
                bm, size=1.0,
                matrix=Matrix.Translation((end_x, 0.0, height - 0.15)) @ Matrix.Diagonal((0.85, width * 0.92, 0.36, 1.0)),
            )
            for f in bm.faces[-6:]:
                f.material_index = 3  # GoldTrim

    bm.normal_update()
    mats = [get_mat("Rock", (0.28, 0.29, 0.30)), get_mat("MossCap", (0.14, 0.32, 0.14))]
    if with_arch_trim:
        mats += [get_mat("Stone", (0.18, 0.18, 0.20)), get_mat("Gold", (0.85, 0.60, 0.15))]
    obj = make_obj(name, bm, mats)
    export_fbx(obj, name)


def build_walkway_pavers(name, length, width, seed, step_rise=0.0):
    """Build irregular mossy ancient stone flagstone pavers + curb stones (safe flat walkable tops <= 4cm relief)."""
    bm = bmesh.new()
    rng = random.Random(seed)
    rows = max(4, int(length / 0.85))
    for r in range(rows):
        t = (r + 0.5) / rows
        cx = (t - 0.5) * length
        z_top = step_rise * t
        cols = rng.randint(2, 3)
        for c in range(cols):
            u = (c + 0.5) / cols - 0.5
            cy = u * width * 0.82 + rng.uniform(-0.10, 0.10)
            px = width / cols * rng.uniform(0.36, 0.44)
            lx = (length / rows) * rng.uniform(0.36, 0.44)
            res = bmesh.ops.create_cube(bm, size=1.0)
            verts = res["verts"]
            rot = Matrix.Rotation(rng.uniform(-0.18, 0.18), 3, "Z")
            for v in verts:
                p = Vector((v.co.x * lx * 2.0, v.co.y * px * 2.0, (v.co.z - 0.5) * 0.24))
                p = rot @ p + Vector((cx + rng.uniform(-0.06, 0.06), cy, z_top + 0.035))
                v.co = p
            bmesh.ops.bevel(bm, geom=verts, offset=0.03, segments=1, affect="EDGES", clamp_overlap=True)
        # Flanking mossy curb boulders on each side
        for side in (-1.0, 1.0):
            if rng.random() < 0.72:
                add_strata_slab(
                    bm,
                    (cx + rng.uniform(-0.2, 0.2), side * (width * 0.58 + rng.uniform(0.05, 0.35)), z_top + 0.12),
                    rng.uniform(0.55, 1.05),
                    rng.uniform(0.50, 0.85),
                    rng.uniform(0.30, 0.58),
                    seed + r * 17 + (1 if side > 0 else 2),
                    0, 1, rng.uniform(-0.6, 0.6),
                )
    bm.normal_update()
    # Tag stone faces as Stone (slot 2) while curb stays Rock/MossCap
    obj = make_obj(name, bm, [get_mat("Stone", (0.20, 0.20, 0.22)), get_mat("MossCap", (0.14, 0.32, 0.14))])
    export_fbx(obj, name)


def build_cathedral_trunk(name, height, base_rad, seed):
    """Build towering buttressed ancient forest trunk with twisted ground roots & upper canopy foliage clusters."""
    bm = bmesh.new()
    rng = random.Random(seed)
    segs = 14
    rings_n = 14
    off = Vector((rng.uniform(-20, 20), rng.uniform(-20, 20), rng.uniform(-20, 20)))

    # 1. Main fluted buttress trunk from Z=-0.6m up to height
    rings = []
    for iz in range(rings_n + 1):
        t = iz / rings_n
        z = -0.6 + (height + 0.6) * t
        taper = (1.0 - 0.58 * t) + 0.75 * max(0.0, 1.0 - t * 4.5) ** 2.0
        lean_x = math.sin(t * 2.1 + seed) * 0.35
        lean_y = math.cos(t * 1.7 + seed) * 0.28
        ring = []
        for ia in range(segs):
            a = 2.0 * math.pi * ia / segs
            flute = 1.0 + (0.34 if t < 0.22 else 0.12) * math.cos(5 * a + t * 1.8)
            r = base_rad * taper * flute + noise.noise(Vector((math.cos(a), math.sin(a), z * 0.5)) + off) * 0.08
            ring.append(bm.verts.new((lean_x + math.cos(a) * r, lean_y + math.sin(a) * r, z)))
        rings.append(ring)
    for a, b in zip(rings, rings[1:]):
        for i in range(segs):
            j = (i + 1) % segs
            f = bm.faces.new((a[i], a[j], b[j], b[i]))
            # Root flare lower Z gets moss patches
            z_avg = sum(v.co.z for v in f.verts) / 4.0
            f.material_index = 1 if (z_avg < 1.6 and rng.random() < 0.38) else 0
            f.smooth = True
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])

    # 2. Gnarled creeping roots snaking radially out along Z ~ 0..0.35m (2.5m - 3.8m reach)
    n_roots = 5
    for k in range(n_roots):
        base_a = (2.0 * math.pi * k / n_roots) + rng.uniform(-0.25, 0.25)
        r_len = rng.uniform(2.4, 3.8)
        prev_ring = None
        for ir in range(7):
            rt = ir / 6.0
            ang = base_a + math.sin(rt * 3.2 + k) * 0.25
            dist = base_rad * 0.65 + rt * r_len
            rz = max(-0.25, 0.72 * (1.0 - rt) ** 1.4 + 0.16 * math.sin(rt * math.pi * 2.0) - 0.10)
            rad = base_rad * (0.36 * (1.0 - 0.72 * rt))
            center = Vector((math.cos(ang) * dist, math.sin(ang) * dist, rz))
            fwd = Vector((math.cos(ang), math.sin(ang), -0.25)).normalized()
            side = fwd.cross(Vector((0, 0, 1))).normalized()
            up = side.cross(fwd).normalized()
            ring = []
            for isg in range(6):
                aa = 2.0 * math.pi * isg / 6.0
                ring.append(bm.verts.new(center + side * (math.cos(aa) * rad) + up * (math.sin(aa) * rad * 0.85)))
            if prev_ring:
                for isg in range(6):
                    j = (isg + 1) % 6
                    f = bm.faces.new((prev_ring[isg], prev_ring[j], ring[j], ring[isg]))
                    f.material_index = 1 if (rt > 0.2 and rng.random() < 0.45) else 0
                    f.smooth = True
            prev_ring = ring

    # 3. High spreading timber limbs + crossed UV foliage leaf cards (alpha-masked dark fern/canopy cards in UE5, zero saucer discs)
    uv_layer = bm.loops.layers.uv.verify()
    for b in range(7):
        ang = 2.0 * math.pi * b / 7.0 + rng.uniform(-0.25, 0.25)
        limb_len = rng.uniform(3.0, 4.6)
        cz = height * rng.uniform(0.58, 0.90)
        # Gnarled limb cylinder angling upward & outward from trunk
        p0 = Vector((math.cos(ang) * base_rad * 0.35, math.sin(ang) * base_rad * 0.35, cz - 1.1))
        p1 = Vector((math.cos(ang) * limb_len, math.sin(ang) * limb_len, cz + rng.uniform(0.8, 2.1)))
        for seg_idx in range(4):
            lt0 = seg_idx / 4.0
            lt1 = (seg_idx + 1) / 4.0
            c0 = p0.lerp(p1, lt0)
            c1 = p0.lerp(p1, lt1)
            r0 = base_rad * 0.26 * (1.0 - 0.55 * lt0)
            r1 = base_rad * 0.26 * (1.0 - 0.55 * lt1)
            dvec = (c1 - c0).normalized()
            svec = dvec.cross(Vector((0, 0, 1))).normalized() if abs(dvec.z) < 0.9 else Vector((1, 0, 0))
            uvec = svec.cross(dvec).normalized()
            ra = [bm.verts.new(c0 + svec * math.cos(2 * math.pi * k / 6) * r0 + uvec * math.sin(2 * math.pi * k / 6) * r0) for k in range(6)]
            rb = [bm.verts.new(c1 + svec * math.cos(2 * math.pi * k / 6) * r1 + uvec * math.sin(2 * math.pi * k / 6) * r1) for k in range(6)]
            for k in range(6):
                j = (k + 1) % 6
                lf = bm.faces.new((ra[k], ra[j], rb[j], rb[k]))
                lf.material_index = 0
                lf.smooth = True

        # Cluster of 4 crossed botanical leaf cards around each limb tip for airy lacy canopy shadows
        for lc in range(4):
            center = p1 + Vector((rng.uniform(-1.1, 1.1), rng.uniform(-1.1, 1.1), rng.uniform(-0.4, 1.0)))
            cw = rng.uniform(1.6, 2.3)
            ch = rng.uniform(1.4, 2.0)
            yaw_c = rng.uniform(0, math.pi)
            tilt_c = rng.uniform(-0.45, 0.45)
            rm = Matrix.Rotation(yaw_c, 3, "Z") @ Matrix.Rotation(tilt_c, 3, "X")
            quad_pts = [Vector((-cw, 0.0, -ch * 0.3)), Vector((cw, 0.0, -ch * 0.3)), Vector((cw, 0.0, ch * 0.7)), Vector((-cw, 0.0, ch * 0.7))]
            quad_uvs = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
            qverts = [bm.verts.new(center + rm @ qp) for qp in quad_pts]
            qf = bm.faces.new(qverts)
            qf.material_index = 2  # Leaf
            for lp, uv_val in zip(qf.loops, quad_uvs):
                lp[uv_layer].uv = uv_val

    bm.normal_update()
    # Assign planar UVs only to Bark/MossCap polygons (preserve exact 0..1 UVs on Leaf cards!)
    bark_mesh = bpy.data.meshes.new(name)
    bm.to_mesh(bark_mesh)
    bm.free()
    uv_active = bark_mesh.uv_layers.active.data
    verts = bark_mesh.vertices
    for poly in bark_mesh.polygons:
        if poly.material_index == 2:
            continue
        n = poly.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for li in poly.loop_indices:
            co = verts[bark_mesh.loops[li].vertex_index].co
            if az >= ax and az >= ay:
                uv_active[li].uv = (co.x * 0.25, co.y * 0.25)
            elif ax >= ay:
                uv_active[li].uv = (co.y * 0.25, co.z * 0.25)
            else:
                uv_active[li].uv = (co.x * 0.25, co.z * 0.25)
    obj = bpy.data.objects.new(name, bark_mesh)
    bpy.context.collection.objects.link(obj)
    for m in [get_mat("Bark", (0.20, 0.15, 0.11)), get_mat("MossCap", (0.12, 0.30, 0.12)), get_mat("Leaf", (0.09, 0.26, 0.11))]:
        bark_mesh.materials.append(m)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out,
        use_selection=True,
        apply_scale_options="FBX_SCALE_UNITS",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        bake_anim=False,
    )
    bark_mesh.calc_loop_triangles()
    d = obj.dimensions
    print(f"HANDCRAFT_BUILT {name}: tris={len(bark_mesh.loop_triangles)} size={d.x:.1f}x{d.y:.1f}x{d.z:.1f}m -> {out}")


def build_root_arch(name, span, height, seed):
    """Build gnarled mossy root arch spanning a side walkway or flanking canyon path."""
    bm = bmesh.new()
    rng = random.Random(seed)
    for strand in range(3):
        prev_ring = None
        for i in range(13):
            t = i / 12.0
            x = (strand - 1) * 0.45 + math.sin(t * math.pi * 2.0 + strand) * 0.22
            y = (t - 0.5) * span
            z = -0.35 + math.sin(t * math.pi) * (height + 0.35 + strand * 0.18)
            rad = 0.26 * (1.0 - 0.35 * math.sin(t * math.pi))
            center = Vector((x, y, z))
            ring = []
            for k in range(7):
                a = 2.0 * math.pi * k / 7.0
                ring.append(bm.verts.new(center + Vector((math.cos(a) * rad, 0.0, math.sin(a) * rad))))
            if prev_ring:
                for k in range(7):
                    j = (k + 1) % 7
                    f = bm.faces.new((prev_ring[k], prev_ring[j], ring[j], ring[k]))
                    f.material_index = 1 if rng.random() < 0.45 else 0
                    f.smooth = True
            prev_ring = ring
    bm.normal_update()
    obj = make_obj(name, bm, [get_mat("Bark", (0.20, 0.15, 0.11)), get_mat("MossCap", (0.12, 0.30, 0.12))])
    export_fbx(obj, name)


def _add_leaf_cards(bm, uv_layer, center, count, size_xy, rng, mat_idx):
    for _ in range(count):
        pos = center + Vector((rng.uniform(-0.85, 0.85), rng.uniform(-0.85, 0.85), rng.uniform(-0.35, 0.65)))
        cw = rng.uniform(size_xy[0] * 0.75, size_xy[0] * 1.15)
        ch = rng.uniform(size_xy[1] * 0.75, size_xy[1] * 1.15)
        rm = Matrix.Rotation(rng.uniform(0, math.pi), 3, "Z") @ Matrix.Rotation(rng.uniform(-0.55, 0.55), 3, "X")
        pts = [Vector((-cw, 0.0, -ch * 0.3)), Vector((cw, 0.0, -ch * 0.3)), Vector((cw, 0.0, ch * 0.7)), Vector((-cw, 0.0, ch * 0.7))]
        qverts = [bm.verts.new(pos + rm @ qp) for qp in pts]
        qf = bm.faces.new(qverts)
        qf.material_index = mat_idx
        for lp, uv_val in zip(qf.loops, [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]):
            lp[uv_layer].uv = uv_val


def _export_multi_mat_PreserveLeafUV(bm, name, mats, leaf_mat_idx):
    bm.normal_update()
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    if not mesh.uv_layers:
        mesh.uv_layers.new(name="UVMap")
    uv_active = mesh.uv_layers.active.data
    verts = mesh.vertices
    for poly in mesh.polygons:
        if poly.material_index == leaf_mat_idx:
            continue
        n = poly.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for li in poly.loop_indices:
            co = verts[mesh.loops[li].vertex_index].co
            if az >= ax and az >= ay:
                uv_active[li].uv = (co.x * 0.25, co.y * 0.25)
            elif ax >= ay:
                uv_active[li].uv = (co.y * 0.25, co.z * 0.25)
            else:
                uv_active[li].uv = (co.x * 0.25, co.z * 0.25)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for m in mats:
        mesh.materials.append(m)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out,
        use_selection=True,
        apply_scale_options="FBX_SCALE_UNITS",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        bake_anim=False,
    )
    mesh.calc_loop_triangles()
    d = obj.dimensions
    print(f"HANDCRAFT_BUILT {name}: tris={len(mesh.loop_triangles)} size={d.x:.1f}x{d.y:.1f}x{d.z:.1f}m -> {out}")
    return obj


def build_karst_spire(name, seed):
    """Towering fractured Electric Dreams karst cliff monolith with vertical fissures and mossy ledge crowns."""
    bm = bmesh.new()
    rng = random.Random(seed)
    tiers = [
        (0.0, 0.0, 2.2, 6.8, 5.6, 5.2, 0.08),
        (-0.4, 0.3, 6.4, 5.4, 4.6, 4.4, -0.14),
        (0.3, -0.2, 10.2, 4.4, 3.8, 4.2, 0.16),
        (-0.2, 0.2, 13.8, 3.3, 2.9, 3.6, -0.10),
        (0.1, 0.0, 16.5, 2.2, 2.0, 2.6, 0.22),
    ]
    for idx, (cx, cy, cz, sx, sy, sz, tw) in enumerate(tiers):
        add_strata_slab(bm, (cx, cy, cz), sx, sy, sz, seed + idx * 37, 0, 1, tw)
        # Side buttress fins breaking the boxy silhouette like eroded limestone towers
        ang = rng.uniform(0, math.pi * 2)
        add_strata_slab(bm, (cx + math.cos(ang) * sx * 0.38, cy + math.sin(ang) * sy * 0.38, cz - sz * 0.15), sx * 0.48, sy * 0.44, sz * 0.85, seed + 200 + idx, 0, 1, tw * 1.4)
    bm.normal_update()
    obj = make_obj(name, bm, [get_mat("Rock", (0.28, 0.26, 0.24)), get_mat("MossCap", (0.14, 0.32, 0.12))])
    export_fbx(obj, name)


def build_cliff_overhang(name, seed):
    """Deep undercut rock ledge brow with hanging vine strands and lacy leaf fronds framing canyon/grotto views."""
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.new("UVMap")
    rng = random.Random(seed)
    # Main heavy stratified shelf jutting forward (+Y) high up (Z = 3.2..6.2m) from a wide rear base
    slabs = [
        (0.0, -2.0, 1.5, 6.5, 3.2, 3.4, 0.04),
        (-2.6, -1.2, 2.2, 3.4, 2.8, 4.2, -0.18),
        (2.6, -1.2, 2.2, 3.4, 2.8, 4.2, 0.18),
        (0.0, 0.2, 4.7, 9.2, 4.8, 2.2, 0.03),
        (0.2, 1.2, 5.7, 7.6, 3.6, 1.5, -0.06),
    ]
    for idx, (cx, cy, cz, sx, sy, sz, tw) in enumerate(slabs):
        add_strata_slab(bm, (cx, cy, cz), sx, sy, sz, seed + idx * 41, 0, 1, tw)
    # Draping roots/vines hanging down from the overhang brow + lacy fern/leaf clusters at brow lip
    for v_idx in range(7):
        vx = rng.uniform(-3.6, 3.6)
        vy = rng.uniform(1.4, 2.5)
        v_top = rng.uniform(4.4, 5.2)
        v_len = rng.uniform(1.8, 3.1)
        prev = None
        for seg in range(7):
            t = seg / 6.0
            c = Vector((vx + math.sin(t * 4.0 + v_idx) * 0.12, vy + math.cos(t * 3.0 + v_idx) * 0.10, v_top - t * v_len))
            rad = 0.065 * (1.0 - 0.55 * t)
            ring = [bm.verts.new(c + Vector((math.cos(2 * math.pi * k / 5) * rad, math.sin(2 * math.pi * k / 5) * rad, 0.0))) for k in range(5)]
            if prev:
                for k in range(5):
                    j = (k + 1) % 5
                    f = bm.faces.new((prev[k], prev[j], ring[j], ring[k]))
                    f.material_index = 2  # Bark
                    f.smooth = True
            prev = ring
        _add_leaf_cards(bm, uv_layer, Vector((vx, vy, v_top + 0.35)), 3, (1.1, 1.0), rng, 3)
    mats = [get_mat("Rock", (0.28, 0.26, 0.24)), get_mat("MossCap", (0.14, 0.32, 0.12)), get_mat("Bark", (0.20, 0.15, 0.11)), get_mat("Leaf", (0.09, 0.26, 0.11))]
    _export_multi_mat_PreserveLeafUV(bm, name, mats, leaf_mat_idx=3)


def build_fallen_log(name, length=7.2, rad=0.46, seed=1010):
    """Moss-draped decaying fallen tree trunk for stream crossings and mossy trail shoulders (along X)."""
    bm = bmesh.new()
    rng = random.Random(seed)
    prev = None
    segs = 14
    for i in range(segs + 1):
        t = i / float(segs)
        x = (t - 0.5) * length
        y = math.sin(t * math.pi * 1.4) * 0.35
        z = rad * 0.72 + math.sin(t * math.pi) * 0.16
        r_here = rad * (1.28 if t < 0.15 else (1.0 - 0.32 * t))
        ring = []
        for k in range(10):
            a = 2.0 * math.pi * k / 10.0
            gnarl = 1.0 + 0.12 * math.sin(3 * a + t * 5.0)
            ring.append(bm.verts.new(Vector((x, y + math.cos(a) * r_here * gnarl, z + math.sin(a) * r_here * gnarl))))
        if prev:
            for k in range(10):
                j = (k + 1) % 10
                f = bm.faces.new((prev[k], prev[j], ring[j], ring[k]))
                # Upper faces get thick moss pillow blanket
                avg_z = (prev[k].co.z + prev[j].co.z + ring[k].co.z + ring[j].co.z) * 0.25
                f.material_index = 1 if avg_z > z + r_here * 0.22 else 0
                f.smooth = True
        prev = ring
    bm.faces.new(list(reversed(prev)))
    # Add two broken root/limb stubs
    for side_s, tx in ((-1.0, -length * 0.42), (1.0, length * 0.18)):
        stub_p0 = Vector((tx, 0.0, rad * 0.8))
        stub_p1 = stub_p0 + Vector((-0.6 if tx < 0 else 0.7, side_s * 0.85, 0.55))
        ra = [bm.verts.new(stub_p0 + Vector((0, math.cos(2 * math.pi * k / 6) * 0.22, math.sin(2 * math.pi * k / 6) * 0.22))) for k in range(6)]
        rb = [bm.verts.new(stub_p1 + Vector((0, math.cos(2 * math.pi * k / 6) * 0.10, math.sin(2 * math.pi * k / 6) * 0.10))) for k in range(6)]
        for k in range(6):
            j = (k + 1) % 6
            f = bm.faces.new((ra[k], ra[j], rb[j], rb[k]))
            f.material_index = 0
            f.smooth = True
    bm.normal_update()
    obj = make_obj(name, bm, [get_mat("Bark", (0.20, 0.15, 0.11)), get_mat("MossCap", (0.14, 0.32, 0.12))])
    export_fbx(obj, name)


def build_jungle_canopy_cluster(name, seed=1111):
    """Multi-stemmed mid-story jungle sapling/shrub cluster with lush arching fronds to fill mid-level foliage tier."""
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.new("UVMap")
    rng = random.Random(seed)
    for stem in range(5):
        ang = 2.0 * math.pi * stem / 5.0 + rng.uniform(-0.3, 0.3)
        h = rng.uniform(4.2, 6.8)
        reach = rng.uniform(1.5, 2.7)
        prev = None
        tip = Vector((0, 0, h))
        for s in range(6):
            t = s / 5.0
            c = Vector((math.cos(ang) * reach * (t ** 1.3), math.sin(ang) * reach * (t ** 1.3), t * h))
            rad = 0.14 * (1.0 - 0.72 * t) + 0.025
            ring = [bm.verts.new(c + Vector((math.cos(2 * math.pi * k / 6) * rad, math.sin(2 * math.pi * k / 6) * rad, 0.0))) for k in range(6)]
            if prev:
                for k in range(6):
                    j = (k + 1) % 6
                    f = bm.faces.new((prev[k], prev[j], ring[j], ring[k]))
                    f.material_index = 0
                    f.smooth = True
            prev = ring
            tip = c
        _add_leaf_cards(bm, uv_layer, tip, 5, (1.5, 1.3), rng, 1)
        _add_leaf_cards(bm, uv_layer, tip * 0.65, 3, (1.2, 1.0), rng, 1)
    mats = [get_mat("Bark", (0.20, 0.15, 0.11)), get_mat("Leaf", (0.10, 0.30, 0.12))]
    _export_multi_mat_PreserveLeafUV(bm, name, mats, leaf_mat_idx=1)


def main():
    reset_scene()
    # 1. Stratified layered cliffs matching reference images' rocky shelves + mossy ledge caps
    build_stratified_cliff(
        "SM_Nagara_Cliff_Stratified_A",
        [
            (0.0, 0.0, 0.8, 7.6, 5.2, 2.2, 0.05),
            (-0.4, 0.5, 2.3, 6.4, 4.4, 1.5, -0.10),
            (0.2, 0.8, 3.5, 5.2, 3.8, 1.3, 0.12),
            (-0.3, 1.0, 4.6, 4.0, 3.0, 1.1, -0.05),
        ],
        101,
    )
    build_stratified_cliff(
        "SM_Nagara_Cliff_Stratified_B",
        [
            (0.0, 0.0, 1.0, 9.6, 5.8, 2.6, -0.08),
            (0.5, 0.4, 2.8, 8.2, 5.0, 1.6, 0.10),
            (-0.4, 0.7, 4.1, 6.8, 4.2, 1.4, -0.14),
            (0.2, 1.0, 5.3, 5.4, 3.5, 1.2, 0.06),
            (-0.2, 1.2, 6.3, 3.8, 2.8, 1.0, 0.15),
        ],
        202,
    )
    # 2. Handcrafted cave grotto tunnels & temple-entrance caves
    build_cave_grotto("SM_Nagara_Cave_Grotto_A", width=5.6, depth=10.5, height=4.4, seed=303, with_arch_trim=False)
    build_cave_grotto("SM_Nagara_Cave_Temple_A", width=5.8, depth=11.0, height=4.6, seed=404, with_arch_trim=True)
    # 3. Handcrafted stone & moss walkways + stepped flagstone ascents
    build_walkway_pavers("SM_Nagara_Walkway_Pavers_A", length=5.2, width=3.4, seed=505, step_rise=0.0)
    build_walkway_pavers("SM_Nagara_Walkway_Steps_A", length=4.8, width=3.6, seed=606, step_rise=1.1)
    # 4. Towering straight ancient cathedral trunks & twisted root arches
    build_cathedral_trunk("SM_Nagara_CathedralTrunk_A", height=16.5, base_rad=0.95, seed=707)
    build_cathedral_trunk("SM_Nagara_CathedralTrunk_B", height=19.0, base_rad=1.15, seed=808)
    build_root_arch("SM_Nagara_RootArch_A", span=6.4, height=4.1, seed=909)
    # 5. Electric Dreams Env biome hero pieces (karst spire, overhanging vine shelf, mossy fallen log, mid-story canopy)
    build_karst_spire("SM_Nagara_KarstSpire_A", seed=1010)
    build_cliff_overhang("SM_Nagara_CliffOverhang_A", seed=1111)
    build_fallen_log("SM_Nagara_FallenLog_A", seed=1212)
    build_jungle_canopy_cluster("SM_Nagara_JungleCanopy_A", seed=1313)


if __name__ == "__main__":
    main()
