"""NAGARA Phase 5 - import the models built in Blender (Tools/Blender/*.py) and give them their materials.

The Blender scripts export FBX files whose material slots are named by role (Stone, Copper, Gold, Bark, Blossom...).
This script imports each FBX into /Game/World/Buildings, then assigns a project material to every slot by that
name: stone from the existing ruin-stone set (projected in world space, so the models need no UVs for it), plain
graded materials for copper, gold, wood, glass and lamps, and the scanned bark and leaf sets for the tree.

Run after phase5_model_materials.py. Re-runnable (NAGARA_REIMPORT=1 re-imports the FBX files).
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
registry = unreal.AssetRegistryHelpers.get_asset_registry()
mel = unreal.MaterialEditingLibrary

SRC = "D:/AI/Game/Downloads/Blender"
DST = "/Game/World/Buildings"
MATS = DST + "/Materials"
REIMPORT = os.environ.get("NAGARA_REIMPORT") == "1"
MODELS = sorted(os.path.splitext(f)[0] for f in os.listdir(SRC) if f.lower().endswith(".fbx"))
MP = unreal.MaterialProperty


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def lin(r, g, b):
    return unreal.LinearColor(r, g, b, 1.0)


# ---------------------------------------------------------------- a plain graded material: two colours mixed by
# soft world-space noise (patina, grain), with roughness, metal and glow
PLAIN = "/Game/World/Materials/M_NagaraPlain"
if assets.does_asset_exist(PLAIN):
    plain = unreal.load_asset(PLAIN)
    mel.delete_all_material_expressions(plain)
else:
    plain = tools.create_asset("M_NagaraPlain", "/Game/World/Materials", unreal.Material, unreal.MaterialFactoryNew())
for flag in ("used_with_instanced_static_meshes", "used_with_nanite"):
    plain.set_editor_property(flag, True)


def node(cls, x, y):
    return mel.create_material_expression(plain, cls, x, y)


def vec(name, colour, y):
    e = node(unreal.MaterialExpressionVectorParameter, -900, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", colour)
    return e


def num(name, value, y):
    e = node(unreal.MaterialExpressionScalarParameter, -900, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


noise = node(unreal.MaterialExpressionNoise, -900, -500)
noise.set_editor_property("scale", 0.02)
noise.set_editor_property("levels", 3)
noise.set_editor_property("output_min", 0.0)
noise.set_editor_property("output_max", 1.0)
try:
    noise.set_editor_property("noise_function", unreal.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX)
except Exception as e:
    log(f"noise function left at its default: {e}")
mix = node(unreal.MaterialExpressionLinearInterpolate, -500, -300)
mel.connect_material_expressions(vec("ColorA", lin(0.5, 0.5, 0.5), -350), "", mix, "A")
mel.connect_material_expressions(vec("ColorB", lin(0.4, 0.4, 0.4), -150), "", mix, "B")
mel.connect_material_expressions(noise, "", mix, "Alpha")
mel.connect_material_property(mix, "", MP.MP_BASE_COLOR)
mel.connect_material_property(num("Roughness", 0.6, 50), "", MP.MP_ROUGHNESS)
mel.connect_material_property(num("Metallic", 0.0, 150), "", MP.MP_METALLIC)
glow = node(unreal.MaterialExpressionMultiply, -500, 300)
mel.connect_material_expressions(mix, "", glow, "A")
mel.connect_material_expressions(num("Glow", 0.0, 350), "", glow, "B")
mel.connect_material_property(glow, "", MP.MP_EMISSIVE_COLOR)
mel.recompile_material(plain)
assets.save_loaded_asset(plain, False)

# the world-projected surface material must also draw on Nanite meshes
surface = unreal.load_asset("/Game/World/Materials/M_NagaraSurface")
changed = False
for flag in ("used_with_instanced_static_meshes", "used_with_nanite"):
    if not surface.get_editor_property(flag):
        surface.set_editor_property(flag, True)
        changed = True
if changed:
    mel.recompile_material(surface)
    assets.save_loaded_asset(surface, False)


def instance(name, parent, scalars=None, colours=None):
    path = f"{MATS}/{name}"
    mi = unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    for key, value in (scalars or {}).items():
        mel.set_material_instance_scalar_parameter_value(mi, key, value)
    for key, value in (colours or {}).items():
        mel.set_material_instance_vector_parameter_value(mi, key, value)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    return mi


ruin = unreal.load_asset("/Game/World/Materials/MI_Forest_RuinStone")
bark = unreal.load_asset("/Game/World/Materials/MI_Forest_Bark")
leaves = unreal.load_asset("/Game/World/Fab/Materials/MI_Fab_BeechFern") or unreal.load_asset("/Game/World/Materials/MI_Forest_LeavesDark")
for needed in (ruin, bark, leaves):
    if not needed:
        raise RuntimeError("a source material is missing: run phase5_textures.py first")

SLOTS = {
    # dark basalt obsidian temples & archways matching art direction + reference images, with warm antique gold trim
    "Stone": instance("MI_Build_Stone", ruin, {"TileSize": 300.0, "Brightness": 0.48, "Desaturation": 0.52}),
    "StoneTrim": instance("MI_Build_StoneTrim", ruin, {"TileSize": 200.0, "Brightness": 0.74, "Desaturation": 0.42}),
    "StoneDark": instance("MI_Build_StoneDark", ruin, {"TileSize": 300.0, "Brightness": 0.30, "Desaturation": 0.58}),
    # weathered obsidian-bronze: dark slate with subtle warm bronze patina (emerald stays reserved for Astra and player)
    "Copper": instance("MI_Build_Copper", plain, {"Roughness": 0.45, "Metallic": 0.65}, {"ColorA": lin(0.025, 0.028, 0.035), "ColorB": lin(0.055, 0.052, 0.048)}),
    "Gold": instance("MI_Build_Gold", plain, {"Roughness": 0.28, "Metallic": 1.0}, {"ColorA": lin(0.88, 0.60, 0.15), "ColorB": lin(0.70, 0.44, 0.10)}),
    "Wood": instance("MI_Build_Wood", plain, {"Roughness": 0.75, "Metallic": 0.0}, {"ColorA": lin(0.065, 0.032, 0.015), "ColorB": lin(0.11, 0.055, 0.026)}),
    "Glass": instance("MI_Build_Glass", plain, {"Roughness": 0.45, "Metallic": 0.1}, {"ColorA": lin(0.012, 0.014, 0.016), "ColorB": lin(0.022, 0.024, 0.026)}),
    "Lamp": instance("MI_Build_Lamp", plain, {"Roughness": 0.5, "Glow": 0.55}, {"ColorA": lin(0.88, 0.48, 0.14), "ColorB": lin(0.95, 0.58, 0.22)}),
    "Bark": bark,
    "Blossom": leaves,
    "Leaf": leaves,
    # dyed cloth for banners and awnings, and fired clay for pots
    "Cloth": instance("MI_Build_Cloth", plain, {"Roughness": 0.85}, {"ColorA": lin(0.025, 0.025, 0.032), "ColorB": lin(0.045, 0.042, 0.048)}),
    "ClothRed": instance("MI_Build_ClothRed", plain, {"Roughness": 0.85}, {"ColorA": lin(0.10, 0.02, 0.018), "ColorB": lin(0.14, 0.03, 0.022)}),
    "Clay": instance("MI_Build_Clay", plain, {"Roughness": 0.7}, {"ColorA": lin(0.36, 0.15, 0.07), "ColorB": lin(0.28, 0.11, 0.05)}),
}

# ---------------------------------------------------------------- import and dress each model
for name in MODELS:
    dest = f"{DST}/{name}"
    path = f"{dest}/{name}"
    fbx = f"{SRC}/{name}.fbx"
    if REIMPORT or not assets.does_asset_exist(path):
        if not os.path.exists(fbx):
            log(f"{name}: {fbx} not found (run the Blender script first), skipped")
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", fbx)
        task.set_editor_property("destination_path", dest)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tools.import_asset_tasks([task])
    meshes = [d.get_asset() for d in registry.get_assets_by_path(dest, recursive=True) if str(d.asset_class_path.asset_name) == "StaticMesh"]
    if len(meshes) != 1:
        raise RuntimeError(f"{name}: expected one static mesh after import, found {[m.get_name() for m in meshes]}")
    sm = meshes[0]
    missing = []
    for index, slot in enumerate(sm.static_materials):
        key = str(slot.material_slot_name)
        if key in SLOTS:
            sm.set_material(index, SLOTS[key])
        else:
            missing.append(key)
    settings = sm.get_editor_property("nanite_settings")
    if not settings.get_editor_property("enabled"):
        settings.set_editor_property("enabled", True)
        sm.set_editor_property("nanite_settings", settings)
    assets.save_loaded_asset(sm, False)
    box = sm.get_bounding_box()
    size = box.max - box.min
    log(f"MODEL {name} | {sm.get_path_name()} | {size.x:.0f} x {size.y:.0f} x {size.z:.0f} cm | min z {box.min.z:.0f} | slots {[str(s.material_slot_name) for s in sm.static_materials]} | unmatched {missing}")
log("DONE")
