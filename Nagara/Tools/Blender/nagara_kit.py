"""NAGARA - shared Blender modelling helpers for the asset scripts in this folder.

Everything is built in metres with +Z up; buildings face -X (their entrance looks toward -X).
Each helper returns a new mesh object carrying one named material; finish() joins a model's parts into one
object whose material slots keep those names, so Unreal can assign its own materials by slot name.
"""
import math

import bmesh
import bpy
from mathutils import Matrix, Vector

# flat preview colours only: the real materials are assigned in Unreal by slot name
PREVIEW = {
    "Stone": (0.55, 0.52, 0.46), "StoneTrim": (0.72, 0.69, 0.60), "StoneDark": (0.30, 0.29, 0.27),
    "Copper": (0.10, 0.42, 0.38), "Gold": (0.83, 0.62, 0.18), "Wood": (0.24, 0.14, 0.08),
    "Glass": (0.05, 0.16, 0.20), "Bark": (0.20, 0.15, 0.11), "Blossom": (0.55, 0.30, 0.75), "Leaf": (0.16, 0.36, 0.12),
    "Lamp": (1.0, 0.75, 0.35),
}


def material(name):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        rgb = PREVIEW.get(name, (0.5, 0.5, 0.5))
        bsdf.inputs["Base Color"].default_value = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
    return mat


def reset_scene():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    for block in (bpy.data.meshes, bpy.data.curves):
        for item in list(block):
            if item.users == 0:
                block.remove(item)


def obj_from_bmesh(name, bm, mat, smooth=False):
    bm.normal_update()
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    mesh.materials.append(material(mat))
    if smooth:
        for poly in mesh.polygons:
            poly.use_smooth = True
    return obj


def bevel(obj, width, segments=2):
    """Round the hard edges a little: real stone is never knife-sharp, and the highlights sell the detail."""
    mod = obj.modifiers.new("Bevel", "BEVEL")
    mod.width = width
    mod.segments = segments
    mod.limit_method = "ANGLE"
    mod.angle_limit = math.radians(40)
    return obj


def box(name, mn, mx, mat, bev=0.0):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    size = Vector(mx) - Vector(mn)
    centre = (Vector(mx) + Vector(mn)) * 0.5
    bmesh.ops.scale(bm, vec=size, verts=bm.verts)
    bmesh.ops.translate(bm, vec=centre, verts=bm.verts)
    obj = obj_from_bmesh(name, bm, mat)
    return bevel(obj, bev) if bev > 0 else obj


def lathe(name, profile, segments, mat, loc=(0, 0, 0), flute=None, smooth=True, squash=(1.0, 1.0)):
    """Spin a profile [(radius, z), ...] around Z. flute=(count, depth, z0, z1) cuts scalloped channels
    between z0 and z1; a negative depth raises ribs instead. squash scales X and Y (oval or square-ish plans)."""
    bm = bmesh.new()
    rings = []
    for radius, z in profile:
        ring = []
        for i in range(segments):
            a = 2 * math.pi * i / segments
            r = radius
            if flute and flute[2] <= z <= flute[3]:
                r = radius - flute[1] * (0.5 + 0.5 * math.cos(flute[0] * a))
            ring.append(bm.verts.new((loc[0] + math.cos(a) * r * squash[0], loc[1] + math.sin(a) * r * squash[1], loc[2] + z)))
        rings.append(ring)
    for a, b in zip(rings, rings[1:]):
        for i in range(segments):
            j = (i + 1) % segments
            bm.faces.new((a[i], a[j], b[j], b[i]))
    if profile[0][0] > 1e-5:
        bm.faces.new(list(reversed(rings[0])))
    if profile[-1][0] > 1e-5:
        bm.faces.new(rings[-1])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    return obj_from_bmesh(name, bm, mat, smooth)


def prism(name, sides, radius, z0, z1, mat, loc=(0, 0, 0), turn=0.0, bev=0.0, top_radius=None):
    bm = bmesh.new()
    top_radius = radius if top_radius is None else top_radius
    lower, upper = [], []
    for i in range(sides):
        a = turn + 2 * math.pi * i / sides
        lower.append(bm.verts.new((loc[0] + math.cos(a) * radius, loc[1] + math.sin(a) * radius, loc[2] + z0)))
        upper.append(bm.verts.new((loc[0] + math.cos(a) * top_radius, loc[1] + math.sin(a) * top_radius, loc[2] + z1)))
    for i in range(sides):
        j = (i + 1) % sides
        bm.faces.new((lower[i], lower[j], upper[j], upper[i]))
    bm.faces.new(list(reversed(lower)))
    if top_radius > 1e-5:
        bm.faces.new(upper)
    else:
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    obj = obj_from_bmesh(name, bm, mat)
    return bevel(obj, bev) if bev > 0 else obj


def arch_outline(half_width, spring, rise, steps=10):
    """A pointed arch seen from the front, as (u, v) points from the left foot over the apex to the right foot."""
    pts = [(-half_width, 0.0), (-half_width, spring)]
    # each side is an arc struck from the opposite springing point, squeezed to the wanted rise
    natural = math.sqrt(3.0) * half_width
    left = []
    for i in range(1, steps + 1):
        a = math.pi - (math.pi / 3.0) * i / steps
        left.append((half_width + 2 * half_width * math.cos(a), spring + 2 * half_width * math.sin(a) * rise / natural))
    pts += left
    pts += [(-u, v) for u, v in reversed(left[:-1])]
    pts += [(half_width, spring), (half_width, 0.0)]
    return pts


def _place(u, v, d, origin, facing):
    """Map arch space (u across, v up, d depth) to world: facing 'x' = the arch looks along X, 'y' = along Y."""
    if facing == "x":
        return (origin[0] + d, origin[1] + u, origin[2] + v)
    return (origin[0] + u, origin[1] + d, origin[2] + v)


def arch_panel(name, half_width, spring, rise, depth, mat, origin, facing="x"):
    """A solid slab in the shape of a pointed arch (doors, glazing, blind niches)."""
    bm = bmesh.new()
    outline = arch_outline(half_width, spring, rise)
    front = [bm.verts.new(_place(u, v, 0.0, origin, facing)) for u, v in outline]
    back = [bm.verts.new(_place(u, v, depth, origin, facing)) for u, v in outline]
    bm.faces.new(front)
    bm.faces.new(list(reversed(back)))
    n = len(outline)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((front[j], front[i], back[i], back[j]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return obj_from_bmesh(name, bm, mat)


def arch_frame(name, half_width, spring, rise, thickness, depth, mat, origin, facing="x", bev=0.0):
    """The moulding around a pointed arch opening: an arch-shaped band, thickness wide and depth deep."""
    bm = bmesh.new()
    inner = arch_outline(half_width, spring, rise)
    outer = arch_outline(half_width + thickness, spring, rise + thickness)   # same number of points as the inner line
    rows = []
    for d in (0.0, depth):
        rows.append(([bm.verts.new(_place(u, v, d, origin, facing)) for u, v in inner], [bm.verts.new(_place(u, v, d, origin, facing)) for u, v in outer]))
    (fi, fo), (bi, bo) = rows
    n = len(inner)
    for i in range(n - 1):
        bm.faces.new((fi[i], fi[i + 1], fo[i + 1], fo[i]))      # front
        bm.faces.new((bi[i + 1], bi[i], bo[i], bo[i + 1]))      # back
        bm.faces.new((fi[i + 1], fi[i], bi[i], bi[i + 1]))      # inside of the opening
        bm.faces.new((fo[i], fo[i + 1], bo[i + 1], bo[i]))      # outside
    for a, b, c, d in ((fi[0], fo[0], bo[0], bi[0]), (fo[-1], fi[-1], bi[-1], bo[-1])):
        bm.faces.new((a, b, c, d))                              # feet
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    obj = obj_from_bmesh(name, bm, mat)
    return bevel(obj, bev) if bev > 0 else obj


def leaf_ring(name, count, radius, height, length, width, curl, mat, loc=(0, 0, 0), turn=0.0, steps=6):
    """A ring of leaves standing around a column and curling outward at their tips (capitals, finials)."""
    bm = bmesh.new()
    for k in range(count):
        a = turn + 2 * math.pi * k / count
        out = Vector((math.cos(a), math.sin(a), 0.0))
        side = Vector((-math.sin(a), math.cos(a), 0.0))
        left, right, mid = [], [], []
        for s in range(steps + 1):
            t = s / steps
            lean = curl * t * t                      # how far the leaf has bent outward
            centre = Vector(loc) + out * (radius + length * 0.25 * t + length * 0.75 * lean) + Vector((0, 0, height * (t - 0.35 * lean * t)))
            half = width * 0.5 * math.sin(math.pi * (0.12 + 0.88 * t)) ** 0.8 * (1.0 - 0.15 * t)
            left.append(bm.verts.new(centre - side * half))
            right.append(bm.verts.new(centre + side * half))
            mid.append(bm.verts.new(centre + out * width * 0.10))   # a raised midrib
        for s in range(steps):
            bm.faces.new((left[s], mid[s], mid[s + 1], left[s + 1]))
            bm.faces.new((mid[s], right[s], right[s + 1], mid[s + 1]))
    obj = obj_from_bmesh(name, bm, mat, smooth=True)
    solid = obj.modifiers.new("Solid", "SOLIDIFY")
    solid.thickness = width * 0.12
    solid.offset = -1.0
    return obj


def turn(obj, euler, pivot):
    """Rotate an object about a point of its own (its geometry is built in world space, so its origin is not there)."""
    from mathutils import Euler
    p = Matrix.Translation(Vector(pivot))
    obj.matrix_world = p @ Euler(euler).to_matrix().to_4x4() @ p.inverted() @ obj.matrix_world
    return obj


def finish(name, parts, origin=(0, 0, 0)):
    """Apply modifiers, join every part into one object named `name`, shade it, and return it with a triangle count."""
    bpy.ops.object.select_all(action="DESELECT")
    for obj in parts:
        bpy.context.view_layer.objects.active = obj
        for mod in list(obj.modifiers):
            try:
                bpy.ops.object.modifier_apply(modifier=mod.name)
            except RuntimeError:
                obj.modifiers.remove(mod)
        obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.name = name
    obj.data.name = name
    obj.location = Vector(obj.location) - Vector(origin)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.shade_auto_smooth(angle=math.radians(35)) if hasattr(bpy.ops.object, "shade_auto_smooth") else None
    obj.data.calc_loop_triangles()
    return obj, len(obj.data.loop_triangles)


def export_fbx(obj, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE",
                             use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False)
