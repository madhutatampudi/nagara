"""NAGARA - imports the PLACEHOLDER loot sounds (Tools/Audio/gen_loot_sounds.py) to /Game/Audio/Loot and routes them through
the Effects sound class, so the effects volume setting applies. Run headless: Tools/run_game.ps1 -Script loot_sounds_import.py
"""
import os
import unreal

DIR = "/Game/Audio/Loot"
SRC = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Audio"))
NAMES = ("S_Loot_Drop", "S_Loot_Legendary", "S_Loot_Pickup")

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tasks = []
for n in NAMES:
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SRC, n + ".wav"))
    task.set_editor_property("destination_path", DIR)
    task.set_editor_property("destination_name", n)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", False)
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

effects = unreal.load_asset("/Game/Audio/Classes/SC_Effects")
for n in NAMES:
    path = DIR + "/" + n
    wave = unreal.load_asset(path)
    if not wave:
        unreal.log_error("NAGARA: LOOT sound missing after import: " + path)
        continue
    if effects:
        wave.set_editor_property("sound_class_object", effects)
    assets.save_loaded_asset(wave, False)
    unreal.log("NAGARA: LOOT sound imported: %s (%.2f s)" % (path, wave.get_editor_property("duration")))
