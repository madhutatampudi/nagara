"""NAGARA - import the placeholder hero sword (EW_Sword_v2.fbx, built from the reference picture 2026-11-23) as the
hero's sword static mesh EW_Sword, replacing the previous one. Materials are created by the import from the FBX
(no textures). The previous EW_Sword is backed up in D:\\AI\\Game\\Backups\\EternalWarrior_2026-11-23."""
import unreal

SRC = "D:/AI/Blender/Meshy/EternalWarrior_rebuild_2026-11-23/sword/EW_Sword_v2.fbx"
DEST = "/Game/Characters/EternalWarrior"

def log(m):
    unreal.log("NAGARA: " + m)

tools = unreal.AssetToolsHelpers.get_asset_tools()
opt = unreal.FbxImportUI()
opt.set_editor_property("import_mesh", True)
opt.set_editor_property("import_textures", False)
opt.set_editor_property("import_materials", True)
opt.set_editor_property("import_as_skeletal", False)
opt.set_editor_property("import_animations", False)
opt.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)

task = unreal.AssetImportTask()
task.filename = SRC
task.destination_path = DEST
task.destination_name = "EW_Sword"
task.automated = True
task.replace_existing = True
task.save = True
task.options = opt
tools.import_asset_tasks([task])
got = [str(p) for p in task.get_editor_property("imported_object_paths")]
log("placeholder sword imported: " + (", ".join(got) if got else "NOTHING IMPORTED"))
log("DONE")
