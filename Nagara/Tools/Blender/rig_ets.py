"""NAGARA - rig the Meshy hero "Emerald Thorn Sovereign" (PLACEHOLDER name, Meshy's) on the Eternal Warrior's skeleton
(2026-11-30, owner: "use this for the main character").
Run:  blender -b <EW stage2_v4_skirtfix.blend> -P rig_ets.py -- <meshy fbx> <out dir>
The Eternal Warrior's file is only read: the result is saved as a NEW file in <out dir>.

Why the same skeleton: the game code (foot lock, cast poses, cloth) and every animation use the Eternal Warrior's bone
names. In Unreal the new mesh is imported onto EW_Hero_Body_Skeleton; animations apply each bone's local rotation, and
"Skeleton" translation mode gives each mesh its own bone lengths (checked in the engine source 2026-11-30). For that
the new bones must keep the Eternal Warrior's axis convention: each bone is re-aimed by the smallest rotation from its
old direction to the new one, which carries its roll along.

Steps: copy EW_Rig, import the Meshy mesh (T-pose, faces -Y) and stand it on the ground, fit every joint to landmarks
measured on the mesh, start the cloth chains at the belt (this hero has no shoulder cape), automatic weights, keep
cloth-bone weights on cloth only, render a test pose, export FBX with the Eternal Warrior's export settings."""
import json
import math
import os
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
MESH_FBX, OUT = argv[0], argv[1]
os.makedirs(os.path.join(OUT, "export"), exist_ok=True)
os.makedirs(os.path.join(OUT, "preview"), exist_ok=True)
REPORT = {}


def log(m):
    print("RIG: " + str(m))


# ---------------------------------------------------------------- the template rig, alone in a new scene
ew = bpy.data.objects["EW_Rig"]
log("template EW_Rig: %d bones, world %s" % (len(ew.data.bones), [round(v, 3) for v in ew.matrix_world.translation]))
for o in list(bpy.data.objects):
    if o is not ew:
        bpy.data.objects.remove(o, do_unlink=True)
rig = ew
rig.data = ew.data.copy()   # the new file's own armature data (the EW file on disk is never saved)
rig.data.name = "ETS_RigData"
rig.animation_data_clear()
for pb in rig.pose.bones:
    pb.matrix_basis.identity()
inv = rig.matrix_world.inverted()

# ---------------------------------------------------------------- the Meshy mesh, standing on the ground
bpy.ops.import_scene.fbx(filepath=MESH_FBX)
body = next(o for o in bpy.context.selected_objects if o.type == "MESH")
body.name = "ETS_Body"
body.data.name = "ETS_BodyMesh"
bpy.context.view_layer.objects.active = body
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
zs = [v.co.z for v in body.data.vertices]
lift = -min(zs)
# the game's combat (reach, hit windows, capsule) and locomotion were tuned for the Eternal Warrior (about 1.74 m); at
# Meshy's 1.90 m his rising slash passed 15-19 cm over the target (2026-11-30). Scale him to TARGET_HEIGHT.
TARGET_HEIGHT = 1.76
k = TARGET_HEIGHT / (max(zs) - min(zs))
for v in body.data.vertices:
    v.co.z += lift
    v.co *= k
log("scaled to %.2f m (x%.3f)" % (TARGET_HEIGHT, k))
V = [inv @ (body.matrix_world @ v.co) for v in body.data.vertices]   # rig space
H = max(v.z for v in V)
log("mesh: %d verts, height %.3f m (lifted %.3f)" % (len(V), H, lift))


def median(a):
    a = sorted(a)
    return a[len(a) // 2] if a else 0.0


def band(z0, dz, pred=lambda v: True):
    return [v for v in V if abs(v.z - z0) < dz and pred(v)]


# ---------------------------------------------------------------- landmarks (T-pose, facing -Y, character's left = +X)
arm_l = [v for v in V if 0.40 < v.x < 0.60]
arm_r = [v for v in V if -0.60 < v.x < -0.40]
z_arm = median([v.z for v in arm_l + arm_r])
y_arm = median([v.y for v in arm_l + arm_r])
tip_l = max(v.x for v in V)
tip_r = min(v.x for v in V)
hand_len = 0.105 * H
sh_x = 0.118 * H
wrist_l, wrist_r = tip_l - hand_len, tip_r + hand_len
elbow_l, elbow_r = (sh_x + wrist_l) / 2, (-sh_x + wrist_r) / 2
low = [v for v in V if v.z < 0.06 * H]
foot_x_l = median([v.x for v in low if v.x > 0])
foot_x_r = median([v.x for v in low if v.x < 0])
toe_l = min(v.y for v in low if v.x > 0)
toe_r = min(v.y for v in low if v.x < 0)
ank_y_l = median([v.y for v in band(0.075 * H, 0.02 * H, lambda v: v.x > 0)])
ank_y_r = median([v.y for v in band(0.075 * H, 0.02 * H, lambda v: v.x < 0)])
REPORT["landmarks"] = dict(H=H, z_arm=z_arm, y_arm=y_arm, tip_l=tip_l, tip_r=tip_r, wrist_l=wrist_l, elbow_l=elbow_l,
                           foot_x_l=foot_x_l, foot_x_r=foot_x_r, toe_l=toe_l, ank_y_l=ank_y_l)
log("arms at z %.3f y %.3f, tips %.3f / %.3f, feet x %.3f / %.3f, toes y %.3f / %.3f" % (z_arm, y_arm, tip_l, tip_r, foot_x_l, foot_x_r, toe_l, toe_r))


def torso_y(z):
    """the body's depth centre at height z (torso only)"""
    pts = band(z, 0.02 * H, lambda v: abs(v.x) < 0.14)
    # midway between the front and the back (a median was pulled forward ~15 cm by the belt and chest plates)
    return (min(v.y for v in pts) + max(v.y for v in pts)) / 2 if pts else 0.0


def back_y(z, x):
    pts = band(z, 0.03 * H, lambda v: abs(v.x - x) < 0.06)
    return max(v.y for v in pts) if pts else 0.15


def front_y(z, x):
    pts = band(z, 0.03 * H, lambda v: abs(v.x - x) < 0.06)
    return min(v.y for v in pts) if pts else -0.15


# joint heights as fractions of the height (the Eternal Warrior's proportions), arms and feet measured above
pelvis_z = 0.500 * H
J = {}
# root is NOT refitted: its axes must stay the Eternal Warrior's, or every animation's root rotation turns the body
J["pelvis"] = (Vector((0, torso_y(pelvis_z), pelvis_z)), None)
J["spine_01"] = (Vector((0, torso_y(0.569 * H), 0.569 * H)), None)
J["spine_02"] = (Vector((0, torso_y(0.650 * H), 0.650 * H)), None)
J["spine_03"] = (Vector((0, torso_y(0.725 * H), 0.725 * H)), None)
neck_z = max(0.805 * H, z_arm + 0.03 * H)
J["neck_01"] = (Vector((0, torso_y(neck_z), neck_z)), None)
J["head"] = (Vector((0, torso_y(0.865 * H), 0.865 * H)), Vector((0, torso_y(0.865 * H), H)))
for s, sx, el, wr, tip in (("l", 1, elbow_l, wrist_l, tip_l), ("r", -1, elbow_r, wrist_r, tip_r)):
    J["clavicle_" + s] = (Vector((sx * 0.025 * H, y_arm, z_arm)), None)
    J["upperarm_" + s] = (Vector((sx * sh_x, y_arm, z_arm)), None)
    J["lowerarm_" + s] = (Vector((el, y_arm + 0.005, z_arm)), None)
    J["hand_" + s] = (Vector((wr, y_arm, z_arm)), Vector((tip - sx * 0.02, y_arm, z_arm)))
for s, fx, toe, ank in (("l", foot_x_l, toe_l, ank_y_l), ("r", foot_x_r, toe_r, ank_y_r)):
    # hips at a normal width (the Eternal Warrior's 0.0575 H); the wide T-pose stance is in the leg angle
    hip_x = (1 if fx > 0 else -1) * 0.0575 * H
    J["thigh_" + s] = (Vector((hip_x, torso_y(pelvis_z), pelvis_z)), None)
    knee_t = (pelvis_z - 0.254 * H) / (pelvis_z - 0.052 * H)
    J["calf_" + s] = (Vector((hip_x + (fx - hip_x) * knee_t, torso_y(pelvis_z) - 0.01, 0.254 * H)), None)
    J["foot_" + s] = (Vector((fx, ank, 0.052 * H)), None)
    ball_y = ank + 0.62 * (toe - ank)
    J["ball_" + s] = (Vector((fx, ball_y, 0.008 * H)), Vector((fx, toe + 0.01, 0.008 * H)))
# cloth: this hero's tabard hangs from the belt (front panel and back panels); no shoulder cape
belt_z = 0.585 * H
hem_z = 0.15 * H
for chain, x in (("cape_c", 0.0), ("cape_l", 0.13), ("cape_r", -0.13)):
    for i in range(5):
        z = belt_z - (belt_z - hem_z) * i / 5.0
        J["%s_%02d" % (chain, i + 1)] = (Vector((x, back_y(z, x) - 0.03, z)), None)
    J["%s_05" % chain] = (J["%s_05" % chain][0], Vector((x, back_y(hem_z, x) - 0.03, hem_z - 0.04)))
for i in range(3):
    z = belt_z - 0.02 - (belt_z - 0.02 - hem_z) * i / 3.0
    J["skirt_f_%02d" % (i + 1)] = (Vector((0.0, front_y(z, 0.0) + 0.03, z)), None)
J["skirt_f_03"] = (J["skirt_f_03"][0], Vector((0.0, front_y(hem_z, 0.0) + 0.03, hem_z - 0.04)))

# ---------------------------------------------------------------- refit the bones (heads, tails, roll carried over)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="EDIT")
eb = rig.data.edit_bones
old = {b.name: (b.head.copy(), b.tail.copy(), b.z_axis.copy()) for b in eb}
old_mat = {b.name: b.matrix.copy() for b in eb}
missing = [n for n in old if n not in J]
log("bones not refitted (kept relative to their parent): %s" % missing)
children = {}
for b in eb:
    if b.parent:
        children.setdefault(b.parent.name, []).append(b.name)
for name, (head, tail) in J.items():
    if name not in eb:
        log("template has no bone %s" % name)
        continue
    b = eb[name]
    b.use_connect = False
    b.head = head
    if tail is None:
        # chain bones end where their first refitted child begins
        kids = [k for k in children.get(name, []) if k in J]   # the chain's next bone (clavicle -> upperarm, cape_c_01 -> 02)
        if name == "spine_03":
            kids = ["neck_01"]
        if name == "pelvis":
            kids = ["spine_01"]
        tail = J[kids[0]][0] if kids else head + (old[name][1] - old[name][0])
    b.tail = tail
for name, (h, t, z) in old.items():
    if name not in J:
        continue
    b = eb[name]
    q = (t - h).normalized().rotation_difference((b.tail - b.head).normalized())
    b.align_roll(q @ z)
# helper bones that were not refitted (sockets such as weapon_r) keep their place relative to their parent: the parent's
# whole change (turn and move, e.g. the A-pose hand to the T-pose hand) is applied to them
for name in missing:
    b = eb[name]
    if b.parent and b.parent.name in old_mat:
        M = b.parent.matrix @ old_mat[b.parent.name].inverted()
        h0, t0, z0 = old[name]
        b.head = M @ h0
        b.tail = M @ t0
        b.align_roll(M.to_3x3() @ z0)
        log("helper %s follows %s" % (name, b.parent.name))
bpy.ops.object.mode_set(mode="OBJECT")

# the Eternal Warrior's mesh in Unreal has bone offsets in centimetres under an unscaled armature node: store the bones
# x100 under a 0.01 object scale so this export matches (2026-11-30: metres under a x100 node shrank the body 100 times
# once "Skeleton" translation mode took the bone offsets from this mesh)
log("rig object scale before: %s" % (tuple(rig.scale),))
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="EDIT")
for b in rig.data.edit_bones:
    z = b.z_axis.copy()
    b.head = b.head * 100.0
    b.tail = b.tail * 100.0
    b.align_roll(z)
bpy.ops.object.mode_set(mode="OBJECT")
rig.scale = (0.01, 0.01, 0.01)
bpy.context.view_layer.update()
log("bones stored x100 under a 0.01 object scale; pelvis head (data) %s" % (tuple(round(v, 2) for v in rig.data.bones["pelvis"].head_local),))

# ---------------------------------------------------------------- weights
bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
groups = {g.index: g.name for g in body.vertex_groups}
empty = [v.index for v in body.data.vertices if not v.groups]
log("automatic weights: %d groups, %d vertices without any weight" % (len(groups), len(empty)))
REPORT["unweighted_vertices"] = len(empty)

cloth = [i for i, n in groups.items() if n.startswith(("cape_", "skirt_"))]
legs = [i for i, n in groups.items() if n in ("thigh_l", "thigh_r", "calf_l", "calf_r", "pelvis", "foot_l", "foot_r")]
torso = [i for i, n in groups.items() if n in ("spine_01", "spine_02", "spine_03", "pelvis")]


def seg_dist(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, (p - a).dot(ab) / max(ab.length_squared, 1e-9)))
    return (a + ab * t - p).length


leg_segs = [(J["thigh_l"][0], J["calf_l"][0]), (J["calf_l"][0], J["foot_l"][0]), (J["thigh_r"][0], J["calf_r"][0]), (J["calf_r"][0], J["foot_r"][0])]
moved_in, moved_out = 0, 0
for v in body.data.vertices:
    w = {g.group: g.weight for g in v.groups}
    p = V[v.index]
    cw = sum(w.get(i, 0.0) for i in cloth)
    near_leg = min(seg_dist(p, a, b) for a, b in leg_segs) < 0.095
    above_belt = p.z > belt_z + 0.02
    if cw > 0.0 and (near_leg or above_belt):
        # leg or torso armour must not ride the cloth: give its cloth weight back to the body bones
        keep = [i for i in w if i not in cloth]
        tot = sum(w[i] for i in keep)
        for i in cloth:
            if i in w:
                body.vertex_groups[groups[i]].remove([v.index])
        if tot > 1e-4:
            for i in keep:
                body.vertex_groups[groups[i]].add([v.index], w[i] / tot, "REPLACE")
        else:
            body.vertex_groups["pelvis" if not above_belt else "spine_01"].add([v.index], 1.0, "REPLACE")
        moved_out += 1
    elif cw >= 0.3:
        # cloth that also follows the legs: cap the leg share (the Eternal Warrior's skirt fix, LEG_CAP 0.2)
        lg = sum(w.get(i, 0.0) for i in legs)
        if lg > 0.2:
            for i in legs:
                if i in w:
                    body.vertex_groups[groups[i]].add([v.index], w[i] * 0.2 / lg, "REPLACE")
            freed = lg - 0.2
            for i in cloth:
                if i in w:
                    body.vertex_groups[groups[i]].add([v.index], w[i] + freed * w[i] / cw, "REPLACE")
            moved_in += 1
bpy.context.view_layer.objects.active = body
bpy.ops.object.vertex_group_normalize_all(lock_active=False)
log("cloth weights removed from %d armour vertices, leg share capped on %d cloth vertices" % (moved_out, moved_in))
REPORT["cloth_fix"] = dict(armour_cleared=moved_out, cloth_capped=moved_in)

# ---------------------------------------------------------------- save, test pose render, export
blend = os.path.join(OUT, "stage2_ets_rigged.blend")
bpy.ops.wm.save_as_mainfile(filepath=blend, copy=True)
log("saved " + blend)

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.render.resolution_x, scene.render.resolution_y = 640, 900
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "TEXTURE"
cam_d = bpy.data.cameras.new("cam")
cam_d.type = "ORTHO"
cam_d.ortho_scale = H * 1.15
cam = bpy.data.objects.new("cam", cam_d)
scene.collection.objects.link(cam)
scene.camera = cam


def shoot(tag):
    for name, loc, rot in (("front", Vector((0, -10, H / 2)), (math.radians(90), 0, 0)),
                           ("side", Vector((10, 0, H / 2)), (math.radians(90), 0, math.radians(90)))):
        cam.location = loc
        cam.rotation_euler = rot
        scene.render.filepath = os.path.join(OUT, "preview", "rig_%s_%s.png" % (tag, name))
        bpy.ops.render.render(write_still=True)


shoot("rest")
# a test pose: arms down by the sides, a step, a spine twist and the tabard swung back
pb = rig.pose.bones
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="POSE")
for s, sg in (("l", 1), ("r", -1)):
    pb["upperarm_" + s].rotation_mode = "XYZ"
pose = {"upperarm_l": ("Z", -70), "upperarm_r": ("Z", 70), "lowerarm_l": ("X", 25), "lowerarm_r": ("X", 25),
        "thigh_l": ("X", -30), "calf_l": ("X", 45), "thigh_r": ("X", 15), "spine_02": ("Y", 15),
        "skirt_f_01": ("X", -20), "cape_c_01": ("X", 15)}
for name, (axis, deg) in pose.items():
    if name in pb:
        b = pb[name]
        b.rotation_mode = "XYZ"
        b.rotation_euler["XYZ".index(axis)] = math.radians(deg)
bpy.ops.object.mode_set(mode="OBJECT")
bpy.context.view_layer.update()
shoot("pose")
for b in pb:
    b.matrix_basis.identity()
bpy.context.view_layer.update()

bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active = body
fbx = os.path.join(OUT, "export", "ETS_Hero_Body.fbx")
bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={"ARMATURE", "MESH"}, use_armature_deform_only=False,   # keep weapon_r, weapon_back, crown (the sword sockets)
                        
                         add_leaf_bones=False, bake_anim=False, apply_scale_options="FBX_SCALE_ALL", axis_forward="-Z",
                         axis_up="Y", use_mesh_modifiers=True, mesh_smooth_type="FACE")
log("exported " + fbx)
REPORT["bones"] = {b.name: {"head": list(b.head_local), "tail": list(b.tail_local)} for b in rig.data.bones}
json.dump(REPORT, open(os.path.join(OUT, "rig_report.json"), "w"), indent=1)
log("DONE")
