"""Create the IK Rigs and the retargeter that carry the Mannequin animations onto the Eternal Warrior.
Run headless: run_game.ps1 -Script hero_retarget.py   (step 1: rigs and chain map; the batch retarget is hero_retarget_anims.py)
"""
import unreal

DEST = "/Game/Characters/EternalWarrior/Rig"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
SRC_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
DST_MESH = "/Game/Characters/EternalWarrior/EW_Hero_Body"


def log(msg):
    unreal.log("NAGARA: " + msg)


def make_rig(name, mesh_path):
    path = f"{DEST}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    rig = unreal.IKRigDefinitionFactory.create_new_ik_rig_asset(DEST, name)
    ctrl = unreal.IKRigController.get_controller(rig)
    mesh = assets.load_asset(mesh_path)
    log("%s set mesh: %s" % (name, ctrl.set_skeletal_mesh(mesh)))
    log("%s auto chains: %s" % (name, ctrl.apply_auto_generated_retarget_definition()))
    for ch in ctrl.get_retarget_chains():
        log("  chain %s: %s -> %s" % (ch.chain_name, ctrl.get_retarget_chain_start_bone(ch.chain_name), ctrl.get_retarget_chain_end_bone(ch.chain_name)))
    log("%s retarget root: %s" % (name, ctrl.get_retarget_root()))
    # the Mannequin clips keep their forward travel in the root bone; without this the retargeter moves it into the pelvis
    # and the mesh runs ahead of the capsule (rubber-band loop)
    try:
        log("%s set root motion bone: %s" % (name, ctrl.set_root_motion_bone("root")))
        log("%s root motion bone now: %s" % (name, ctrl.get_root_motion_bone()))
    except Exception as e:
        log("%s root motion bone failed: %s" % (name, str(e)[:120]))
    assets.save_loaded_asset(rig, False)
    return rig


src = make_rig("IK_Mannequin_Src", SRC_MESH)
dst = make_rig("IK_EW_Hero", DST_MESH)
log("DONE")
