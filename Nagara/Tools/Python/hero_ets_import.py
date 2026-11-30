"""NAGARA - import the second hero, "Emerald Thorn Sovereign" (PLACEHOLDER name, Meshy's), onto the Eternal Warrior's
skeleton (2026-11-30, owner: "use this for the main character").
Source: D:/AI/Blender/Meshy/EmeraldThornSovereign_work (export/ETS_Hero_Body.fbx from scripts/rig_ets.py; Meshy's maps).
Output: /Game/Characters/EmeraldThornSovereign (mesh, physics asset, 4 textures, M_ETS_Body). The Eternal Warrior's
assets are not touched, except his skeleton's per-bone translation retargeting: root Animation, pelvis AnimationScaled,
the rest Skeleton, so each mesh on the shared skeleton keeps its own bone lengths (logged before and after).
Run headless: run_game.ps1 -Script hero_ets_import.py"""
import os

import unreal

SRC = "D:/AI/Blender/Meshy/EmeraldThornSovereign_work"
TEX_SRC = SRC + "/source/Meshy_AI_Emerald_Thorn_Sovereign_20261118_texture_remesh_tri_fbx/Meshy_AI_Emerald_Thorn_Sovereign_20261118_texture_remesh_tri"
DEST = "/Game/Characters/EmeraldThornSovereign"
SKELETON = "/Game/Characters/EternalWarrior/EW_Hero_Body_Skeleton"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary


def log(m):
    unreal.log("NAGARA: ETS " + str(m))


def run_task(path, dest, name, options=None):
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = dest
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    if options:
        t.options = options
    tools.import_asset_tasks([t])
    return [str(p) for p in t.imported_object_paths]


# ---- textures
tex = {}
for key, suffix, kind in (("base", "", "srgb"), ("normal", "_normal", "normal"), ("rough", "_roughness", "mask"), ("metal", "_metallic", "mask")):
    name = "T_ETS_" + key.capitalize()
    run_task(TEX_SRC + suffix + ".png", DEST + "/Textures", name)
    t = assets.load_asset(DEST + "/Textures/" + name)
    if kind == "normal":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property("srgb", False)
        t.set_editor_property("flip_green_channel", True)   # Meshy/Blender maps are OpenGL; checked in the look shots
    elif kind == "mask":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property("srgb", False)
    assets.save_loaded_asset(t, False)
    tex[key] = t
log("textures: %s" % sorted(tex))

# ---- material
mpath = DEST + "/M_ETS_Body"
if assets.does_asset_exist(mpath):
    assets.delete_asset(mpath)
m = tools.create_asset("M_ETS_Body", DEST, unreal.Material, unreal.MaterialFactoryNew())


def sample(t, x, y, stype=None):
    n = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, x, y)
    n.set_editor_property("texture", t)
    if stype is not None:
        n.set_editor_property("sampler_type", stype)
    return n


b = sample(tex["base"], -600, -200)
mel.connect_material_property(b, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
n = sample(tex["normal"], -600, 0, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
mel.connect_material_property(n, "RGB", unreal.MaterialProperty.MP_NORMAL)
r = sample(tex["rough"], -600, 200, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
mel.connect_material_property(r, "R", unreal.MaterialProperty.MP_ROUGHNESS)
mt = sample(tex["metal"], -600, 400, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
mel.connect_material_property(mt, "R", unreal.MaterialProperty.MP_METALLIC)
m.set_editor_property("used_with_skeletal_mesh", True)
mel.layout_material_expressions(m)
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
log("material " + mpath)

# ---- the mesh, onto the Eternal Warrior's skeleton
skel = assets.load_asset(SKELETON)
before = unreal.NagaraEditorLibrary.shared_skeleton_retargeting(skel, False)
opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
opts.set_editor_property("skeleton", skel)
opts.set_editor_property("import_materials", False)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", True)
sk = opts.get_editor_property("skeletal_mesh_import_data")
sk.set_editor_property("import_morph_targets", False)
sk.set_editor_property("update_skeleton_reference_pose", False)
paths = run_task(SRC + "/export/ETS_Hero_Body.fbx", DEST, "ETS_Hero_Body", opts)
log("imported: %s" % paths)
mesh = assets.load_asset(DEST + "/ETS_Hero_Body")
if mesh is None:
    raise RuntimeError("mesh did not import")
log("mesh skeleton: %s" % mesh.get_editor_property("skeleton").get_path_name())
mats = list(mesh.get_editor_property("materials"))
for sm in mats:
    sm.set_editor_property("material_interface", m)
mesh.set_editor_property("materials", mats)
assets.save_loaded_asset(mesh, False)
bb = mesh.get_bounds()
log("mesh bounds extent (cm): %s, %d material slots" % (bb.box_extent, len(mats)))

# ---- each mesh keeps its own bone lengths on the shared skeleton
after = unreal.NagaraEditorLibrary.shared_skeleton_retargeting(skel, True)
assets.save_loaded_asset(skel, False)
log("translation retargeting before: %s" % before)
log("translation retargeting after:  %s" % after)
log("DONE")
