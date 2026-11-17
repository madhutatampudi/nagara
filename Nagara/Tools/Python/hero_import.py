"""Import the Eternal Warrior hero (rigged body, sword, baked textures) into /Game/Characters/EternalWarrior.

Source: D:\AI\Blender\Meshy\EternalWarrior_work\export (EW_Hero_Body.fbx, EW_Sword.fbx) and ...\bake (PNG maps).
Run headless:  run_game.ps1 -Script hero_import.py
Textures: base colour sRGB; normal map compressed as normal with the green channel flipped (Blender is OpenGL);
roughness and metallic linear masks. Materials are built by hero_material.py.
"""
import unreal

SRC = "D:/AI/Blender/Meshy/EternalWarrior_work"
DEST = "/Game/Characters/EternalWarrior"
tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)


def log(msg):
    unreal.log("NAGARA: " + msg)


def do_import(path, dest, options=None):
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = dest
    task.automated = True
    task.replace_existing = True
    task.save = True
    if options is not None:
        task.options = options
    tools.import_asset_tasks([task])
    return [str(p) for p in task.get_editor_property("imported_object_paths")]


# --- textures
for name, srgb, comp, flip in (
    ("body_basecolor", True, unreal.TextureCompressionSettings.TC_DEFAULT, False),
    ("body_normal", False, unreal.TextureCompressionSettings.TC_NORMALMAP, True),
    ("body_roughness", False, unreal.TextureCompressionSettings.TC_MASKS, False),
    ("body_metallic", False, unreal.TextureCompressionSettings.TC_MASKS, False),
    ("sword_basecolor", True, unreal.TextureCompressionSettings.TC_DEFAULT, False),
    ("sword_normal", False, unreal.TextureCompressionSettings.TC_NORMALMAP, True),
    ("sword_roughness", False, unreal.TextureCompressionSettings.TC_MASKS, False),
    ("sword_metallic", False, unreal.TextureCompressionSettings.TC_MASKS, False),
):
    got = do_import(SRC + "/bake_v2/" + name + ".png", DEST + "/Textures")
    for p in got:
        tex = assets.load_asset(p.split(".")[0])
        tex.set_editor_property("srgb", srgb)
        tex.set_editor_property("compression_settings", comp)
        tex.set_editor_property("flip_green_channel", flip)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
        # crisp hero textures (owner: "textures are blurry"): never stream them down to blurry mips, sharpen the mip chain
        # of the colour maps, and use the higher-quality BC7 compression for colour.
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("lod_bias", 0)
        if srgb:
            tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SHARPEN5)
            bc7 = getattr(unreal.TextureCompressionSettings, "TC_BC7", None)
            if bc7 is not None:
                tex.set_editor_property("compression_settings", bc7)
        assets.save_loaded_asset(tex, False)
    log("texture " + name + ": " + (got[0] if got else "FAILED"))

# --- skeletal body
opt = unreal.FbxImportUI()
opt.set_editor_property("import_mesh", True)
opt.set_editor_property("import_textures", False)
opt.set_editor_property("import_materials", False)
opt.set_editor_property("import_as_skeletal", True)
opt.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
opt.set_editor_property("create_physics_asset", True)
got = do_import(SRC + "/export_v2/EW_Hero_Body.fbx", DEST, opt)
log("body import: " + ", ".join(got))

# --- sword static mesh
opt2 = unreal.FbxImportUI()
opt2.set_editor_property("import_mesh", True)
opt2.set_editor_property("import_textures", False)
opt2.set_editor_property("import_materials", False)
opt2.set_editor_property("import_as_skeletal", False)
opt2.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
got = do_import(SRC + "/export_v2/EW_Sword.fbx", DEST, opt2)
log("sword import: " + ", ".join(got))

# --- report
for p in assets.list_assets(DEST, recursive=True, include_folder=False):
    obj = assets.load_asset(p.split(".")[0])
    cls = obj.get_class().get_name() if obj else "?"
    if cls == "SkeletalMesh":
        b = obj.get_bounds()
        sk = obj.get_editor_property("skeleton")
        log("SkeletalMesh %s extent (cm) %.0f x %.0f x %.0f, bones %d, tris LOD0 %d" % (
            p, b.box_extent.x * 2, b.box_extent.y * 2, b.box_extent.z * 2,
            len(obj.get_editor_property("ref_skeleton").get_editor_property("ref_bone_info")) if False else sk.get_editor_property("bone_tree").__len__() if False else -1,
            unreal.SkeletalMeshEditorSubsystem().get_lod_info(obj, 0) if False else -1))
    elif cls == "StaticMesh":
        b = obj.get_bounds()
        log("StaticMesh %s extent (cm) %.0f x %.0f x %.0f" % (p, b.box_extent.x * 2, b.box_extent.y * 2, b.box_extent.z * 2))
    else:
        log("%s %s" % (cls, p))
log("DONE")
