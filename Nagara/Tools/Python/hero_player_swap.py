"""Put the Eternal Warrior in the game: BP_ThirdPersonCharacter uses his mesh, his locomotion anim blueprint, his sword,
and the combat component and combo data use his retargeted animations (Mannequin versions stay on disk).
Needs hero_import, hero_retarget_anims and hero_retarget_player to have run. Run headless: run_game.ps1 -Script hero_player_swap.py
"""
import unreal

BASE = "/Game/Characters/EternalWarrior"
BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)


def log(msg):
    unreal.log("NAGARA: " + msg)


def load(path):
    obj = assets.load_asset(path)
    if obj is None:
        log("MISSING " + path)
    return obj


bp = load(BP_PATH)
cdo = unreal.get_default_object(bp.generated_class())
mesh = cdo.get_editor_property("mesh")
mesh.set_skeletal_mesh_asset(load(BASE + "/EW_Hero_Body"))
abp = load(BASE + "/Anims/EW_ABP_Unarmed")
mesh.set_editor_property("anim_class", abp.generated_class())
log("mesh and anim class set")

sword = cdo.get_editor_property("sword")
sword.set_editor_property("static_mesh", load(BASE + "/EW_Sword"))
try:
    sword.set_editor_property("attach_socket_name", "weapon_r")
    log("sword socket weapon_r")
except Exception as e:
    log("sword socket not set: %s" % e)
sword.set_editor_property("relative_location", unreal.Vector(0, 0, 0))
# weapon_r points forward along the blade; the sword asset has its blade along +X, so turn it -90 degrees about Z (yaw)
sword.set_editor_property("relative_rotation", unreal.Rotator(0, 0, -90))
sword.set_editor_property("relative_scale3d", unreal.Vector(1, 1, 1))

combat = cdo.get_editor_property("combat")
A = BASE + "/Anims/"
combat.set_editor_property("dodge_anim", load(A + "EW_MM_Dash"))
combat.set_editor_property("light_hit_reacts", [load(A + "EW_MM_HitReact_Front_Lgt_0%d" % i) for i in (1, 2, 3, 4)])
combat.set_editor_property("heavy_hit_react", load(A + "EW_MM_HitReact_Front_Hvy_01"))
combat.set_editor_property("death_anim", load(A + "EW_MM_Death_Front_01"))
combat.set_editor_property("astra_anim", load(A + "EW_MM_Attack_03"))
log("combat animations set")

combo = load("/Game/Combat/Data/DA_SwordCombo")
steps = combo.get_editor_property("steps")
combo_m = load(A + "EW_AM_ComboAttack")
for s in steps:
    s.set_editor_property("montage", combo_m)
combo.set_editor_property("steps", steps)
combo.set_editor_property("charge_montage", load(A + "EW_AM_ChargedAttack"))
assets.save_loaded_asset(combo, False)
log("combo data set: %d steps" % len(steps))

unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assets.save_loaded_asset(bp, False)
log("DONE")
