"""Create RTG_Mannequin_to_EW (IK Retargeter) and retarget the Mannequin animations onto the Eternal Warrior.
Needs hero_import.py and hero_retarget.py to have run. Output: /Game/Characters/EternalWarrior/Anims.
Run headless: run_game.ps1 -Script hero_retarget_anims.py
"""
import unreal

BASE = "/Game/Characters/EternalWarrior"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
SRC_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
DST_MESH = BASE + "/EW_Hero_Body"


def log(msg):
    unreal.log("NAGARA: " + msg)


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
for r in result[:60]:
    log("  " + str(r.package_name))
log("DONE")
