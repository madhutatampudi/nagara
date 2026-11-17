"""Retarget what the PLAYER needs onto the hero: the locomotion anim blueprint (ABP_Unarmed) and the hit reactions.
Needs hero_retarget_anims.py to have created RTG_Mannequin_to_EW. Output: /Game/Characters/EternalWarrior/Anims (prefix EW_).
Run headless: run_game.ps1 -Script hero_retarget_player.py
"""
import unreal

BASE = "/Game/Characters/EternalWarrior"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
SRC_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
DST_MESH = BASE + "/EW_Hero_Body"


def log(msg):
    unreal.log("NAGARA: " + msg)


rtg = assets.load_asset(BASE + "/Rig/RTG_Mannequin_to_EW")
want = ["/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"]
for p in assets.list_assets("/Game/Characters/Mannequins/Anims/Rifle/HitReact", recursive=True, include_folder=False):
    want.append(p.split(".")[0])
data = []
for w in want:
    d = assets.find_asset_data(w)
    log("%s -> %s" % (w, d.asset_class_path.asset_name))
    data.append(d)
result = unreal.IKRetargetBatchOperation.duplicate_and_retarget(
    data, assets.load_asset(SRC_MESH), assets.load_asset(DST_MESH), rtg, "", "", "EW_", "", BASE + "/Anims", False, True, True)
assets.save_directory(BASE + "/Anims", False, True)
log("retargeted: %d" % len(result))
for r in result:
    log("  " + str(r.package_name))
log("DONE")
