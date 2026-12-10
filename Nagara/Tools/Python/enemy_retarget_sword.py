"""NAGARA - reverse retarget: the hero's sword clips (EW skeleton) onto the Mannequin skeleton used by raiders.
Creates Rig/RTG_EW_to_Mannequin (source IK_EW_Hero -> target IK_Mannequin_Src) and writes EN_* clips to /Game/Combat/EnemyAnims.
Mirrors hero_retarget_anims.py guards. Run: Tools/run_py.ps1 -Script enemy_retarget_sword.py  (2026-12-10)"""
import unreal
BASE = "/Game/Characters/EternalWarrior"
OUT = "/Game/Combat/EnemyAnims"
CLIPS = ["EW_MM_Sword_Light01", "EW_MM_Sword_Light02", "EW_MM_Sword_Light03", "EW_MM_Sword_Heavy", "EW_MM_Sword_Charged"]
A = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
def log(m): unreal.log("NAGARA: " + m)
path = BASE + "/Rig/RTG_EW_to_Mannequin"
rtg = A.load_asset(path) if A.does_asset_exist(path) else tools.create_asset("RTG_EW_to_Mannequin", BASE + "/Rig", unreal.IKRetargeter, unreal.IKRetargetFactory())
ctrl = unreal.IKRetargeterController.get_controller(rtg)
S, T = unreal.RetargetSourceOrTarget.SOURCE, unreal.RetargetSourceOrTarget.TARGET
src_rig = A.load_asset(BASE + "/Rig/IK_EW_Hero"); dst_rig = A.load_asset(BASE + "/Rig/IK_Mannequin_Src")
ctrl.set_ik_rig(S, src_rig); ctrl.set_ik_rig(T, dst_rig)
ctrl.remove_all_ops(); ctrl.add_default_ops()
ctrl.assign_ik_rig_to_all_ops(T, dst_rig)
ctrl.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
try:
    ctrl.reset_retarget_pose(ctrl.get_current_retarget_pose_name(T), [], T)
except Exception as e:
    log("reset pose: %s" % e)
for nm in ("CHAIN_TO_CHAIN", "DIRECT"):
    m = getattr(unreal.RetargetAutoAlignMethod, nm, None)
    if m is not None:
        try:
            ctrl.auto_align_all_bones(T, m); log("auto_align " + nm); break
        except Exception as e:
            log("auto_align %s failed %s" % (nm, e))
for i in range(ctrl.get_num_retarget_ops()):
    try: ctrl.run_op_initial_setup(i)
    except Exception as e: log("op setup %d: %s" % (i, e))
src_mesh = A.load_asset(BASE + "/EW_Hero_Body"); dst_mesh = A.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
ctrl.set_preview_mesh(S, src_mesh); ctrl.set_preview_mesh(T, dst_mesh)
for s in ctrl.get_all_chain_settings():
    log("chain: %s" % (s,))
A.save_loaded_asset(rtg)
srcs = [unreal.EditorAssetLibrary.find_asset_data(BASE + "/Anims/" + c) for c in CLIPS]
res = unreal.IKRetargetBatchOperation.duplicate_and_retarget(srcs, src_mesh, dst_mesh, rtg, "", "", "EN_", "", OUT, False, True, True)
log("retargeted %d" % len(res))
E = unreal.AnimPoseExtensions
for c in CLIPS:
    p = OUT + "/EN_" + c
    an = A.load_asset(p)
    if not an:
        log("MISSING " + p); continue
    unreal.AnimationLibrary.set_root_motion_enabled(an, False)
    an.modify(); A.save_loaded_asset(an)
    T0 = an.get_editor_property("sequence_length")
    poses = [E.get_anim_pose_at_time(an, T0 * k / 12.0, unreal.AnimPoseEvaluationOptions()) for k in range(13)]
    mv = 0
    for b in E.get_bone_names(poses[0]):
        q = [E.get_bone_pose(pp, b, unreal.AnimPoseSpaces.LOCAL).rotation for pp in poses]
        if max(max(abs(x.x - q[0].x), abs(x.y - q[0].y), abs(x.z - q[0].z)) for x in q) > 0.02: mv += 1
    log("SELFCHECK %s len=%.3f moving bones=%d %s" % (c, T0, mv, "OK" if mv >= 12 else "FAIL"))
log("DONE")
