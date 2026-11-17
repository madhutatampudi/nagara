"""Build M_EW_Body and M_EW_Sword from the imported maps and assign them to the hero meshes.
Maps: base colour (sRGB), roughness and metallic (grey, read from R), normal (Blender maps, green flipped on import).
Emerald gem glow and the sword's emerald edge come later from an emissive mask.
Run headless: run_game.ps1 -Script hero_material.py
"""
import unreal

DEST = "/Game/Characters/EternalWarrior"
mel = unreal.MaterialEditingLibrary
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
OUT = unreal.MaterialProperty


def log(msg):
    unreal.log("NAGARA: " + msg)


def build(name, part):
    path = f"{DEST}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    def tex(kind, x, y, sampler):
        node = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, x, y)
        node.texture = assets.load_asset(f"{DEST}/Textures/{part}_{kind}")
        node.set_editor_property("sampler_type", sampler)
        return node
    base = tex("basecolor", -600, -300, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    rough = tex("roughness", -600, 0, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    metal = tex("metallic", -600, 300, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    norm = tex("normal", -600, 600, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    mel.connect_material_property(base, "RGB", OUT.MP_BASE_COLOR)
    mel.connect_material_property(rough, "R", OUT.MP_ROUGHNESS)
    mel.connect_material_property(metal, "R", OUT.MP_METALLIC)
    mel.connect_material_property(norm, "RGB", OUT.MP_NORMAL)
    mel.recompile_material(m)
    assets.save_loaded_asset(m, False)
    log("material " + path)
    return m


body_mat = build("M_EW_Body", "body")
sword_mat = build("M_EW_Sword", "sword")

body = assets.load_asset(DEST + "/EW_Hero_Body")
slots = list(body.get_editor_property("materials"))
for s in slots:
    s.set_editor_property("material_interface", body_mat)
body.set_editor_property("materials", slots)
assets.save_loaded_asset(body, False)
log("body slots: %d" % len(slots))

sword = assets.load_asset(DEST + "/EW_Sword")
sword.set_material(0, sword_mat)
assets.save_loaded_asset(sword, False)
log("DONE")
