"""NAGARA - remove the Astra placeholder wiring (Fix 2).
What the code actually does (verified in Source/Nagara/Combat/):
  - The four Astras play FNagaraAstraSpec.Anim (per-Astra, played by
    UNagaraCombatComponent::CastAstra as a dynamic montage). The code defaults
    in NagaraAstraTypes.cpp set NO Anim for any of the four, so today the
    four Astras play NO cast animation at all.
  - The legacy single AstraAnim (EW_MM_Attack_03, set by hero_player_swap.py)
    is used ONLY by LegacyAgniAstra(), which runs only when
    bUseLegacyAgniAstra is true. It is not the four-Astra path.
What this script does:
  - Report mode (default, APPLY = False): prints, for each of the four
    Astras, the spec Anim currently set (or None), the legacy AstraAnim, and
    whether each proposed new cast clip exists on disk.
  - APPLY = True: clears the legacy AstraAnim (sets it to None) AND, for each
    Astra whose proposed cast clip exists, sets that spec's Anim to it. A
    spec whose clip does not exist yet is left alone and logged MISSING -
    the script never wires a clip that is not there.
Proposed new clips (authored in Fix 2, Sequencer Bake-to-Control-Rig):
  VajraBreaker -> EW_MM_Astra_VajraBreaker, SerpentsReach -> EW_MM_Astra_SerpentsReach,
  DivineBastion -> EW_MM_Astra_DivineBastion, VajraStorm -> EW_MM_Astra_VajraStorm
  in /Game/Characters/EternalWarrior/Anims/.
Also check after running: each spec's CastTime must equal its clip length /
PlayRate (Breaker 0.95s @0.9, Reach 0.62s @1.15, Bastion 0.5s @0.8,
Storm 1.45s @0.75 - values from MakeDefaultSpecs). If a cast clip is longer
or shorter, adjust the spec's CastTime and ImpactDelay in the editor, not here.
Run headless: run_game.ps1 -Script hero_astra_unwire.py
Check first: run hero_backup.py. Rollback: re-run hero_player_swap.py (sets
legacy AstraAnim back to EW_MM_Attack_03) and clear the four spec Anims in
the editor, or restore from the backup folder.
"""
import unreal

APPLY = False
BASE = "/Game/Characters/EternalWarrior/Anims/"
BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
# (Astra Type enum name as stored in the spec, proposed cast clip)
CASTS = (
    ("VajraBreaker", "EW_MM_Astra_VajraBreaker"),
    ("SerpentsReach", "EW_MM_Astra_SerpentsReach"),
    ("DivineBastion", "EW_MM_Astra_DivineBastion"),
    ("VajraStorm", "EW_MM_Astra_VajraStorm"),
)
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
legacy = combat.get_editor_property("astra_anim")
log("legacy AstraAnim now: %s (used only by LegacyAgniAstra)" % (legacy.get_name() if legacy else "None"))
specs = list(combat.get_editor_property("astra_specs"))
log("AstraSpecs entries: %d" % len(specs))
by_type = {}
for s in specs:
    by_type[str(s.get_editor_property("type"))] = s
for type_name, clip in CASTS:
    spec = by_type.get(type_name)
    if spec is None:
        log("%s: NO SPEC FOUND - check the AstraSpecs array in the editor" % type_name)
        continue
    anim = spec.get_editor_property("anim")
    log("%s: spec Anim now %s, CastTime %s, ImpactDelay %s, proposed clip %s exists=%s" % (
        type_name, anim.get_name() if anim else "None",
        spec.get_editor_property("cast_time"), spec.get_editor_property("impact_delay"),
        clip, assets.does_asset_exist(BASE + clip)))
if not APPLY:
    log("REPORT ONLY. Set APPLY = True to clear the legacy AstraAnim and wire existing cast clips.")
else:
    combat.set_editor_property("astra_anim", None)
    wired = 0
    for type_name, clip in CASTS:
        spec = by_type.get(type_name)
        if spec is None:
            continue
        obj = assets.load_asset(BASE + clip)
        if obj is None:
            log("%s: clip missing, spec Anim left as %s" % (type_name, spec.get_editor_property("anim")))
            continue
        spec.set_editor_property("anim", obj)
        wired += 1
        log("%s: spec Anim set to %s" % (type_name, clip))
    combat.set_editor_property("astra_specs", specs)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    assets.save_loaded_asset(bp, False)
    log("DONE legacy AstraAnim cleared, %d of 4 spec Anims wired" % wired)
