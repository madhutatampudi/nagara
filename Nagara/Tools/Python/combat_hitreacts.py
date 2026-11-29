"""NAGARA - wire the Forest Raider's medium and back hit reactions (2026-11-30, owner: "stronger impact reactions").

ANagaraEnemy picks its reaction with NagaraEnemyRules::PickHitReact: back (a blow from behind), heavy (a stagger), medium
(MediumReactPoise or more poise damage) or light. Light and heavy were wired in phase3_combat_setup.py; this adds the medium
and back clips from the Mannequin rifle hit-react set (the only directional set in the project: front and back).
Run headless after a build: Tools/run_game.ps1 -Script combat_hitreacts.py
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
A = "/Game/Characters/Mannequins/Anims/Rifle/HitReact/"
RAIDER = "/Game/Combat/Blueprints/BP_ForestRaider"


def log(m):
    unreal.log("NAGARA: " + m)


def load(name):
    a = assets.load_asset(A + name)
    if not a:
        raise RuntimeError("missing clip " + A + name)
    return a


bp = assets.load_asset(RAIDER)
if not bp:
    raise RuntimeError("missing " + RAIDER)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("medium_hit_reacts", [load("MM_HitReact_Front_Med_01"), load("MM_HitReact_Front_Med_02")])
cdo.set_editor_property("back_hit_react", load("MM_HitReact_Back_Med_01"))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assets.save_loaded_asset(bp, False)
log("HITREACTS BP_ForestRaider medium=%d back=%s" % (len(cdo.get_editor_property("medium_hit_reacts")),
                                                      cdo.get_editor_property("back_hit_react").get_name()))
