"""NAGARA UI - import the menu art cut from the owner's reference images (Tools/UIArt/*.png) into /Game/UI/Textures.
UI texture settings: no mips, never stream, sRGB, UI compression group. Safe to re-run (replaces).
Run: Tools/run_game.ps1 -Script ui_import_art.py   (or UnrealEditor-Cmd -run=pythonscript)"""
import unreal, os
SRC = "D:/AI/Game/Nagara/Tools/UIArt"
DST = "/Game/UI/Textures"
tools = unreal.AssetToolsHelpers.get_asset_tools()
tasks = []
for f in sorted(os.listdir(SRC)):
    if not f.endswith(".png"): continue
    t = unreal.AssetImportTask(); t.filename = f"{SRC}/{f}"; t.destination_path = DST
    t.destination_name = os.path.splitext(f)[0]; t.replace_existing = True; t.automated = True; t.save = True
    tasks.append(t)
tools.import_asset_tasks(tasks)
for t in tasks:
    tex = unreal.EditorAssetLibrary.load_asset(f"{DST}/{t.destination_name}")
    if not tex: unreal.log_error(f"NAGARA: failed {t.destination_name}"); continue
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    unreal.log(f"NAGARA: imported {DST}/{t.destination_name} {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()}")
