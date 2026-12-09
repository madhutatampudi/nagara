"""NAGARA - kit for the world 1 places (POI models; names are PLACEHOLDERS). Design: Docs/Design/2026-11-29-world1-dungeon-places-design.md.

Conventions (as nagara_kit.py): metres, +Z up, the entrance faces -X, the model origin is on the ground at the footprint centre and
z = 0 is the main door's threshold. Everything is built as separate chipped stone blocks (never one flat box), each piece added to
one bmesh with a material slot named by role. Collision hulls (UCX_<Model>_NN, convex) are collected alongside and exported with
the model. paint_masks() writes the POI_Mask colour attribute (R moss, G dirt near the ground, B per-piece damage, A contact shadow) that the Unreal
material reads. Builders grow task by task (YAGNI); see the part A plan.
"""
import math
import os
import random

import bmesh
import bpy
from mathutils import Matrix, Vector, noise

EXPORT_DIR = "D:/AI/Game/Downloads/Blender/POI"
MASK = "POI_Mask"
GAP = 0.014                 # m between neighbouring blocks: the joints that make a wall read as built

# preview looks only (Blender renders for the owner); Unreal assigns its own materials by slot name
PREVIEW = {
    "Stone": dict(color=(0.072, 0.069, 0.064), rough=0.88),
    "StoneTrim": dict(color=(0.115, 0.108, 0.096), rough=0.82),
    "Gold": dict(color=(0.80, 0.58, 0.20), rough=0.35, metal=1.0),
    "Rock": dict(color=(0.15, 0.14, 0.125), rough=0.9),
    "Door": dict(color=(0.10, 0.075, 0.05), rough=0.5, metal=0.6),
    "Iron": dict(color=(0.07, 0.07, 0.075), rough=0.45, metal=0.85),
    "Wood": dict(color=(0.20, 0.12, 0.06), rough=0.8),
    "Cloth": dict(color=(0.42, 0.05, 0.04), rough=0.9),
    "Mist": dict(color=(0.30, 0.78, 0.74), rough=1.0, emit=2.5, alpha=0.3),
    "Ivy": dict(color=(0.045, 0.095, 0.022), rough=0.6),
    "Rust": dict(color=(0.20, 0.075, 0.03), rough=0.92, metal=0.25),   # hill city market metal (2026-12-01): brown-orange, rough
}
MOSSY = {"Stone", "StoneTrim", "Rock", "Rust"}   # Rust: rusted iron with moss (hill city design)


def preview_material(slot):
    mat = bpy.data.materials.get(slot)
    if mat is not None:
        return mat
    p = PREVIEW.get(slot, dict(color=(0.5, 0.5, 0.5), rough=0.8))
    base = p["color"]
    mat = bpy.data.materials.new(slot)
    mat.use_nodes = True
    mat.diffuse_color = (base[0], base[1], base[2], 1.0)
    nt = mat.node_tree
    bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    bsdf.inputs["Base Color"].default_value = (base[0], base[1], base[2], 1.0)
    bsdf.inputs["Roughness"].default_value = p["rough"]
    bsdf.inputs["Metallic"].default_value = p.get("metal", 0.0)
    if slot in MOSSY:
        try:
            coord = nt.nodes.new("ShaderNodeTexCoord")
            tex = nt.nodes.new("ShaderNodeTexNoise")
            tex.inputs["Scale"].default_value = 2.2
            tex.inputs["Detail"].default_value = 9.0
            nt.links.new(coord.outputs["Object"], tex.inputs["Vector"])
            ramp = nt.nodes.new("ShaderNodeValToRGB")
            ramp.color_ramp.elements[0].color = (base[0] * 0.6, base[1] * 0.6, base[2] * 0.6, 1.0)
            ramp.color_ramp.elements[1].color = (base[0] * 1.45, base[1] * 1.42, base[2] * 1.35, 1.0)
            nt.links.new(tex.outputs["Fac"], ramp.inputs["Fac"])
            attr = nt.nodes.new("ShaderNodeVertexColor")
            attr.layer_name = MASK
            sep = nt.nodes.new("ShaderNodeSeparateColor")
            nt.links.new(attr.outputs["Color"], sep.inputs["Color"])
            # each piece its own tone (B = per-piece value), so a wall reads as many stones
            tone = nt.nodes.new("ShaderNodeMapRange")
            tone.inputs["To Min"].default_value = 0.7
            tone.inputs["To Max"].default_value = 1.3
            nt.links.new(sep.outputs["Blue"], tone.inputs["Value"])
            toned = nt.nodes.new("ShaderNodeMix")
            toned.data_type = "RGBA"
            toned.blend_type = "MULTIPLY"
            toned.inputs[0].default_value = 1.0
            nt.links.new(ramp.outputs["Color"], toned.inputs[6])
            nt.links.new(tone.outputs["Result"], toned.inputs[7])
            ao = nt.nodes.new("ShaderNodeAmbientOcclusion")
            ao.inputs["Distance"].default_value = 0.25
            nt.links.new(toned.outputs[2], ao.inputs["Color"])
            rng = nt.nodes.new("ShaderNodeMapRange")
            rng.inputs["From Min"].default_value = 0.5
            rng.inputs["From Max"].default_value = 0.9
            nt.links.new(sep.outputs["Red"], rng.inputs["Value"])
            moss = nt.nodes.new("ShaderNodeMix")
            moss.data_type = "RGBA"
            nt.links.new(rng.outputs["Result"], moss.inputs[0])
            nt.links.new(ao.outputs["Color"], moss.inputs[6])
            moss.inputs[7].default_value = (0.055, 0.1, 0.026, 1.0)
            dirt = nt.nodes.new("ShaderNodeMix")
            dirt.data_type = "RGBA"
            dirt.blend_type = "MULTIPLY"
            nt.links.new(sep.outputs["Green"], dirt.inputs[0])
            nt.links.new(moss.outputs[2], dirt.inputs[6])
            dirt.inputs[7].default_value = (0.55, 0.5, 0.45, 1.0)
            nt.links.new(dirt.outputs[2], bsdf.inputs["Base Color"])
            bump = nt.nodes.new("ShaderNodeBump")
            bump.inputs["Strength"].default_value = 0.4
            nt.links.new(tex.outputs["Fac"], bump.inputs["Height"])
            nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
        except (KeyError, IndexError, RuntimeError) as err:
            print(f"POI_KIT preview material {slot}: plain colour ({err})")
    if slot == "Ivy":
        try:
            attr = nt.nodes.new("ShaderNodeVertexColor")
            attr.layer_name = MASK
            sep = nt.nodes.new("ShaderNodeSeparateColor")
            nt.links.new(attr.outputs["Color"], sep.inputs["Color"])
            tone = nt.nodes.new("ShaderNodeMapRange")
            tone.inputs["To Min"].default_value = 0.6
            tone.inputs["To Max"].default_value = 1.6
            nt.links.new(sep.outputs["Blue"], tone.inputs["Value"])
            mul = nt.nodes.new("ShaderNodeMix")
            mul.data_type = "RGBA"
            mul.blend_type = "MULTIPLY"
            mul.inputs[0].default_value = 1.0
            mul.inputs[6].default_value = (base[0], base[1], base[2], 1.0)
            nt.links.new(tone.outputs["Result"], mul.inputs[7])
            nt.links.new(mul.outputs[2], bsdf.inputs["Base Color"])
        except (KeyError, IndexError, RuntimeError) as err:
            print(f"POI_KIT preview material Ivy: plain colour ({err})")
    if "emit" in p:
        for key in ("Emission Color", "Emission"):
            if key in bsdf.inputs:
                bsdf.inputs[key].default_value = (base[0], base[1], base[2], 1.0)
                break
        if "Emission Strength" in bsdf.inputs:
            bsdf.inputs["Emission Strength"].default_value = p["emit"]
    if "alpha" in p:
        bsdf.inputs["Alpha"].default_value = p["alpha"]
        if hasattr(mat, "surface_render_method"):
            mat.surface_render_method = "BLENDED"
    return mat


def reset_scene():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    for block in (bpy.data.meshes, bpy.data.materials, bpy.data.cameras, bpy.data.lights):
        for item in list(block):
            if item.users == 0:
                block.remove(item)


def _rot(yaw):
    return Matrix.Rotation(yaw, 3, "Z")


class Model:
    """One POI model being built: geometry in a single bmesh with role material slots, collision hulls and metadata."""

    def __init__(self, name, seed=1):
        self.name = name
        self.rng = random.Random(seed)
        self.bm = bmesh.new()
        self.slots = []
        self.hulls = []
        self.meta = {}

    def idx(self, slot):
        if slot not in self.slots:
            self.slots.append(slot)
        return self.slots.index(slot)

    def merge(self, tmp, slot, smooth=False):
        i = self.idx(slot)
        vmap = {v: self.bm.verts.new(v.co) for v in tmp.verts}
        for f in tmp.faces:
            try:
                nf = self.bm.faces.new([vmap[v] for v in f.verts])
            except ValueError:
                continue
            nf.material_index = i
            nf.smooth = smooth
        tmp.free()

    # ------------------------------------------------------------------ primitives
    def block(self, centre, size, yaw=0.0, slot="Stone", chamfer=0.045, chips=1, chip_depth=(0.04, 0.12), tilt=(0.0, 0.0),
              jitter=0.012):
        """One stone block: a box with chamfered edges, a chipped corner or two and slightly uneven faces (jitter, metres),
        size (along yaw, across, up)."""
        tmp = bmesh.new()
        bmesh.ops.create_cube(tmp, size=1.0)
        bmesh.ops.scale(tmp, vec=Vector(size), verts=tmp.verts)
        c = min(chamfer, min(size) * 0.3)
        if c > 0.003:
            bmesh.ops.bevel(tmp, geom=list(tmp.edges), offset=c, offset_type="OFFSET", segments=1, profile=0.5,
                            affect="EDGES", clamp_overlap=True)
        h = Vector(size) * 0.5
        for _ in range(chips):
            corner = Vector((self.rng.choice((-1, 1)) * h.x, self.rng.choice((-1, 1)) * h.y, self.rng.choice((-1, 1)) * h.z))
            depth = min(self.rng.uniform(*chip_depth), min(size) * 0.25)
            reach = c * 1.8 + depth * 1.3
            inward = -corner.normalized()
            for v in tmp.verts:
                dist = (v.co - corner).length
                if dist < reach:
                    v.co += inward * depth * (1.0 - 0.5 * dist / reach)
        if jitter > 0:
            j = min(jitter, min(size) * 0.08)
            for v in tmp.verts:
                v.co += Vector((self.rng.uniform(-j, j), self.rng.uniform(-j, j), self.rng.uniform(-j, j)))
        mtx = Matrix.Translation(Vector(centre)) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(tilt[0], 4, "X") @ Matrix.Rotation(tilt[1], 4, "Y")
        bmesh.ops.transform(tmp, matrix=mtx, verts=tmp.verts)
        self.merge(tmp, slot)

    def prism(self, base, sides, r0, r1, height, slot="Stone", turn=0.0, smooth=False):
        """A straight-sided column section with `sides` faces from radius r0 at the bottom to r1 at the top."""
        tmp = bmesh.new()
        b = Vector(base)
        lo, hi = [], []
        for i in range(sides):
            a = turn + 2 * math.pi * i / sides
            lo.append(tmp.verts.new(b + Vector((math.cos(a) * r0, math.sin(a) * r0, 0.0))))
            hi.append(tmp.verts.new(b + Vector((math.cos(a) * r1, math.sin(a) * r1, height))))
        for i in range(sides):
            j = (i + 1) % sides
            tmp.faces.new((lo[i], lo[j], hi[j], hi[i]))
        tmp.faces.new(list(reversed(lo)))
        tmp.faces.new(hi)
        self.merge(tmp, slot, smooth)

    def lathe(self, base, profile, segments, slot="Stone", flute=None, smooth=True, rot=None):
        """Spin [(radius, z), ...] about Z at base (or about rot @ Z when rot, a 3x3 Matrix, is given).
        flute=(count, depth) cuts channels (negative depth raises ribs)."""
        tmp = bmesh.new()
        b = Vector(base)
        rot = rot or Matrix.Identity(3)
        rings = []
        for radius, z in profile:
            ring = []
            for i in range(segments):
                a = 2 * math.pi * i / segments
                r = radius - (flute[1] * (0.5 + 0.5 * math.cos(flute[0] * a)) if flute else 0.0)
                ring.append(tmp.verts.new(b + rot @ Vector((math.cos(a) * r, math.sin(a) * r, z))))
            rings.append(ring)
        for lo, hi in zip(rings, rings[1:]):
            for i in range(segments):
                j = (i + 1) % segments
                tmp.faces.new((lo[i], lo[j], hi[j], hi[i]))
        if profile[0][0] > 1e-4:
            tmp.faces.new(list(reversed(rings[0])))
        if profile[-1][0] > 1e-4:
            tmp.faces.new(rings[-1])
        bmesh.ops.remove_doubles(tmp, verts=tmp.verts, dist=1e-5)
        self.merge(tmp, slot, smooth)

    def slab(self, outline, depth, origin, yaw=0.0, slot="Stone", d0=0.0):
        """Extrude a polygon drawn in a facade plane: outline [(u across, v up), ...], from depth d0 to d0 + depth along the
        facing axis (+X turned by yaw, i.e. into the wall for a facade that faces -X)."""
        tmp = bmesh.new()
        o, r = Vector(origin), _rot(yaw)
        front = [tmp.verts.new(o + r @ Vector((d0, u, v))) for u, v in outline]
        back = [tmp.verts.new(o + r @ Vector((d0 + depth, u, v))) for u, v in outline]
        tmp.faces.new(front)
        tmp.faces.new(list(reversed(back)))
        n = len(front)
        for i in range(n):
            j = (i + 1) % n
            tmp.faces.new((front[j], front[i], back[i], back[j]))
        bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
        self.merge(tmp, slot)

    # ------------------------------------------------------------------ collision
    def hull_box(self, centre, size, yaw=0.0):
        c, r, h = Vector(centre), _rot(yaw), Vector(size) * 0.5
        self.hulls.append([c + r @ Vector((sx * h.x, sy * h.y, sz * h.z)) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)])

    def hull_points(self, pts):
        self.hulls.append([Vector(p) for p in pts])

    # ------------------------------------------------------------------ output
    def to_object(self):
        for o in list(bpy.data.objects):
            if o.name == self.name or o.name.startswith(f"UCX_{self.name}_"):
                bpy.data.objects.remove(o, do_unlink=True)
        for me in list(bpy.data.meshes):
            if me.users == 0 and (me.name.startswith(self.name) or me.name.startswith(f"UCX_{self.name}_")):
                bpy.data.meshes.remove(me)
        me = bpy.data.meshes.new(self.name)
        self.bm.normal_update()
        self.bm.to_mesh(me)
        self.bm.free()
        for s in self.slots:
            me.materials.append(preview_material(s))
        obj = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(obj)
        _box_uv(me)
        paint_masks(obj, self.rng.randint(1, 10_000))
        for k, v in self.meta.items():
            obj[k] = v
        for i, pts in enumerate(self.hulls):
            _make_hull(self.name, i, pts)
        return obj


def _make_hull(name, i, pts):
    bm = bmesh.new()
    verts = [bm.verts.new(p) for p in pts]
    bmesh.ops.convex_hull(bm, input=verts)
    loose = [v for v in bm.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(bm, geom=loose, context="VERTS")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(f"UCX_{name}_{i:02d}")
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(me.name, me)
    bpy.context.scene.collection.objects.link(o)
    o.display_type = "WIRE"
    o.hide_render = True
    return o


def _box_uv(me, scale=0.5):
    """A world-size box projection (half a texture per metre): enough for the slots Unreal maps by UV (door, wood, cloth)."""
    uv = me.uv_layers.new(name="UVMap")
    data = [0.0] * (len(me.loops) * 2)
    verts = me.vertices
    for p in me.polygons:
        n = p.normal
        ax = max(range(3), key=lambda a: abs(n[a]))
        for li in p.loop_indices:
            co = verts[me.loops[li].vertex_index].co
            u, v = (co.y, co.z) if ax == 0 else ((co.x, co.z) if ax == 1 else (co.x, co.y))
            data[li * 2] = u * scale
            data[li * 2 + 1] = v * scale
    uv.data.foreach_set("uv", data)


CAVITY_MAX_H = 0.7      # m: pieces up to this tall get a contact-shadow gradient in POI_Mask A (steps, wall courses)
STEP_TUCK = 0.06        # m: how far a step block reaches down into the step below


def paint_masks(obj, seed=7):
    """POI_Mask per corner: R moss (upward faces, the tops of pieces and wall bases, in noisy patches), G dirt (fades out 1.5 m
    above the model's lowest point), B damage (one random value per piece), A contact shadow (0 at the foot of a short piece's
    side faces, 1 at its top; 1 on top faces and on pieces taller than CAVITY_MAX_H)."""
    me = obj.data
    n = len(me.vertices)
    parent = list(range(n))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for e in me.edges:
        a, b = find(e.vertices[0]), find(e.vertices[1])
        if a != b:
            parent[a] = b
    root = [find(i) for i in range(n)]
    top, bottom = {}, {}
    zmin = min(v.co.z for v in me.vertices) if n else 0.0
    for v in me.vertices:
        r = root[v.index]
        top[r] = max(top.get(r, -1e9), v.co.z)
        bottom[r] = min(bottom.get(r, 1e9), v.co.z)
    rnd = random.Random(seed)
    damage = {}
    # moss needs rain and light: a piece with roof over its top (indoors) keeps only a trace of it
    from mathutils.bvhtree import BVHTree
    sums = {}
    for v in me.vertices:
        r = root[v.index]
        if top[r] - v.co.z < 0.02:
            acc = sums.setdefault(r, [Vector((0, 0, 0)), 0])
            acc[0] += v.co
            acc[1] += 1
    tree = BVHTree.FromPolygons([v.co for v in me.vertices], [p.vertices for p in me.polygons])
    sheltered = {}
    for r, (total, count) in sums.items():
        c = total / count
        hit, _, _, _ = tree.ray_cast(c + Vector((0, 0, 0.06)), Vector((0, 0, 1)), 60.0)
        sheltered[r] = hit is not None
    attr = me.color_attributes.new(MASK, "BYTE_COLOR", "CORNER")
    cols = [0.0] * (len(me.loops) * 4)
    loops = me.loops
    verts = me.vertices
    for p in me.polygons:
        nz = p.normal.z
        pz = [verts[vi].co.z for vi in p.vertices]
        tall = max(pz) - min(pz) > 0.7          # a tall face only has corner colours: edge moss would tint all of it
        for li in p.loop_indices:
            vi = loops[li].vertex_index
            co = verts[vi].co
            r = root[vi]
            patch = max(0.0, min(1.0, 0.5 + 0.9 * noise.noise(co * 0.45)))
            patch = patch * patch
            moss = 0.0
            if nz > 0.55:
                moss = 0.42 + 0.58 * patch
            elif not tall and top[r] - co.z < min(0.35, 0.3 * (top[r] - bottom[r])) and nz > -0.2:
                moss = 0.3 + 0.7 * patch
            if not tall and co.z - zmin < 0.6 and nz > -0.3:
                moss = max(moss, 0.4 + 0.55 * patch)
            if not tall and co.z - bottom[r] < min(0.08, 0.2 * (top[r] - bottom[r])) and nz > -0.3:   # moss out of the joints
                moss = max(moss, 0.2 + 0.7 * patch)
            if r not in damage:
                damage[r] = rnd.random()
            if sheltered.get(r, False):
                moss *= 0.15
            k = li * 4
            cols[k] = min(1.0, moss)
            cols[k + 1] = max(0.0, 1.0 - (co.z - zmin) / 1.5)
            cols[k + 2] = damage[r]
            # A: contact shadow. The side faces of a short piece (a step, a wall course) run dark at its foot and light at
            # its top, so in Unreal each step and course shows the shadow line Blender's AO node drew (round 3, 2026-11-29)
            h = top[r] - bottom[r]
            cols[k + 3] = min(1.0, (co.z - bottom[r]) / h) if (h <= CAVITY_MAX_H and h > 1e-4 and nz < 0.55) else 1.0
    attr.data.foreach_set("color", cols)


def add_sockets(obj, sockets):
    """Unreal static mesh sockets: one SOCKET_<name> empty per {name: ((x, y, z), yaw)} (model space, metres), parented to obj
    so export_poi writes them into the FBX. Returns {name: [x, y, z]} for the sockets JSON."""
    for o in list(bpy.data.objects):
        if o.type == "EMPTY" and o.name in sockets:
            bpy.data.objects.remove(o, do_unlink=True)
    out = {}
    for name, (pos, yaw) in sockets.items():
        e = bpy.data.objects.new(name, None)
        e.empty_display_type = "ARROWS"
        e.empty_display_size = 1.0
        bpy.context.scene.collection.objects.link(e)
        e.parent = obj
        e.location = pos
        e.rotation_euler = (0.0, 0.0, yaw)
        out[name] = [round(float(c), 4) for c in pos]
    return out


def export_poi(obj, out_dir=EXPORT_DIR):
    os.makedirs(out_dir, exist_ok=True)
    for o in bpy.data.objects:
        o.select_set(False)
    obj.select_set(True)
    for o in bpy.data.objects:
        if o.name.startswith(f"UCX_{obj.name}_") or (o.parent == obj and o.type == "EMPTY" and o.name.startswith("SOCKET_")):
            o.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = os.path.join(out_dir, obj.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE",
                             use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False)
    print(f"POI_KIT exported {path}")
    return path


# ====================================================================== builders
def wall(m, a, b, base_z, height, thick, slot="Stone", course=(0.42, 0.62), length=(0.7, 1.5), broken=None, holes=(),
         missing=0.02, fall_z=None, hull=True, core=True, fall_side=0, fall_reach=(0.4, 2.4), fall_ok=None,
         vines=0.0, vine_len=(1.0, 3.5), vine_side=0, vine_ok=None, moss=0.0):
    """A wall of separate blocks from 2D point a to b, its bottom at base_z. broken(t) -> 0..1 scales the top height along the
    wall (t = 0 at a, 1 at b). holes: functions inside(u, z) -> bool (u = metres from a); blocks touching a hole are split once and
    the touching parts skipped. Blocks above a broken top may fall to the foot at fall_z (default base_z): on side fall_side
    (+1 = the wall's left of a->b, -1 = right, 0 = either), fall_reach metres out, only where fall_ok(x, y) allows.
    vines: leafy strands per metre of wall that creep over the real top and hang down a face (vine_side as fall_side), never
    into a hole or where vine_ok(x, y, z) is False; moss: chance of a moss cushion on each top block (owner, 2026-11-29)."""
    a, b = Vector((a[0], a[1])), Vector((b[0], b[1]))
    length_ab = (b - a).length
    d = (b - a) / length_ab
    perp = Vector((-d.y, d.x))
    yaw = math.atan2(d.y, d.x)
    fall_z = base_z if fall_z is None else fall_z
    top_at = (lambda u: base_z + height * broken(u / length_ab)) if broken else (lambda u: base_z + height)

    def inside_hole(u0, u1, z0, z1):
        pts = [(u0, z0), (u1, z0), (u0, z1), (u1, z1), ((u0 + u1) / 2, (z0 + z1) / 2), ((u0 + u1) / 2, z1), ((u0 + u1) / 2, z0)]
        hits = [any(h(u, z) for h in holes) for u, z in pts]
        return all(hits), any(hits)

    def put(u0, u1, z0, z1, row):
        um = (u0 + u1) * 0.5
        if z1 > top_at(um) + 0.02:
            if m.rng.random() < 0.35 and z0 > base_z + 0.3:
                side = fall_side or m.rng.choice((-1, 1))
                p = a + d * (um + m.rng.uniform(-0.8, 0.8)) + perp * side * (thick * 0.5 + m.rng.uniform(*fall_reach))
                if fall_ok is None or fall_ok(p.x, p.y):
                    hgt = z1 - z0
                    m.block((p.x, p.y, fall_z + hgt * 0.45), (u1 - u0 - GAP, thick * m.rng.uniform(0.8, 1.0), hgt - GAP),
                            m.rng.uniform(0, math.pi), slot, chips=2, tilt=(m.rng.uniform(-0.4, 0.4), m.rng.uniform(-0.3, 0.3)))
            return
        if row > 1 and m.rng.random() < missing:
            return
        if holes:
            full, some = inside_hole(u0, u1, z0, z1)
            if full:
                return
            if some:
                if u1 - u0 > 0.3 and z1 - z0 > 0.2:
                    um2, zm = (u0 + u1) / 2, (z0 + z1) / 2
                    for su0, su1 in ((u0, um2), (um2, u1)):
                        for sz0, sz1 in ((z0, zm), (zm, z1)):
                            f2, s2 = inside_hole(su0, su1, sz0, sz1)
                            if not s2:
                                _wall_block(m, a, d, perp, yaw, su0, su1, sz0, sz1, thick, slot)
                                placed.append((su0, su1, sz1))
                return
        _wall_block(m, a, d, perp, yaw, u0, u1, z0, z1, thick, slot)
        placed.append((u0, u1, z1))

    placed = []
    z, row = base_z, 0
    while z < base_z + height - 0.1:
        h = min(m.rng.uniform(*course), base_z + height - z)
        if h < 0.15:
            break
        u = 0.0 if row % 2 == 0 else -m.rng.uniform(0.25, 0.6)
        while u < length_ab - 0.05:
            seg = m.rng.uniform(*length)
            u0, u1 = max(u, 0.0), min(u + seg, length_ab)
            if length_ab - u1 < 0.25:
                u1 = length_ab
            if u1 - u0 > 0.12:
                put(u0, u1, z, z + h, row)
            u += seg if u1 < length_ab else length_ab
        z += h
        row += 1
    if vines > 0 or moss > 0:
        _overgrow(m, a, d, perp, yaw, length_ab, base_z, thick, placed, holes, vines, vine_len, vine_side, vine_ok, moss)
    if core and not holes:
        steps = max(2, int(length_ab / 0.5))
        top = [(length_ab * i / steps, top_at(length_ab * i / steps) - 0.2 - base_z) for i in range(steps + 1)]
        outline = [(0.0, 0.0), (length_ab, 0.0)] + [(u, max(0.2, v)) for u, v in reversed(top)]
        # slab axes: u runs along the wall (yaw - 90 deg maps the slab's across axis onto d), depth runs from the +perp face inward
        origin = a + perp * (thick * 0.5 - 0.1)
        m.slab(outline, max(0.1, thick - 0.2), (origin.x, origin.y, base_z), yaw - math.pi / 2, slot)
    if hull:
        mid = (a + b) * 0.5
        mean_top = sum(top_at(length_ab * i / 8) for i in range(9)) / 9.0
        m.hull_box((mid.x, mid.y, (base_z + mean_top) * 0.5), (length_ab, thick, mean_top - base_z), yaw)


def _overgrow(m, a, d, perp, yaw, length_ab, base_z, thick, placed, holes, vines, vine_len, vine_side, vine_ok, moss):
    """Vines over the real top of a wall and down one face; moss cushions on its top blocks."""
    def real_top(u):
        tops = [z1 for u0, u1, z1 in placed if u0 <= u <= u1]
        return max(tops) if tops else None

    def world(u, z, off):
        p = a + d * u + perp * off
        return Vector((p.x, p.y, z))
    for u0, u1, z1 in placed:
        um = (u0 + u1) / 2
        rt = real_top(um)
        if moss > 0 and rt is not None and z1 >= rt - 0.01 and m.rng.random() < moss:
            c = world(um + m.rng.uniform(-0.1, 0.1), z1 + 0.004, m.rng.uniform(-0.1, 0.1))
            moss_pad(m, c, min(u1 - u0, 1.3) * m.rng.uniform(0.55, 0.95), thick * m.rng.uniform(0.6, 0.95), yaw)
    count = int(round(vines * length_ab + m.rng.random() * 0.5))
    for _ in range(count):
        u = m.rng.uniform(0.3, max(0.31, length_ab - 0.3))
        top = real_top(u)
        if top is None or top - base_z < 0.6:
            continue
        side = vine_side or m.rng.choice((-1, 1))
        face = side * (thick / 2 + 0.035)
        out = Vector((perp.x * side, perp.y * side, 0.0))
        pts = [world(u, top + 0.03, m.rng.uniform(-0.25, 0.25) * thick)]
        if m.rng.random() < 0.4:                       # creep along the top first
            run = m.rng.uniform(0.5, 1.6) * m.rng.choice((-1, 1))
            for k in range(1, 7):
                uu = min(max(u + run * k / 6, 0.1), length_ab - 0.1)
                t2 = real_top(uu)
                if t2 is None or abs(t2 - top) > 0.3:
                    break
                u, top = uu, t2
                pts.append(world(u, top + 0.03, m.rng.uniform(-0.2, 0.2) * thick))
        pts.append(world(u, top + 0.02, face))
        z = top
        drop = m.rng.uniform(*vine_len)
        drift = m.rng.uniform(-0.25, 0.25)
        while z > top - drop and z > base_z + 0.15:
            z -= 0.14
            u = min(max(u + drift * 0.14 + m.rng.uniform(-0.05, 0.05), 0.05), length_ab - 0.05)
            rt = real_top(u)
            p = world(u, z, face)
            if rt is None or rt < z or any(h(u, z) for h in holes) or (vine_ok and not vine_ok(p.x, p.y, p.z)):
                break
            pts.append(p)
        if len(pts) >= 3:
            vine(m, pts, out)


def vine(m, pts, out, slot="Ivy", leaves_per_m=40, leaf=(0.15, 0.30), radius=0.02, cluster=30):
    """A leafy ivy strand along the points: a thin stem and leaves (folded opaque shapes, about 13-26 cm) facing `out`, a vector
    or a function point -> vector; `cluster` extra leaves bunch at its start, where ivy is thickest."""
    pts = [Vector(p) for p in pts]
    if callable(out):
        out_at = out
    else:
        fixed = Vector(out).normalized()
        out_at = lambda p: fixed
    tmp = bmesh.new()
    rings = []
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)])
        t = t.normalized() if t.length > 1e-6 else Vector((0, 0, -1))
        b1 = t.cross(out_at(p))
        if b1.length < 1e-4:
            b1 = t.orthogonal()
        b1.normalize()
        b2 = t.cross(b1).normalized()
        r = radius * (1.0 - 0.5 * i / len(pts))
        rings.append([tmp.verts.new(p + (b1 * math.cos(k * math.pi / 2) + b2 * math.sin(k * math.pi / 2)) * r) for k in range(4)])
    for r0, r1 in zip(rings, rings[1:]):
        for k in range(4):
            tmp.faces.new((r0[k], r0[(k + 1) % 4], r1[(k + 1) % 4], r1[k]))
    seg = [(pts[i], pts[i + 1], (pts[i + 1] - pts[i]).length) for i in range(len(pts) - 1)]
    total = sum(sg[2] for sg in seg)
    for _ in range(int(total * leaves_per_m)):
        s_at = m.rng.random() * total
        p = pts[-1]
        for p0, p1, ln in seg:
            if s_at <= ln:
                p = p0.lerp(p1, s_at / max(ln, 1e-6))
                break
            s_at -= ln
        _leaf(tmp, p, out_at(p), m.rng, leaf)
    for _ in range(cluster):
        p = pts[min(len(pts) - 1, m.rng.randint(0, 2))] + Vector((m.rng.uniform(-0.3, 0.3), m.rng.uniform(-0.3, 0.3), m.rng.uniform(-0.1, 0.1)))
        _leaf(tmp, p, out_at(p), m.rng, (leaf[0] * 1.1, leaf[1] * 1.2))
    m.merge(tmp, slot)


def _leaf(tmp, p, out, rng, size):
    length = rng.uniform(*size)
    width = length * rng.uniform(0.7, 0.95)
    o = Vector(out).normalized()
    r = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))
    r -= o * r.dot(o)
    if r.length < 1e-3:
        r = Vector((0, 0, -1))
    axis = (r.normalized() + Vector((0, 0, -0.6))).normalized()
    n = (o + Vector((rng.uniform(-0.4, 0.4), rng.uniform(-0.4, 0.4), rng.uniform(-0.2, 0.5)))).normalized()
    side = axis.cross(n)
    if side.length < 1e-3:
        side = axis.orthogonal()
    side.normalize()
    n = side.cross(axis).normalized()
    if n.dot(o) < 0:
        n = -n
    base = p + o * rng.uniform(0.01, 0.06) + side * rng.uniform(-0.05, 0.05)
    tip = base + axis * length
    mid = base + axis * (length * 0.45)
    left = mid - side * (width * 0.5) + n * (width * 0.12)
    right = mid + side * (width * 0.5) + n * (width * 0.12)
    v = [tmp.verts.new(q) for q in (base, right, tip, left)]
    tmp.faces.new((v[0], v[1], v[2]))
    tmp.faces.new((v[0], v[2], v[3]))


def moss_pad(m, centre, sx, sy, yaw, slot="Ivy"):
    """A soft, lumpy moss cushion lying on a top surface (about 8 cm thick)."""
    tmp = bmesh.new()
    bmesh.ops.create_uvsphere(tmp, u_segments=10, v_segments=5, radius=0.5)
    for v in tmp.verts:
        v.co.x *= sx
        v.co.y *= sy
        v.co.z *= 0.16 if v.co.z > 0 else 0.04
        v.co += Vector((m.rng.uniform(-0.02, 0.02), m.rng.uniform(-0.02, 0.02), m.rng.uniform(0.0, 0.02)))
    bmesh.ops.rotate(tmp, verts=tmp.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(yaw, 3, "Z"))
    bmesh.ops.translate(tmp, vec=Vector(centre), verts=tmp.verts)
    m.merge(tmp, slot, smooth=True)


def pillar_vine(m, base, height, width, turns_per_m=0.45):
    """Ivy spiralling up a pillar shaft from just above its pedestal."""
    x, y, z = base
    radius = width * 0.72 + 0.06
    pts = []
    a0 = m.rng.uniform(0, 2 * math.pi)
    zz = z + 0.85
    while zz < z + height:
        a = a0 + (zz - z) * turns_per_m * 2 * math.pi
        pts.append(Vector((x + math.cos(a) * radius, y + math.sin(a) * radius, zz)))
        zz += 0.12
    if len(pts) >= 3:
        vine(m, pts, lambda p, cx=x, cy=y: Vector((p.x - cx, p.y - cy, 0.0)), leaves_per_m=30)


def _wall_block(m, a, d, perp, yaw, u0, u1, z0, z1, thick, slot):
    um = (u0 + u1) * 0.5
    p = a + d * um + perp * m.rng.uniform(-0.015, 0.015)
    m.block((p.x, p.y, (z0 + z1) * 0.5), (u1 - u0 - GAP, thick + m.rng.uniform(-0.03, 0.02), z1 - z0 - GAP),
            yaw + m.rng.uniform(-0.02, 0.02), slot, chips=m.rng.choice((0, 1, 1, 2)))


def paving(m, mn, mx, z_top, thick=0.28, size=(0.8, 1.35), slot="Stone", missing=0.03, keep=()):
    """Floor slabs over the rectangle mn..mx (2D), tops at z_top. keep: rectangles (x0, x1, y0, y1) kept whole and level
    (stair lines, door paths), so nothing walkable gets a hole or a lifted slab."""
    def kept(x, y):
        return any(k[0] - 0.6 <= x <= k[1] + 0.6 and k[2] - 0.6 <= y <= k[3] + 0.6 for k in keep)
    x = mn[0]
    while x < mx[0] - 0.05:
        lx = min(m.rng.uniform(*size), mx[0] - x)
        if mx[0] - (x + lx) < 0.3:
            lx = mx[0] - x
        y = mn[1]
        while y < mx[1] - 0.05:
            ly = min(m.rng.uniform(size[0] * 0.8, size[1] * 0.9), mx[1] - y)
            if mx[1] - (y + ly) < 0.3:
                ly = mx[1] - y
            cx, cy = x + lx / 2, y + ly / 2
            safe = kept(cx, cy)
            if safe or m.rng.random() > missing:
                tilt = (0.0, 0.0) if safe else (m.rng.uniform(-0.02, 0.02), m.rng.uniform(-0.02, 0.02))
                lift = 0.0 if safe else m.rng.uniform(-0.01, 0.01)
                m.block((cx, cy, z_top - thick / 2 + lift), (lx - GAP, ly - GAP, thick), 0.0, slot, chamfer=0.025,
                        chips=0 if safe else 1, tilt=tilt, jitter=0.0 if safe else 0.008)
            y += ly
        x += lx


def platform(m, mn, mx, z_bottom, z_top, slot="Stone", keep=(), face=True, vines=0.0, vine_ok=None, pave=(0.8, 1.35)):
    """A raised terrace: a solid core, block facing on all four sides and paving on top (slabs pave[0]..pave[1] m); one
    collision box."""
    core_mn = (mn[0] + 0.45, mn[1] + 0.45)
    core_mx = (mx[0] - 0.45, mx[1] - 0.45)
    m.block(((core_mn[0] + core_mx[0]) / 2, (core_mn[1] + core_mx[1]) / 2, (z_bottom + z_top - 0.28) / 2),
            (core_mx[0] - core_mn[0], core_mx[1] - core_mn[1], z_top - 0.28 - z_bottom), 0.0, slot, chamfer=0.0, chips=0)
    if face and z_top - z_bottom > 0.5:
        h = z_top - 0.28 - z_bottom
        inset = 0.25
        corners = [(mn[0] + inset, mn[1] + inset), (mx[0] - inset, mn[1] + inset), (mx[0] - inset, mx[1] - inset), (mn[0] + inset, mx[1] - inset)]
        for i in range(4):
            wall(m, corners[i], corners[(i + 1) % 4], z_bottom, h, 0.5, slot, hull=False, core=False, missing=0.0,
                 vines=vines, vine_len=(0.6, 1.6), vine_side=-1, vine_ok=vine_ok)
    paving(m, mn, mx, z_top, size=pave, slot=slot, keep=keep)
    m.hull_box(((mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2, (z_bottom + z_top) / 2), (mx[0] - mn[0], mx[1] - mn[1], z_top - z_bottom))


def stairs(m, toe, yaw, width, steps, rise=0.25, tread=0.50, slot="Stone", landing_every=10, landing_len=2.0, cheek=0.7,
           cheek_thick=0.6, pieces=3, vines=0.0, moss=0.0):
    """A stair climbing along +X turned by yaw from its toe (front centre at ground, toe = (x, y, z)). Each step is a row of
    separate slabs (the middle one covers the centre line), stepped cheek walls run up both sides, a landing comes after
    every `landing_every` steps. Collision: one ramp wedge per flight through the middle of each riser, plus a flat box per
    landing. Returns the stair centre line [x0, y0, z0, x1, y1, z1] (first tread to the top) for poi_stairs."""
    o = Vector(toe)
    f = Vector((math.cos(yaw), math.sin(yaw), 0.0))
    side = Vector((-f.y, f.x, 0.0))
    z0 = o.z

    def at(s, lat, z):
        return o + f * s + side * lat + Vector((0, 0, z - o.z))

    s, z = 0.0, z0
    k = 0
    flights = []
    profile = []            # (s0, s1, cheek top z) per step and landing
    while k < steps:
        n = min(landing_every, steps - k)
        fs, fz = s, z
        for j in range(n):
            top = z + rise
            # one riser tall plus a tuck into the step below: the POI_Mask A gradient then spans the visible riser, which
            # gives each step its shadow line in Unreal (a 0.6 m block put the visible riser in its light top half)
            bottom = max(z0, top - rise - STEP_TUCK)
            splits = _splits(m, width, pieces)
            for (l0, l1), mid in splits:
                c = at(s + tread / 2 + 0.04, (l0 + l1) / 2, (top + bottom) / 2)
                m.block(c, (tread + 0.08 - GAP, l1 - l0 - GAP, top - bottom), yaw, slot, chamfer=0.02,
                        chips=0 if mid else 1, tilt=(0.0, 0.0) if mid else (m.rng.uniform(-0.006, 0.006), 0.0),
                        jitter=0.0 if mid else 0.008)
            profile.append((s, s + tread, top + cheek))
            s += tread
            z = top
        # core under the flight, so gaps between slabs never show through
        run = s - fs
        if n > 1:
            pts = [(fs + tread * 1.5, z0), (s, z0), (s, z - 0.30)]     # close under the thinner steps
            if z - 0.30 > z0 + 0.05:
                _side_slab(m, at, pts, width - 0.1, slot)
        # ramp through the middle of each riser: z = fz + (j + 0.5) * rise at the nose of step j
        toe_s = fs - tread * 0.5
        end_s = fs + (n - 0.5) * tread
        wedge = []
        for lat in (-width / 2, width / 2):
            wedge += [at(toe_s, lat, fz), at(end_s, lat, fz), at(end_s, lat, z)]
        m.hull_points(wedge)
        flat_end = s + (landing_len if k + n < steps else 0.6)
        if z - fz > 0.2:
            m.hull_box(at((end_s + flat_end) / 2, 0.0, (fz + z) / 2), (flat_end - end_s, width, z - fz), yaw)
        for sd in (-1, 1):
            lat = sd * (width / 2 + cheek_thick / 2 + 0.01)
            m.hull_box(at(fs + run / 2, lat, (z0 + z + cheek) / 2), (run, cheek_thick, z + cheek - z0), yaw)
        flights.append((fs, s))
        k += n
        if k < steps:
            paving_strip(m, at, s, s + landing_len + 0.1, width, z, slot)
            profile.append((s, s + landing_len, z + cheek))
            m.hull_box(at(s + landing_len / 2, 0.0, (z0 + z) / 2), (landing_len, width, z - z0), yaw)
            s += landing_len
    top_z = max(t for _, _, t in profile)
    height = top_z - z0

    def cheek_top(t):
        u = t * s
        for s0, s1, tz in profile:
            if s0 - 1e-6 <= u <= s1 + 1e-6:
                return (tz - z0) / height
        return (profile[-1][2] - z0) / height
    for sd in (-1, 1):
        lat = sd * (width / 2 + cheek_thick / 2 + 0.01)
        wall(m, at(0.0, lat, z0)[:2], at(s, lat, z0)[:2], z0, height, cheek_thick, slot, broken=cheek_top, hull=False,
             core=False, missing=0.0, fall_ok=lambda x, y: False, vines=vines, vine_len=(0.8, 2.6), vine_side=sd, moss=moss)
    first = at(tread * 0.3, 0.0, z0 + rise)
    last = at(s + 0.6, 0.0, z)
    return [first.x, first.y, first.z, last.x, last.y, last.z], s, z


def _splits(m, width, pieces):
    if pieces <= 1:
        return [((-width / 2, width / 2), True)]
    mid = width * m.rng.uniform(0.36, 0.46)
    l0, l1 = -mid / 2 + m.rng.uniform(-0.1, 0.1), 0.0
    l1 = l0 + mid
    return [((-width / 2, l0), False), ((l0, l1), True), ((l1, width / 2), False)]


def paving_strip(m, at, s0, s1, width, z_top, slot):
    """Level landing slabs between s0 and s1 along a stair (no holes, no tilt)."""
    s = s0
    while s < s1 - 0.05:
        ls = min(m.rng.uniform(0.8, 1.2), s1 - s)
        if s1 - (s + ls) < 0.3:
            ls = s1 - s
        lat = -width / 2
        while lat < width / 2 - 0.05:
            lw = min(m.rng.uniform(0.9, 1.4), width / 2 - lat)
            if width / 2 - (lat + lw) < 0.3:
                lw = width / 2 - lat
            c = at(s + ls / 2, lat + lw / 2, z_top - 0.14)
            m.block(c, (ls - GAP, lw - GAP, 0.28), math.atan2((at(1, 0, 0) - at(0, 0, 0)).y, (at(1, 0, 0) - at(0, 0, 0)).x), slot,
                    chamfer=0.02, chips=0, jitter=0.0)
            lat += lw
        s += ls


def _side_slab(m, at, pts_sz, width, slot):
    """A solid prism under a stair: the (s, z) polygon pts_sz extruded across the stair width."""
    tmp = bmesh.new()
    left = [tmp.verts.new(at(s, -width / 2, z)) for s, z in pts_sz]
    right = [tmp.verts.new(at(s, width / 2, z)) for s, z in pts_sz]
    tmp.faces.new(left)
    tmp.faces.new(list(reversed(right)))
    n = len(left)
    for i in range(n):
        j = (i + 1) % n
        tmp.faces.new((left[j], left[i], right[i], right[j]))
    bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
    m.merge(tmp, slot)


def pillar(m, base, height, capital="bracket", broken_at=None, slot="Stone", trim="StoneTrim", gold=True, width=0.62, hull=True,
           fall_angle=None):
    """An Indian temple pillar: square plinth and pedestal, then square, octagonal and sixteen-sided shaft sections with
    banded joints, and a bracket capital (stepped corbels in four directions) or a ribbed cushion capital. One thin gold band
    under the capital. broken_at (0..1) snaps the shaft there and lays the upper piece on the ground beside it."""
    x, y, z = base
    w = width
    cap_h = {"bracket": 0.95, "bracket2": 0.8, "pot": 1.05}.get(capital, 0.9)
    m.block((x, y, z + 0.175), (w + 0.42, w + 0.42, 0.35), 0.0, slot, chamfer=0.04, chips=2)
    m.block((x, y, z + 0.55), (w + 0.18, w + 0.18, 0.40), 0.0, trim, chamfer=0.03, chips=1)
    shaft = height - 0.75 - cap_h
    zc = z + 0.75
    stop = z + height * broken_at if broken_at else z + height + 1
    sections = [("sq", 0.30), ("band", 0.0), ("oct", 0.34), ("band", 0.0), ("hex", 0.18), ("band", 0.0), ("sq", 0.18)]
    for kind, frac in sections:
        h = 0.08 if kind == "band" else shaft * frac
        if zc + h > stop:
            _fallen_shaft(m, x, y, z, w, slot, fall_angle)
            if hull:
                m.hull_box((x, y, z + (stop - z) / 2), (w + 0.42, w + 0.42, stop - z))
            return
        if kind == "sq":
            m.block((x, y, zc + h / 2), (w, w, h - 0.01), 0.0, slot, chamfer=0.025, chips=1)
            if h > 0.5:
                _face_medallions(m, x, y, zc + h / 2, w, min(0.3 * w, h * 0.32), trim)
        elif kind == "oct":
            m.prism((x, y, zc), 8, w * 0.54, w * 0.54, h - 0.01, slot, turn=math.pi / 8)
        elif kind == "hex":
            m.prism((x, y, zc), 16, w * 0.5, w * 0.5, h - 0.01, slot, smooth=True)
        else:
            m.prism((x, y, zc), 16, w * 0.58, w * 0.58, h - 0.005, trim, smooth=True)
        zc += h
    if gold:
        m.prism((x, y, zc), 24, w * 0.52, w * 0.52, 0.06, "Gold", smooth=True)
        zc += 0.06
    if capital in ("bracket", "bracket2"):
        tiers, step = (3, 0.17) if capital == "bracket" else (2, 0.3)
        m.block((x, y, zc + 0.12), (w + 0.12, w + 0.12, 0.24), 0.0, trim, chamfer=0.02, chips=0)
        zc += 0.24
        for tier in range(tiers):
            reach = w * 0.5 + step * (tier + 1)
            for ang in (0.0, math.pi / 2, math.pi, 1.5 * math.pi):
                cx, cy = x + math.cos(ang) * reach / 2, y + math.sin(ang) * reach / 2
                m.block((cx, cy, zc + 0.08), (reach, w * 0.5, 0.16), ang, trim, chamfer=0.015, chips=0)
            zc += 0.16
        m.block((x, y, zc + 0.1), (w + 0.8, w + 0.8, 0.2), 0.0, slot, chamfer=0.03, chips=1)
    elif capital == "pot":
        r = w * 0.6
        m.lathe((x, y, zc), [(r * 0.45, 0.0), (r * 0.9, 0.18), (r * 1.05, 0.4), (r * 0.82, 0.6), (r * 0.5, 0.68), (r * 0.66, 0.78)], 28, trim)
        for i in range(10):
            a = 2 * math.pi * i / 10
            m.block((x + math.cos(a) * r * 0.92, y + math.sin(a) * r * 0.92, zc + 0.56), (0.07, 0.2, 0.34), a, trim,
                    chamfer=0.01, chips=0, jitter=0.0, tilt=(0.0, -0.45))
        m.block((x, y, zc + 0.9), (w + 0.6, w + 0.6, 0.2), 0.0, slot, chamfer=0.03, chips=1)
    else:
        r = w * 0.62
        m.lathe((x, y, zc), [(r * 0.55, 0.0), (r * 0.95, 0.12), (r * 1.08, 0.32), (r * 0.95, 0.52), (r * 0.6, 0.62)], 32, trim,
                flute=(16, -0.035))
        m.block((x, y, zc + 0.72), (w + 0.55, w + 0.55, 0.2), 0.0, slot, chamfer=0.03, chips=1)
    if hull:
        m.hull_box((x, y, z + height / 2), (w + 0.42, w + 0.42, height))


def _face_medallions(m, x, y, zc, w, radius, slot):
    """A raised eight-petal lotus disc on each of a square pillar section's four faces."""
    ring = [(math.cos(i * math.pi / 8) * radius * (1.0 if i % 2 == 0 else 0.72),
             math.sin(i * math.pi / 8) * radius * (1.0 if i % 2 == 0 else 0.72)) for i in range(16)]
    inner = [(u * 0.45, v * 0.45) for u, v in ring[::2]]
    for k in range(4):
        theta = k * math.pi / 2
        face = (x + math.cos(theta) * w / 2, y + math.sin(theta) * w / 2, zc)
        m.slab(ring, 0.05, face, theta + math.pi, slot, d0=-0.035)
        m.slab(inner, 0.05, face, theta + math.pi, slot, d0=-0.06)


def _fallen_shaft(m, x, y, z, w, slot, ang=None):
    ang = m.rng.uniform(0, 2 * math.pi) if ang is None else ang
    length = m.rng.uniform(1.1, 1.8)
    cx, cy = x + math.cos(ang) * (length / 2 + 0.8), y + math.sin(ang) * (length / 2 + 0.8)
    m.block((cx, cy, z + w * 0.42), (length, w * 0.95, w * 0.95), ang, slot, chips=2, tilt=(m.rng.uniform(-0.15, 0.15), 0.08))


def gate_arch(m, centre, yaw, half_width, spring, rise, depth, ring=0.55, voussoirs=13, cusps=7, cusp_depth=0.24, slot="Stone",
              key_slot="StoneTrim", gold_key=True, jamb_course=(0.42, 0.6), jambs=True):
    """A cusped pointed arch for a gateway in a wall that faces -X turned by yaw. centre = the threshold centre on the wall's
    front face. Built as jamb blocks up to the springing, then `voussoirs` wedge stones round a multi-lobed opening (cusps
    lobes), the middle one a protruding keystone with a gold plate. Returns inside(u, z) for wall() holes, u lateral from centre."""
    from nagara_kit import arch_outline
    steps = voussoirs * 3
    inner = arch_outline(half_width, spring, rise, steps)[1:-1]
    outer = arch_outline(half_width + ring, spring, rise + ring, steps)[1:-1]
    count = len(inner) - 1
    for i in range(1, count):
        s = i / count
        lobe = cusp_depth * (0.5 - 0.5 * math.cos(2 * math.pi * cusps * s))
        iu, iv = inner[i]
        ou, ov = outer[i]
        dvec = Vector((ou - iu, ov - iv))
        if dvec.length > 1e-6:
            dvec.normalize()
            inner[i] = (iu + dvec.x * lobe, iv + dvec.y * lobe)
    per = count // voussoirs
    for k in range(voussoirs):
        i0, i1 = k * per, (k + 1) * per if k < voussoirs - 1 else count
        ins = [inner[i] for i in range(i0, i1 + 1)]
        outs = [outer[i] for i in range(i0, i1 + 1)]
        ins = _trim_ends(ins, 0.012)
        outs = _trim_ends(outs, 0.012)
        outline = ins + list(reversed(outs))
        key = k == voussoirs // 2
        m.slab(outline, depth + (0.12 if key else 0.0), centre, yaw, key_slot if key else slot, d0=-0.12 if key else 0.0)
        if key and gold_key:
            cu = sum(p[0] for p in outline) / len(outline)
            cv = sum(p[1] for p in outline) / len(outline)
            plate = [(cu + (u - cu) * 0.55, cv + (v - cv) * 0.55) for u, v in outline]
            m.slab(plate, 0.03, centre, yaw, "Gold", d0=-0.15)
    o, r = Vector(centre), _rot(yaw)
    for sd in ((-1, 1) if jambs else ()):
        zc, row = 0.0, 0
        while zc < spring - 0.1:
            h = min(m.rng.uniform(*jamb_course), spring - zc)
            wide = ring + (0.25 if row % 2 else 0.0)
            u = sd * (half_width + wide / 2)
            m.block(o + r @ Vector((depth / 2, u, zc + h / 2)), (depth - GAP, wide - GAP, h - GAP), yaw, slot, chips=1)
            zc += h
            row += 1

    def outer_v(u):
        au = abs(u)
        if au > half_width + ring:
            return -1.0
        best = spring
        for (u0, v0), (u1, v1) in zip(outer, outer[1:]):
            if min(u0, u1) <= u <= max(u0, u1) and abs(u1 - u0) > 1e-6:
                best = max(best, v0 + (v1 - v0) * (u - u0) / (u1 - u0))
        return best

    def inside(u, z):
        reach = half_width + ring + (0.25 if z < spring else 0.0) + 0.02
        return abs(u) < reach and z < outer_v(max(-half_width - ring, min(half_width + ring, u))) + 0.03
    return inside, outer


def _trim_ends(pts, d):
    if len(pts) < 2:
        return pts
    out = list(pts)
    a, b = Vector(out[0]), Vector(out[1])
    out[0] = tuple(a + (b - a).normalized() * min(d, (b - a).length * 0.4))
    a, b = Vector(out[-1]), Vector(out[-2])
    out[-1] = tuple(a + (b - a).normalized() * min(d, (b - a).length * 0.4))
    return out


def door_panel(m, centre, yaw, half_width, spring, rise, recess, thickness=0.18, arched=True, studs=True):
    """A sealed door filling an opening, set back `recess` from the wall's front face: dark bronze leaves with iron-style bands
    and studs (all slot Door; gold stays on the trims). Adds a collision box so the door blocks."""
    from nagara_kit import arch_outline
    outline = arch_outline(half_width, spring, rise, 16) if arched else [(-half_width, 0.0), (-half_width, spring), (half_width, spring), (half_width, 0.0)]
    outline = [(u * 0.998, max(0.0, v)) for u, v in outline]
    m.slab(list(reversed(outline)), thickness, centre, yaw, "Door", d0=recess)
    o, r = Vector(centre), _rot(yaw)
    for band_v in (0.6, spring * 0.5, spring - 0.6):
        m.slab([(-half_width + 0.05, band_v - 0.07), (half_width - 0.05, band_v - 0.07), (half_width - 0.05, band_v + 0.07),
                (-half_width + 0.05, band_v + 0.07)], 0.025, centre, yaw, "Door", d0=recess - 0.025)
    if studs:
        rows = max(3, int(spring / 0.55))
        cols = max(3, int(half_width * 2 / 0.5))
        for i in range(rows):
            for j in range(cols):
                u = -half_width + 0.25 + j * (2 * half_width - 0.5) / max(1, cols - 1)
                v = 0.35 + i * (spring - 0.7) / max(1, rows - 1)
                p = o + r @ Vector((recess - 0.005, u, v))
                tmp = bmesh.new()
                bmesh.ops.create_uvsphere(tmp, u_segments=8, v_segments=4, radius=0.035)
                bmesh.ops.scale(tmp, vec=Vector((0.8, 1.0, 1.0)), verts=tmp.verts)
                bmesh.ops.translate(tmp, vec=p, verts=tmp.verts)
                m.merge(tmp, "Door", smooth=True)
    m.hull_box(o + r @ Vector((recess + thickness / 2, 0.0, (spring + rise) / 2)), (thickness, half_width * 2, spring + rise), yaw)


def rubble(m, centre, radius, count, ground_z, size=(0.25, 0.75), slot="Stone"):
    """Loose fallen blocks lying on the ground around centre."""
    for _ in range(count):
        ang = m.rng.uniform(0, 2 * math.pi)
        dist = radius * math.sqrt(m.rng.random())
        sx, sy, sz = (m.rng.uniform(*size) for _ in range(3))
        sz *= 0.7
        p = (centre[0] + math.cos(ang) * dist, centre[1] + math.sin(ang) * dist, ground_z + sz * 0.42)
        m.block(p, (sx, sy, sz), m.rng.uniform(0, math.pi), slot, chips=2,
                tilt=(m.rng.uniform(-0.35, 0.35), m.rng.uniform(-0.25, 0.25)))


def ratha_plan(half, proj=0.10, proj_w=0.42, notch=0.10):
    """Plan of a Nagara tower course: a square with a projecting band at the middle of each face and stepped corners."""
    face = [(half, -half * (1 - notch)), (half, -proj_w * half), (half * (1 + proj), -proj_w * half),
            (half * (1 + proj), proj_w * half), (half, proj_w * half), (half, half * (1 - notch))]
    pts = []
    for k in range(4):
        c, sn = math.cos(k * math.pi / 2), math.sin(k * math.pi / 2)
        for x, y in face:
            pts.append((x * c - y * sn, x * sn + y * c))
        cx, cy = half * (1 - notch), half * (1 - notch)
        pts.append((cx * c - cy * sn, cx * sn + cy * c))
    return pts


def _loft(m, plan, centre, s0, z0, s1, z1, slot):
    tmp = bmesh.new()
    lo = [tmp.verts.new((centre[0] + x * s0, centre[1] + y * s0, z0)) for x, y in plan]
    hi = [tmp.verts.new((centre[0] + x * s1, centre[1] + y * s1, z1)) for x, y in plan]
    n = len(plan)
    for i in range(n):
        j = (i + 1) % n
        tmp.faces.new((lo[i], lo[j], hi[j], hi[i]))
    tmp.faces.new(list(reversed(lo)))
    tmp.faces.new(hi)
    bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
    m.merge(tmp, slot)


def shikhara(m, base, half, height, tiers, slot="Stone", trim="StoneTrim", minis=(), finial=True, hull=True, vines=0,
             bhumi=0, cascade=False, sukanasa=None):
    """A curvilinear Nagara tower: `tiers` separate courses on a ratha plan, curving inward as they rise (stronger near the top),
    a projecting cornice band on every other course, a ribbed amalaka disc and a pot finial with one gold ring.
    minis: face angles (radians) that get a smaller tower leaning against the main one at its base."""
    x, y, z = base
    plan = ratha_plan(1.0)
    th = height / tiers

    def scale(i):
        t = i / tiers
        return half * (1.0 - 0.58 * t ** 1.45)
    for i in range(tiers):
        z0, z1 = z + i * th, z + (i + 1) * th
        _loft(m, plan, (x, y), scale(i), z0, scale(i + 1) * 1.005, z1 - 0.04, slot)
        if i % 2 == 1:
            _loft(m, plan, (x, y), scale(i + 1) * 1.06, z1 - 0.16, scale(i + 1) * 1.06, z1 - 0.02, trim)
        if bhumi and i % bhumi == bhumi - 1 and i < tiers - 1:
            sc = scale(i + 1)
            for k in range(4):                     # a ribbed storey disc on each corner of the tower
                a = math.pi / 4 + k * math.pi / 2
                cx, cy = x + math.cos(a) * sc * 1.27, y + math.sin(a) * sc * 1.27
                m.lathe((cx, cy, z1 - 0.05), [(0.10 * sc, 0.0), (0.2 * sc, 0.08 * th + 0.05), (0.22 * sc, 0.25 * th + 0.1),
                                             (0.2 * sc, 0.42 * th + 0.15), (0.1 * sc, 0.5 * th + 0.2)], 20, trim, flute=(14, -0.02 * sc))
        elif i < tiers - 2 and th > 0.6:
            _gavakshas(m, x, y, z0, th, scale(i), trim)
    top = z + height
    r = scale(tiers) * 0.95
    if finial:
        m.lathe((x, y, top), [(r * 0.55, 0.0), (r * 0.95, 0.22), (r * 1.02, 0.5), (r * 0.95, 0.78), (r * 0.5, 1.0)], 40, trim,
                flute=(28, -0.07))
        m.lathe((x, y, top + 1.0), [(r * 0.3, 0.0), (r * 0.42, 0.25), (r * 0.48, 0.55), (r * 0.3, 0.85), (r * 0.16, 1.0),
                                    (r * 0.22, 1.2), (0.02, 1.7)], 24, trim)
        m.prism((x, y, top + 1.82), 24, r * 0.27, r * 0.27, 0.07, "Gold", smooth=True)
    for _ in range(vines):
        theta = m.rng.choice((0.0, math.pi / 2, math.pi, -math.pi / 2)) + m.rng.uniform(-0.25, 0.25)
        ox, oy = math.cos(theta), math.sin(theta)
        zs = z + height * m.rng.uniform(0.3, 0.7)
        drop = m.rng.uniform(3.0, 8.0)
        pts = []
        zz = zs
        while zz > max(z + 0.2, zs - drop):
            sc = scale(min(tiers, max(0.0, (zz - z) / th)))
            pts.append(Vector((x + ox * (sc * 1.1 + 0.08), y + oy * (sc * 1.1 + 0.08), zz)))
            zz -= 0.14
        if len(pts) >= 3:
            vine(m, pts, (ox, oy, 0.0))
    if cascade:
        for ang in minis:                      # a second, smaller tower climbing behind the first: the mountain-range cascade
            d = half * 0.55
            shikhara(m, (x + math.cos(ang) * d, y + math.sin(ang) * d, z + height * 0.2), half * 0.22, height * 0.34,
                     max(5, tiers // 2), slot, trim, finial=True, hull=False, bhumi=2)
        for k in range(4):                     # corner spirelets on the tower's foot
            a = math.pi / 4 + k * math.pi / 2
            d = half * 0.95
            shikhara(m, (x + math.cos(a) * d, y + math.sin(a) * d, z), half * 0.17, height * 0.22, 5, slot, trim, finial=True,
                     hull=False)
    if sukanasa is not None:
        from nagara_kit import arch_outline
        ang = sukanasa
        sc = scale(tiers * 0.12)
        hw = half * 0.62
        zb = z + height * 0.1
        outline = arch_outline(hw, height * 0.12, height * 0.2, 12)
        origin = (x + math.cos(ang) * (sc * 1.1 + 1.4), y + math.sin(ang) * (sc * 1.1 + 1.4), zb)
        yaw = ang + math.pi
        m.slab(outline, 2.4, origin, yaw, trim)
        inner = [(u * 0.62, height * 0.02 + v * 0.7) for u, v in arch_outline(hw, height * 0.12, height * 0.2, 12)]
        m.slab(inner, 0.2, origin, yaw, slot, d0=-0.12)
        ring = [(math.cos(i * math.pi / 8) * hw * 0.32 * (1.0 if i % 2 == 0 else 0.7),
                 height * 0.13 + math.sin(i * math.pi / 8) * hw * 0.32 * (1.0 if i % 2 == 0 else 0.7)) for i in range(16)]
        m.slab(ring, 0.1, origin, yaw, trim, d0=-0.2)
    for ang in minis:
        d = half * 0.72            # the small tower's outer face lines up with the main tower's foot, never overhanging it
        mx_, my_ = x + math.cos(ang) * d, y + math.sin(ang) * d
        shikhara(m, (mx_, my_, z), half * 0.28, height * 0.36, max(5, tiers // 2), slot, trim, finial=True, hull=False,
                 bhumi=2 if bhumi else 0)
    if hull:
        lo, hi = half * 1.1, scale(tiers)
        m.hull_points([(x + sx * lo, y + sy * lo, z) for sx in (-1, 1) for sy in (-1, 1)] +
                      [(x + sx * hi, y + sy * hi, top + 1.0) for sx in (-1, 1) for sy in (-1, 1)])


def _gavakshas(m, x, y, z0, th, sc, slot):
    """A small horseshoe-arch window relief (gavaksha) on the central band of each face of a tower course."""
    from nagara_kit import arch_outline
    hw = min(0.32 * sc, th * 0.42)
    outline = arch_outline(hw, th * 0.35, th * 0.4, 8)
    outline = [(u, v + th * 0.08) for u, v in outline]
    inner = [(u * 0.62, th * 0.08 + (v - th * 0.08) * 0.78 + th * 0.06) for u, v in outline]
    for k in range(4):
        theta = k * math.pi / 2
        face = (x + math.cos(theta) * sc * 1.1, y + math.sin(theta) * sc * 1.1, z0)
        m.slab(outline, 0.12, face, theta + math.pi, slot, d0=-0.06)
        m.slab(inner, 0.1, face, theta + math.pi, "Stone", d0=-0.02)


def lion(m, base, yaw, scale=1.0, plinth=(2.0, 1.4, 1.2), slot="Stone"):
    """A weathered seated guardian lion (stylised, archaic blocks) on a plinth, facing -X turned by yaw. base = plinth foot."""
    o = Vector(base)
    r = _rot(yaw)
    pw, pd, ph = plinth
    m.block(o + Vector((0, 0, ph / 2)), (pd, pw, ph), yaw, slot, chamfer=0.05, chips=2)
    m.block(o + Vector((0, 0, ph + 0.08)), (pd + 0.12, pw + 0.12, 0.16), yaw, "StoneTrim", chamfer=0.03, chips=1)
    top = o + Vector((0, 0, ph + 0.16))

    def put(local, size, chamfer=0.1, tilt=(0.0, 0.0), chips=2):
        p = top + r @ (Vector(local) * scale)
        m.block(p, tuple(v * scale for v in size), yaw, slot, chamfer=chamfer * scale, chips=chips, tilt=tilt, jitter=0.02)
    put((0.35, 0.0, 0.42), (0.9, 0.95, 0.84), 0.18)                       # haunches
    put((-0.05, 0.0, 0.95), (0.75, 0.78, 1.15), 0.15, tilt=(0.0, 0.35))    # chest, leaning back
    for side in (-1, 1):
        p = top + r @ (Vector((-0.38, side * 0.2, 0.0)) * scale)
        m.prism(p, 8, 0.13 * scale, 0.12 * scale, 0.95 * scale, slot, turn=math.pi / 8)
        put((-0.48, side * 0.2, 0.08), (0.3, 0.22, 0.16), 0.05, chips=1)    # paws
        put((-0.15, side * 0.27, 2.08), (0.12, 0.1, 0.16), 0.03, chips=0)   # ears
    put((-0.28, 0.0, 1.75), (0.62, 0.6, 0.6), 0.16)                        # head
    put((-0.62, 0.0, 1.66), (0.3, 0.36, 0.3), 0.08, chips=1)               # muzzle
    put((-0.55, 0.0, 1.86), (0.12, 0.5, 0.1), 0.03, chips=0)               # brow
    # mane: a ribbed collar of curls round the head, facing forward (-X)
    collar = top + r @ (Vector((0.12, 0.0, 1.74)) * scale)
    face_fwd = r @ Matrix.Rotation(-math.pi / 2, 3, "Y")
    m.lathe(collar, [(0.18 * scale, 0.0), (0.48 * scale, 0.04 * scale), (0.6 * scale, 0.18 * scale), (0.52 * scale, 0.34 * scale),
                     (0.26 * scale, 0.42 * scale)], 28, slot, flute=(14, -0.07 * scale), rot=face_fwd)
    put((0.72, 0.28, 0.32), (0.12, 0.12, 0.6), 0.04, tilt=(0.3, 0.0), chips=1)  # tail
    m.hull_box(o + Vector((0, 0, (ph + 2.3 * scale) / 2)), (pd, pw, ph + 2.3 * scale), yaw)


def _loft_xy(m, plan, centre, sx0, sy0, z0, sx1, sy1, z1, slot):
    tmp = bmesh.new()
    lo = [tmp.verts.new((centre[0] + px * sx0, centre[1] + py * sy0, z0)) for px, py in plan]
    hi = [tmp.verts.new((centre[0] + px * sx1, centre[1] + py * sy1, z1)) for px, py in plan]
    n = len(plan)
    for i in range(n):
        j = (i + 1) % n
        tmp.faces.new((lo[i], lo[j], hi[j], hi[i]))
    tmp.faces.new(list(reversed(lo)))
    tmp.faces.new(hi)
    bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
    m.merge(tmp, slot)


def phamsana(m, centre, hx, hy, z0, tiers, tier_h=0.6, step=0.5, slot="Stone", trim="StoneTrim", hull=True):
    """A hall roof of the Nagara kind: receding stepped tiers (each a slab and a projecting cornice), then a ribbed bell (ghanta),
    a small amalaka and a pot finial with a gold ring. Returns the height of its top."""
    x, y = centre
    plan = ratha_plan(1.0, proj=0.06, proj_w=0.5, notch=0.08)
    z = z0
    for i in range(tiers):
        sx, sy = max(0.6, hx - i * step), max(0.6, hy - i * step)
        _loft_xy(m, plan, (x, y), sx, sy, z, sx - step * 0.35, sy - step * 0.35, z + tier_h * 0.7, slot)
        _loft_xy(m, plan, (x, y), sx + 0.12, sy + 0.12, z + tier_h * 0.7, sx + 0.08, sy + 0.08, z + tier_h, trim)
        z += tier_h
    r = max(0.8, min(hx, hy) - tiers * step) * 0.9
    m.lathe((x, y, z), [(r * 0.98, 0.0), (r * 0.92, 0.3 * r), (r * 0.7, 0.75 * r), (r * 0.4, 1.0 * r), (r * 0.18, 1.12 * r)], 32, trim,
            flute=(24, -0.04 * r))
    z += 1.12 * r
    a = r * 0.45
    m.lathe((x, y, z), [(a * 0.5, 0.0), (a, 0.18), (a * 1.05, 0.3), (a, 0.42), (a * 0.5, 0.55)], 24, trim, flute=(18, -0.03))
    z += 0.55
    m.lathe((x, y, z), [(a * 0.35, 0.0), (a * 0.5, 0.25), (a * 0.4, 0.5), (a * 0.18, 0.7), (0.02, 1.05)], 16, trim)
    m.prism((x, y, z + 0.42), 16, a * 0.36, a * 0.36, 0.06, "Gold", smooth=True)
    if hull:
        m.hull_points([(x + sx * hx, y + sy * hy, z0) for sx in (-1, 1) for sy in (-1, 1)] +
                      [(x + sx * r, y + sy * r, z) for sx in (-1, 1) for sy in (-1, 1)])
    return z + 1.05


def band_ring(m, rect, z0, h, proj, slot="Stone", chamfer=0.04, depth=0.7, seg=(1.0, 1.7), skip=()):
    """One horizontal moulding band round a rectangle (x0, x1, y0, y1): separate long stones standing proj metres proud of
    the rectangle's faces, h tall, z0 at the bottom. skip: edges left bare (0: the x0 face, 1: x1, 2: y0, 3: y1)."""
    x0, x1, y0, y1 = rect
    w = proj + depth
    edges = [((x0, y0 - proj), (x0, y1 + proj), (-1, 0)), ((x1, y0 - proj), (x1, y1 + proj), (1, 0)),
             ((x0, y0), (x1, y0), (0, -1)), ((x0, y1), (x1, y1), (0, 1))]
    for e, ((ax, ay), (bx, by), (nx, ny)) in enumerate(edges):
        if e in skip:
            continue
        a, b = Vector((ax, ay)), Vector((bx, by))
        length = (b - a).length
        d = (b - a) / length
        u = 0.0
        while u < length - 0.05:
            ln = min(m.rng.uniform(*seg), length - u)
            if length - (u + ln) < 0.4:
                ln = length - u
            c = a + d * (u + ln / 2) + Vector((nx, ny)) * (proj - w / 2)
            m.block((c.x, c.y, z0 + h / 2), (ln - GAP, w, h - GAP), math.atan2(d.y, d.x), slot, chamfer=chamfer, chips=1,
                    jitter=0.006)
            u += ln


# Nagara plinth (adhishthana) mouldings bottom to top: khura, kumbha, kalasha, antarapatta (recess), kapota, pattika.
# (share of the plinth height, metres proud of the wall plane, chamfer, slot) - research: Docs/Research and the 2026-11-29 report
PLINTH_BANDS = ((0.14, 0.42, 0.12, "Stone"), (0.24, 0.32, 0.16, "Stone"), (0.12, 0.40, 0.07, "StoneTrim"),
                (0.10, 0.06, 0.02, "Stone"), (0.16, 0.48, 0.06, "StoneTrim"), (0.24, 0.16, 0.03, "Stone"))


def moulded_plinth(m, rects, z_bottom, z_top, keep=(), pave=(0.8, 1.35)):
    """The moulded plinth the temple stands on: for each rectangle a solid core, the six moulding bands, and paving on top."""
    h = z_top - z_bottom
    for rect in rects:
        x0, x1, y0, y1 = rect
        m.block(((x0 + x1) / 2, (y0 + y1) / 2, (z_bottom + z_top - 0.28) / 2), (x1 - x0 - 0.2, y1 - y0 - 0.2, h - 0.28), 0.0,
                "Stone", chamfer=0.0, chips=0)
        z = z_bottom
        for share, proj, chamfer, slot in PLINTH_BANDS:
            bh = share * h
            band_ring(m, rect, z, bh, proj, slot, chamfer)
            z += bh
        paving(m, (x0, y0), (x1, y1), z_top + 0.0, size=pave, slot="Stone", keep=keep)
        m.hull_box(((x0 + x1) / 2, (y0 + y1) / 2, (z_bottom + z_top) / 2), (x1 - x0 + 0.6, y1 - y0 + 0.6, h))


def pendant_ceiling(m, centre, z_ceiling, r0, rings=6, ring_h=0.18, step=0.42, slot="StoneTrim"):
    """A carved hall ceiling seen from below: concentric octagonal rings hanging lower and smaller toward the middle, ending
    in a lotus pendant."""
    x, y = centre
    z = z_ceiling
    for k in range(rings):
        r = r0 - k * step
        if r < 0.4:
            break
        m.prism((x, y, z - ring_h), 8, r, r, ring_h, slot if k % 2 == 0 else "Stone", turn=math.pi / 8)
        z -= ring_h
    m.lathe((x, y, z - 0.6), [(0.02, 0.0), (0.25, 0.15), (0.42, 0.38), (0.35, 0.52), (0.5, 0.6)], 16, slot, flute=(8, 0.06))
