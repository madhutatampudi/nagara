"""NAGARA Map Update - detailed world-aligned surface materials from Fab (Quixel Megascans) 2K PBR sets.

Imports/wires the prepared 2K sets in D:/AI/Game/Downloads/Fab/_prepared/Textures/Surface (B, DirectX N, ORM)
into /Game/World/Fab/Textures/Surface, rebuilds M_NagaraSurface, and re-parents all MI_Forest_* instances
onto 100% Fab textures (zero Poly Haven textures).

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import os
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

SRC = "D:/AI/Game/Downloads/Fab/_prepared/Textures/Surface"
TEX_DIR = "/Game/World/Fab/Textures/Surface"
MAT_DIR = "/Game/World/Materials"
MASTER = MAT_DIR + "/M_NagaraSurface"

SETS = (
    "mossy_forest_floor",
    "forest_path",
    "mossy_boulder",
    "icelandic_boulder",
    "trampled_forest_path",
    "granite_cliff",
    "moist_fallen_leaves",
    "wild_grass",
)

# instance -> (texture set, tile size in cm, tint, desaturation, brightness)
INSTANCES = {
    "MI_Forest_Moss": ("mossy_forest_floor", 320.0, (0.48, 0.84, 0.36), 0.06, 0.96),
    "MI_Forest_Path": ("trampled_forest_path", 290.0, (0.76, 0.64, 0.46), 0.10, 0.88),
    "MI_Forest_Rock": ("mossy_boulder", 420.0, (0.74, 0.80, 0.72), 0.15, 0.88),
    "MI_Forest_RuinStone": ("granite_cliff", 340.0, (0.34, 0.36, 0.38), 0.48, 0.58),
    "MI_Forest_Bark": ("moist_fallen_leaves", 240.0, (0.52, 0.44, 0.36), 0.25, 0.72),
    "MI_Forest_Leaves": ("mossy_forest_floor", 280.0, (0.36, 0.70, 0.28), 0.45, 0.92),
    "MI_Forest_LeavesDark": ("mossy_forest_floor", 280.0, (0.20, 0.46, 0.20), 0.45, 0.82),
}


def log(msg):
    unreal.log("NAGARA: " + str(msg))


# ------------------------------------------------------------------ textures

def import_texture(set_name, kind):
    name = f"T_{set_name}_{kind}"
    folder = f"{TEX_DIR}/{set_name}"
    path = f"{folder}/{name}"
    if not assets.does_asset_exist(path):
        src = f"{SRC}/{set_name}/{name}.png"
        if not os.path.exists(src):
            raise RuntimeError("missing source texture " + src)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", src)
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not tex:
        raise RuntimeError("import failed for " + path)
    if kind == "N":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    elif kind == "ORM":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
    else:
        tex.set_editor_property("srgb", True)
    tex.set_editor_property("max_texture_size", 2048)
    assets.save_loaded_asset(tex, False)
    return tex


textures = {}
for set_name in SETS:
    textures[set_name] = {
        "D": import_texture(set_name, "B"),
        "N": import_texture(set_name, "N"),
        "ARM": import_texture(set_name, "ORM"),
    }
log(f"Fab textures ready: {len(textures) * 3}")

# ------------------------------------------------------------------ master material

if assets.does_asset_exist(MASTER):
    fallback = assets.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
    for inst_name in INSTANCES:
        mi_p = f"{MAT_DIR}/{inst_name}"
        if assets.does_asset_exist(mi_p):
            mi_obj = assets.load_asset(mi_p)
            mel.set_material_instance_parent(mi_obj, fallback)
            assets.save_loaded_asset(mi_obj, False)
    if not assets.delete_asset(MASTER):
        raise RuntimeError("Could not delete old M_NagaraSurface cleanly")
master = tools.create_asset("M_NagaraSurface", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())

WAT = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
WAN = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal")
if not WAT or not WAN:
    raise RuntimeError("engine WorldAligned material functions not found")

default = textures["mossy_forest_floor"]


def expr(cls, x, y):
    return mel.create_material_expression(master, cls, x, y)


def link(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"could not connect {a.get_name()}[{a_out}] -> {b.get_name()}[{b_in}]")


def tex_param(name, tex, sampler, y):
    p = expr(unreal.MaterialExpressionTextureObjectParameter, -1300, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("texture", tex)
    p.set_editor_property("sampler_type", sampler)
    return p


def scalar(name, value, x, y):
    p = expr(unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", value)
    return p


tile = scalar("TileSize", 400.0, -1300, -300)
# the functions want a 3-vector size
tile3 = expr(unreal.MaterialExpressionAppendVector, -1100, -300)
tile2 = expr(unreal.MaterialExpressionAppendVector, -1200, -300)
link(tile, "", tile2, "A")
link(tile, "", tile2, "B")
link(tile2, "", tile3, "A")
link(tile, "", tile3, "B")


def world_aligned(func, tex_expr, y):
    call = expr(unreal.MaterialExpressionMaterialFunctionCall, -900, y)
    call.set_material_function(func)
    link(tex_expr, "", call, "TextureObject")
    link(tile3, "", call, "TextureSize")
    return call


base = world_aligned(WAT, tex_param("BaseColorTex", default["D"], unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, 0), 0)
arm = world_aligned(WAT, tex_param("ARMTex", default["ARM"], unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, 300), 300)
nrm = world_aligned(WAN, tex_param("NormalTex", default["N"], unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 600), 600)

# base colour: optional desaturation, tint, brightness
desat = expr(unreal.MaterialExpressionDesaturation, -550, 0)
link(base, "XYZ Texture", desat, "")
link(scalar("Desaturation", 0.0, -750, 120), "", desat, "Fraction")
tint = expr(unreal.MaterialExpressionVectorParameter, -550, 160)
tint.set_editor_property("parameter_name", "Tint")
tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
mul_tint = expr(unreal.MaterialExpressionMultiply, -350, 0)
link(desat, "", mul_tint, "A")
link(tint, "", mul_tint, "B")
mul_bright = expr(unreal.MaterialExpressionMultiply, -200, 0)
link(mul_tint, "", mul_bright, "A")
link(scalar("Brightness", 1.0, -350, 160), "", mul_bright, "B")
mel.connect_material_property(mul_bright, "", unreal.MaterialProperty.MP_BASE_COLOR)

# packed map: R = ambient occlusion, G = roughness (B = metal, unused: these are all non-metals)
ao = expr(unreal.MaterialExpressionComponentMask, -550, 300)
ao.set_editor_property("r", True)
ao.set_editor_property("g", False)
ao.set_editor_property("b", False)
ao.set_editor_property("a", False)
link(arm, "XYZ Texture", ao, "")
rough = expr(unreal.MaterialExpressionComponentMask, -550, 420)
rough.set_editor_property("r", False)
rough.set_editor_property("g", True)
rough.set_editor_property("b", False)
rough.set_editor_property("a", False)
link(arm, "XYZ Texture", rough, "")
mel.connect_material_property(ao, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(nrm, "XYZ Texture", unreal.MaterialProperty.MP_NORMAL)

master.set_editor_property("tangent_space_normal", False)
master.set_editor_property("used_with_instanced_static_meshes", True)
master.set_editor_property("used_with_skeletal_mesh", True)
mel.layout_material_expressions(master)
mel.recompile_material(master)
assets.save_loaded_asset(master, False)
log("master material built: " + MASTER)

# Also enable skeletal-mesh + ISM usage on M_NagaraPlain so skeletal NPCs never fall back to grey default material.
plain_path = MAT_DIR + "/M_NagaraPlain"
if assets.does_asset_exist(plain_path):
    plain = assets.load_asset(plain_path)
    p_chg = False
    for prop in ("used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
        if not plain.get_editor_property(prop):
            plain.set_editor_property(prop, True)
            p_chg = True
    if p_chg:
        mel.recompile_material(plain)
        assets.save_loaded_asset(plain, False)
        log("enabled skeletal_mesh + ISM usage on M_NagaraPlain")

# ------------------------------------------------------------------ instances

for name, (set_name, tile_size, tint_rgb, desaturation, brightness) in INSTANCES.items():
    path = f"{MAT_DIR}/{name}"
    mi = assets.load_asset(path)
    if not mi:
        mi = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, master)
    t = textures[set_name]
    mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", t["D"])
    mel.set_material_instance_texture_parameter_value(mi, "NormalTex", t["N"])
    mel.set_material_instance_texture_parameter_value(mi, "ARMTex", t["ARM"])
    mel.set_material_instance_scalar_parameter_value(mi, "TileSize", tile_size)
    mel.set_material_instance_scalar_parameter_value(mi, "Desaturation", desaturation)
    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", brightness)
    mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(tint_rgb[0], tint_rgb[1], tint_rgb[2], 1.0))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    log(f"{name} -> {set_name} (tile {tile_size:.0f} cm)")

log("DONE")
