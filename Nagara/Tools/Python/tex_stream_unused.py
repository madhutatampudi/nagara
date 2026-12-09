"""Let the textures that never stream (and nothing draws) stream: NAGARA_TEX_STREAM=old puts NeverStream back. 2026-12-07 (texture pass phase 5):
a world 1 ListTextures (-NagaraMapCheck -NagaraMemReport) showed 98 MB of non-streaming asset textures, 61 MB of them the Eternal Warrior's
4K body and sword maps, usage count 0 (the hero is the Emerald Thorn Sovereign). Streaming lets the pool drop their mips while unused.
The HUD textures (UI group, tiny) and the engine's own are not touched.
Run headless: Tools/run_game.ps1 -Script tex_stream_unused.py"""
import os
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
FOLDER = "/Game/Characters/EternalWarrior/Textures"
never = os.environ.get("NAGARA_TEX_STREAM", "new") == "old"
n = 0
for path in assets.list_assets(FOLDER, recursive=True, include_folder=False):
    t = assets.load_asset(path)
    if isinstance(t, unreal.Texture2D):
        before = t.get_editor_property("never_stream")
        t.set_editor_property("never_stream", never)
        assets.save_loaded_asset(t, False)
        n += 1
        unreal.log(f"NAGARA: TEX_STREAM {path.split('.')[0]} never_stream {before} -> {never} {t.get_editor_property('max_texture_size')}")
unreal.log(f"NAGARA: TEX_STREAM DONE {n} textures in {FOLDER}")
