"""NAGARA - confirm which Blend Space EW_ABP_Unarmed actually uses (F7).
Both EW_BS_Idle_Walk_Run and EW_BS_Idle_Walk_Run1 exist in
/Game/Characters/EternalWarrior/Anims/. gb_hero_locomotion.py tunes and names
...Run1 as the live one, but the Anim Blueprint asset itself was never opened
to confirm it, so neither file may be deleted on the strength of a name.
What this script does:
  - Report mode (default, DELETE_ORPHAN = False): lists both Blend Spaces
    with their axes, sample counts and the assets that reference them (via
    the Asset Registry), and prints which one gb_hero_locomotion.py claims
    is live. It deletes NOTHING.
  - DELETE_ORPHAN = True: deletes the asset named in ORPHAN_PATH, but ONLY
    if you have first confirmed in the editor that EW_ABP_Unarmed references
    the other one, and typed that other path into LIVE_PATH below. If
    LIVE_PATH is still the placeholder, the script refuses and exits.
    After deletion it re-runs the locomotion tuning by executing
    gb_hero_locomotion.py (UNVERIFIED API: unreal.PythonScriptLibrary
    .execute_python_script - if it fails in your editor, run
    gb_hero_locomotion.py by hand with run_game.ps1 -Script instead).
Run headless: run_game.ps1 -Script hero_blendspace_check.py
Check first: open EW_ABP_Unarmed in the editor, find the Blend Space node,
note which asset it references, and only then set LIVE_PATH / ORPHAN_PATH.
Rollback: restore the deleted Blend Space from the backup folder (run
hero_backup.py first) or from source control.
"""
import unreal

DELETE_ORPHAN = False
LIVE_PATH = "/Game/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run1"  # <-- confirm in the editor, then edit if wrong
ORPHAN_PATH = "/Game/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
registry = unreal.AssetRegistryHelpers.get_asset_registry()


def log(msg):
    unreal.log("NAGARA: " + msg)


for path in (LIVE_PATH, ORPHAN_PATH):
    obj = assets.load_asset(path)
    if obj is None:
        log("MISSING " + path)
        continue
    try:
        axes = [str(x.get_editor_property("display_name")) for x in obj.get_editor_property("blend_parameters")]
    except Exception as e:
        axes = ["unreadable: %s" % e]
    try:
        refs = [str(r.package_name) for r in registry.get_referencers(path, unreal.AssetRegistryDependencyOptions(include_hard_references=True, include_soft_references=False, include_searchable_names=False))]
    except Exception as e:
        refs = ["unreadable: %s" % e]
    log("%s axes=%s referenced_by=%s" % (path, axes, refs))
log("gb_hero_locomotion.py claims the live one is EW_BS_Idle_Walk_Run1 - confirm in EW_ABP_Unarmed before deleting anything.")
if not DELETE_ORPHAN:
    log("REPORT ONLY. Set DELETE_ORPHAN = True and LIVE_PATH/ORPHAN_PATH correctly to delete.")
else:
    if LIVE_PATH == "/Game/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run1" and ORPHAN_PATH == "/Game/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run":
        log("LIVE_PATH/ORPHAN_PATH are still the defaults - open the AnimBP and confirm them first. Refusing to delete.")
    elif assets.does_asset_exist(ORPHAN_PATH):
        assets.delete_asset(ORPHAN_PATH)
        log("deleted orphan " + ORPHAN_PATH)
        try:
            unreal.PythonScriptLibrary.execute_python_script("D:/AI/Game/Nagara/Tools/Python/gb_hero_locomotion.py")
            log("re-ran gb_hero_locomotion.py")
        except Exception as e:
            log("could not re-run gb_hero_locomotion.py (%s) - run it by hand: run_game.ps1 -Script gb_hero_locomotion.py" % e)
        log("DONE - play the game and confirm locomotion still blends idle/walk/jog.")
    else:
        log("orphan does not exist, nothing to delete: " + ORPHAN_PATH)
