"""
build_humanoids.py - Blender blockout generator for Robot vs Zombie characters.

Creates stylized toy humanoids with a UE5-Mannequin-compatible skeleton
(root, pelvis, spine_01..03, neck_01, head, clavicle/upperarm/lowerarm/hand,
thigh/calf/foot/ball for _l and _r), rigid-bound so each part follows its bone.

Run inside Blender (Scripting tab -> Open -> Run), or headless:
    blender --background --python build_humanoids.py -- --export //export/

Edit CHARACTERS below to add or change characters.
Target: Blender 3.6 / 4.x.
"""

import bpy
import os
import sys
from mathutils import Vector

# --------------------------------------------------------------------------
# Character definitions (heights in meters; Blender units = meters)
# --------------------------------------------------------------------------
CHARACTERS = {
    "SK_Bolt": dict(
        kind="robot", height=1.40, head=0.44, chest_w=0.46, hip_w=0.36,
        limb_r=0.075, arm_scale=1.0, quirk="bent_antenna",
        colors=dict(body="#2F7BFF", trim="#F4F6FA", joint="#FFB21E",
                    face="#14182B", eyes="#7DF9FF"),
    ),
    "SK_Sunny": dict(
        kind="robot", height=1.36, head=0.46, chest_w=0.54, hip_w=0.42,
        limb_r=0.085, arm_scale=0.95, quirk="dented_visor",
        colors=dict(body="#FFB21E", trim="#F4F6FA", joint="#2F7BFF",
                    face="#14182B", eyes="#B8FF6A"),
    ),
    "SK_ZombieShambler": dict(
        kind="zombie", height=1.40, head=0.42, chest_w=0.44, hip_w=0.36,
        limb_r=0.07, arm_scale=1.1, quirk="uneven_eyes",
        colors=dict(body="#7FA65A", trim="#7B4FC9", joint="#5E7F42",
                    face="#2A1E2E", eyes="#FFF3B0"),
    ),
    "SK_ZombieRunner": dict(
        kind="zombie", height=1.50, head=0.40, chest_w=0.34, hip_w=0.28,
        limb_r=0.055, arm_scale=1.2, quirk="uneven_eyes",
        colors=dict(body="#7FA65A", trim="#7B4FC9", joint="#5E7F42",
                    face="#2A1E2E", eyes="#FFF3B0"),
    ),
    "SK_ZombieBrute": dict(
        kind="zombie", height=1.85, head=0.44, chest_w=0.80, hip_w=0.50,
        limb_r=0.12, arm_scale=1.35, quirk="uneven_eyes",
        colors=dict(body="#7FA65A", trim="#7B4FC9", joint="#5E7F42",
                    face="#2A1E2E", eyes="#FFF3B0"),
    ),
}

SPACING = 2.0  # meters between characters in the viewport


# --------------------------------------------------------------------------
# Helpers
# --------------------------------------------------------------------------
def srgb_to_linear(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def hex_rgba(h):
    h = h.lstrip("#")
    return tuple(srgb_to_linear(int(h[i:i + 2], 16) / 255) for i in (0, 2, 4)) + (1.0,)


_materials = {}


def material(name, hex_color, emissive=False, roughness=0.35):
    key = (name, hex_color, emissive)
    if key in _materials:
        return _materials[key]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    rgba = hex_rgba(hex_color)
    bsdf.inputs["Base Color"].default_value = rgba
    bsdf.inputs["Roughness"].default_value = roughness
    mat.diffuse_color = rgba  # viewport solid-mode color
    if emissive:
        sock = bsdf.inputs.get("Emission Color") or bsdf.inputs.get("Emission")
        sock.default_value = rgba
        if "Emission Strength" in bsdf.inputs:
            bsdf.inputs["Emission Strength"].default_value = 3.0
    _materials[key] = mat
    return mat


def _finish(obj, bone, mat, bevel=0.0, smooth=True):
    """Apply transforms, optional bevel, assign material and bone vertex group."""
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    if bevel > 0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        bpy.ops.object.modifier_apply(modifier=mod.name)
    if smooth:
        bpy.ops.object.shade_smooth()
    obj.data.materials.append(mat)
    vg = obj.vertex_groups.new(name=bone)
    vg.add(list(range(len(obj.data.vertices))), 1.0, "REPLACE")
    return obj


def box(loc, size, bone, mat, bevel=0.03):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    obj = bpy.context.active_object
    obj.scale = size
    return _finish(obj, bone, mat, bevel=bevel)


def ball(loc, radius, bone, mat, scale=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=radius, location=loc, segments=16, ring_count=10)
    obj = bpy.context.active_object
    obj.scale = scale
    return _finish(obj, bone, mat)


def limb(a, b, radius, bone, mat):
    a, b = Vector(a), Vector(b)
    d = b - a
    bpy.ops.mesh.primitive_cylinder_add(radius=radius, depth=d.length, location=(a + b) / 2, vertices=12)
    obj = bpy.context.active_object
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = d.to_track_quat("Z", "Y")
    return _finish(obj, bone, mat)


# --------------------------------------------------------------------------
# Skeleton layout (character faces -Y, left side = +X, feet at z=0)
# --------------------------------------------------------------------------
def joints(c):
    H, hd = c["height"], c["head"]
    neck_top = H - hd
    chest_top = neck_top - 0.05
    pelvis = (H - hd) * 0.52
    s = c["arm_scale"]
    j = {}
    j["root"] = ((0, 0, 0), (0, 0, 0.12))
    j["pelvis"] = ((0, 0, pelvis), (0, 0, pelvis + 0.06))
    span = chest_top - (pelvis + 0.06)
    p = [pelvis + 0.06 + span * t for t in (0, 1 / 3, 2 / 3, 1)]
    j["spine_01"] = ((0, 0, p[0]), (0, 0, p[1]))
    j["spine_02"] = ((0, 0, p[1]), (0, 0, p[2]))
    j["spine_03"] = ((0, 0, p[2]), (0, 0, p[3]))
    j["neck_01"] = ((0, 0, chest_top), (0, 0, neck_top))
    j["head"] = ((0, 0, neck_top), (0, 0, H))
    sh_z = chest_top - 0.06
    sx = c["chest_w"] / 2 + 0.02
    ua, la, hl = 0.20 * s * H / 1.4, 0.18 * s * H / 1.4, 0.08 * s
    knee, ankle = pelvis * 0.50, 0.07
    tx = c["hip_w"] / 2 - 0.05
    for side, m in (("l", 1), ("r", -1)):
        j[f"clavicle_{side}"] = ((m * 0.04, 0, sh_z), (m * sx, 0, sh_z))
        j[f"upperarm_{side}"] = ((m * sx, 0, sh_z), (m * (sx + ua), 0, sh_z))
        j[f"lowerarm_{side}"] = ((m * (sx + ua), 0, sh_z), (m * (sx + ua + la), 0, sh_z))
        j[f"hand_{side}"] = ((m * (sx + ua + la), 0, sh_z), (m * (sx + ua + la + hl), 0, sh_z))
        j[f"thigh_{side}"] = ((m * tx, 0, pelvis), (m * tx, 0, knee))
        j[f"calf_{side}"] = ((m * tx, 0, knee), (m * tx, 0, ankle))
        j[f"foot_{side}"] = ((m * tx, 0, ankle), (m * tx, -0.09, 0.03))
        j[f"ball_{side}"] = ((m * tx, -0.09, 0.03), (m * tx, -0.16, 0.03))
    return j


PARENTS = {
    "pelvis": "root", "spine_01": "pelvis", "spine_02": "spine_01", "spine_03": "spine_02",
    "neck_01": "spine_03", "head": "neck_01",
}
for _s in ("l", "r"):
    PARENTS.update({
        f"clavicle_{_s}": "spine_03", f"upperarm_{_s}": f"clavicle_{_s}",
        f"lowerarm_{_s}": f"upperarm_{_s}", f"hand_{_s}": f"lowerarm_{_s}",
        f"thigh_{_s}": "pelvis", f"calf_{_s}": f"thigh_{_s}",
        f"foot_{_s}": f"calf_{_s}", f"ball_{_s}": f"foot_{_s}",
    })


def build_armature(name, j):
    data = bpy.data.armatures.new(name + "_Rig")
    arm = bpy.data.objects.new("Armature_" + name, data)
    bpy.context.scene.collection.objects.link(arm)
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    for bone, (h, t) in j.items():
        eb = data.edit_bones.new(bone)
        eb.head, eb.tail = h, t
    for bone, parent in PARENTS.items():
        data.edit_bones[bone].parent = data.edit_bones[parent]
        data.edit_bones[bone].use_connect = False
    bpy.ops.object.mode_set(mode="OBJECT")
    return arm


# --------------------------------------------------------------------------
# Body parts
# --------------------------------------------------------------------------
def build_body(name, c, j):
    col = c["colors"]
    is_robot = c["kind"] == "robot"
    M = lambda k, **kw: material(f"M_{name[3:]}_{k}", col[k], **kw)
    body, trim, joint, face = M("body"), M("trim"), M("joint"), M("face", roughness=0.2)
    eyes = M("eyes", emissive=is_robot)
    r = c["limb_r"]
    hd = c["head"]
    parts = []

    pz = j["pelvis"][0][2]
    chest_top = j["neck_01"][0][2]
    belly_top = j["spine_02"][0][2]

    # Torso: pelvis, belly, chest
    parts.append(box((0, 0, pz), (c["hip_w"], 0.26, 0.16), "pelvis", body if is_robot else trim))
    parts.append(box((0, 0, (pz + belly_top) / 2 + 0.04), (c["hip_w"] * 0.95, 0.26, belly_top - pz),
                     "spine_01", trim, bevel=0.05))
    chest_h = chest_top - belly_top + 0.02
    parts.append(box((0, 0, belly_top + chest_h / 2), (c["chest_w"], 0.30, chest_h),
                     "spine_03", body if is_robot else trim, bevel=0.06))
    # Neck
    parts.append(limb(j["neck_01"][0], j["neck_01"][1], r * 0.9, "neck_01", joint))

    # Head
    neck_top = j["head"][0][2]
    hc = (0, 0, neck_top + hd / 2)
    if is_robot:
        parts.append(box(hc, (hd * 1.05, hd * 0.9, hd), "head", body, bevel=0.08))
        vis_w = hd * 0.85
        visor_tilt = 0.02 if c["quirk"] == "dented_visor" else 0.0
        parts.append(box((visor_tilt, -hd * 0.45, hc[2] + 0.01), (vis_w, 0.04, hd * 0.55), "head", face, bevel=0.015))
        for m in (1, -1):
            parts.append(ball((m * hd * 0.18, -hd * 0.48, hc[2] + 0.03), hd * 0.09, "head", eyes,
                              scale=(1, 0.4, 1.3)))
        # Antenna (bent on Bolt for a hand-made, asymmetric silhouette)
        a0 = Vector((hd * 0.2, 0, neck_top + hd))
        a1 = a0 + Vector((0.0, 0.0, 0.12))
        a2 = a1 + (Vector((0.07, 0.02, 0.05)) if c["quirk"] == "bent_antenna" else Vector((0, 0, 0.06)))
        parts.append(limb(a0, a1, 0.012, "head", joint))
        parts.append(limb(a1, a2, 0.012, "head", joint))
        parts.append(ball(a2, 0.03, "head", eyes))
    else:
        parts.append(ball(hc, hd * 0.55, "head", body, scale=(1.0, 0.92, 0.95)))
        # Uneven eyes = instant personality
        parts.append(ball((hd * 0.17, -hd * 0.45, hc[2] + 0.04), hd * 0.11, "head", eyes))
        parts.append(ball((-hd * 0.19, -hd * 0.46, hc[2] + 0.02), hd * 0.075, "head", eyes))
        # Slack jaw / mouth
        parts.append(box((0.02, -hd * 0.47, hc[2] - hd * 0.18), (hd * 0.38, 0.05, hd * 0.12), "head", face, bevel=0.02))

    # Limbs
    for s in ("l", "r"):
        for b in ("upperarm", "lowerarm"):
            h, t = j[f"{b}_{s}"]
            parts.append(limb(h, t, r * (1.0 if b == "upperarm" else 0.9), f"{b}_{s}", body))
        parts.append(ball(j[f"upperarm_{s}"][0], r * 1.35, f"upperarm_{s}", joint))   # shoulder
        parts.append(ball(j[f"lowerarm_{s}"][0], r * 1.1, f"lowerarm_{s}", joint))    # elbow
        parts.append(ball(j[f"hand_{s}"][1], r * 1.5, f"hand_{s}", trim if is_robot else body))  # mitten hand
        for b in ("thigh", "calf"):
            h, t = j[f"{b}_{s}"]
            parts.append(limb(h, t, r * (1.15 if b == "thigh" else 1.0), f"{b}_{s}", body if is_robot else trim))
        parts.append(ball(j[f"calf_{s}"][0], r * 1.2, f"calf_{s}", joint))            # knee
        fh = Vector(j[f"foot_{s}"][0])
        parts.append(box((fh.x, -0.05, 0.05), (r * 2.4, 0.26, 0.10), "foot_" + s,
                         trim if is_robot else face, bevel=0.03))

    # Join into one mesh
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    mesh = bpy.context.active_object
    mesh.name = name
    mesh.data.name = name + "_Mesh"
    return mesh


def build_character(name, c, offset_x):
    j = joints(c)
    arm = build_armature(name, j)
    mesh = build_body(name, c, j)
    mesh.parent = arm
    mod = mesh.modifiers.new("Armature", "ARMATURE")
    mod.object = arm
    arm.location.x = offset_x
    return arm, mesh


# --------------------------------------------------------------------------
# FBX export with UE5 settings (armature temporarily renamed to "Armature")
# --------------------------------------------------------------------------
def export_ue(arm, mesh, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    old_name, old_loc = arm.name, arm.location.copy()
    arm.location = (0, 0, 0)
    arm.name = "Armature"
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    mesh.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(out_dir, mesh.name + ".fbx"),
        use_selection=True, object_types={"ARMATURE", "MESH"},
        apply_scale_options="FBX_SCALE_ALL", axis_forward="-Y", axis_up="Z",
        mesh_smooth_type="FACE", use_tspace=True, add_leaf_bones=False,
        primary_bone_axis="Y", secondary_bone_axis="X", bake_anim=False,
    )
    arm.name, arm.location = old_name, old_loc


def run(only=None, export_dir=None):
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0
    built = []
    for i, (name, c) in enumerate(CHARACTERS.items()):
        if only and name not in only:
            continue
        built.append(build_character(name, c, i * SPACING))
        print(f"[build_humanoids] built {name}")
    if export_dir:
        for arm, mesh in built:
            export_ue(arm, mesh, export_dir)
            print(f"[build_humanoids] exported {mesh.name}.fbx -> {export_dir}")
    return built


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    export_dir = bpy.path.abspath(argv[argv.index("--export") + 1]) if "--export" in argv else None
    only = argv[argv.index("--only") + 1].split(",") if "--only" in argv else None
    run(only, export_dir)


if __name__ == "__main__":
    main()
