"""NAGARA - preview renders of a POI model for the owner's gate (works in headless Blender).

render_views(name, out_dir) lights the scene with a low warm sun and a teal-grey sky, lays a dark ground under the model, stands a
1.8 m figure beside every door or cave mouth for scale, and renders front, three_quarter, top and a door close-up at 1600x900
to <out_dir>/<name>_<view>.png. These are previews only: Unreal assigns the real 4K materials by slot name.
"""
import math
import os

import bpy
from mathutils import Vector

FIGURE_H = 1.8          # m, the hero
RES = (1600, 900)


def _engine(scene):
    for e in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
        try:
            scene.render.engine = e
            return e
        except TypeError:
            continue
    scene.render.engine = "CYCLES"
    return "CYCLES"


def _mat(name, rgb, rough=0.9):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    bsdf.inputs["Base Color"].default_value = (rgb[0], rgb[1], rgb[2], 1.0)
    bsdf.inputs["Roughness"].default_value = rough
    return mat


def _clear_helpers():
    for o in list(bpy.data.objects):
        if o.name.startswith("POIR_"):
            bpy.data.objects.remove(o, do_unlink=True)


def _add(name, data):
    o = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(o)
    return o


def _figure(at):
    import bmesh
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=16, radius1=0.2, radius2=0.17, depth=1.42)
    bmesh.ops.translate(bm, vec=Vector((0, 0, 0.71)), verts=bm.verts)
    head = bmesh.new()
    bmesh.ops.create_uvsphere(head, u_segments=16, v_segments=8, radius=0.12)
    me = bpy.data.meshes.new("POIR_Figure")
    bm.to_mesh(me)
    bm.free()
    o = _add("POIR_Figure", me)
    o.location = at
    me.materials.append(_mat("POIR_FigureMat", (0.62, 0.6, 0.56), 0.6))
    hm = bpy.data.meshes.new("POIR_Head")
    head.to_mesh(hm)
    head.free()
    h = _add("POIR_Head", hm)
    h.location = Vector(at) + Vector((0, 0, FIGURE_H - 0.13))
    hm.materials.append(_mat("POIR_FigureMat", (0.62, 0.6, 0.56), 0.6))


def _look(cam, eye, target):
    cam.location = eye
    cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()


def render_views(name, out_dir):
    obj = bpy.data.objects.get(name)
    if obj is None:
        print(f"POI_RENDER {name} FAIL object missing")
        return []
    scene = bpy.context.scene
    engine = _engine(scene)
    if hasattr(scene, "eevee") and hasattr(scene.eevee, "taa_render_samples"):
        scene.eevee.taa_render_samples = 48
    if engine == "CYCLES":
        scene.cycles.samples = 48
    scene.render.resolution_x, scene.render.resolution_y = RES
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    _clear_helpers()

    world = bpy.data.worlds.get("POIR_World") or bpy.data.worlds.new("POIR_World")
    world.use_nodes = True
    bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs["Color"].default_value = (0.30, 0.40, 0.42, 1.0)
    bg.inputs["Strength"].default_value = 0.5
    rig = bool(obj.get("poi_shrine_rig"))
    if rig:        # overcast cool-grey sky, low cool rim sun from behind-left, cyan glow lights (skeleton shrine)
        bg.inputs["Color"].default_value = (0.36, 0.40, 0.42, 1.0)
        bg.inputs["Strength"].default_value = 1.1
    scene.world = world

    sun_data = bpy.data.lights.get("POIR_Sun") or bpy.data.lights.new("POIR_Sun", "SUN")
    sun_data.energy = 5.0
    sun_data.color = (1.0, 0.88, 0.72)
    sun_data.angle = math.radians(1.5)
    sun = _add("POIR_Sun", sun_data)
    sun.rotation_euler = (math.radians(62), 0.0, math.radians(-60))   # low sun from the front-left (-X, -Y)
    if rig:
        sun_data.energy, sun_data.color = 2.2, (0.78, 0.88, 1.0)
        sun.rotation_euler = (math.radians(78), 0.0, math.radians(-125))   # low rim from behind-left

    lights = obj.get("poi_preview_lights")
    for label in (lights.keys() if lights else []):
        lx, ly, lz, watts = list(lights[label])        # preview only: interiors lit as torches would light them in the game
        ld = bpy.data.lights.get("POIR_L_" + label) or bpy.data.lights.new("POIR_L_" + label, "POINT")
        ld.energy = watts
        ld.color = (0.42, 0.9, 0.92) if rig else (1.0, 0.78, 0.5)
        ld.shadow_soft_size = 0.5
        lo = _add("POIR_L_" + label, ld)
        lo.location = (lx, ly, lz)

    pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
    mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    centre = (mn + mx) * 0.5
    radius = (mx - mn).length * 0.5

    gm = bpy.data.meshes.new("POIR_Ground")
    s = max(200.0, radius * 8)
    profile = [list(p) for p in obj.get("poi_preview_ground", [])]
    if profile:
        # preview only: the land the model will stand on in the game, as an (x, z) profile run across Y
        verts, faces = [], []
        for x, z in profile:
            verts += [(x, centre.y - s, z), (x, centre.y + s, z)]
        for i in range(len(profile) - 1):
            faces.append((2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1))
        gm.from_pydata(verts, [], faces)
        ground = _add("POIR_Ground", gm)
    else:
        gm.from_pydata([(-s, -s, 0), (s, -s, 0), (s, s, 0), (-s, s, 0)], [], [(0, 1, 2, 3)])
        ground = _add("POIR_Ground", gm)
        ground.location = (centre.x, centre.y, mn.z - 0.02)
    gm.materials.append(_mat("POIR_GroundMat", (0.06, 0.07, 0.045), 1.0))

    doors = [list(d) for d in obj.get("poi_doors", [])]
    mouth = list(obj.get("poi_mouth", []))
    spots = [(d[0], d[1], d[2], d[4], d[5]) for d in doors] + ([(mouth[0], mouth[1], mouth[2], mouth[4], mouth[5])] if mouth else [])
    for x, y, z, h, depth in spots:
        _figure((x - 2.2, y + 0.9, z))
    for p in obj.get("poi_preview_figures", []):       # extra 1.8 m figures for scale (e.g. in the temple's boss hall)
        _figure(tuple(p))

    cam_data = bpy.data.cameras.get("POIR_Cam") or bpy.data.cameras.new("POIR_Cam")
    cam_data.lens = 32
    cam_data.clip_end = 2000
    cam = _add("POIR_Cam", cam_data)
    scene.camera = cam
    vfov = 2 * math.atan((36.0 * RES[1] / RES[0]) / 2 / cam_data.lens)
    dist = radius / math.sin(vfov / 2) * 1.0
    views = [("front", Vector((-1.0, -0.22, 0.30))), ("three_quarter", Vector((-0.75, -0.85, 0.55))), ("top", Vector((-0.35, -0.25, 1.0)))]
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    for label, direction in views:
        _look(cam, centre + direction.normalized() * dist, centre)
        paths.append(_render(scene, out_dir, name, label))
    if obj.get("poi_turnaround"):
        # orthographic front / side / back / top-down like a turnaround sheet (entrance -X: side view has the stairs on the left,
        # top view has the entrance at the bottom)
        scene.render.resolution_x, scene.render.resolution_y = 1000, 1000
        cam_data.type = "ORTHO"
        cam_data.ortho_scale = max(mx.z - mn.z, mx.y - mn.y, mx.x - mn.x) * 1.12
        far = 300.0
        for label, d, extent in (("turn_front", Vector((-1, 0, 0)), None), ("turn_side", Vector((0, -1, 0)), None),
                                 ("turn_back", Vector((1, 0, 0)), None)):
            _look(cam, centre + d * far, centre)
            paths.append(_render(scene, out_dir, name, label))
        cam.location = Vector((centre.x, centre.y, centre.z + far))
        cam.rotation_euler = (0.0, 0.0, -math.pi / 2)
        paths.append(_render(scene, out_dir, name, "turn_top"))
        cam_data.type = "PERSP"
        scene.render.resolution_x, scene.render.resolution_y = RES
    if spots:
        x, y, z, h, depth = spots[0]
        cam_data.lens = 26
        dc = list(obj.get("poi_door_cam", []))
        if len(dc) == 6:
            _look(cam, Vector(dc[:3]), Vector(dc[3:]))
        else:
            _look(cam, Vector((x - 10.0, y - 4.0, z + 2.2)), Vector((x + depth * 0.5, y, z + h * 0.45)))
        paths.append(_render(scene, out_dir, name, "door"))
        cam_data.lens = 32
    extra = obj.get("poi_extra_cams")
    for label in (extra.keys() if extra else []):
        ex, ey, ez, tx, ty, tz = list(extra[label])
        cam_data.lens = 24
        _look(cam, Vector((ex, ey, ez)), Vector((tx, ty, tz)))
        paths.append(_render(scene, out_dir, name, str(label)))
    _clear_helpers()
    return paths


def _render(scene, out_dir, name, label):
    path = os.path.join(out_dir, f"{name}_{label}.png")
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return path
