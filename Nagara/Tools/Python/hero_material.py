"""Build M_EW_Body and M_EW_Sword from the imported maps and assign them to the hero meshes.
Maps: base colour (sRGB), roughness and metallic (grey, read from R), normal (Blender maps, green flipped on import).
Look controls (material parameters, tuned from the owner's "dull colours" feedback 2026-11-17):
  ColorBoost (brightness), Saturation (1 = as baked), RoughnessScale, EmeraldGlow (emissive on emerald-green texels).
Run headless: run_game.ps1 -Script hero_material.py
"""
import unreal

DEST = "/Game/Characters/EternalWarrior"
mel = unreal.MaterialEditingLibrary
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
OUT = unreal.MaterialProperty
ME = unreal.MaterialExpressionTextureSample


def log(msg):
    unreal.log("NAGARA: " + msg)


def node(m, cls, x, y):
    return mel.create_material_expression(m, cls, x, y)


def param(m, name, value, x, y):
    p = node(m, unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", value)
    return p


def link(a, a_out, b, b_in):
    mel.connect_material_expressions(a, a_out, b, b_in)


def build(name, part, boost, sat, rough_scale, glow):
    path = f"{DEST}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())

    def tex(kind, x, y, sampler):
        n = node(m, ME, x, y)
        n.texture = assets.load_asset(f"{DEST}/Textures/{part}_{kind}")
        n.set_editor_property("sampler_type", sampler)
        return n

    base = tex("basecolor", -1400, -400, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    rough = tex("roughness", -1400, 0, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    metal = tex("metallic", -1400, 300, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    norm = tex("normal", -1400, 600, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    # colour: brightness, then saturation (lerp from grey)
    mul = node(m, unreal.MaterialExpressionMultiply, -1100, -400)
    link(base, "RGB", mul, "A"); link(param(m, "ColorBoost", boost, -1300, -250), "", mul, "B")
    grey = node(m, unreal.MaterialExpressionDesaturation, -900, -450)
    link(mul, "", grey, "")
    lerp = node(m, unreal.MaterialExpressionLinearInterpolate, -700, -400)
    link(grey, "", lerp, "A"); link(mul, "", lerp, "B"); link(param(m, "Saturation", sat, -900, -300), "", lerp, "Alpha")
    mel.connect_material_property(lerp, "", OUT.MP_BASE_COLOR)
    # emerald glow: texels where green clearly beats red and blue
    def mask(ch, y):
        c = node(m, unreal.MaterialExpressionComponentMask, -1100, y)
        for k in ("r", "g", "b", "a"):
            c.set_editor_property(k, k == ch)
        link(base, "RGB", c, "")
        return c
    r_, g_, b_ = mask("r", -150), mask("g", -50), mask("b", 50)
    mx = node(m, unreal.MaterialExpressionMax, -900, 0); link(r_, "", mx, "A"); link(b_, "", mx, "B")
    sub = node(m, unreal.MaterialExpressionSubtract, -750, -50); link(g_, "", sub, "A"); link(mx, "", sub, "B")
    m8 = node(m, unreal.MaterialExpressionMultiply, -600, -50); link(sub, "", m8, "A"); link(param(m, "EmeraldMaskGain", 8.0, -750, 50), "", m8, "B")
    sat_ = node(m, unreal.MaterialExpressionSaturate, -450, -50); link(m8, "", sat_, "")
    em1 = node(m, unreal.MaterialExpressionMultiply, -300, -150); link(lerp, "", em1, "A"); link(sat_, "", em1, "B")
    em2 = node(m, unreal.MaterialExpressionMultiply, -150, -150); link(em1, "", em2, "A"); link(param(m, "EmeraldGlow", glow, -300, 0), "", em2, "B")
    mel.connect_material_property(em2, "", OUT.MP_EMISSIVE_COLOR)
    # roughness and metallic
    rs = node(m, unreal.MaterialExpressionMultiply, -1100, 0)
    link(rough, "R", rs, "A"); link(param(m, "RoughnessScale", rough_scale, -1300, 100), "", rs, "B")
    mel.connect_material_property(rs, "", OUT.MP_ROUGHNESS)
    mel.connect_material_property(metal, "R", OUT.MP_METALLIC)
    mel.connect_material_property(norm, "RGB", OUT.MP_NORMAL)
    mel.recompile_material(m)
    assets.save_loaded_asset(m, False)
    log("material " + path)
    return m


body_mat = build("M_EW_Body", "body", 1.45, 1.35, 0.85, 3.0)
sword_mat = build("M_EW_Sword", "sword", 1.35, 1.3, 0.8, 4.0)

body = assets.load_asset(DEST + "/EW_Hero_Body")
slots = list(body.get_editor_property("materials"))
for i, s in enumerate(slots):
    # slot 0 = the body, slot 1 = the sword on his back (joined into the mesh, skinned to spine_03)
    s.set_editor_property("material_interface", body_mat if i == 0 else sword_mat)
body.set_editor_property("materials", slots)
assets.save_loaded_asset(body, False)
log("body slots: %d" % len(slots))

sword = assets.load_asset(DEST + "/EW_Sword")
sword.set_material(0, sword_mat)
assets.save_loaded_asset(sword, False)
log("DONE")
