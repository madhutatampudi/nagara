"""NAGARA UI - create the assets the menus need. Safe to run more than once (existing assets are kept).

Creates:
  /Game/Audio/SCM_NagaraSettings                  sound mix the Settings > Audio sliders write into
  /Game/Audio/Classes/SC_Music, SC_Effects, SC_Ambience, SC_Voice, SC_Interface
                                                  flat sound classes (no parent on purpose: the code applies
                                                  Master x own volume to each, so nothing is applied twice).
                                                  Master is the engine's default class /Engine/EngineSounds/Master.
  /Game/Maps/Lvl_Title                            empty title map; World Settings game mode = ANagaraMenuGameMode
  /Game/UI/Input/DT_NagaraUIActions               CommonUI input action table (row struct CommonInputActionDataBase)
                                                  rows "Confirm" (Enter / gamepad A) and "Back" (Esc / gamepad B);
                                                  UNagaraUIInputData (C++) points its click and back actions at it.

Needs the C++ module built first with the CommonUI plugin enabled (it loads /Script/Nagara.NagaraMenuGameMode
and /Script/CommonUI.CommonInputActionDataBase).
Does NOT touch any existing map, the project settings, or any hero / combat asset.
Assigning existing sounds to these classes is audio work and is not done here.

Run headless (same pattern as the other Tools/Python scripts):
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/ui_setup_assets.py" -unattended -nullrhi
or: Tools/run_game.ps1 -Script ui_setup_assets.py
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

AUDIO_DIR = "/Game/Audio"
CLASS_DIR = "/Game/Audio/Classes"
MIX_NAME = "SCM_NagaraSettings"
CLASS_NAMES = ["SC_Music", "SC_Effects", "SC_Ambience", "SC_Voice", "SC_Interface"]
TITLE_MAP = "/Game/Maps/Lvl_Title"
MENU_GAME_MODE = "/Script/Nagara.NagaraMenuGameMode"

failures = 0


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def fail(msg):
    global failures
    failures += 1
    unreal.log_error("NAGARA: FAIL " + str(msg))


def ensure(name, folder, cls, factory):
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        log("kept " + path)
        return assets.load_asset(path)
    asset = tools.create_asset(name, folder, cls, factory)
    if asset is None:
        fail("could not create " + path)
        return None
    assets.save_loaded_asset(asset)
    log("created " + path)
    return asset


# ------------------------------------------------------------------ audio
for n in CLASS_NAMES:
    ensure(n, CLASS_DIR, unreal.SoundClass, unreal.SoundClassFactory())
ensure(MIX_NAME, AUDIO_DIR, unreal.SoundMix, unreal.SoundMixFactory())

# ------------------------------------------------------------------ title map
gm = unreal.load_class(None, MENU_GAME_MODE)
if gm is None:
    fail("C++ class " + MENU_GAME_MODE + " not found - build the Nagara module with the UI files first")
elif assets.does_asset_exist(TITLE_MAP):
    log("kept " + TITLE_MAP + " (not modified)")
else:
    if not levels.new_level(TITLE_MAP, False):
        fail("could not create " + TITLE_MAP)
    else:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        world.get_world_settings().set_editor_property("default_game_mode", gm)
        levels.save_current_level()
        log("created " + TITLE_MAP + " with game mode NagaraMenuGameMode")

# ------------------------------------------------------------------ CommonUI input actions
INPUT_DIR = "/Game/UI/Input"
ACTIONS_NAME = "DT_NagaraUIActions"
ACTIONS_PATH = INPUT_DIR + "/" + ACTIONS_NAME
ACTION_ROWS = [
    {"Name": "Confirm", "DisplayName": "NSLOCTEXT(\"NagaraMenu\", \"ActConfirm\", \"Select\")",
     "KeyboardInputTypeInfo": {"Key": "Enter"},
     "DefaultGamepadInputTypeInfo": {"Key": "Gamepad_FaceButton_Bottom"}},
    {"Name": "Back", "DisplayName": "NSLOCTEXT(\"NagaraMenu\", \"ActBack\", \"Back\")",
     "KeyboardInputTypeInfo": {"Key": "Escape"},
     "DefaultGamepadInputTypeInfo": {"Key": "Gamepad_FaceButton_Right"}},
]
row_struct = unreal.find_object(None, "/Script/CommonUI.CommonInputActionDataBase")
if row_struct is None:
    fail("struct /Script/CommonUI.CommonInputActionDataBase not found - is the CommonUI plugin enabled?")
elif assets.does_asset_exist(ACTIONS_PATH):
    log("kept " + ACTIONS_PATH + " (not modified)")
else:
    import json
    factory = unreal.DataTableFactory()
    factory.set_editor_property("struct", row_struct)
    table = tools.create_asset(ACTIONS_NAME, INPUT_DIR, unreal.DataTable, factory)
    if table is None:
        fail("could not create " + ACTIONS_PATH)
    else:
        ok = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps(ACTION_ROWS))
        names = [str(n) for n in unreal.DataTableFunctionLibrary.get_data_table_row_names(table)]
        if not ok or "Confirm" not in names or "Back" not in names:
            fail("rows not filled in " + ACTIONS_PATH + " (got %s); fill Confirm / Back by hand in the editor" % names)
        assets.save_loaded_asset(table)
        log("created " + ACTIONS_PATH + " rows=%s" % names)

log("ui_setup_assets done, failures=%d" % failures)
