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
sword.set_editor_property("override_materials", [])
try:
    sword.set_editor_property("attach_socket_name", "weapon_r")
    log("sword socket weapon_r")
except Exception as e:
    log("sword socket not set: %s" % e)
sword.set_editor_property("relative_location", unreal.Vector(-2.8, 6.0, -1.4))
# weapon_r -Y points along the blade direction (+Z of EW_Sword), +Z is crossguard alignment (matches NagaraCharacter::AttachSwordToHand)
sword.set_editor_property("relative_rotation", unreal.Rotator(90, 0, -90))
sword.set_editor_property("relative_scale3d", unreal.Vector(1, 1, 1))

combat = cdo.get_editor_property("combat")
A = BASE + "/Anims/"
combat.set_editor_property("dodge_anim", load(A + "EW_MM_Dodge_Fwd"))
combat.set_editor_property("dodge_back_anim", load(A + "EW_MM_Dodge_Back"))
combat.set_editor_property("dodge_left_anim", load(A + "EW_MM_Dodge_Left"))
combat.set_editor_property("dodge_right_anim", load(A + "EW_MM_Dodge_Right"))
combat.set_editor_property("block_raise_anim", load(A + "EW_MM_Block_Raise"))
combat.set_editor_property("block_deflect_anim", load(A + "EW_MM_Block_Deflect"))
combat.set_editor_property("block_hit_anim", load(A + "EW_MM_Block_Hit"))
combat.set_editor_property("block_guard_break_anim", load(A + "EW_MM_Block_GuardBreak"))
combat.set_editor_property("light_hit_reacts", [load(A + "EW_MM_HitReact_Front_Lgt_0%d" % i) for i in (1, 2, 3, 4)])
combat.set_editor_property("heavy_hit_react", load(A + "EW_MM_HitReact_Front_Hvy_01"))
combat.set_editor_property("death_anim", load(A + "EW_MM_Death_Front_01"))
combat.set_editor_property("astra_anim", load(A + "EW_MM_Attack_03"))
log("combat animations set (keep DA_SwordCombo multi-step montages intact)")

unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assets.save_loaded_asset(bp, False)
log("DONE")
