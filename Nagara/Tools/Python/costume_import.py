"""NAGARA - import the first-pass hero costume pieces (Blender, 2026-11-23) as static meshes into /Game/Costume/.
Attachment to the Mannequin's bones is a separate step. Placeholder quality."""
import unreal

SRC_DIR = "D:/AI/Blender/Costume_2026-11-23"
DEST = "/Game/Costume"
PIECES = ["costume_chest", "costume_belt", "costume_pauldron_l", "costume_pauldron_r",
          "costume_trim_chest", "costume_gem", "costume_cloak"]

tools = unreal.AssetToolsHelpers.get_asset_tools()
ea = unreal.EditorAssetLibrary
imported = []
for name in PIECES:
    opt = unreal.FbxImportUI()
    opt.set_editor_property("import_mesh", True)
    opt.set_editor_property("import_textures", False)
    opt.set_editor_property("import_materials", False)
    opt.set_editor_property("import_as_skeletal", False)
    opt.set_editor_property("import_animations", False)
    opt.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    task = unreal.AssetImportTask()
    task.filename = "%s/%s.fbx" % (SRC_DIR, name)
    task.destination_path = DEST
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = opt
    tools.import_asset_tasks([task])
    got = [str(p) for p in task.get_editor_property("imported_object_paths")]
    if got:
        ea.save_asset(got[0].split(".")[0], only_if_is_dirty=False)
        imported.append(name)
    unreal.log("NAGARA: costume %s: %s" % (name, "ok" if got else "NOT IMPORTED"))
unreal.log("NAGARA: costume imported %d of %d" % (len(imported), len(PIECES)))
