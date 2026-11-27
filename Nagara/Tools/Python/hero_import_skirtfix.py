"""NAGARA - re-import the skirt-fixed hero body (Blender export_v4) as a MESH ONLY into the existing skeleton, so the
35 hero animations, the anim blueprint and the physics asset stay valid. Backup of the previous hero assets:
D:\\AI\\Game\\Backups\\EternalWarrior_2026-11-23. Bones are unchanged; only skin weights changed."""
import unreal

SRC = "D:/AI/Blender/Meshy/EternalWarrior_work/export_v4/EW_Hero_Body.fbx"
DEST = "/Game/Characters/EternalWarrior"
SKEL = DEST + "/EW_Hero_Body_Skeleton"

def log(m):
    unreal.log("NAGARA: " + m)

skel = unreal.EditorAssetLibrary.load_asset(SKEL)
if skel is None:
    log("ERROR: skeleton %s not found" % SKEL)
    raise SystemExit(1)

tools = unreal.AssetToolsHelpers.get_asset_tools()
opt = unreal.FbxImportUI()
opt.set_editor_property("import_mesh", True)
opt.set_editor_property("import_textures", False)
opt.set_editor_property("import_materials", False)
opt.set_editor_property("import_animations", False)
opt.set_editor_property("import_as_skeletal", True)
opt.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
opt.set_editor_property("create_physics_asset", False)
opt.set_editor_property("skeleton", skel)

task = unreal.AssetImportTask()
task.filename = SRC
task.destination_path = DEST
task.destination_name = "EW_Hero_Body"
task.automated = True
task.replace_existing = True
task.save = True
task.options = opt
tools.import_asset_tasks([task])
got = [str(p) for p in task.get_editor_property("imported_object_paths")]
log("skirt-fixed body imported: " + (", ".join(got) if got else "NOTHING IMPORTED"))
log("DONE")
