"""Import sound files into /Game/Audio (NOT run by Claude; run it inside the editor).

  set NAGARA_AUDIO_SRC=D:\\path\\to\\wav\\folder
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/import_audio.py" -unattended -nullrhi

Every .wav under NAGARA_AUDIO_SRC (sub-folders included) is imported by file name. Name files <Prefix>_01.wav,
<Prefix>_02.wav ... using the prefixes in Docs/AudioEvents.md. Destination by prefix (same rule as NagaraAudioRules.h):
  Music*  -> /Game/Audio/Music     (streaming; Menu, Explore, Combat, Boss loop; Victory, Death play once)
  Amb*    -> /Game/Audio/Ambience  (streaming, loops)
  Ui*     -> /Game/Audio/UI
  others  -> /Game/Audio/SFX
No recompile is needed: the game looks for those names at level start. Prints every asset path made.
"""
import os
import unreal

SRC = os.environ.get("NAGARA_AUDIO_SRC", "")
ROOT = "/Game/Audio"
LOOPING = ("MusicMenu", "MusicExplore", "MusicCombat", "MusicBoss")  # + anything starting with Amb


def folder_for(stem):
    if stem.startswith("Music"):
        return ROOT + "/Music"
    if stem.startswith("Amb"):
        return ROOT + "/Ambience"
    if stem.startswith("Ui"):
        return ROOT + "/UI"
    return ROOT + "/SFX"


def is_long(stem):
    return stem.startswith("Music") or stem.startswith("Amb")


def is_looping(stem):
    return stem.startswith("Amb") or stem.startswith(LOOPING)


def main():
    if not SRC or not os.path.isdir(SRC):
        unreal.log_error("NAGARA_AUDIO: set NAGARA_AUDIO_SRC to a folder of .wav files (got '%s')" % SRC)
        return
    tasks = []
    meta = {}
    for dirpath, _dirs, files in os.walk(SRC):
        for f in sorted(files):
            if not f.lower().endswith(".wav"):
                continue
            stem = os.path.splitext(f)[0].replace(" ", "_").replace("-", "_")
            dest = folder_for(stem)
            if unreal.EditorAssetLibrary.does_asset_exist(dest + "/" + stem):
                unreal.log("NAGARA_AUDIO keeping existing " + dest + "/" + stem)
                continue
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", os.path.join(dirpath, f))
            task.set_editor_property("destination_path", dest)
            task.set_editor_property("destination_name", stem)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", False)
            task.set_editor_property("save", False)
            task.set_editor_property("factory", unreal.SoundFactory())
            tasks.append(task)
            meta[dest + "/" + stem] = stem
    if not tasks:
        unreal.log_warning("NAGARA_AUDIO: no .wav files under %s" % SRC)
        return
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    made = []
    for path, stem in sorted(meta.items()):
        asset = unreal.EditorAssetLibrary.load_asset(path)
        if not asset:
            unreal.log_warning("NAGARA_AUDIO: import failed for " + path)
            continue
        try:
            asset.set_editor_property("looping", is_looping(stem))
            if is_long(stem):
                asset.set_editor_property("streaming", True)  # music and ambience stream from disk
                try:
                    asset.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.LOAD_ON_DEMAND)
                except Exception:
                    pass
        except Exception as e:  # property names differ between engine versions: report, keep going
            unreal.log_warning("NAGARA_AUDIO: could not set flags on %s: %s" % (path, e))
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            unreal.log_error("NAGARA_AUDIO save failed for " + path)
            continue
        made.append(path)
    for p in made:
        print("NAGARA_AUDIO imported " + p + "." + p.rsplit("/", 1)[1])
    print("NAGARA_AUDIO %d of %d files imported" % (len(made), len(tasks)))


main()
