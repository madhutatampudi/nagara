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
    # ---- palette remap (owner's reference sheets, 2026-11-17: bright glowing gold and vivid emerald, not dull brown)
    def c3(r, g, b, x, y):
        n = node(m, unreal.MaterialExpressionConstant3Vector, x, y)
        n.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
        return n

    def vparam(name, r, g, b, x, y):
        n = node(m, unreal.MaterialExpressionVectorParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", unreal.LinearColor(r, g, b, 1.0))
        return n

    def k(v, x, y):
        n = node(m, unreal.MaterialExpressionConstant, x, y)
        n.set_editor_property("r", v)
        return n

    def cmask(ch, x, y):
        c = node(m, unreal.MaterialExpressionComponentMask, x, y)
        for k in ("r", "g", "b", "a"):
            c.set_editor_property(k, k == ch)
        link(base, "RGB", c, "")
        return c

    def mulN(a, b, x, y):
        n = node(m, unreal.MaterialExpressionMultiply, x, y); link(a, "", n, "A"); link(b, "", n, "B"); return n

    def subN(a, b, x, y):
        n = node(m, unreal.MaterialExpressionSubtract, x, y); link(a, "", n, "A"); link(b, "", n, "B"); return n

    def addN(a, b, x, y):
        n = node(m, unreal.MaterialExpressionAdd, x, y); link(a, "", n, "A"); link(b, "", n, "B"); return n

    def satN(a, x, y):
        n = node(m, unreal.MaterialExpressionSaturate, x, y); link(a, "", n, ""); return n

    r_, g_, b_ = cmask("r", -2400, -600), cmask("g", -2400, -500), cmask("b", -2400, -400)
    lum = node(m, unreal.MaterialExpressionDotProduct, -2400, -250)
    link(base, "RGB", lum, "A"); link(c3(0.30, 0.59, 0.11, -2600, -200), "", lum, "B")
    # gold mask: red clearly above blue relative to red (saturated warm), and not black
    rb = subN(r_, b_, -2150, -600)
    dv = node(m, unreal.MaterialExpressionDivide, -1950, -600); link(rb, "", dv, "A"); link(addN(r_, k(0.01, -2150, -520), -2150, -540), "", dv, "B")
    # (the constant above is 0 by default; give it a tiny value to avoid dividing by zero)
    sat_gold = satN(mulN(subN(dv, k(0.64, -1950, -520), -1800, -560), param(m, "GoldGain", 14.0, -1950, -450), -1650, -560), -1500, -560)
    lum_gate = satN(mulN(subN(lum, k(0.05, -2300, -120), -2150, -180), param(m, "GoldLumGate", 14.0, -2200, -150), -2000, -200), -1800, -200)   # dark warm blacks (hair, plain plate) must not count as gold
    gold_mask = mulN(sat_gold, lum_gate, -1350, -450)
    gold_out = mulN(vparam("GoldTint", 1.0, 0.72, 0.12, -1500, -700), addN(param(m, "GoldBase", 0.35, -1700, -750), mulN(lum, param(m, "GoldLumScale", 3.0, -1700, -650), -1500, -650), -1300, -700), -1100, -700)
    # emerald mask: green clearly above red and blue
    gmax = node(m, unreal.MaterialExpressionMax, -2150, -300); link(r_, "", gmax, "A"); link(b_, "", gmax, "B")
    emer_mask = satN(mulN(subN(subN(g_, gmax, -1950, -300), k(0.025, -1950, -250), -1850, -280), param(m, "EmeraldMaskGain", 50.0, -1950, -200), -1750, -300), -1550, -300)   # faint speckles (diff < 0.025) must not glow green
    emer_out = mulN(vparam("EmeraldTint", 0.0, 0.85, 0.32, -1500, -350), addN(param(m, "EmeraldBase", 0.30, -1700, -400), mulN(lum, param(m, "EmeraldLumScale", 4.0, -1700, -300), -1500, -300), -1300, -350), -1100, -350)
    # colour: brightness x saturation first, then the gold and emerald remaps
    mul = node(m, unreal.MaterialExpressionMultiply, -1100, -400)
    link(base, "RGB", mul, "A"); link(param(m, "ColorBoost", boost, -1300, -250), "", mul, "B")
    grey = node(m, unreal.MaterialExpressionDesaturation, -900, -450)
    link(mul, "", grey, "")
    lerp = node(m, unreal.MaterialExpressionLinearInterpolate, -700, -400)
    link(grey, "", lerp, "A"); link(mul, "", lerp, "B"); link(param(m, "Saturation", sat, -900, -300), "", lerp, "Alpha")
    lg = node(m, unreal.MaterialExpressionLinearInterpolate, -500, -400)
    link(lerp, "", lg, "A"); link(gold_out, "", lg, "B"); link(gold_mask, "", lg, "Alpha")
    le = node(m, unreal.MaterialExpressionLinearInterpolate, -300, -400)
    link(lg, "", le, "A"); link(emer_out, "", le, "B"); link(emer_mask, "", le, "Alpha")
    mel.connect_material_property(le, "", OUT.MP_BASE_COLOR)
    # emissive: emerald glows strongly, gold a little
    e1 = mulN(mulN(emer_out, emer_mask, -300, -150), param(m, "EmeraldGlow", glow, -300, 0), -150, -150)
    e2 = mulN(mulN(gold_out, gold_mask, -300, 100), param(m, "GoldGlow", 0.25, -300, 200), -150, 100)
    mel.connect_material_property(addN(e1, e2, 0, -50), "", OUT.MP_EMISSIVE_COLOR)
    # roughness and metallic
    rs = node(m, unreal.MaterialExpressionMultiply, -1100, 0)
    link(rough, "R", rs, "A"); link(param(m, "RoughnessScale", rough_scale, -1300, 100), "", rs, "B")
    gr = node(m, unreal.MaterialExpressionLinearInterpolate, -900, 100)
    link(rs, "", gr, "A"); link(param(m, "GoldRoughness", 0.22, -1000, 200), "", gr, "B"); link(gold_mask, "", gr, "Alpha")
    gm = node(m, unreal.MaterialExpressionLinearInterpolate, -900, 350)
    link(mulN(metal, param(m, "NonGoldMetal", 0.6, -1150, 350), -1000, 330), "", gm, "A"); link(param(m, "GoldMetallic", 1.0, -1000, 450), "", gm, "B"); link(gold_mask, "", gm, "Alpha")
    mel.connect_material_property(gr, "", OUT.MP_ROUGHNESS)
    mel.connect_material_property(gm, "", OUT.MP_METALLIC)
    mel.connect_material_property(norm, "RGB", OUT.MP_NORMAL)
    # the game (not the editor) needs the usage flag set and saved, or it falls back to the default material
    m.set_editor_property("used_with_skeletal_mesh", True)
    m.set_editor_property("used_with_static_lighting", False)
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
