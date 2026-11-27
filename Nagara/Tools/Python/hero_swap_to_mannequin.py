"""NAGARA - the player's body becomes the Unreal Mannequin (SK_Mannequin with ABP_Unarmed) in BP_ThirdPersonCharacter.
The Eternal Warrior assets are NOT deleted: they stay in Content\\Characters\\EternalWarrior (backup in
D:\\AI\\Game\\Backups\\EternalWarrior_2026-11-23). Idempotent: a second run changes nothing."""
import unreal

BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
ANIM_BP = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"

def log(m):
    unreal.log("NAGARA: " + m)

ea = unreal.EditorAssetLibrary
bp = ea.load_asset(BP_PATH)
mesh = ea.load_asset(MESH)
anim = ea.load_asset(ANIM_BP)
if bp is None or mesh is None or anim is None:
    log("ERROR: missing asset (bp %s mesh %s anim %s)" % (bp is not None, mesh is not None, anim is not None))
    raise SystemExit(1)

gen = unreal.EditorAssetLibrary.load_blueprint_class(BP_PATH)
cdo = unreal.get_default_object(gen)
comps = cdo.get_components_by_class(unreal.SkeletalMeshComponent)
if not comps:
    log("ERROR: no SkeletalMeshComponent on %s" % BP_PATH)
    raise SystemExit(1)
sk = comps[0]
before = sk.get_editor_property("skeletal_mesh_asset")
sk.set_editor_property("skeletal_mesh_asset", mesh)
anim_class = unreal.EditorAssetLibrary.load_blueprint_class(ANIM_BP)
sk.set_editor_property("anim_class", anim_class)
log("mesh %s -> %s, anim class -> %s" % (before.get_name() if before else None, mesh.get_name(), anim_class.get_name() if anim_class else None))

ea.save_loaded_asset(bp)
log("saved %s" % BP_PATH)
log("DONE")
