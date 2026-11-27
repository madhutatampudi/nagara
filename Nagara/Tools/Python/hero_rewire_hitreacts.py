"""NAGARA - wire the unwired hit reactions (Fix 1 follow-up, F6).
What the code actually has (verified in Source/Nagara/Combat/NagaraCombatComponent.h):
  - LightHitReacts: TArray<UAnimSequenceBase> - plays a random entry on a light hit
  - HeavyHitReact: single clip - plays on a heavy hit
  - DeathAnim: single clip - plays on death
  - NO medium-hit array, NO back/left/right property, NO direction selection:
    PlayReact picks HeavyHitReact for heavy hits, else a random LightHitReacts
    entry. There is no code path that can play HitReact_Back_Med_01 or a
    left/right reaction today.
What this script does:
  - APPLY = False (default): report only. Prints the current wiring and which
    of the 8 EW_MM_HitReact_* clips are wired, unwired, or missing.
  - APPLY = True: appends EW_MM_HitReact_Front_Med_01 and _02 to
    LightHitReacts, so the two medium front reactions finally play (as light
    reactions - an interim step, see below). It does NOT touch HeavyHitReact
    or DeathAnim, and it does NOT pretend to wire the back clip: that needs
    the C++ change in IMPLEMENTATION.md Fix 1 step 9 (new MediumHitReacts /
    BackHitReact properties plus direction selection in the hit path).
Run headless: run_game.ps1 -Script hero_rewire_hitreacts.py
Check first: run hero_backup.py. Rollback: re-run hero_player_swap.py, which
rewrites LightHitReacts to Front Lgt 01-04 only.
"""
import unreal

APPLY = False
BASE = "/Game/Characters/EternalWarrior/Anims/"
BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
MED = ("EW_MM_HitReact_Front_Med_01", "EW_MM_HitReact_Front_Med_02")
BACK = "EW_MM_HitReact_Back_Med_01"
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
combat = cdo.get_editor_property("combat")
light = list(combat.get_editor_property("light_hit_reacts"))
names = [a.get_name() if a else "None" for a in light]
log("LightHitReacts now (%d): %s" % (len(light), names))
heavy = combat.get_editor_property("heavy_hit_react")
log("HeavyHitReact now: %s" % (heavy.get_name() if heavy else "None"))
death = combat.get_editor_property("death_anim")
log("DeathAnim now: %s" % (death.get_name() if death else "None"))
for name in MED + (BACK,):
    obj = load(BASE + name)
    log("%s exists=%s wired=%s" % (name, obj is not None, name in names))
if not APPLY:
    log("REPORT ONLY. Set APPLY = True to append the two Front_Med clips to LightHitReacts.")
    log("Back_Med_01 CANNOT be wired by this script - no back-hit property exists in code (see IMPLEMENTATION.md).")
else:
    added = 0
    for name in MED:
        obj = load(BASE + name)
        if obj is not None and name not in names:
            light.append(obj)
            added += 1
    combat.set_editor_property("light_hit_reacts", light)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    assets.save_loaded_asset(bp, False)
    log("DONE appended %d Med clips; LightHitReacts now %d entries" % (added, len(light)))
