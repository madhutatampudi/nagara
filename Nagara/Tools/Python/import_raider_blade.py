"""NAGARA - import the PLACEHOLDER raider blade FBX as /Game/Combat/Meshes/SM_RaiderBlade."""
import unreal
opt = unreal.FbxImportUI()
opt.set_editor_property("import_mesh", True)
opt.set_editor_property("import_textures", False)
opt.set_editor_property("import_materials", True)
opt.set_editor_property("import_as_skeletal", False)
opt.set_editor_property("import_animations", False)
opt.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
t = unreal.AssetImportTask()
t.filename = "D:/AI/Game/Nagara/Saved/Art/raider_blade.fbx"
t.destination_path = "/Game/Combat/Meshes"
t.destination_name = "SM_RaiderBlade"
t.automated = True; t.replace_existing = True; t.save = True; t.options = opt
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
unreal.log("NAGARA: blade imported: " + ", ".join(str(p) for p in t.get_editor_property("imported_object_paths")))
m = unreal.load_asset("/Game/Combat/Meshes/SM_RaiderBlade")
if m:
    b = m.get_bounds()
    unreal.log(f"NAGARA: blade bounds origin={b.origin} extent={b.box_extent}")
