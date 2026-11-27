"""NAGARA rock-formation kit: import what prep_fab_rock_kit.py staged into /Game/World/Kit.

Textures -> /Game/World/Kit/Textures/<set>, one M_FabRock instance per set -> /Game/World/Kit/Materials,
meshes -> /Game/World/Kit/Models (Nanite on, collision on the cliffs and rocks). Re-runnable: existing assets are
reused unless NAGARA_REIMPORT=1.

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/fab_import_kit.py" -unattended -nullrhi
"""
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
TC = unreal.TextureCompressionSettings

PREP = "D:/AI/Game/Downloads/Fab/_prepared/Kit"
KIT_TEX = "/Game/World/Kit/Textures"
KIT_MAT = "/Game/World/Kit/Materials"
KIT_MDL = "/Game/World/Kit/Models"
ROCK_MASTER = "/Game/World/Fab/Materials/M_FabRock"
MOSS_TEX = "/Game/World/Fab/Textures/Surface/mossy_forest_floor/T_mossy_forest_floor_B"
REIMPORT = os.environ.get("NAGARA_REIMPORT") == "1"

# texture set -> (in-game max size, rock tint, moss amount, moss threshold)
SETS = {
    "cliff_sharp": (2048, (0.36, 0.38, 0.36), 0.70, 0.34),
    "cliff_nordic": (2048, (0.34, 0.37, 0.35), 0.78, 0.30),
    "roots_temple": (1024, (0.42, 0.40, 0.36), 0.40, 0.45),
    "roots_mossy": (1024, (0.40, 0.42, 0.36), 0.55, 0.40),
    "rockpack_01": (1024, (0.40, 0.42, 0.40), 0.70, 0.32),
    "rockpack_02": (1024, (0.40, 0.42, 0.40), 0.70, 0.32),
    "rockpack_03": (1024, (0.40, 0.42, 0.40), 0.70, 0.32),
    "rockpack_04": (1024, (0.40, 0.42, 0.40), 0.70, 0.32),
    "ground_rocks": (1024, (0.42, 0.42, 0.40), 0.50, 0.40),
}

# mesh -> (texture set, collision)
MESHES = {
    "SM_Kit_Cliff_Sharp": ("cliff_sharp", True),
    "SM_Kit_Cliff_Nordic": ("cliff_nordic", True),
    "SM_Kit_Roots_Temple": ("roots_temple", False),
    "SM_Kit_Roots_Mossy": ("roots_mossy", False),
    "SM_Kit_GroundRocks": ("ground_rocks", False),
}
# rock pack: the FBX's single slot is named after its texture set (rockpack_0N)
for i in range(1, 13):
    MESHES[f"SM_Kit_Rock_{i:02d}"] = (None, True)


def log(msg):
    unreal.log("NAGARA_KIT: " + str(msg))


def import_file(src, dest_dir, name, options=None):
    pkg = f"{dest_dir}/{name}"
    if REIMPORT or not assets.does_asset_exist(pkg):
        if not os.path.exists(src):
            raise RuntimeError("Missing prepared file: " + src)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", src)
        task.set_editor_property("destination_path", dest_dir)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        if options:
            task.set_editor_property("options", options)
        tools.import_asset_tasks([task])
    a = assets.load_asset(pkg)
    if not a:
        raise RuntimeError("Import failed: " + pkg)
    return a


def import_tex(s, kind, size):
    tex = import_file(f"{PREP}/Textures/{s}/T_{s}_{kind}.png", f"{KIT_TEX}/{s}", f"T_{s}_{kind}")
    tex.set_editor_property("compression_settings", {"B": TC.TC_DEFAULT, "N": TC.TC_NORMALMAP, "ORM": TC.TC_MASKS}[kind])
    tex.set_editor_property("srgb", kind == "B")
    tex.set_editor_property("max_texture_size", size)
    assets.save_loaded_asset(tex, False)
    return tex


master = assets.load_asset(ROCK_MASTER)
moss = assets.load_asset(MOSS_TEX)
if not master or not moss:
    raise RuntimeError("M_FabRock or the moss texture is missing; run fab_import_world.py first")

mis = {}
for s, (size, tint, mamt, mth) in SETS.items():
    b, n, orm = import_tex(s, "B", size), import_tex(s, "N", size), import_tex(s, "ORM", size)
    mi_name = f"MI_Kit_{s}"
    mi_path = f"{KIT_MAT}/{mi_name}"
    mi = assets.load_asset(mi_path) if assets.does_asset_exist(mi_path) else tools.create_asset(
        mi_name, KIT_MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, master)
    mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", b)
    mel.set_material_instance_texture_parameter_value(mi, "NormalTex", n)
    mel.set_material_instance_texture_parameter_value(mi, "ORMTex", orm)
    mel.set_material_instance_texture_parameter_value(mi, "MossOverlayTex", moss)
    mel.set_material_instance_vector_parameter_value(mi, "RockTint", unreal.LinearColor(*tint, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "MossAmount", mamt)
    mel.set_material_instance_scalar_parameter_value(mi, "MossThreshold", mth)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    mis[s] = mi
log(f"{len(mis)} kit material instances ready")

for mesh_name, (tset, collide) in MESHES.items():
    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    smd = opts.get_editor_property("static_mesh_import_data")
    smd.set_editor_property("import_uniform_scale", 1.0)
    smd.set_editor_property("combine_meshes", True)
    smd.set_editor_property("auto_generate_collision", collide)
    sm = import_file(f"{PREP}/Models/{mesh_name}.fbx", KIT_MDL, mesh_name, opts)
    slots = sm.get_editor_property("static_materials")
    for idx, slot in enumerate(slots):
        key = tset or str(slot.get_editor_property("material_slot_name"))
        if key not in mis:
            raise RuntimeError(f"{mesh_name}: no material for slot '{key}'")
        sm.set_material(idx, mis[key])
    nanite = sm.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", True)
    sm.set_editor_property("nanite_settings", nanite)
    assets.save_loaded_asset(sm, False)
    box = sm.get_bounding_box()
    sz = box.max - box.min
    log(f"mesh {mesh_name}: {sz.x:.0f} x {sz.y:.0f} x {sz.z:.0f} cm, collision={collide}")

log("KIT IMPORT DONE")
