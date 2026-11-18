"""Create RTG_Mannequin_to_EW (IK Retargeter) and retarget the Mannequin animations onto the Eternal Warrior.
Needs hero_import.py and hero_retarget.py to have run. Output: /Game/Characters/EternalWarrior/Anims.
Run headless: run_game.ps1 -Script hero_retarget_anims.py
"""
import unreal

import math

BASE = "/Game/Characters/EternalWarrior"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
SRC_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
DST_MESH = BASE + "/EW_Hero_Body"

# ARM CLEARANCE (2026-11-18). The retarget copies the Mannequin's arm directions exactly (auto align), but the hero's
# armoured torso and cloak are far wider than the Mannequin's, so at rest the hands and forearms sink into the body.
# The fix lives in the TARGET retarget pose: each upper arm is swung out (abducted) by this many degrees, so every
# retargeted clip carries its arms that much further from the body. Rebuilt from scratch on every run (the pose is
# reset first), so re-running this script reproduces it and never stacks it. The anim instance adds ArmSpreadIdle
# (4 deg) on top at runtime, plus a torso-clearance guard (UNagaraHeroAnimInstance, Humanize.bArmClearance).
ARM_OUT_DEG = {"upperarm_l": 10.0, "upperarm_r": 10.0}
# self-check: hands / forearms of the retargeted idle must stay at least this far (cm, horizontal) from the
# pelvis->spine_03 line. A starting guess for the armour's half-width plus the hand; the screenshot is the real test.
ARM_CLEAR_CM = 22.0
IDLE_SRC = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"
IDLE_DST = BASE + "/Anims/EW_MM_Idle"
TGT = unreal.RetargetSourceOrTarget.TARGET


def log(msg):
    unreal.log("NAGARA: " + msg)


# --- small quaternion helpers (x, y, z, w); qmul(a, b) = FQuat a * b (b applied first)
def q_of(q):
    return (q.x, q.y, q.z, q.w)


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def qinv(a):
    return (-a[0], -a[1], -a[2], a[3])


def qaxis(axis, deg):
    n = math.sqrt(sum(c * c for c in axis)) or 1.0
    s = math.sin(math.radians(deg) * 0.5)
    return (axis[0] / n * s, axis[1] / n * s, axis[2] / n * s, math.cos(math.radians(deg) * 0.5))


def v_of(v):
    return (v.x, v.y, v.z)


def vsub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def vdot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def vcross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def horiz_from_axis(p, a, b):
    """distance from p to the line a->b, measured in the plane perpendicular to that line (cm)"""
    u = vsub(b, a)
    n = math.sqrt(vdot(u, u)) or 1.0
    u = (u[0] / n, u[1] / n, u[2] / n)
    d = vsub(p, a)
    t = vdot(d, u)
    r = (d[0] - u[0] * t, d[1] - u[1] * t, d[2] - u[2] * t)
    return math.sqrt(vdot(r, r)), r


def _set_pose(E, pose, t, bone):
    r = E.set_bone_pose(pose, t, bone, unreal.AnimPoseSpaces.LOCAL)   # ref param: newer bindings return the pose
    return r if isinstance(r, unreal.AnimPose) else pose


def apply_arm_clearance(ctrl):
    """Swing each upper arm out by ARM_OUT_DEG on the target retarget pose, on top of what auto align stored.
    The retargeter applies offsets as Local = RefLocal * Delta (IKRetargetProcessor.cpp), so a component-space swing R
    of a bone whose retarget-pose global rotation is G becomes Delta_new = Delta_old * (G^-1 * R * G)."""
    E = unreal.AnimPoseExtensions
    skel = assets.load_asset(DST_MESH).get_editor_property("skeleton")
    pose = E.get_reference_pose(skel)
    names = [str(n) for n in E.get_bone_names(pose)]
    # rebuild the current target retarget pose (ref pose + every stored offset) so G is the pose the retargeter uses
    for b in names:
        d = q_of(ctrl.get_rotation_offset_for_retarget_pose_bone(b, TGT))
        if abs(d[3]) > 0.999999:
            continue
        loc = E.get_ref_bone_pose(pose, b, unreal.AnimPoseSpaces.LOCAL)
        t = unreal.Transform()
        t.translation = loc.translation
        t.rotation = unreal.Quat(*qmul(q_of(loc.rotation), d))
        t.scale3d = loc.scale3d
        pose = _set_pose(E, pose, t, b)
    W = unreal.AnimPoseSpaces.WORLD
    for need in ("pelvis", "spine_03"):
        if need not in names:
            log("ARM CLEARANCE skipped: no %s bone" % need)
            return
    pel = v_of(E.get_bone_pose(pose, "pelvis", W).translation)
    chest = v_of(E.get_bone_pose(pose, "spine_03", W).translation)
    for upper, deg in ARM_OUT_DEG.items():
        side = upper[-2:]
        hand = "hand" + side
        if upper not in names or hand not in names or abs(deg) < 0.01:
            log("ARM CLEARANCE %s skipped (bone missing or 0 deg)" % upper)
            continue
        g_t = E.get_bone_pose(pose, upper, W)
        g = q_of(g_t.rotation)
        sh = v_of(g_t.translation)
        arm = vsub(v_of(E.get_bone_pose(pose, hand, W).translation), sh)
        _, out = horiz_from_axis(sh, pel, chest)          # from the torso line out to this shoulder: "away from the body"
        axis = vcross(arm, out)                           # rotating arm about arm x out moves it toward out
        r = qaxis(axis, deg)
        old = q_of(ctrl.get_rotation_offset_for_retarget_pose_bone(upper, TGT))
        new = qmul(old, qmul(qinv(g), qmul(r, g)))
        ctrl.set_rotation_offset_for_retarget_pose_bone(upper, unreal.Quat(*new), TGT)
        log("ARM CLEARANCE %s out %.1f deg (offset %s -> %s)" % (upper, deg, tuple(round(c, 3) for c in old), tuple(round(c, 3) for c in new)))


def idle_clearance(anim_path):
    """min horizontal distance (cm) of each hand / forearm from the pelvis->spine_03 line over the clip"""
    an = assets.load_asset(anim_path) if assets.does_asset_exist(anim_path) else None
    if an is None:
        return None
    E = unreal.AnimPoseExtensions
    W = unreal.AnimPoseSpaces.WORLD
    T = an.get_editor_property("sequence_length")
    out = {}
    for k in range(13):
        p = E.get_anim_pose_at_time(an, T * k / 12.0, unreal.AnimPoseEvaluationOptions())
        a = v_of(E.get_bone_pose(p, "pelvis", W).translation)
        b = v_of(E.get_bone_pose(p, "spine_03", W).translation)
        for bone in ("hand_l", "hand_r", "lowerarm_l", "lowerarm_r"):
            d, _ = horiz_from_axis(v_of(E.get_bone_pose(p, bone, W).translation), a, b)
            out[bone] = min(out.get(bone, 1e9), d)
    return out


# --- retargeter asset
name = "RTG_Mannequin_to_EW"
path = BASE + "/Rig/" + name
rtg = assets.load_asset(path) if assets.does_asset_exist(path) else None
if rtg is None:
    factory = None
    for fname in ("IKRetargetFactory", "IKRetargeterFactory"):
        if hasattr(unreal, fname):
            factory = getattr(unreal, fname)()
            log("factory " + fname)
            break
    rtg = tools.create_asset(name, BASE + "/Rig", unreal.IKRetargeter, factory)
log("retargeter: %s" % rtg)
ctrl = unreal.IKRetargeterController.get_controller(rtg)
src_rig = assets.load_asset(BASE + "/Rig/IK_Mannequin_Src")
dst_rig = assets.load_asset(BASE + "/Rig/IK_EW_Hero")
try:
    ctrl.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, src_rig)
    log("source rig set")
except Exception as e:
    log("set_ik_rig SOURCE failed: %s" % e)
try:
    # the TARGET rig must be set on the retargeter itself. Without it every FK chain is silently skipped and only the pelvis
    # animates (a fresh retargeter has no target rig; an old one kept it, which hid this).
    ctrl.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, dst_rig)
    log("target rig set")
except Exception as e:
    log("set_ik_rig TARGET failed: %s" % e)
try:
    ctrl.remove_all_ops()
    ctrl.add_default_ops()
except Exception as e:
    log("add_default_ops: %s" % e)
try:
    ctrl.assign_ik_rig_to_all_ops(unreal.RetargetSourceOrTarget.TARGET, dst_rig)
    log("target rig assigned to ops")
except Exception as e:
    log("assign_ik_rig_to_all_ops failed: %s" % e)
for mode_name in ("EXACT", "FUZZY"):
    mode = getattr(getattr(unreal, "AutoMapChainType", None), mode_name, None)
    if mode is not None:
        try:
            ctrl.auto_map_chains(mode, True)
            log("auto_map_chains " + mode_name)
            break
        except Exception as e:
            log("auto_map_chains %s failed: %s" % (mode_name, e))
# start the target retarget pose from the reference pose every run, so the arm clearance below never stacks
try:
    _pose_name = ctrl.get_current_retarget_pose_name(TGT)
    ctrl.reset_retarget_pose(_pose_name, [], TGT)
    log("target retarget pose reset: %s" % _pose_name)
except Exception as e:
    log("reset_retarget_pose failed (arm clearance may stack on old offsets): %s" % e)
# align the target's retarget pose (arms, legs, spine) to the source's so the motion lands in the right places
align = getattr(unreal, "RetargetAutoAlignMethod", None)
if align is not None:
    log("align methods: " + ", ".join(n for n in dir(align) if n.isupper()))
    for nm in ("CHAIN_TO_CHAIN", "DIRECT"):
        m = getattr(align, nm, None)
        if m is not None:
            try:
                ctrl.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET, m)
                log("auto_align_all_bones " + nm)
                break
            except Exception as e:
                log("auto_align " + nm + " failed: " + str(e)[:120])
# swing the upper arms out so the hands clear the armoured torso and cloak (see ARM_OUT_DEG)
try:
    apply_arm_clearance(ctrl)
except Exception as e:
    log("ARM CLEARANCE FAILED (hands may sink into the body): %s" % e)
for _i in range(ctrl.get_num_retarget_ops()):          # every op needs its initial setup (the Root Motion op binds the target root here)
    try:
        ctrl.run_op_initial_setup(_i)
    except Exception as e:
        log("run_op_initial_setup(%d): %s" % (_i, e))
try:
    _rm = ctrl.get_op_controller(3)
    log("root motion op: source %s target root %s target pelvis %s" % (_rm.get_source_root_bone(), _rm.get_target_root_bone(), _rm.get_target_pelvis_bone()))
except Exception as e:
    log("root motion op unreadable: %s" % e)
try:
    ctrl.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, assets.load_asset(SRC_MESH))
    ctrl.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, assets.load_asset(DST_MESH))
except Exception as e:
    log("set_preview_mesh: %s" % e)
log("ops: %d" % ctrl.get_num_retarget_ops())
# list the chain mapping
try:
    for s in ctrl.get_all_chain_settings():
        log("chain settings: %s" % (s,))
except Exception as e:
    log("get_all_chain_settings: %s" % e)
assets.save_loaded_asset(rtg, False)

# --- animations to carry over
want = []
for root in ("/Game/Characters/Mannequins/Anims/Unarmed", "/Game/Characters/Mannequins/Anims/Death", "/Game/Variant_Combat/Anims", "/Game/Characters/Mannequins/Anims"):
    for p in assets.list_assets(root, recursive=True, include_folder=False):
        obj_path = p.split(".")[0]
        if obj_path in [w[0] for w in want]:
            continue
        if any(k in obj_path for k in ("/Pistol/", "/Rifle/", "/Anims/Death/")):
            if "/Death/" not in obj_path:
                continue
        data = assets.find_asset_data(obj_path)
        cls = str(data.asset_class_path.asset_name)
        if cls in ("AnimSequence", "BlendSpace", "BlendSpace1D", "AnimMontage"):
            want.append((obj_path, cls))
log("animations found: %d" % len(want))
sources = [assets.find_asset_data(w[0]) for w in want]
src_mesh = assets.load_asset(SRC_MESH)
dst_mesh = assets.load_asset(DST_MESH)
result = unreal.IKRetargetBatchOperation.duplicate_and_retarget(
    sources, src_mesh, dst_mesh, rtg, "", "", "EW_", "", BASE + "/Anims", False, True, True)
log("retargeted assets: %d" % len(result))
assets.save_directory(BASE + "/Anims", False, True)
for r in result[:60]:
    log("  " + str(r.package_name))
# self-check: a retargeted jog must move many bones, not just the pelvis (the silent failure above)
_E = unreal.AnimPoseExtensions
_an = assets.load_asset(BASE + "/Anims/EW_MF_Unarmed_Jog_Fwd")
if _an:
    _T = _an.get_editor_property("sequence_length")
    _poses = [_E.get_anim_pose_at_time(_an, _T * k / 12.0, unreal.AnimPoseEvaluationOptions()) for k in range(13)]
    _mv = 0
    for _b in _E.get_bone_names(_poses[0]):
        _q = [_E.get_bone_pose(p, _b, unreal.AnimPoseSpaces.LOCAL).rotation for p in _poses]
        if max(max(abs(x.x - _q[0].x), abs(x.y - _q[0].y), abs(x.z - _q[0].z)) for x in _q) > 0.02:
            _mv += 1
    log("SELFCHECK jog moving bones: %d (%s)" % (_mv, "OK" if _mv >= 12 else "FAIL: limbs are not animated"))
# self-check: in the retargeted idle the hands must clear the torso line (measures the OUTPUT, not the setting; an
# active hand IK goal in the retargeter would pull the hands back in and show up here). Mannequin numbers are the baseline.
try:
    _dst = idle_clearance(IDLE_DST)
    _src = idle_clearance(IDLE_SRC)
    if _dst is None:
        log("SELFCHECK idle arm clearance: %s not found" % IDLE_DST)
    else:
        _f = lambda c: " ".join("%s=%.1f" % (k, c[k]) for k in sorted(c)) if c else "n/a"
        _ok = min(_dst["hand_l"], _dst["hand_r"]) >= ARM_CLEAR_CM
        log("SELFCHECK idle arm clearance cm: hero %s | Mannequin %s" % (_f(_dst), _f(_src)))
        log("SELFCHECK idle hands vs %.0f cm: %s" % (ARM_CLEAR_CM, "OK" if _ok else "LOW: raise ARM_OUT_DEG (or check arm IK goals) and re-run"))
except Exception as e:
    log("SELFCHECK idle arm clearance failed: %s" % e)
log("DONE")
