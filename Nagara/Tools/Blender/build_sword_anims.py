"""
Nagara - Hand-authored / procedural-keyframed greatsword combat animations for Meshy Eternal Warrior.
Operates on D:/AI/Blender/Meshy/EternalWarrior_work/stage3_sword_anims.blend (copy of stage2_v4_skirtfix.blend),
authors 13 actions with 2-bone analytical leg/arm IK, calibrated weapon_r sword alignment, torso follow-through,
head counter-stabilization, and exact root-motion rules matching UE5 export_body_v4.py conventions.
"""

import math
import os
import bpy
from mathutils import Vector, Matrix, Quaternion

BLEND_PATH = r"D:\AI\Blender\Meshy\EternalWarrior_work\stage3_sword_anims.blend"
SWORD_FBX = r"D:\AI\Blender\Meshy\EternalWarrior_work\export_v2\EW_Sword.fbx"
EXPORT_DIR = r"D:\AI\Blender\Meshy\EternalWarrior_work\export_sword_anims"
SHOT_DIR = r"C:\Users\madhu\.gemini\antigravity\brain\5129d9e8-0819-4014-ad43-341431751851\scratch\blender_sword_shots"

FPS = 30
ARMATURE_NAME = "EW_Rig"
FWD_W = Vector((0.0, -1.0, 0.0))
BACK_W = Vector((0.0, 1.0, 0.0))
LEFT_W = Vector((1.0, 0.0, 0.0))
RIGHT_W = Vector((-1.0, 0.0, 0.0))
UP_W = Vector((0.0, 0.0, 1.0))

CX = 0.03
CY = 0.03


def clamp(x, lo, hi):
    return lo if x < lo else (hi if x > hi else x)


def lerp(a, b, t):
    return a + (b - a) * t


def ease_in_out(t):
    t = clamp(t, 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def ease_out_cubic(t):
    t = clamp(t, 0.0, 1.0)
    u = 1.0 - t
    return 1.0 - u * u * u


def ease_in_cubic(t):
    t = clamp(t, 0.0, 1.0)
    return t * t * t


def eval_scalar_keys(keys, f):
    if f <= keys[0][0]:
        return keys[0][1]
    if f >= keys[-1][0]:
        return keys[-1][1]
    for i in range(len(keys) - 1):
        f0, v0, mode = keys[i]
        f1, v1, _ = keys[i + 1]
        if f <= f1:
            t = (f - f0) / max(1e-6, (f1 - f0))
            if mode == "IN":
                t = ease_in_cubic(t)
            elif mode == "OUT":
                t = ease_out_cubic(t)
            elif mode == "SMOOTH":
                t = ease_in_out(t)
            elif mode == "SNAP":
                t = pow(t, 0.42)
            if isinstance(v0, Vector):
                return v0.lerp(v1, t)
            return lerp(v0, v1, t)
    return keys[-1][1]


def rot_axis_angle(axis, deg):
    return Matrix.Rotation(math.radians(deg), 3, axis.normalized())


def swing_arc_dir(az_deg, el_deg):
    """az: 0=fwd(-Y), +90=left(+X), -90=right(-X). el: +90=up(+Z)."""
    az = math.radians(az_deg)
    el = math.radians(el_deg)
    ce = math.cos(el)
    return Vector((math.sin(az) * ce, -math.cos(az) * ce, math.sin(el))).normalized()


def arc_point(center, radius, az_deg, el_deg):
    return center + swing_arc_dir(az_deg, el_deg) * radius


class RigSolver:
    def __init__(self, arm_obj):
        self.arm = arm_obj
        self.rest_mat = {}
        self.rest_rel = {}
        self.parent_map = {}
        self.bone_len = {}
        for b in arm_obj.data.bones:
            self.rest_mat[b.name] = b.matrix_local.copy()
            self.parent_map[b.name] = b.parent.name if b.parent else None
            self.bone_len[b.name] = (b.tail_local - b.head_local).length
        for b in arm_obj.data.bones:
            if b.parent:
                self.rest_rel[b.name] = self.rest_mat[b.parent.name].inverted() @ self.rest_mat[b.name]
            else:
                self.rest_rel[b.name] = self.rest_mat[b.name].copy()
        self.posed = {}
        self.prev_quats = {}

    def reset_frame(self):
        self.posed = {}
        for pb in self.arm.pose.bones:
            pb.rotation_mode = 'QUATERNION'
            pb.location = Vector((0.0, 0.0, 0.0))
            pb.rotation_quaternion = Quaternion((1.0, 0.0, 0.0, 0.0))
            pb.scale = Vector((1.0, 1.0, 1.0))

    def _neutral(self, name):
        p = self.parent_map[name]
        if p is None:
            return self.rest_rel[name]
        return self.get_posed(p) @ self.rest_rel[name]

    def get_posed(self, name):
        if name in self.posed:
            return self.posed[name]
        pb = self.arm.pose.bones[name]
        m = self._neutral(name) @ Matrix.Translation(pb.location) @ pb.rotation_quaternion.to_matrix().to_4x4()
        self.posed[name] = m
        return m

    def set_world_rot_and_loc(self, name, world_rot3, local_pos=None):
        pb = self.arm.pose.bones[name]
        m_neut = self._neutral(name)
        if local_pos is not None:
            pb.location = local_pos
        r_basis = m_neut.to_3x3().inverted() @ world_rot3
        q = r_basis.to_quaternion().normalized()
        if name in self.prev_quats and q.dot(self.prev_quats[name]) < 0.0:
            q = -q
        self.prev_quats[name] = q.copy()
        pb.rotation_mode = 'QUATERNION'
        pb.rotation_quaternion = q
        self.posed[name] = m_neut @ Matrix.Translation(pb.location) @ q.to_matrix().to_4x4()

    def set_world_translation(self, name, world_delta_from_neutral, world_rot3):
        """Translates bone head by `world_delta_from_neutral` relative to its current neutral (parent-driven) head."""
        m_neut = self._neutral(name)
        loc_basis = m_neut.to_3x3().inverted() @ world_delta_from_neutral
        self.set_world_rot_and_loc(name, world_rot3, loc_basis)

    def head_pos(self, name):
        return self.get_posed(name).to_translation()

    def solve_2bone(self, upper_name, lower_name, target_pos, pole_pos, hinge_axis_sign=1.0):
        s = self.head_pos(upper_name)
        l1 = self.bone_len[upper_name]
        l2 = self.bone_len[lower_name]
        v = target_pos - s
        raw_d = v.length
        if raw_d < 1e-4:
            v = Vector((0.0, -0.2, -0.2))
            raw_d = v.length
        max_d = 0.990 * (l1 + l2)
        min_d = max(0.08, abs(l1 - l2) + 0.03)
        d = clamp(raw_d, min_d, max_d)
        u = v.normalized()
        w = s + u * d

        p_vec = (pole_pos - s) - u * (pole_pos - s).dot(u)
        if p_vec.length < 1e-4:
            p_vec = BACK_W - u * BACK_W.dot(u)
            if p_vec.length < 1e-4:
                p_vec = LEFT_W
        p_dir = p_vec.normalized()

        cos_a = clamp((l1 * l1 + d * d - l2 * l2) / (2.0 * l1 * d), -1.0, 1.0)
        sin_a = math.sqrt(max(0.0, 1.0 - cos_a * cos_a))
        e = s + u * (l1 * cos_a) + p_dir * (l1 * sin_a)

        y_up = (e - s).normalized()
        y_lo = (w - e).normalized()
        n_hinge = y_up.cross(y_lo)
        if n_hinge.length < 1e-4:
            n_hinge = p_dir.cross(u)
        n_hinge = (n_hinge.normalized()) * hinge_axis_sign

        def make_mat(x_hint, y_dir):
            y = y_dir.normalized()
            z = x_hint.cross(y)
            if z.length < 1e-5:
                z = UP_W.cross(y)
            z.normalize()
            x = y.cross(z).normalized()
            return Matrix((x, y, z)).transposed()

        self.set_world_rot_and_loc(upper_name, make_mat(n_hinge, y_up))
        self.set_world_rot_and_loc(lower_name, make_mat(n_hinge, y_lo))
        return w, e

    def set_hand_r_sword(self, blade_dir, palm_inward_hint):
        z_ax = -blade_dir.normalized()
        x_proj = palm_inward_hint - z_ax * palm_inward_hint.dot(z_ax)
        if x_proj.length < 1e-4:
            x_proj = LEFT_W - z_ax * LEFT_W.dot(z_ax)
            if x_proj.length < 1e-4:
                x_proj = UP_W - z_ax * UP_W.dot(z_ax)
        x_ax = x_proj.normalized()
        y_ax = z_ax.cross(x_ax).normalized()
        x_ax = y_ax.cross(z_ax).normalized()
        self.set_world_rot_and_loc("hand_r", Matrix((x_ax, y_ax, z_ax)).transposed())
        self.arm.pose.bones["weapon_r"].rotation_quaternion = Quaternion((1, 0, 0, 0))
        self.arm.pose.bones["weapon_r"].location = Vector((0, 0, 0))

    def set_hand_l_aim(self, finger_dir, palm_inward_hint):
        y_ax = finger_dir.normalized()
        x_proj = (-palm_inward_hint) - y_ax * (-palm_inward_hint).dot(y_ax)
        if x_proj.length < 1e-4:
            x_proj = LEFT_W - y_ax * LEFT_W.dot(y_ax)
        x_ax = x_proj.normalized()
        z_ax = x_ax.cross(y_ax).normalized()
        x_ax = y_ax.cross(z_ax).normalized()
        self.set_world_rot_and_loc("hand_l", Matrix((x_ax, y_ax, z_ax)).transposed())


def ensure_body_clearance(grip_pos, torso_pos):
    """Pushes grip horizontally outside chest/pauldron/belt envelope so hands & sword guard never clip mesh."""
    dx = grip_pos.x - torso_pos.x
    dy = grip_pos.y - torso_pos.y
    horiz_d = math.hypot(dx, dy)
    # Torso/hip/skirt clearance cylinder (0.65..1.58 m)
    if 0.65 <= grip_pos.z <= 1.58:
        min_r = 0.29 if grip_pos.z >= 1.10 else 0.31
        if horiz_d < min_r:
            if horiz_d < 1e-4:
                dx, dy, horiz_d = 0.0, -1.0, 1.0
            scale = min_r / horiz_d
            return Vector((torso_pos.x + dx * scale, torso_pos.y + dy * scale, grip_pos.z))
    return grip_pos


def apply_pose(solver, p, frame_idx):
    root_fwd = p.get("root_fwd", 0.0)
    root_side = p.get("root_side", 0.0)
    root_world_delta = LEFT_W * root_side + FWD_W * root_fwd
    solver.set_world_translation("root", root_world_delta, solver.rest_mat["root"].to_3x3())

    # IMPORTANT: pelvis is a child of root, so neutral("pelvis") ALREADY includes root_world_delta!
    # Pass ONLY p_off (the pelvis offset in actor-local coords), NOT root_world_delta + p_off!
    p_off = p.get("pelvis_off", Vector((0.0, 0.0, -0.05)))
    p_yaw, p_pit, p_roll = p.get("pelvis_ypr", (0.0, 0.0, 0.0))
    r_pelvis = rot_axis_angle(UP_W, p_yaw) @ rot_axis_angle(LEFT_W, p_pit) @ rot_axis_angle(FWD_W, p_roll)
    solver.set_world_translation("pelvis", p_off, r_pelvis @ solver.rest_mat["pelvis"].to_3x3())

    t_yaw, t_pit, t_roll = p.get("torso_ypr", (0.0, 0.0, 0.0))
    total_yaw_3 = p_yaw + t_yaw
    for bn, w_frac in [("spine_01", 0.30), ("spine_02", 0.65), ("spine_03", 1.00)]:
        ry = p_yaw + t_yaw * w_frac
        rp = p_pit + t_pit * w_frac
        rr = p_roll + t_roll * w_frac
        rm = rot_axis_angle(UP_W, ry) @ rot_axis_angle(LEFT_W, rp) @ rot_axis_angle(FWD_W, rr)
        solver.set_world_rot_and_loc(bn, rm @ solver.rest_mat[bn].to_3x3())

    comp = p.get("head_comp", 0.78)
    head_yaw = total_yaw_3 * (1.0 - comp)
    head_pit = p.get("head_pitch", 4.0)
    r_neck = rot_axis_angle(UP_W, lerp(total_yaw_3, head_yaw, 0.5)) @ rot_axis_angle(LEFT_W, lerp(p_pit + t_pit, head_pit, 0.5))
    r_head = rot_axis_angle(UP_W, head_yaw) @ rot_axis_angle(LEFT_W, head_pit)
    solver.set_world_rot_and_loc("neck_01", r_neck @ solver.rest_mat["neck_01"].to_3x3())
    solver.set_world_rot_and_loc("head", r_head @ solver.rest_mat["head"].to_3x3())

    # ---- Legs IK (compact natural stance tracking root translation) ----
    fl_def = Vector((CX + 0.14 + root_side, CY - 0.12 - root_fwd, 0.090))
    fr_def = Vector((CX - 0.14 + root_side, CY + 0.12 - root_fwd, 0.090))
    fl_t = p.get("foot_l", fl_def)
    fr_t = p.get("foot_r", fr_def)
    yaw_rad_mid = math.radians(p_yaw * 0.5)
    knee_fwd_dir = Vector((-math.sin(yaw_rad_mid), -math.cos(yaw_rad_mid), 0.0))
    pole_l = fl_t + knee_fwd_dir * 0.45 + LEFT_W * 0.16 + UP_W * 0.35
    pole_r = fr_t + knee_fwd_dir * 0.45 + RIGHT_W * 0.16 + UP_W * 0.35
    solver.solve_2bone("thigh_l", "calf_l", fl_t, pole_l, hinge_axis_sign=1.0)
    solver.solve_2bone("thigh_r", "calf_r", fr_t, pole_r, hinge_axis_sign=1.0)

    rf_l = rot_axis_angle(UP_W, p.get("foot_l_yaw", 12.0)) @ rot_axis_angle(LEFT_W, p.get("foot_l_pitch", 0.0)) @ solver.rest_mat["foot_l"].to_3x3()
    rf_r = rot_axis_angle(UP_W, p.get("foot_r_yaw", -20.0)) @ rot_axis_angle(LEFT_W, p.get("foot_r_pitch", 0.0)) @ solver.rest_mat["foot_r"].to_3x3()
    solver.set_world_rot_and_loc("foot_l", rf_l)
    solver.set_world_rot_and_loc("foot_r", rf_r)

    # ---- Right Arm & Sword ----
    chest_p = solver.head_pos("spine_03")
    grip_t = p.get("grip_pos", Vector((CX - 0.28, CY - 0.35, 1.15)))
    grip_w = ensure_body_clearance(grip_t + root_world_delta, chest_p)
    blade_d = p.get("blade_dir", swing_arc_dir(-15.0, 20.0)).normalized()
    palm_h = p.get("palm_hint", LEFT_W).normalized()

    sh_r0 = solver.head_pos("clavicle_r")
    to_hand_r = (grip_w - sh_r0).normalized()
    clav_lift = clamp((grip_w.z - 1.25) * 30.0, -8.0, 26.0)
    clav_fwd = clamp((-to_hand_r.y) * 24.0, -16.0, 24.0)
    # Verified: FWD_W x (-X) = -UP_W, so -clav_lift lifts clavicle_r UP! +clav_fwd rotates forward!
    r_clav_r = rot_axis_angle(UP_W, total_yaw_3 + clav_fwd) @ rot_axis_angle(FWD_W, -clav_lift)
    solver.set_world_rot_and_loc("clavicle_r", r_clav_r @ solver.rest_mat["clavicle_r"].to_3x3())

    sh_r = solver.head_pos("upperarm_r")
    elbow_r_pole = sh_r + RIGHT_W * 0.38 + BACK_W * 0.30 - UP_W * 0.25 + p.get("elbow_r_bias", Vector((0, 0, 0)))
    actual_grip_w, _ = solver.solve_2bone("upperarm_r", "lowerarm_r", grip_w, elbow_r_pole, hinge_axis_sign=-1.0)
    solver.set_hand_r_sword(blade_d, palm_h)

    # ---- Left Arm ----
    hl_mode = p.get("hand_l_mode", "COUNTER")
    if hl_mode == "TWO_HAND":
        hl_w = actual_grip_w - blade_d * 0.135
    elif isinstance(hl_mode, Vector):
        hl_w = ensure_body_clearance(hl_mode + root_world_delta, chest_p)
    else:
        hl_w = ensure_body_clearance(chest_p + rot_axis_angle(UP_W, total_yaw_3 * 0.4) @ Vector((0.32, -0.18, -0.32)), chest_p)

    sh_l0 = solver.head_pos("clavicle_l")
    to_hand_l = (hl_w - sh_l0).normalized()
    clav_l_lift = clamp((hl_w.z - 1.25) * 30.0, -8.0, 26.0)
    clav_l_fwd = clamp((-to_hand_l.y) * 24.0, -16.0, 24.0)
    # Verified: FWD_W x (+X) = +UP_W, so +clav_l_lift lifts clavicle_l UP! -clav_l_fwd rotates forward!
    r_clav_l = rot_axis_angle(UP_W, total_yaw_3 - clav_l_fwd) @ rot_axis_angle(FWD_W, +clav_l_lift)
    solver.set_world_rot_and_loc("clavicle_l", r_clav_l @ solver.rest_mat["clavicle_l"].to_3x3())

    sh_l = solver.head_pos("upperarm_l")
    elbow_l_pole = sh_l + LEFT_W * 0.38 + BACK_W * 0.30 - UP_W * 0.25 + p.get("elbow_l_bias", Vector((0, 0, 0)))
    actual_hl_w, elbow_l_pos = solver.solve_2bone("upperarm_l", "lowerarm_l", hl_w, elbow_l_pole, hinge_axis_sign=-1.0)
    fore_l = (actual_hl_w - elbow_l_pos).normalized()
    hl_palm = (actual_grip_w - chest_p).normalized() if hl_mode == "TWO_HAND" else p.get("hand_l_palm", RIGHT_W)
    solver.set_hand_l_aim(fore_l, hl_palm)

    # ---- Subtle Cape & Skirt Secondary Flare ----
    cape_flare = p.get("cape_flare", 6.0)
    cape_yaw_lag = -t_yaw * 0.16
    for bn, frac in [("cape_c_01", 1.0), ("cape_l_01", 1.0), ("cape_r_01", 1.0)]:
        r_c = rot_axis_angle(UP_W, total_yaw_3 + cape_yaw_lag) @ rot_axis_angle(LEFT_W, -cape_flare * frac)
        solver.set_world_rot_and_loc(bn, r_c @ solver.rest_mat[bn].to_3x3())
    for bn in ["cape_c_02", "cape_l_02", "cape_r_02"]:
        r_c = rot_axis_angle(UP_W, total_yaw_3 + cape_yaw_lag * 1.4) @ rot_axis_angle(LEFT_W, -cape_flare * 1.35)
        solver.set_world_rot_and_loc(bn, r_c @ solver.rest_mat[bn].to_3x3())
    skirt_fwd = p.get("skirt_flare", -4.0)  # negative around +X tilts slightly forward without bunching!
    for bn in ["skirt_f_01", "skirt_f_02"]:
        r_s = rot_axis_angle(UP_W, p_yaw) @ rot_axis_angle(LEFT_W, skirt_fwd)
        solver.set_world_rot_and_loc(bn, r_s @ solver.rest_mat[bn].to_3x3())


def evaluate_and_keyframe(solver, action_name, num_frames, pose_fn):
    arm = solver.arm
    if not arm.animation_data:
        arm.animation_data_create()
    if action_name in bpy.data.actions:
        bpy.data.actions.remove(bpy.data.actions[action_name])
    act = bpy.data.actions.new(name=action_name)
    act.use_fake_user = True
    arm.animation_data.action = act

    if hasattr(act, "slots") and len(act.slots) == 0:
        try:
            arm.animation_data.action_slot = act.slots.new(id_type='OBJECT', name=arm.name)
        except Exception:
            pass
    elif hasattr(act, "slots") and len(act.slots) > 0:
        try:
            arm.animation_data.action_slot = act.slots[0]
        except Exception:
            pass

    solver.prev_quats = {}
    key_bones = [
        "root", "pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "head",
        "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "weapon_r",
        "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
        "thigh_l", "calf_l", "foot_l", "ball_l",
        "thigh_r", "calf_r", "foot_r", "ball_r",
        "cape_c_01", "cape_c_02", "cape_l_01", "cape_l_02", "cape_r_01", "cape_r_02",
        "skirt_f_01", "skirt_f_02",
    ]

    for f in range(num_frames + 1):
        bpy.context.scene.frame_set(f)
        solver.reset_frame()
        apply_pose(solver, pose_fn(min(f, num_frames - 1), num_frames), min(f, num_frames - 1))
        for bn in key_bones:
            pb = arm.pose.bones.get(bn)
            if not pb:
                continue
            if bn == "root" or bn == "pelvis":
                pb.keyframe_insert(data_path="location", frame=f)
            pb.keyframe_insert(data_path="rotation_quaternion", frame=f)

    def set_linear(fcurves):
        for fc in fcurves:
            for kp in fc.keyframe_points:
                kp.interpolation = 'LINEAR'
    if hasattr(act, "fcurves") and act.fcurves:
        set_linear(act.fcurves)
    if hasattr(act, "layers"):
        for lyr in act.layers:
            for st in getattr(lyr, "strips", []):
                for cb in getattr(st, "channelbags", []):
                    set_linear(cb.fcurves)
    return act


def chest_origin(p_off):
    return Vector((CX + p_off.x, CY + p_off.y - 0.03, 1.32 + p_off.z))


def build_key_interpolator(tracks, f):
    out = {}
    for k, keys in tracks.items():
        if isinstance(keys[0][1], (list, tuple)):
            dim = len(keys[0][1])
            vals = []
            for d in range(dim):
                vals.append(eval_scalar_keys([(kf[0], kf[1][d], kf[2]) for kf in keys], f))
            out[k] = tuple(vals)
        else:
            out[k] = eval_scalar_keys(keys, f)
    return out


# ---------------- Sekiro Combat Attack Clips (crisp coil -> explosive cut -> balanced kamae settle) ----------------

def anim_light01(f, N):
    # 26f (0.867s): Sekiro diagonal Kesagiri right-to-left cut (f4 coil -> f8 crisp slash -> f13 low Chudan check).
    tracks = {
        "pelvis_off": [(0, Vector((0, 0, -0.04)), "SMOOTH"), (4, Vector((-0.03, 0.02, -0.08)), "SNAP"),
                       (8, Vector((0.02, -0.07, -0.09)), "OUT"), (13, Vector((0.03, -0.05, -0.07)), "SMOOTH"),
                       (25, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-6, 5, 0), "SMOOTH"), (4, (-28, -2, -3), "SNAP"),
                       (8, (22, 14, 4), "OUT"), (13, (32, 9, 4), "SMOOTH"), (25, (6, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-8, 6, 0), "SMOOTH"), (4, (-36, -4, -4), "SNAP"),
                       (8, (28, 16, 5), "OUT"), (13, (38, 10, 4), "SMOOTH"), (25, (8, 6, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  (-38.0,  6.0, 0.44), "SMOOTH"),
            (4,  (-96.0, 32.0, 0.44), "SNAP"),
            (6,  (-34.0,  8.0, 0.54), "LINEAR"),
            (8,  ( 10.0, -8.0, 0.60), "OUT"),      # IMPACT!
            (13, ( 76.0, -20.0, 0.50), "OUT"),     # crisp compact follow-through!
            (25, ( 34.0, -10.0, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  (-26.0,  20.0), "SMOOTH"),
            (4,  (-122.0, 44.0), "SNAP"),
            (6,  (-50.0,  14.0), "LINEAR"),
            (8,  ( 14.0,  -6.0), "OUT"),
            (13, ( 98.0, -18.0), "OUT"),
            (25, ( 22.0,  10.0), "SMOOTH"),
        ],
        "palm": [(0, LEFT_W, "SMOOTH"), (4, (LEFT_W + Vector((0, 0, -0.4))).normalized(), "SNAP"),
                 (8, (UP_W * 0.55 + LEFT_W * 0.6).normalized(), "OUT"), (13, UP_W, "SMOOTH"), (25, LEFT_W, "SMOOTH")],
        "hl_az_el_rad": [(0, (55, -18, 0.38), "SMOOTH"), (4, (44, -8, 0.42), "SNAP"),
                         (8, (132, -16, 0.45), "OUT"), (13, (142, -18, 0.45), "SMOOTH"), (25, (64, -18, 0.38), "SMOOTH")],
        "cape_flare": [(0, 6.0, "SMOOTH"), (8, 22.0, "OUT"), (25, 7.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    return {
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0.0, 0.0, -0.07)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": v["palm"],
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0.0, 0.0, -0.09)),
        "elbow_l_bias": Vector((0.15, 0.15, -0.10)),
        "foot_l": Vector((CX + 0.16, CY - 0.16, 0.09)),
        "foot_r": Vector((CX - 0.15, CY + 0.14, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_light02(f, N):
    # 26f (0.867s): Sekiro rising Gyaku-Kesa reverse cut (f4 low-left coil -> f8 fast diagonal sweep -> f13 high Chudan check).
    tracks = {
        "pelvis_off": [(0, Vector((0.03, -0.03, -0.07)), "SMOOTH"), (4, Vector((0.04, 0.01, -0.09)), "SNAP"),
                       (8, Vector((-0.02, -0.07, -0.06)), "OUT"), (13, Vector((-0.03, -0.03, -0.05)), "SMOOTH"),
                       (25, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (24, 7, 3), "SMOOTH"), (4, (22, 9, 3), "SNAP"),
                       (8, (-24, 6, -4), "OUT"), (13, (-32, 2, -3), "SMOOTH"), (25, (-6, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (30, 8, 3), "SMOOTH"), (4, (28, 10, 4), "SNAP"),
                       (8, (-28, 4, -5), "OUT"), (13, (-38, -2, -4), "SMOOTH"), (25, (-8, 5, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  ( 64.0, -20.0, 0.48), "SMOOTH"),
            (4,  ( 58.0, -18.0, 0.56), "SNAP"),
            (6,  ( 14.0,  -8.0, 0.60), "LINEAR"),
            (8,  (-34.0,   4.0, 0.66), "OUT"),
            (13, (-84.0,  22.0, 0.54), "OUT"),
            (25, (-28.0,  -6.0, 0.46), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  ( 86.0, -16.0), "SMOOTH"),
            (4,  (102.0, -24.0), "SNAP"),
            (6,  ( 24.0,  -2.0), "LINEAR"),
            (8,  (-36.0,  22.0), "OUT"),
            (13, (-98.0,  34.0), "OUT"),
            (25, (-16.0,  14.0), "SMOOTH"),
        ],
        "palm": [(0, UP_W, "SMOOTH"), (4, (-UP_W * 0.4 + RIGHT_W * 0.8).normalized(), "SNAP"),
                 (8, (-UP_W * 0.5 + RIGHT_W * 0.7).normalized(), "OUT"), (25, LEFT_W, "SMOOTH")],
        "hl_az_el_rad": [(0, (124, -18, 0.44), "SMOOTH"), (4, (134, -20, 0.44), "SNAP"),
                         (8, (78, -22, 0.44), "OUT"), (25, (60, -20, 0.38), "SMOOTH")],
        "cape_flare": [(0, 7.0, "SMOOTH"), (8, 23.0, "OUT"), (25, 7.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    return {
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0.0, 0.0, -0.05)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": v["palm"].normalized(),
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0.0, 0.0, -0.09)),
        "elbow_l_bias": Vector((0.18, 0.15, -0.12)),
        "foot_l": Vector((CX + 0.16, CY - 0.16, 0.09)),
        "foot_r": Vector((CX - 0.15, CY + 0.14, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_light03(f, N):
    # 32f (1.067s): Sekiro two-hand Chudan snap thrust -> crisp horizontal finish cut (distinct forward-piercing silhouette!).
    tracks = {
        "pelvis_off": [(0, Vector((-0.02, -0.02, -0.06)), "SMOOTH"), (4, Vector((-0.03, 0.04, -0.09)), "SNAP"),
                       (10, Vector((0.01, -0.09, -0.09)), "OUT"), (16, Vector((0.03, -0.05, -0.07)), "SMOOTH"),
                       (31, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-16, 6, -1), "SMOOTH"), (4, (-30, 8, -3), "SNAP"),
                       (10, (8, 16, 2), "OUT"), (16, (30, 10, 4), "OUT"), (31, (4, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-22, 8, -2), "SMOOTH"), (4, (-38, 10, -4), "SNAP"),
                       (10, (12, 20, 2), "OUT"), (16, (38, 12, 4), "OUT"), (31, (6, 5, 0), "SMOOTH")],
        "grip_xyz": [
            (0,  Vector((CX - 0.24, CY - 0.18, 1.06)), "SMOOTH"),
            (4,  Vector((CX - 0.34, CY + 0.04, 1.04)), "SNAP"),   # pulled tight right hip
            (10, Vector((CX - 0.04, CY - 0.62, 1.16)), "OUT"),    # explosive two-hand piercing drive!
            (16, Vector((CX + 0.28, CY - 0.40, 1.12)), "OUT"),    # crisp cross-left draw slash
            (31, Vector((CX - 0.16, CY - 0.32, 1.08)), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  (-18.0, 14.0), "SMOOTH"),
            (4,  (-14.0,  2.0), "SNAP"),
            (10, (  2.0,  2.0), "OUT"),
            (16, ( 76.0, -8.0), "OUT"),
            (31, (  8.0, 14.0), "SMOOTH"),
        ],
        "cape_flare": [(0, 7.0, "SMOOTH"), (10, 24.0, "OUT"), (31, 6.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    baz, bel = v["blade_az_el"]
    return {
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (UP_W * 0.7 + LEFT_W * 0.5).normalized(),
        "hand_l_mode": "TWO_HAND",
        "elbow_r_bias": Vector((-0.14, 0.04, -0.08)),
        "elbow_l_bias": Vector((0.14, 0.04, -0.08)),
        "foot_l": Vector((CX + 0.16, CY - 0.22, 0.09)),
        "foot_r": Vector((CX - 0.16, CY + 0.16, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_heavy(f, N):
    # 34f (1.133s, RM=80cm): Sekiro Ichimonji vertical two-handed cleave — wide high Jodan windup (no elbow pinch!) -> crisp vertical drop.
    tracks = {
        "root_fwd": [(0, 0.0, "IN"), (5, 0.14, "SNAP"), (12, 0.74, "OUT"), (33, 0.80, "SMOOTH")],
        "pelvis_off": [(0, Vector((0, 0, -0.05)), "SMOOTH"), (5, Vector((0, 0.02, -0.02)), "SNAP"),
                       (11, Vector((0, -0.06, -0.10)), "OUT"), (17, Vector((0, -0.04, -0.11)), "SMOOTH"),
                       (33, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-4, 4, 0), "SMOOTH"), (5, (-8, -8, -2), "SNAP"),
                       (11, (6, 16, 2), "OUT"), (33, (0, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-6, 5, 0), "SMOOTH"), (5, (-10, -12, -2), "SNAP"),
                       (11, (8, 22, 2), "OUT"), (17, (6, 20, 2), "SMOOTH"), (33, (0, 5, 0), "SMOOTH")],
        "grip_xyz": [
            (0,  Vector((CX - 0.14, CY - 0.36, 1.12)), "SMOOTH"),
            (5,  Vector((CX - 0.04, CY - 0.26, 1.72)), "SNAP"),   # crisp Jodan crown guard well ahead of helmet
            (8,  Vector((CX - 0.02, CY - 0.48, 1.48)), "LINEAR"),
            (11, Vector((CX - 0.02, CY - 0.56, 0.96)), "OUT"),    # vertical split impact!
            (17, Vector((CX + 0.02, CY - 0.48, 0.84)), "SMOOTH"),
            (33, Vector((CX - 0.12, CY - 0.34, 1.08)), "SMOOTH"),
        ],
        "blade_az_el": [(0, (8, 24), "SMOOTH"), (5, (-10, 68), "SNAP"), (8, (0, 28), "LINEAR"),
                        (11, (2, -26), "OUT"), (17, (4, -36), "SMOOTH"), (33, (4, 16), "SMOOTH")],
        "cape_flare": [(0, 6.0, "SMOOTH"), (12, 25.0, "OUT"), (33, 6.0, "SMOOTH")],
        "fl_y": [(0, CY - 0.14, "SMOOTH"), (5, CY - 0.16, "SNAP"), (11, CY - 0.22, "OUT"), (33, CY - 0.14, "SMOOTH")],
        "fr_y": [(0, CY + 0.14, "SMOOTH"), (5, CY + 0.14, "SNAP"), (11, CY + 0.16, "OUT"), (33, CY + 0.14, "SMOOTH")],
        "fl_z": [(0, 0.09, "SMOOTH"), (7, 0.18, "SMOOTH"), (11, 0.09, "LINEAR"), (33, 0.09, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    rfwd = v["root_fwd"]
    baz, bel = v["blade_az_el"]
    return {
        "root_fwd": rfwd,
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": LEFT_W,
        "hand_l_mode": "TWO_HAND",
        "elbow_r_bias": Vector((-0.22, -0.06, -0.04)),
        "elbow_l_bias": Vector((0.22, -0.06, -0.04)),
        "foot_l": Vector((CX + 0.16, v["fl_y"] - rfwd, v["fl_z"])),
        "foot_r": Vector((CX - 0.16, v["fr_y"] - rfwd, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_earthshaker(f, N):
    # 38f (1.267s, RM=80cm): Distinct low wide-stance Sekiro sweeping plunge — reverse-shoulder coil -> sweeping crater strike + hip-punch counterbalance!
    tracks = {
        "root_fwd": [(0, 0.0, "IN"), (7, 0.20, "SNAP"), (16, 0.74, "OUT"), (37, 0.80, "SMOOTH")],
        "pelvis_off": [(0, Vector((0, 0, -0.05)), "SMOOTH"), (7, Vector((-0.05, 0.03, -0.10)), "SNAP"),
                       (15, Vector((0.02, -0.07, -0.14)), "OUT"), (22, Vector((0.02, -0.06, -0.15)), "SMOOTH"),
                       (37, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-8, 5, 0), "SMOOTH"), (7, (-42, 10, -5), "SNAP"),
                       (15, (14, 24, 3), "OUT"), (37, (0, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-12, 6, 0), "SMOOTH"), (7, (-56, 12, -6), "SNAP"),
                       (15, (20, 32, 4), "OUT"), (22, (16, 30, 4), "SMOOTH"), (37, (0, 5, 0), "SMOOTH")],
        "grip_xyz": [
            (0,  Vector((CX - 0.28, CY - 0.24, 1.06)), "SMOOTH"),
            (7,  Vector((CX - 0.44, CY + 0.06, 1.46)), "SNAP"),   # wide sweeping shoulder windup right-side
            (12, Vector((CX - 0.22, CY - 0.46, 1.32)), "LINEAR"),
            (15, Vector((CX - 0.02, CY - 0.56, 0.78)), "OUT"),    # heavy low earth-splitting drive!
            (22, Vector((CX + 0.06, CY - 0.48, 0.72)), "SMOOTH"),
            (37, Vector((CX - 0.16, CY - 0.32, 1.06)), "SMOOTH"),
        ],
        "blade_az_el": [(0, (-22, 18), "SMOOTH"), (7, (-112, 34), "SNAP"), (12, (-30, 8), "LINEAR"),
                        (15, (6, -54), "OUT"), (22, (10, -58), "SMOOTH"), (37, (6, 14), "SMOOTH")],
        "hl_xyz": [
            (0,  Vector((CX + 0.24, CY - 0.28, 1.04)), "SMOOTH"),
            (7,  Vector((CX + 0.30, CY - 0.34, 1.18)), "SNAP"),
            (15, Vector((CX + 0.38, CY + 0.14, 0.96)), "OUT"),    # off-hand whipped back for raw slam power!
            (37, Vector((CX + 0.26, CY - 0.22, 1.02)), "SMOOTH"),
        ],
        "cape_flare": [(0, 6.0, "SMOOTH"), (15, 30.0, "OUT"), (37, 6.0, "SMOOTH")],
        "fl_z": [(0, 0.09, "SMOOTH"), (10, 0.20, "SMOOTH"), (15, 0.09, "LINEAR"), (37, 0.09, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    rfwd = v["root_fwd"]
    baz, bel = v["blade_az_el"]
    return {
        "root_fwd": rfwd,
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": LEFT_W,
        "hand_l_mode": v["hl_xyz"],
        "hand_l_palm": RIGHT_W,
        "elbow_r_bias": Vector((-0.20, -0.05, 0.0)),
        "elbow_l_bias": Vector((0.20, 0.12, -0.05)),
        "foot_l": Vector((CX + 0.22, CY - 0.20 - rfwd, v["fl_z"])),
        "foot_r": Vector((CX - 0.20, CY + 0.16 - rfwd, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_finisher(f, N):
    # 38f (1.267s, RM=105cm): Whirling Ashina 360 horizontal tornado slash with planted lunge!
    tracks = {
        "root_fwd": [(0, 0.0, "IN"), (6, 0.20, "LINEAR"), (16, 0.98, "OUT"), (37, 1.05, "SMOOTH")],
        "pelvis_off": [(0, Vector((0, 0, -0.05)), "SMOOTH"), (5, Vector((0.02, 0.0, -0.09)), "LINEAR"),
                       (14, Vector((0, -0.06, -0.10)), "OUT"), (20, Vector((0.02, -0.04, -0.09)), "SMOOTH"),
                       (37, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (0, 6, 0), "SMOOTH"), (5, (65, 8, 3), "LINEAR"),
                       (10, (215, 10, 3), "LINEAR"), (14, (344, 12, 3), "LINEAR"),
                       (20, (382, 8, 4), "OUT"), (37, (360, 4, 0), "SMOOTH")],
        "torso_ypr":  [(0, (0, 6, 0), "SMOOTH"), (5, (78, 10, 4), "LINEAR"),
                       (10, (230, 12, 4), "LINEAR"), (14, (352, 14, 4), "LINEAR"),
                       (20, (392, 8, 4), "OUT"), (37, (360, 4, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  ( 30.0, -10.0, 0.45), "SMOOTH"),
            (5,  ( 66.0,  -6.0, 0.54), "LINEAR"),
            (10, (220.0,   4.0, 0.56), "LINEAR"),
            (14, (342.0,  -2.0, 0.64), "OUT"),
            (20, (424.0, -10.0, 0.54), "OUT"),
            (37, (380.0, -10.0, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  ( 20.0,  10.0), "SMOOTH"),
            (5,  ( 96.0,  -2.0), "LINEAR"),
            (10, (245.0,   4.0), "LINEAR"),
            (14, (352.0,  -2.0), "OUT"),
            (20, (456.0,  -8.0), "OUT"),
            (37, (372.0,  10.0), "SMOOTH"),
        ],
        "hl_az_el_rad": [
            (0,  ( 60, -18, 0.40), "SMOOTH"),
            (5,  (142, -14, 0.45), "LINEAR"),
            (10, (295, -12, 0.46), "LINEAR"),
            (14, (496, -16, 0.48), "OUT"),
            (20, (505, -18, 0.45), "OUT"),
            (37, (420, -20, 0.38), "SMOOTH"),
        ],
        "cape_flare": [(0, 6.0, "SMOOTH"), (14, 28.0, "OUT"), (37, 7.0, "SMOOTH")],
        "foot_lift_l": [(0, 0.09, "SMOOTH"), (7, 0.16, "SMOOTH"), (13, 0.09, "LINEAR"), (37, 0.09, "SMOOTH")],
        "foot_lift_r": [(0, 0.09, "SMOOTH"), (4, 0.15, "SMOOTH"), (10, 0.09, "LINEAR"), (37, 0.09, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    rfwd = v["root_fwd"]
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    yaw_cur = v["pelvis_ypr"][0]
    rad_y = math.radians(yaw_cur)
    c, s = math.cos(rad_y), math.sin(rad_y)
    fl_base = Vector((CX + 0.15 * c + 0.12 * s, CY + 0.15 * s - 0.12 * c - rfwd, v["foot_lift_l"]))
    fr_base = Vector((CX - 0.15 * c - 0.12 * s, CY - 0.15 * s + 0.12 * c - rfwd, v["foot_lift_r"]))
    return {
        "root_fwd": rfwd,
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "head_comp": 0.68,
        "grip_pos": arc_point(co, rad, az, el) + Vector((0, 0, -0.06)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (UP_W * 0.7 + rot_axis_angle(UP_W, yaw_cur) @ LEFT_W * 0.5).normalized(),
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0, 0, -0.10)),
        "foot_l": fl_base,
        "foot_r": fr_base,
        "foot_l_yaw": yaw_cur + 12.0,
        "foot_r_yaw": yaw_cur - 16.0,
        "cape_flare": v["cape_flare"],
    }


def anim_charged(f, N):
    # 48f (1.600s, RM=125cm): Crisp Waki-gamae charge coil [5..20] -> explosive Dragon Flash Ashina lunge cut!
    if 5 <= f <= 20:
        phase = (f - 5) / 15.0
        breath = math.sin(phase * 2.0 * math.pi)
        p_off = Vector((-0.05, 0.02, -0.10 - 0.008 * breath))
        p_ypr = (-38.0, 4.0 + 1.0 * breath, -4.0)
        t_ypr = (-52.0, 6.0 + 1.5 * breath, -5.0)
        co = chest_origin(p_off)
        grip = arc_point(co, 0.48, -94.0, -8.0 + breath * 1.2) + Vector((0, 0, -0.10))
        bdir = swing_arc_dir(-132.0, 10.0 + breath * 1.0)
        l_guard = arc_point(co, 0.42, 36.0, -6.0) + Vector((0, 0, -0.09))
        return {
            "root_fwd": 0.0,
            "pelvis_off": p_off,
            "pelvis_ypr": p_ypr,
            "torso_ypr": t_ypr,
            "grip_pos": grip,
            "blade_dir": bdir,
            "palm_hint": (UP_W * 0.55 + LEFT_W * 0.6).normalized(),
            "hand_l_mode": l_guard,
            "hand_l_palm": RIGHT_W,
            "foot_l": Vector((CX + 0.16, CY - 0.18, 0.09)),
            "foot_r": Vector((CX - 0.16, CY + 0.17, 0.09)),
            "cape_flare": 10.0 + 2.0 * breath,
        }

    tracks = {
        "root_fwd": [(0, 0.0, "SMOOTH"), (5, 0.0, "LINEAR"), (20, 0.0, "IN"),
                     (29, 1.15, "OUT"), (38, 1.25, "SMOOTH"), (47, 1.25, "SMOOTH")],
        "pelvis_off": [(0, Vector((0, 0, -0.04)), "SMOOTH"), (5, Vector((-0.05, 0.02, -0.10)), "LINEAR"),
                       (20, Vector((-0.05, 0.02, -0.10)), "SNAP"),
                       (28, Vector((0.02, -0.07, -0.11)), "OUT"),
                       (34, Vector((0.03, -0.04, -0.08)), "SMOOTH"), (47, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-8, 4, 0), "SMOOTH"), (5, (-38, 4, -4), "LINEAR"),
                       (20, (-38, 4, -4), "SNAP"), (28, (26, 16, 4), "OUT"),
                       (34, (34, 10, 4), "SMOOTH"), (47, (4, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-10, 4, 0), "SMOOTH"), (5, (-52, 6, -5), "LINEAR"),
                       (20, (-52, 6, -5), "SNAP"), (28, (32, 18, 5), "OUT"),
                       (34, (40, 10, 4), "SMOOTH"), (47, (6, 5, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  (-45,  8, 0.44), "SMOOTH"),
            (5,  (-94, -8, 0.48), "LINEAR"),
            (20, (-94, -8, 0.48), "SNAP"),
            (24, (-28,  0, 0.56), "LINEAR"),
            (28, ( 12,  4, 0.60), "OUT"),
            (34, ( 70, 16, 0.54), "OUT"),
            (47, ( 26, -8, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  (-35, 16), "SMOOTH"),
            (5,  (-132, 10), "LINEAR"),
            (20, (-132, 10), "SNAP"),
            (24, (-44,   4), "LINEAR"),
            (28, ( 16,   6), "OUT"),
            (34, ( 98,  26), "OUT"),
            (47, ( 18,  10), "SMOOTH"),
        ],
        "palm": [(0, LEFT_W, "SMOOTH"), (5, (UP_W * 0.55 + LEFT_W * 0.6).normalized(), "LINEAR"),
                 (20, (UP_W * 0.55 + LEFT_W * 0.6).normalized(), "SNAP"),
                 (28, (UP_W * 0.75 + LEFT_W * 0.4).normalized(), "OUT"), (47, LEFT_W, "SMOOTH")],
        "hl_az_el_rad": [
            (0,  ( 55, -18, 0.40), "SMOOTH"),
            (5,  ( 36,  -6, 0.42), "LINEAR"),
            (20, ( 36,  -6, 0.42), "SNAP"),
            (28, (132, -16, 0.45), "OUT"),
            (34, (144, -18, 0.45), "OUT"),
            (47, ( 64, -20, 0.38), "SMOOTH"),
        ],
        "fl_y": [(0, CY - 0.14, "SMOOTH"), (5, CY - 0.18, "LINEAR"), (20, CY - 0.18, "SNAP"),
                 (28, CY - 0.22, "OUT"), (47, CY - 0.14, "SMOOTH")],
        "fr_y": [(0, CY + 0.14, "SMOOTH"), (5, CY + 0.17, "LINEAR"), (20, CY + 0.17, "SNAP"),
                 (28, CY + 0.18, "OUT"), (47, CY + 0.14, "SMOOTH")],
        "fl_z": [(0, 0.09, "SMOOTH"), (20, 0.09, "SMOOTH"), (24, 0.18, "SMOOTH"), (28, 0.09, "LINEAR"), (47, 0.09, "SMOOTH")],
        "cape_flare": [(0, 6.0, "SMOOTH"), (5, 10.0, "LINEAR"), (20, 10.0, "SNAP"), (30, 28.0, "OUT"), (47, 7.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    rfwd = v["root_fwd"]
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    return {
        "root_fwd": rfwd,
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0, 0, -0.07)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": v["palm"],
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0, 0, -0.10)),
        "elbow_l_bias": Vector((0.16, 0.14, -0.10)),
        "foot_l": Vector((CX + 0.16, v["fl_y"] - rfwd, v["fl_z"])),
        "foot_r": Vector((CX - 0.16, v["fr_y"] - rfwd, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_rising_slash(f, N):
    # 28f (0.933s): Low crouched iai-scoop uppercut launching blade up from knee level.
    tracks = {
        "pelvis_off": [(0, Vector((0, 0, -0.06)), "SMOOTH"), (4, Vector((-0.04, 0.02, -0.12)), "SNAP"),
                       (9, Vector((0.02, -0.05, 0.01)), "OUT"), (16, Vector((0.02, -0.03, -0.03)), "SMOOTH"),
                       (27, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-12, 8, -2), "SMOOTH"), (4, (-30, 14, -5), "SNAP"),
                       (9, (22, -4, 4), "OUT"), (27, (4, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-16, 10, -2), "SMOOTH"), (4, (-40, 18, -7), "SNAP"),
                       (9, (28, -6, 5), "OUT"), (27, (6, 5, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  (-55, -20, 0.44), "SMOOTH"),
            (4,  (-85, -44, 0.48), "SNAP"),
            (7,  (-22,  -6, 0.56), "LINEAR"),
            (9,  ( 14,  34, 0.58), "OUT"),
            (13, ( 38,  72, 0.50), "OUT"),
            (27, ( 22,  -6, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  (-65, -24), "SMOOTH"),
            (4,  (-108, -52), "SNAP"),
            (7,  (-26,   2), "LINEAR"),
            (9,  ( 16,  50), "OUT"),
            (13, ( 48,  76), "OUT"),
            (27, ( 15,  12), "SMOOTH"),
        ],
        "palm": [(0, LEFT_W, "SMOOTH"), (4, (-UP_W * 0.4 + LEFT_W * 0.7).normalized(), "SNAP"),
                 (9, LEFT_W, "OUT"), (27, LEFT_W, "SMOOTH")],
        "hl_az_el_rad": [(0, (55, -22, 0.38), "SMOOTH"), (4, (52, -12, 0.44), "SNAP"),
                         (9, (124, -24, 0.44), "OUT"), (27, (62, -22, 0.38), "SMOOTH")],
        "cape_flare": [(0, 6.0, "SMOOTH"), (9, 24.0, "OUT"), (27, 6.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    return {
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0, 0, -0.05)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": v["palm"],
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0, 0, -0.10)),
        "foot_l": Vector((CX + 0.15, CY - 0.16, 0.09)),
        "foot_r": Vector((CX - 0.15, CY + 0.14, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_cleave(f, N):
    # 32f (1.067s, RM=75cm): Wide Mortal-Blade two-handed horizontal 240-deg sweep.
    tracks = {
        "root_fwd": [(0, 0.0, "IN"), (6, 0.16, "SNAP"), (14, 0.70, "OUT"), (31, 0.75, "SMOOTH")],
        "pelvis_off": [(0, Vector((0, 0, -0.04)), "SMOOTH"), (6, Vector((-0.05, 0.02, -0.09)), "SNAP"),
                       (11, Vector((0.02, -0.05, -0.09)), "OUT"), (31, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-12, 4, 0), "SMOOTH"), (6, (-44, 2, -4), "SNAP"),
                       (11, (26, 12, 4), "OUT"), (16, (38, 10, 4), "SMOOTH"), (31, (4, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-16, 4, 0), "SMOOTH"), (6, (-60, 2, -5), "SNAP"),
                       (11, (32, 14, 5), "OUT"), (16, (46, 10, 4), "SMOOTH"), (31, (6, 5, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  (-45,  0, 0.44), "SMOOTH"),
            (6,  (-108, -4, 0.46), "SNAP"),
            (9,  (-34, -4, 0.54), "LINEAR"),
            (11, ( 12, -4, 0.56), "OUT"),
            (16, ( 74, -6, 0.50), "OUT"),
            (31, ( 22, -6, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [
            (0,  (-35,  6), "SMOOTH"),
            (6,  (-136, 4), "SNAP"),
            (9,  (-54, -2), "LINEAR"),
            (11, ( 14,  0), "OUT"),
            (16, (106, -4), "OUT"),
            (31, ( 16,  8), "SMOOTH"),
        ],
        "fl_y": [(0, CY - 0.14, "SMOOTH"), (6, CY - 0.15, "SNAP"), (11, CY - 0.19, "OUT"), (31, CY - 0.14, "SMOOTH")],
        "fr_y": [(0, CY + 0.14, "SMOOTH"), (6, CY + 0.15, "SNAP"), (11, CY + 0.17, "OUT"), (31, CY + 0.14, "SMOOTH")],
        "cape_flare": [(0, 6.0, "SMOOTH"), (11, 24.0, "OUT"), (31, 6.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    rfwd = v["root_fwd"]
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    return {
        "root_fwd": rfwd,
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0, 0, -0.08)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (UP_W * 0.75 + LEFT_W * 0.4).normalized(),
        "hand_l_mode": "TWO_HAND",
        "foot_l": Vector((CX + 0.15, v["fl_y"] - rfwd, 0.09)),
        "foot_r": Vector((CX - 0.15, v["fr_y"] - rfwd, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_skyfall(f, N):
    # 34f (1.133s, RM=105cm): Vaulting Sekiro Senpou/Sakura leap slam!
    tracks = {
        "root_fwd": [(0, 0.0, "SMOOTH"), (5, 0.15, "IN"), (15, 0.98, "OUT"), (33, 1.05, "SMOOTH")],
        "pelvis_off": [(0, Vector((0, 0, -0.05)), "SMOOTH"), (4, Vector((0, 0.02, -0.10)), "OUT"),
                       (9, Vector((0, -0.02, 0.24)), "IN"),
                       (15, Vector((0, -0.06, -0.11)), "OUT"),
                       (20, Vector((0, -0.04, -0.11)), "SMOOTH"),
                       (33, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (0, 6, 0), "SMOOTH"), (4, (-8, 12, 0), "OUT"), (9, (-6, -10, 0), "SNAP"),
                       (15, (8, 18, 0), "OUT"), (33, (0, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (0, 6, 0), "SMOOTH"), (4, (-10, 14, 0), "OUT"), (9, (-8, -14, 0), "SNAP"),
                       (15, (10, 24, 0), "OUT"), (33, (0, 5, 0), "SMOOTH")],
        "grip_xyz": [
            (0,  Vector((CX - 0.14, CY - 0.34, 1.06)), "SMOOTH"),
            (4,  Vector((CX - 0.04, CY - 0.24, 1.54)), "OUT"),
            (9,  Vector((CX - 0.02, CY - 0.22, 1.94)), "SNAP"),
            (15, Vector((CX - 0.02, CY - 0.56, 0.90)), "OUT"),
            (20, Vector((CX,        CY - 0.50, 0.80)), "SMOOTH"),
            (33, Vector((CX - 0.12, CY - 0.34, 1.06)), "SMOOTH"),
        ],
        "blade_az_el": [(0, (8, 18), "SMOOTH"), (4, (-10, 58), "OUT"), (9, (-12, 72), "SNAP"),
                        (15, (4, -36), "OUT"), (20, (4, -44), "SMOOTH"), (33, (4, 15), "SMOOTH")],
        "foot_lift": [(0, 0.09, "SMOOTH"), (4, 0.09, "OUT"), (9, 0.30, "IN"), (15, 0.09, "LINEAR"), (33, 0.09, "SMOOTH")],
        "cape_flare": [(0, 6.0, "SMOOTH"), (9, 26.0, "IN"), (16, 30.0, "OUT"), (33, 6.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    rfwd = v["root_fwd"]
    baz, bel = v["blade_az_el"]
    fz = v["foot_lift"]
    return {
        "root_fwd": rfwd,
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": LEFT_W,
        "hand_l_mode": "TWO_HAND",
        "elbow_r_bias": Vector((-0.18, -0.05, 0.0)),
        "elbow_l_bias": Vector((0.18, -0.05, 0.0)),
        "foot_l": Vector((CX + 0.16, CY - 0.18 - rfwd, fz + (0.04 if 7 <= f <= 13 else 0.0))),
        "foot_r": Vector((CX - 0.16, CY + 0.14 - rfwd, fz)),
        "cape_flare": v["cape_flare"],
    }


def anim_dash_strike(f, N):
    # 24f (0.800s): Ultra-crisp Sekiro running lunge thrust.
    tracks = {
        "pelvis_off": [(0, Vector((0, -0.03, -0.08)), "SMOOTH"), (3, Vector((-0.03, -0.04, -0.09)), "SNAP"),
                       (7, Vector((0.02, -0.09, -0.08)), "OUT"), (23, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-12, 16, 0), "SMOOTH"), (3, (-26, 18, -3), "SNAP"),
                       (7, (18, 20, 4), "OUT"), (23, (4, 6, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-16, 20, 0), "SMOOTH"), (3, (-34, 22, -4), "SNAP"),
                       (7, (22, 22, 5), "OUT"), (23, (4, 6, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  (-55, -8, 0.46), "SMOOTH"), (3, (-84, -8, 0.44), "SNAP"),
            (7,  (  6, -2, 0.60), "OUT"), (13, (64, -12, 0.50), "OUT"), (23, (22, -10, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [(0, (-12, 4), "SMOOTH"), (3, (-22, 2), "SNAP"), (7, (4, 2), "OUT"),
                        (13, (86, -10), "OUT"), (23, (16, 8), "SMOOTH")],
        "hl_az_el_rad": [(0, (118, -12, 0.44), "SMOOTH"), (7, (148, -8, 0.46), "OUT"), (23, (68, -20, 0.38), "SMOOTH")],
        "cape_flare": [(0, 16.0, "SMOOTH"), (7, 25.0, "OUT"), (23, 7.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    return {
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0, 0, -0.08)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (UP_W * 0.5 + LEFT_W * 0.6).normalized(),
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0, 0, -0.10)),
        "foot_l": Vector((CX + 0.15, CY - 0.18, 0.09)),
        "foot_r": Vector((CX - 0.15, CY + 0.16, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_evasive_slash(f, N):
    # 24f (0.800s): Step-back dodge counter-slash.
    tracks = {
        "pelvis_off": [(0, Vector((0.03, 0.01, -0.10)), "SMOOTH"), (3, Vector((0.03, 0.02, -0.11)), "SNAP"),
                       (7, Vector((-0.03, -0.06, -0.07)), "OUT"), (23, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (22, 12, 3), "SMOOTH"), (3, (28, 14, 4), "SNAP"),
                       (7, (-24, 6, -4), "OUT"), (23, (-4, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (28, 14, 4), "SMOOTH"), (3, (36, 16, 5), "SNAP"),
                       (7, (-28, 4, -5), "OUT"), (23, (-6, 5, 0), "SMOOTH")],
        "grip_az_el_rad": [
            (0,  ( 58, -18, 0.48), "SMOOTH"), (3, (64, -20, 0.52), "SNAP"),
            (7,  (-14,  10, 0.58), "OUT"), (12, (-78, 24, 0.50), "OUT"), (23, (-28, -8, 0.44), "SMOOTH"),
        ],
        "blade_az_el": [(0, (92, -20), "SMOOTH"), (3, (108, -24), "SNAP"),
                        (7, (-16, 14), "OUT"), (12, (-92, 32), "OUT"), (23, (-14, 12), "SMOOTH")],
        "hl_az_el_rad": [(0, (124, -18, 0.44), "SMOOTH"), (7, (84, -22, 0.44), "OUT"), (23, (62, -20, 0.38), "SMOOTH")],
        "cape_flare": [(0, 12.0, "SMOOTH"), (7, 22.0, "OUT"), (23, 6.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    p_off = v["pelvis_off"]
    co = chest_origin(p_off)
    az, el, rad = v["grip_az_el_rad"]
    baz, bel = v["blade_az_el"]
    laz, lel, lrad = v["hl_az_el_rad"]
    return {
        "pelvis_off": p_off,
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": arc_point(co, rad, az, el) + Vector((0, 0, -0.04)),
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (-UP_W * 0.4 + RIGHT_W * 0.7).normalized(),
        "hand_l_mode": arc_point(co, lrad, laz, lel) + Vector((0, 0, -0.10)),
        "foot_l": Vector((CX + 0.16, CY - 0.16, 0.09)),
        "foot_r": Vector((CX - 0.16, CY + 0.15, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_riposte(f, N):
    # 32f (1.067s): Post-deflect Sekiro Deathblow thrust -> crisp diagonal extraction!
    tracks = {
        "pelvis_off": [(0, Vector((-0.03, 0.02, -0.06)), "SMOOTH"), (4, Vector((-0.04, 0.03, -0.09)), "SNAP"),
                       (9, Vector((0.02, -0.09, -0.08)), "OUT"), (18, Vector((0.02, -0.05, -0.07)), "SMOOTH"),
                       (31, Vector((0, 0, -0.05)), "SMOOTH")],
        "pelvis_ypr": [(0, (-22, 6, 0), "SMOOTH"), (4, (-34, 8, -2), "SNAP"),
                       (9, (14, 16, 2), "OUT"), (18, (-18, 8, -3), "OUT"), (31, (0, 5, 0), "SMOOTH")],
        "torso_ypr":  [(0, (-28, 6, 0), "SMOOTH"), (4, (-44, 8, -3), "SNAP"),
                       (9, (18, 20, 2), "OUT"), (18, (-24, 6, -3), "OUT"), (31, (0, 5, 0), "SMOOTH")],
        "grip_xyz": [
            (0,  Vector((CX - 0.34, CY - 0.06, 1.08)), "SMOOTH"),
            (4,  Vector((CX - 0.36, CY + 0.02, 1.06)), "SNAP"),
            (9,  Vector((CX - 0.06, CY - 0.64, 1.16)), "OUT"),
            (18, Vector((CX - 0.44, CY - 0.18, 1.14)), "OUT"),
            (31, Vector((CX - 0.18, CY - 0.30, 1.06)), "SMOOTH"),
        ],
        "blade_az_el": [(0, (-4, 4), "SMOOTH"), (4, (-4, 2), "SNAP"), (9, (0, 0), "OUT"),
                        (18, (-65, 14), "OUT"), (31, (6, 10), "SMOOTH")],
        "hl_xyz": [
            (0,  Vector((CX + 0.28, CY - 0.34, 1.18)), "SMOOTH"),
            (4,  Vector((CX + 0.32, CY - 0.36, 1.24)), "SNAP"),
            (9,  Vector((CX + 0.38, CY + 0.10, 1.06)), "OUT"),
            (18, Vector((CX + 0.36, CY - 0.18, 1.08)), "SMOOTH"),
            (31, Vector((CX + 0.28, CY - 0.22, 1.02)), "SMOOTH"),
        ],
        "cape_flare": [(0, 8.0, "SMOOTH"), (9, 24.0, "OUT"), (18, 18.0, "SMOOTH"), (31, 6.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    baz, bel = v["blade_az_el"]
    return {
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (UP_W * 0.75 + LEFT_W * 0.4).normalized() if f <= 12 else LEFT_W,
        "hand_l_mode": v["hl_xyz"],
        "hand_l_palm": RIGHT_W,
        "elbow_l_bias": Vector((0.16, 0.15, -0.10)),
        "foot_l": Vector((CX + 0.15, CY - 0.18, 0.09)),
        "foot_r": Vector((CX - 0.15, CY + 0.16, 0.09)),
        "cape_flare": v["cape_flare"],
    }


# ---------------- Sekiro Defense & 4-Way Dodge Clips (In-Place: capsule impulse in C++) ----------------

def anim_block_raise(f, N):
    # 10f (0.333s): Snap into crisp two-handed high diagonal parry guard shielding chest/face.
    tracks = {
        "pelvis_off": [(0, Vector((0, 0, -0.03)), "SMOOTH"), (4, Vector((0, 0.02, -0.07)), "OUT"), (9, Vector((0, 0.01, -0.06)), "SMOOTH")],
        "pelvis_ypr": [(0, (0, 2, 0), "SMOOTH"), (9, (-14, 8, -2), "OUT")],
        "torso_ypr":  [(0, (0, 2, 0), "SMOOTH"), (9, (-20, 10, -2), "OUT")],
        "grip_xyz": [
            (0, Vector((CX - 0.24, CY - 0.26, 1.02)), "SMOOTH"),
            (4, Vector((CX - 0.14, CY - 0.36, 1.24)), "SNAP"),
            (9, Vector((CX - 0.12, CY - 0.34, 1.22)), "SMOOTH"),
        ],
        "blade_az_el": [(0, (-10, 18), "SMOOTH"), (4, (44, 52), "SNAP"), (9, (40, 48), "SMOOTH")],
        "hl_xyz": [
            (0, Vector((CX + 0.24, CY - 0.22, 1.00)), "SMOOTH"),
            (4, Vector((CX + 0.06, CY - 0.42, 1.28)), "SNAP"),
            (9, Vector((CX + 0.06, CY - 0.40, 1.26)), "SMOOTH"),
        ],
        "cape_flare": [(0, 4.0, "SMOOTH"), (9, 8.0, "OUT")],
    }
    v = build_key_interpolator(tracks, f)
    baz, bel = v["blade_az_el"]
    return {
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (LEFT_W * 0.6 + BACK_W * 0.6).normalized(),
        "hand_l_mode": v["hl_xyz"],
        "hand_l_palm": RIGHT_W,
        "elbow_r_bias": Vector((-0.18, -0.06, -0.10)),
        "elbow_l_bias": Vector((0.18, -0.06, -0.10)),
        "foot_l": Vector((CX + 0.17, CY - 0.18, 0.09)),
        "foot_r": Vector((CX - 0.17, CY + 0.16, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_block_deflect(f, N):
    # 12f (0.400s): Crisp Sekiro perfect-parry snap — punches blade forward-right off-line, locks straight back into guard!
    tracks = {
        "pelvis_off": [(0, Vector((0, 0.01, -0.06)), "SMOOTH"), (2, Vector((-0.03, -0.06, -0.09)), "SNAP"), (11, Vector((0, 0.01, -0.06)), "SMOOTH")],
        "pelvis_ypr": [(0, (-14, 8, -2), "SMOOTH"), (2, (12, 12, 3), "SNAP"), (11, (-14, 8, -2), "OUT")],
        "torso_ypr":  [(0, (-20, 10, -2), "SMOOTH"), (2, (18, 16, 4), "SNAP"), (11, (-20, 10, -2), "OUT")],
        "grip_xyz": [
            (0,  Vector((CX - 0.14, CY - 0.36, 1.20)), "SMOOTH"),
            (2,  Vector((CX - 0.30, CY - 0.52, 1.22)), "SNAP"),
            (6,  Vector((CX - 0.22, CY - 0.44, 1.21)), "OUT"),
            (11, Vector((CX - 0.14, CY - 0.36, 1.20)), "SMOOTH"),
        ],
        "blade_az_el": [(0, (40, 46), "SMOOTH"), (2, (-58, 38), "SNAP"), (6, (18, 46), "OUT"), (11, (40, 46), "SMOOTH")],
        "hl_xyz": [
            (0,  Vector((CX + 0.08, CY - 0.40, 1.24)), "SMOOTH"),
            (2,  Vector((CX + 0.26, CY - 0.44, 1.22)), "SNAP"),
            (11, Vector((CX + 0.08, CY - 0.40, 1.24)), "OUT"),
        ],
        "cape_flare": [(0, 8.0, "SMOOTH"), (2, 18.0, "SNAP"), (11, 8.0, "SMOOTH")],
    }
    v = build_key_interpolator(tracks, f)
    baz, bel = v["blade_az_el"]
    return {
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (LEFT_W * 0.6 + BACK_W * 0.6).normalized(),
        "hand_l_mode": v["hl_xyz"],
        "hand_l_palm": RIGHT_W,
        "elbow_r_bias": Vector((-0.18, -0.06, -0.08)),
        "elbow_l_bias": Vector((0.18, -0.06, -0.08)),
        "foot_l": Vector((CX + 0.18, CY - 0.19, 0.09)),
        "foot_r": Vector((CX - 0.18, CY + 0.17, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_block_hit(f, N):
    # 12f (0.400s): Heavy blocked impact absorption — hips drop -9cm, guard holds firm and springs back.
    tracks = {
        "pelvis_off": [(0, Vector((0, 0.01, -0.06)), "SMOOTH"), (3, Vector((0.02, 0.06, -0.11)), "SNAP"), (11, Vector((0, 0.01, -0.06)), "OUT")],
        "pelvis_ypr": [(0, (-14, 8, -2), "SMOOTH"), (3, (-22, -4, -4), "SNAP"), (11, (-14, 8, -2), "OUT")],
        "torso_ypr":  [(0, (-20, 10, -2), "SMOOTH"), (3, (-28, -8, -5), "SNAP"), (11, (-20, 10, -2), "OUT")],
        "grip_xyz": [
            (0,  Vector((CX - 0.12, CY - 0.34, 1.22)), "SMOOTH"),
            (3,  Vector((CX - 0.10, CY - 0.28, 1.14)), "SNAP"),
            (11, Vector((CX - 0.12, CY - 0.34, 1.22)), "OUT"),
        ],
        "blade_az_el": [(0, (40, 48), "SMOOTH"), (3, (56, 40), "SNAP"), (11, (40, 48), "OUT")],
        "hl_xyz": [
            (0,  Vector((CX + 0.06, CY - 0.40, 1.26)), "SMOOTH"),
            (3,  Vector((CX + 0.04, CY - 0.34, 1.18)), "SNAP"),
            (11, Vector((CX + 0.06, CY - 0.40, 1.26)), "OUT"),
        ],
        "cape_flare": [(0, 8.0, "SMOOTH"), (3, 14.0, "SNAP"), (11, 8.0, "OUT")],
    }
    v = build_key_interpolator(tracks, f)
    baz, bel = v["blade_az_el"]
    return {
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": (LEFT_W * 0.6 + BACK_W * 0.6).normalized(),
        "hand_l_mode": v["hl_xyz"],
        "hand_l_palm": RIGHT_W,
        "foot_l": Vector((CX + 0.18, CY - 0.18, 0.09)),
        "foot_r": Vector((CX - 0.18, CY + 0.18, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def anim_block_guard_break(f, N):
    # 26f (0.867s): Posture shattered open — knees bend deep (-18cm hip drop), weapon flung wide-right, chest thrown back exposed.
    tracks = {
        "pelvis_off": [(0, Vector((0, 0.01, -0.06)), "SMOOTH"), (5, Vector((0, 0.09, -0.18)), "SNAP"),
                       (14, Vector((0, 0.06, -0.17)), "SMOOTH"), (25, Vector((0, 0, -0.05)), "OUT")],
        "pelvis_ypr": [(0, (-14, 8, -2), "SMOOTH"), (5, (-28, -16, -5), "SNAP"), (14, (-20, -10, -3), "SMOOTH"), (25, (0, 4, 0), "OUT")],
        "torso_ypr":  [(0, (-20, 10, -2), "SMOOTH"), (5, (-38, -22, -7), "SNAP"), (14, (-28, -14, -4), "SMOOTH"), (25, (0, 4, 0), "OUT")],
        "grip_xyz": [
            (0,  Vector((CX - 0.12, CY - 0.34, 1.22)), "SMOOTH"),
            (5,  Vector((CX - 0.56, CY - 0.04, 1.06)), "SNAP"),
            (14, Vector((CX - 0.48, CY - 0.12, 0.92)), "SMOOTH"),
            (25, Vector((CX - 0.20, CY - 0.28, 1.04)), "OUT"),
        ],
        "blade_az_el": [(0, (40, 48), "SMOOTH"), (5, (-98, -18), "SNAP"), (14, (-80, -32), "SMOOTH"), (25, (10, 12), "OUT")],
        "hl_xyz": [
            (0,  Vector((CX + 0.06, CY - 0.40, 1.26)), "SMOOTH"),
            (5,  Vector((CX + 0.46, CY - 0.10, 1.10)), "SNAP"),
            (14, Vector((CX + 0.38, CY - 0.14, 0.98)), "SMOOTH"),
            (25, Vector((CX + 0.24, CY - 0.24, 1.02)), "OUT"),
        ],
        "cape_flare": [(0, 8.0, "SMOOTH"), (5, 24.0, "SNAP"), (25, 6.0, "OUT")],
    }
    v = build_key_interpolator(tracks, f)
    baz, bel = v["blade_az_el"]
    return {
        "pelvis_off": v["pelvis_off"],
        "pelvis_ypr": v["pelvis_ypr"],
        "torso_ypr": v["torso_ypr"],
        "grip_pos": v["grip_xyz"],
        "blade_dir": swing_arc_dir(baz, bel),
        "palm_hint": RIGHT_W,
        "hand_l_mode": v["hl_xyz"],
        "hand_l_palm": LEFT_W,
        "foot_l": Vector((CX + 0.24, CY - 0.14, 0.09)),
        "foot_r": Vector((CX - 0.24, CY + 0.28, 0.09)),
        "cape_flare": v["cape_flare"],
    }


def _bump(f, a, b, c):
    """0 before a, smooth rise to 1 at b, smooth fall to 0 at c (frames)."""
    if f <= a or f >= c:
        return 0.0
    return ease_in_out((f - a) / max(1e-6, b - a)) if f <= b else ease_in_out((c - f) / max(1e-6, c - b))


def _anim_dodge_step(f, N, lean_ypr, p_dip, fl_off, fr_off, grip_p, blade_ae):
    # 2026-12-10 combat-feel re-key (was a symmetric sine with the feet 10 cm off the ground while the capsule slid 3 m):
    # f0-2 coil (crouch, weight back), f3-11 AIRBORNE burst (both feet clear of the ground, so nothing can skate; the game's
    # speed curve is 0->peak in 0.04 s then eases out, so the capsule is still moving ~0.27 s = f11 at game rate 1.4),
    # f11-15 landing compression, f16-21 rise to the guard (matches the old end pose so the blend out stays clean).
    s_arc = _bump(f, 1.0, 6.0, 16.0)                 # lean / stretch envelope
    air = ease_in_out((f - 2.0) / 2.0) * (1.0 - ease_in_out((f - 10.0) / 2.5))   # feet off the ground f2-12
    antic = _bump(f, -1.0, 1.5, 4.0)                 # coil before the launch
    land = _bump(f, 10.5, 13.0, 18.0)                # landing compression
    pel = (Vector((p_dip[0], p_dip[1], p_dip[2])) * s_arc + Vector((0, 0, -0.05))
           + Vector((0, 0.04 * antic, -0.07 * antic - 0.11 * land)))
    f_lift_l = 0.09 + 0.17 * air
    f_lift_r = 0.09 + 0.13 * air
    co = chest_origin(pel)
    return {
        "pelvis_off": pel,
        "pelvis_ypr": (lean_ypr[0] * s_arc, 6.0 + lean_ypr[1] * s_arc, lean_ypr[2] * s_arc),
        "torso_ypr":  (lean_ypr[0] * 1.25 * s_arc, 8.0 + lean_ypr[1] * 1.3 * s_arc, lean_ypr[2] * 1.2 * s_arc),
        "grip_pos": Vector((co.x + grip_p[0], co.y + grip_p[1], co.z + grip_p[2])),
        "blade_dir": swing_arc_dir(blade_ae[0], blade_ae[1]),
        "palm_hint": LEFT_W,
        "hand_l_mode": Vector((co.x + 0.34, co.y - 0.32, co.z - 0.18)),
        "foot_l": Vector((CX + 0.16 + fl_off[0] * air * 1.4, CY - 0.15 + fl_off[1] * air * 1.4, f_lift_l)),
        "foot_r": Vector((CX - 0.16 + fr_off[0] * air * 1.4, CY + 0.15 + fr_off[1] * air * 1.4, f_lift_r)),
        "cape_flare": 8.0 + 18.0 * max(s_arc, land),
    }


def anim_dodge_fwd(f, N):
    return _anim_dodge_step(f, N, lean_ypr=(8, 22, 0), p_dip=(0.0, -0.06, -0.08),
                            fl_off=(0.02, -0.18), fr_off=(-0.02, 0.18),
                            grip_p=(-0.30, 0.04, -0.22), blade_ae=(-142, -16))


def anim_dodge_back(f, N):
    return _anim_dodge_step(f, N, lean_ypr=(-6, 12, 0), p_dip=(0.0, 0.05, -0.07),
                            fl_off=(0.02, 0.16), fr_off=(-0.02, -0.14),
                            grip_p=(-0.22, -0.32, -0.12), blade_ae=(32, 34))


def anim_dodge_left(f, N):
    return _anim_dodge_step(f, N, lean_ypr=(-14, 10, -14), p_dip=(0.08, -0.02, -0.09),
                            fl_off=(0.16, -0.04), fr_off=(-0.10, 0.06),
                            grip_p=(-0.28, -0.22, -0.16), blade_ae=(-55, 22))


def anim_dodge_right(f, N):
    return _anim_dodge_step(f, N, lean_ypr=(14, 10, 14), p_dip=(-0.08, -0.02, -0.09),
                            fl_off=(0.10, 0.06), fr_off=(-0.16, -0.04),
                            grip_p=(-0.14, -0.36, -0.10), blade_ae=(44, 38))


def _with_lead_step(fn, strike_f, step=0.14, back_start=None):
    """2026-12-10 combat feel: the lead (left) foot lifts at strike_f-4 and plants forward by `step` m at strike_f (the body
    drives into the blow), holds through the follow-through, then eases back to stance by the last frame. Timing of the
    blow itself is unchanged (damage windows stay put)."""
    def wrapped(f, N):
        d = fn(f, N)
        up = ease_in_out((f - (strike_f - 4.0)) / 4.0)
        bs = back_start if back_start is not None else strike_f + 6.0
        down = ease_in_out((f - bs) / max(1.0, (N - 1) - bs))
        e = up * (1.0 - down)
        lift = 0.09 * math.sin(math.pi * clamp((f - (strike_f - 4.0)) / 4.0, 0.0, 1.0))
        base = d["foot_l"]
        d["foot_l"] = Vector((base.x, base.y - step * e, base.z + lift))
        return d
    return wrapped


CLIPS = [
    ("EW_MM_Sword_Light01",      26, _with_lead_step(anim_light01, 8)),
    ("EW_MM_Sword_Light02",      26, _with_lead_step(anim_light02, 8)),
    ("EW_MM_Sword_Light03",      32, _with_lead_step(anim_light03, 10)),
    ("EW_MM_Sword_Heavy",        34, anim_heavy),
    ("EW_MM_Sword_Finisher",     38, anim_finisher),
    ("EW_MM_Sword_Charged",      48, anim_charged),
    ("EW_MM_Sword_RisingSlash",  28, anim_rising_slash),
    ("EW_MM_Sword_Cleave",       32, anim_cleave),
    ("EW_MM_Sword_Skyfall",      34, anim_skyfall),
    ("EW_MM_Sword_Earthshaker",  38, anim_earthshaker),
    ("EW_MM_Sword_DashStrike",   24, anim_dash_strike),
    ("EW_MM_Sword_EvasiveSlash", 24, anim_evasive_slash),
    ("EW_MM_Sword_Riposte",      32, anim_riposte),
    ("EW_MM_Block_Raise",        10, anim_block_raise),
    ("EW_MM_Block_Deflect",      12, anim_block_deflect),
    ("EW_MM_Block_Hit",          12, anim_block_hit),
    ("EW_MM_Block_GuardBreak",   26, anim_block_guard_break),
    ("EW_MM_Dodge_Fwd",          22, anim_dodge_fwd),
    ("EW_MM_Dodge_Back",         22, anim_dodge_back),
    ("EW_MM_Dodge_Left",         22, anim_dodge_left),
    ("EW_MM_Dodge_Right",        22, anim_dodge_right),
]


def setup_preview_sword(arm):
    if "SwordLow" in bpy.data.objects:
        bpy.data.objects["SwordLow"].hide_render = True
        bpy.data.objects["SwordLow"].hide_viewport = True
    for o in list(bpy.data.objects):
        if o.name.startswith("Preview_EW_Sword"):
            bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.import_scene.fbx(filepath=SWORD_FBX)
    sw = [o for o in bpy.context.selected_objects if o.type == 'MESH'][0]
    sw.name = "Preview_EW_Sword"
    sw.parent = arm
    sw.parent_type = 'BONE'
    sw.parent_bone = "weapon_r"
    sw.matrix_parent_inverse = Matrix.Identity(4)
    rot_mat = Matrix(((0.0, 0.0, 1.0), (1.0, 0.0, 0.0), (0.0, 1.0, 0.0)))
    sw.rotation_mode = 'XYZ'
    sw.rotation_euler = rot_mat.to_euler('XYZ')
    grip_shift = rot_mat @ Vector((0.06, 0.0, 0.0))
    sw.location = Vector((-0.028, -0.080, -0.014)) + grip_shift
    return sw


def export_action_fbx(arm, action, out_path):
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.select_all(action='DESELECT')
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    arm.animation_data.action = action
    if hasattr(action, "slots") and len(action.slots) > 0:
        try:
            arm.animation_data.action_slot = action.slots[0]
        except Exception:
            pass
    f_start, f_end = action.frame_range
    bpy.context.scene.render.fps = FPS
    bpy.context.scene.render.fps_base = 1.0
    bpy.context.scene.frame_start = int(round(f_start))
    bpy.context.scene.frame_end = int(round(f_end))
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        object_types={'ARMATURE'},
        use_mesh_modifiers=False,
        add_leaf_bones=False,
        bake_anim=True,
        bake_anim_use_all_bones=True,
        bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True,
        bake_anim_step=1.0,
        bake_anim_simplify_factor=0.0,
        axis_forward='-Z',
        axis_up='Y',
        apply_scale_options='FBX_SCALE_ALL',
        mesh_smooth_type='OFF',
    )


def setup_render_rig():
    bpy.context.scene.render.engine = 'BLENDER_EEVEE'
    bpy.context.scene.render.resolution_x = 320
    bpy.context.scene.render.resolution_y = 320
    if bpy.context.scene.world:
        bg = bpy.context.scene.world.node_tree.nodes.get("Background")
        if bg:
            bg.inputs[0].default_value = (0.04, 0.05, 0.07, 1.0)
            bg.inputs[1].default_value = 0.6
    for o in list(bpy.data.objects):
        if o.type in {'LIGHT', 'CAMERA'} and o.name.startswith("QA_"):
            bpy.data.objects.remove(o, do_unlink=True)
    ld = bpy.data.lights.new("QA_Key", type='SUN')
    ld.energy = 3.2
    lo = bpy.data.objects.new("QA_Key", ld)
    lo.rotation_euler = (math.radians(42), math.radians(-18), math.radians(32))
    bpy.context.collection.objects.link(lo)
    fd = bpy.data.lights.new("QA_Fill", type='SUN')
    fd.energy = 1.0
    fo = bpy.data.objects.new("QA_Fill", fd)
    fo.rotation_euler = (math.radians(55), math.radians(25), math.radians(-120))
    bpy.context.collection.objects.link(fo)
    cd = bpy.data.cameras.new("QA_Cam")
    cam = bpy.data.objects.new("QA_Cam", cd)
    bpy.context.collection.objects.link(cam)
    bpy.context.scene.camera = cam
    return cam


def _pack_contact_sheet(paths, out_png, cols=3):
    import numpy as np
    if not paths:
        return
    tiles = []
    for p in paths:
        img = bpy.data.images.load(p, check_existing=False)
        w, h = img.size[0], img.size[1]
        buf = np.empty(w * h * 4, dtype=np.float32)
        img.pixels.foreach_get(buf)
        bpy.data.images.remove(img)
        tiles.append(np.ascontiguousarray(buf.reshape((h, w, 4))[::-1]))
    th, tw, _ = tiles[0].shape
    rows = (len(tiles) + cols - 1) // cols
    canvas = np.zeros((rows * th, cols * tw, 4), dtype=np.float32)
    canvas[..., 3] = 1.0
    for idx, tile in enumerate(tiles):
        r, c = divmod(idx, cols)
        canvas[r * th:(r + 1) * th, c * tw:(c + 1) * tw] = tile
    out_img = bpy.data.images.new("SheetTmp", width=cols * tw, height=rows * th, alpha=True)
    out_img.pixels.foreach_set(canvas[::-1].ravel())
    out_img.filepath_raw = out_png
    out_img.file_format = 'PNG'
    out_img.save()
    bpy.data.images.remove(out_img)


def render_key_poses(arm, actions_dict, cam):
    os.makedirs(SHOT_DIR, exist_ok=True)
    groups = {
        "sheet_attacks_1.png": [
            ("EW_MM_Sword_Light01", 8, "L1"), ("EW_MM_Sword_Light02", 8, "L2"), ("EW_MM_Sword_Light03", 10, "L3"),
            ("EW_MM_Sword_Heavy", 11, "Hvy"), ("EW_MM_Sword_Charged", 12, "ChgHold"), ("EW_MM_Sword_Charged", 28, "ChgHit"),
            ("EW_MM_Sword_Finisher", 14, "Fin"), ("EW_MM_Sword_RisingSlash", 9, "Rise"), ("EW_MM_Sword_Cleave", 11, "Clv"),
        ],
        "sheet_defense_dodge.png": [
            ("EW_MM_Block_Raise", 9, "Blk"), ("EW_MM_Block_Deflect", 2, "Parry"), ("EW_MM_Block_Hit", 3, "BlkHit"),
            ("EW_MM_Block_GuardBreak", 5, "Brk"), ("EW_MM_Dodge_Fwd", 11, "DFwd"), ("EW_MM_Dodge_Back", 11, "DBk"),
            ("EW_MM_Dodge_Left", 11, "DLft"), ("EW_MM_Dodge_Right", 11, "DRgt"), ("EW_MM_Sword_Riposte", 9, "Rip"),
        ],
    }
    for sheet_name, entries in groups.items():
        shot_paths = []
        for clip_name, fr, tag in entries:
            act = actions_dict[clip_name]
            arm.animation_data.action = act
            if hasattr(act, "slots") and len(act.slots) > 0:
                try:
                    arm.animation_data.action_slot = act.slots[0]
                except Exception:
                    pass
            bpy.context.scene.frame_set(fr)
            bpy.context.view_layer.update()
            pelvis_pos = (arm.matrix_world @ arm.pose.bones["pelvis"].head)
            eye = Vector((pelvis_pos.x - 1.9, pelvis_pos.y - 2.6, pelvis_pos.z + 0.55))
            tgt = Vector((pelvis_pos.x, pelvis_pos.y - 0.15, pelvis_pos.z + 0.15))
            cam.location = eye
            cam.rotation_euler = (tgt - eye).to_track_quat('-Z', 'Y').to_euler()
            out_tile = os.path.join(SHOT_DIR, f"{clip_name}_f{fr:02d}_{tag}.png")
            bpy.context.scene.render.filepath = out_tile
            bpy.ops.render.render(write_still=True)
            shot_paths.append(out_tile)
        _pack_contact_sheet(shot_paths, os.path.join(SHOT_DIR, sheet_name), cols=3)


def main():
    bpy.ops.wm.open_mainfile(filepath=BLEND_PATH)
    arm = bpy.data.objects[ARMATURE_NAME]
    setup_preview_sword(arm)
    bpy.context.scene.render.fps = FPS
    bpy.context.scene.render.fps_base = 1.0

    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='POSE')
    solver = RigSolver(arm)

    actions = {}
    for clip_name, nf, fn in CLIPS:
        act = evaluate_and_keyframe(solver, clip_name, nf, fn)
        actions[clip_name] = act
        bpy.context.scene.frame_set(nf)
        bpy.context.view_layer.update()
        delta_cm = -(arm.pose.bones["root"].head.y - 0.03) * 100.0
        print(f"BUILT {clip_name:24s} frames={nf:2d} len={nf/FPS:.3f}s rootFwd={delta_cm:.1f}cm")

    bpy.ops.object.mode_set(mode='OBJECT')
    os.makedirs(EXPORT_DIR, exist_ok=True)
    for clip_name, _, _ in CLIPS:
        fbx_path = os.path.join(EXPORT_DIR, f"{clip_name}.fbx")
        export_action_fbx(arm, actions[clip_name], fbx_path)
        print(f"EXPORTED {fbx_path}")

    if os.environ.get("NAGARA_SKIP_RENDER") != "1":
        cam = setup_render_rig()
        render_key_poses(arm, actions, cam)
    bpy.ops.wm.save_as_mainfile(filepath=BLEND_PATH)
    print(f"SAVED {BLEND_PATH} with {len(actions)} sword + defense/dodge actions.")


if __name__ == "__main__":
    main()
