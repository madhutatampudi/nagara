"""Build high-fidelity M_EW_Body and M_EW_Sword with micro-detail normals,
PBR material separation (obsidian armor, royal gold filigree, emerald gems/runes, velvet cloth),
Fresnel fabric sheen, gem edge glow, and cavity ambient occlusion.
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


def import_texture_if_needed(png_path, dest_dir, asset_name, is_normal=False):
    asset_path = f"{dest_dir}/{asset_name}"
    if not assets.does_asset_exist(asset_path):
        task = unreal.AssetImportTask()
        task.filename = png_path
        task.destination_path = dest_dir
        task.destination_name = asset_name
        task.automated = True
        task.replace_existing = True
        task.save = True
        tools.import_asset_tasks([task])
    tex = assets.load_asset(asset_path)
    if tex:
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("lod_bias", 0)
        if is_normal:
            tex.set_editor_property("srgb", False)
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("flip_green_channel", False)
        assets.save_loaded_asset(tex, False)
        log(f"Imported/configured texture: {asset_path}")
    return tex


# Import detail normal texture
detail_tex = import_texture_if_needed(
    "D:/AI/Game/Nagara/Tools/T_EW_DetailNormal.png",
    f"{DEST}/Textures",
    "T_EW_DetailNormal",
    is_normal=True
)


def node(m, cls, x, y):
    return mel.create_material_expression(m, cls, x, y)


def param(m, name, value, x, y):
    p = node(m, unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", float(value))
    return p


def vparam(m, name, r, g, b, x, y):
    n = node(m, unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", unreal.LinearColor(r, g, b, 1.0))
    return n


def link(a, a_out, b, b_in):
    mel.connect_material_expressions(a, a_out, b, b_in)


def k(m, v, x, y):
    n = node(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def c3(m, r, g, b, x, y):
    n = node(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return n


def mulN(m, a, b, x, y, a_out="", b_out=""):
    n = node(m, unreal.MaterialExpressionMultiply, x, y)
    link(a, a_out, n, "A")
    link(b, b_out, n, "B")
    return n


def addN(m, a, b, x, y, a_out="", b_out=""):
    n = node(m, unreal.MaterialExpressionAdd, x, y)
    link(a, a_out, n, "A")
    link(b, b_out, n, "B")
    return n


def subN(m, a, b, x, y, a_out="", b_out=""):
    n = node(m, unreal.MaterialExpressionSubtract, x, y)
    link(a, a_out, n, "A")
    link(b, b_out, n, "B")
    return n


def divN(m, a, b, x, y, a_out="", b_out=""):
    n = node(m, unreal.MaterialExpressionDivide, x, y)
    link(a, a_out, n, "A")
    link(b, b_out, n, "B")
    return n


def satN(m, a, x, y, a_out=""):
    n = node(m, unreal.MaterialExpressionSaturate, x, y)
    link(a, a_out, n, "")
    return n


def lerpN(m, a, b, alpha, x, y, a_out="", b_out="", alpha_out=""):
    n = node(m, unreal.MaterialExpressionLinearInterpolate, x, y)
    link(a, a_out, n, "A")
    link(b, b_out, n, "B")
    link(alpha, alpha_out, n, "Alpha")
    return n


def cmask(m, src, ch, x, y, src_out=""):
    c = node(m, unreal.MaterialExpressionComponentMask, x, y)
    for key in ("r", "g", "b", "a"):
        c.set_editor_property(key, key == ch)
    link(src, src_out, c, "")
    return c


def build_enhanced(name, part, boost, sat, rough_scale, glow, detail_tile, detail_strength):
    path = f"{DEST}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    mat = tools.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())

    def tex(kind, x, y, sampler):
        n = node(mat, ME, x, y)
        n.texture = assets.load_asset(f"{DEST}/Textures/{part}_{kind}")
        n.set_editor_property("sampler_type", sampler)
        return n

    # Primary textures
    base = tex("basecolor", -2800, -600, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    rough = tex("roughness", -2800, 200, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    metal = tex("metallic", -2800, 600, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    norm = tex("normal", -2800, 1100, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)

    # Micro-detail Normal texture & tiling
    tc = node(mat, unreal.MaterialExpressionTextureCoordinate, -3100, 1400)
    tc.set_editor_property("u_tiling", float(detail_tile))
    tc.set_editor_property("v_tiling", float(detail_tile))

    det_sample = node(mat, ME, -2800, 1400)
    det_sample.texture = detail_tex
    det_sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    link(tc, "", det_sample, "UVs")

    # --- Tangent-space Normal Blend (Whiteout / Angle-Corrected)
    base_norm_xy = node(mat, unreal.MaterialExpressionComponentMask, -2500, 1100)
    base_norm_xy.set_editor_property("r", True)
    base_norm_xy.set_editor_property("g", True)
    base_norm_xy.set_editor_property("b", False)
    base_norm_xy.set_editor_property("a", False)
    link(norm, "", base_norm_xy, "")

    base_norm_z = node(mat, unreal.MaterialExpressionComponentMask, -2500, 1250)
    base_norm_z.set_editor_property("r", False)
    base_norm_z.set_editor_property("g", False)
    base_norm_z.set_editor_property("b", True)
    base_norm_z.set_editor_property("a", False)
    link(norm, "", base_norm_z, "")

    det_norm_xy = node(mat, unreal.MaterialExpressionComponentMask, -2500, 1400)
    det_norm_xy.set_editor_property("r", True)
    det_norm_xy.set_editor_property("g", True)
    det_norm_xy.set_editor_property("b", False)
    det_norm_xy.set_editor_property("a", False)
    link(det_sample, "", det_norm_xy, "")

    scaled_det_xy = mulN(mat, det_norm_xy, param(mat, "DetailNormalStrength", detail_strength, -2500, 1550), -2300, 1400)
    blended_xy = addN(mat, base_norm_xy, scaled_det_xy, -2100, 1200)

    appended_norm = node(mat, unreal.MaterialExpressionAppendVector, -1900, 1200)
    link(blended_xy, "", appended_norm, "A")
    link(base_norm_z, "", appended_norm, "B")

    final_normal = node(mat, unreal.MaterialExpressionNormalize, -1700, 1200)
    link(appended_norm, "", final_normal, "")
    mel.connect_material_property(final_normal, "", OUT.MP_NORMAL)

    # --- Segmentation & Color Masking
    r_ = cmask(mat, base, "r", -2500, -700, "RGB")
    g_ = cmask(mat, base, "g", -2500, -580, "RGB")
    b_ = cmask(mat, base, "b", -2500, -460, "RGB")

    lum = node(mat, unreal.MaterialExpressionDotProduct, -2500, -320)
    link(base, "RGB", lum, "A")
    link(c3(mat, 0.30, 0.59, 0.11, -2700, -300), "", lum, "B")

    # Gold mask: warm saturated yellow/amber
    rb = subN(mat, r_, b_, -2250, -700)
    dv = divN(mat, rb, addN(mat, r_, k(mat, 0.01, -2350, -600), -2250, -620), -2050, -680)
    sat_gold = satN(mat, mulN(mat, subN(mat, dv, k(mat, 0.64, -2050, -580), -1900, -620), param(mat, "GoldGain", 14.0, -2050, -500), -1750, -620), -1600, -620)
    lum_gate = satN(mat, mulN(mat, subN(mat, lum, k(mat, 0.05, -2350, -180), -2200, -220), param(mat, "GoldLumGate", 14.0, -2250, -120), -2050, -220), -1850, -220)
    gold_mask = mulN(mat, sat_gold, lum_gate, -1450, -500)

    # Emerald mask: green distinctly above red and blue
    gmax = node(mat, unreal.MaterialExpressionMax, -2250, -380)
    link(r_, "", gmax, "A")
    link(b_, "", gmax, "B")
    g_diff = subN(mat, subN(mat, g_, gmax, -2050, -380), k(mat, 0.025, -2050, -300), -1950, -350)
    emer_mask = satN(mat, mulN(mat, g_diff, param(mat, "EmeraldMaskGain", 50.0, -2050, -240), -1800, -350), -1600, -350)

    # Distinguish Emerald Gems/Runes from Emerald/Teal Cloth
    gem_gate = satN(mat, mulN(mat, subN(mat, lum, k(mat, 0.20, -1700, -200), -1550, -220), param(mat, "GemGateGain", 6.0, -1550, -140), -1400, -220), -1250, -220)
    emer_gem_mask = mulN(mat, emer_mask, gem_gate, -1100, -280)
    emer_cloth_mask = mulN(mat, emer_mask, subN(mat, k(mat, 1.0, -1300, -80), gem_gate, -1200, -100), -1050, -150)

    # --- Shading Palette Ramps
    gold_tint = vparam(mat, "GoldTint", 1.0, 0.78, 0.16, -1600, -750)
    gold_shading = mulN(mat, gold_tint, addN(mat, param(mat, "GoldBase", 0.38, -1800, -800), mulN(mat, lum, param(mat, "GoldLumScale", 3.2, -1800, -700), -1600, -700), -1400, -750), -1200, -750)

    emer_tint = vparam(mat, "EmeraldTint", 0.02, 0.90, 0.32, -1600, -400)
    gem_shading = mulN(mat, emer_tint, addN(mat, param(mat, "EmeraldBase", 0.32, -1800, -450), mulN(mat, lum, param(mat, "EmeraldLumScale", 4.2, -1800, -350), -1600, -350), -1400, -400), -1200, -400)

    # --- Base Color with Cloth Sheen
    boosted_base = mulN(mat, base, param(mat, "ColorBoost", boost, -2400, -900), -2200, -900, "RGB")
    grey = node(mat, unreal.MaterialExpressionDesaturation, -2000, -900)
    link(boosted_base, "", grey, "")
    desat_color = lerpN(mat, grey, boosted_base, param(mat, "Saturation", sat, -2000, -800), -1800, -900)

    # Cloth Fresnel Rim / Velvet Sheen
    fresnel_cloth = node(mat, unreal.MaterialExpressionFresnel, -1800, -1050)
    fresnel_cloth.set_editor_property("exponent", 3.2)
    cloth_sheen = mulN(mat, emer_tint, mulN(mat, fresnel_cloth, param(mat, "ClothSheenStrength", 0.45, -1600, -1000), -1400, -1050), -1200, -1050)
    cloth_final_color = addN(mat, desat_color, cloth_sheen, -1000, -950)

    # Compose Base Color layers
    col_with_cloth = lerpN(mat, desat_color, cloth_final_color, emer_cloth_mask, -800, -800)
    col_with_gold = lerpN(mat, col_with_cloth, gold_shading, gold_mask, -600, -750)
    final_base_color = lerpN(mat, col_with_gold, gem_shading, emer_gem_mask, -400, -700)
    mel.connect_material_property(final_base_color, "", OUT.MP_BASE_COLOR)

    # --- Metallic: Gold=1.0, Armor=0.92, Cloth=0.0, Gems=0.0
    metal_r = cmask(mat, metal, "r", -2500, 600)
    armor_metal = mulN(mat, metal_r, param(mat, "ArmorMetallic", 0.92, -2300, 700), -2100, 600)
    non_cloth_metal = lerpN(mat, armor_metal, k(mat, 0.0, -1900, 750), emer_cloth_mask, -1700, 600)
    non_gem_metal = lerpN(mat, non_cloth_metal, k(mat, 0.0, -1500, 750), emer_gem_mask, -1300, 600)
    final_metallic = lerpN(mat, non_gem_metal, param(mat, "GoldMetallic", 1.0, -1100, 750), gold_mask, -900, 600)
    mel.connect_material_property(final_metallic, "", OUT.MP_METALLIC)

    # --- Roughness: Gold=0.18, Gems=0.08, Armor=0.34, Cloth=0.76
    rough_r = cmask(mat, rough, "r", -2500, 200)
    scaled_rough = mulN(mat, rough_r, param(mat, "RoughnessScale", rough_scale, -2300, 320), -2100, 200)
    rough_with_cloth = lerpN(mat, scaled_rough, param(mat, "ClothRoughness", 0.76, -1900, 350), emer_cloth_mask, -1700, 200)
    rough_with_gold = lerpN(mat, rough_with_cloth, param(mat, "GoldRoughness", 0.18, -1500, 350), gold_mask, -1300, 200)
    final_roughness = lerpN(mat, rough_with_gold, param(mat, "GemRoughness", 0.08, -1100, 350), emer_gem_mask, -900, 200)
    mel.connect_material_property(final_roughness, "", OUT.MP_ROUGHNESS)

    # --- Specular: High on gems (0.90), soft on cloth (0.25), standard (0.50) on armor
    spec_with_cloth = lerpN(mat, k(mat, 0.50, -1700, 480), param(mat, "ClothSpecular", 0.25, -1500, 520), emer_cloth_mask, -1300, 480)
    final_specular = lerpN(mat, spec_with_cloth, param(mat, "GemSpecular", 0.90, -1100, 520), emer_gem_mask, -900, 480)
    mel.connect_material_property(final_specular, "", OUT.MP_SPECULAR)

    # --- Emissive: Radiant Emerald Gems/Runes + Fresnel Edge Pulse + Sacred Gold Sheen
    e_gem_core = mulN(mat, mulN(mat, gem_shading, emer_gem_mask, -700, -350), param(mat, "EmeraldGlow", glow, -700, -250), -500, -350)
    fresnel_gem = node(mat, unreal.MaterialExpressionFresnel, -700, -100)
    fresnel_gem.set_editor_property("exponent", 2.2)
    e_gem_pulse = mulN(mat, mulN(mat, emer_tint, fresnel_gem, -500, -100), mulN(mat, emer_gem_mask, param(mat, "GemEdgePulse", 2.0, -500, 0), -350, -50), -200, -100)
    e_gold_sheen = mulN(mat, mulN(mat, gold_shading, gold_mask, -700, 50), param(mat, "GoldGlow", 0.20, -700, 150), -500, 50)
    final_emissive = addN(mat, addN(mat, e_gem_core, e_gem_pulse, -200, -250), e_gold_sheen, 0, -150)
    mel.connect_material_property(final_emissive, "", OUT.MP_EMISSIVE_COLOR)

    # --- Ambient Occlusion / Micro-Cavity Darkening
    cavity = satN(mat, addN(mat, mulN(mat, lum, param(mat, "CavityGain", 2.2, -1800, 950), -1600, 900), k(mat, 0.35, -1600, 1020), -1400, 900), -1200, 900)
    mel.connect_material_property(cavity, "", OUT.MP_AMBIENT_OCCLUSION)

    # Skeletal mesh usage flags
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mat.set_editor_property("used_with_static_lighting", False)
    mel.recompile_material(mat)
    assets.save_loaded_asset(mat, False)
    log(f"Enhanced material built: {path}")
    return mat


# Body: Tiling 24.0, Strength 0.65, Glow 3.5
body_mat = build_enhanced("M_EW_Body", "body", boost=1.45, sat=1.35, rough_scale=0.82, glow=3.5, detail_tile=24.0, detail_strength=0.65)

# Sword: Tiling 32.0, Strength 0.75, Glow 5.5 (extra radiant blade runes)
sword_mat = build_enhanced("M_EW_Sword", "sword", boost=1.40, sat=1.30, rough_scale=0.75, glow=5.5, detail_tile=32.0, detail_strength=0.75)

# Assign to Body Mesh
body = assets.load_asset(DEST + "/EW_Hero_Body")
if body:
    slots = list(body.get_editor_property("materials"))
    for i, s in enumerate(slots):
        s.set_editor_property("material_interface", body_mat if i == 0 else sword_mat)
    body.set_editor_property("materials", slots)
    assets.save_loaded_asset(body, False)
    log(f"Assigned M_EW_Body to EW_Hero_Body ({len(slots)} slots)")

# Assign to Sword Mesh (all material slots)
sword = assets.load_asset(DEST + "/EW_Sword")
if sword:
    slots = sword.get_editor_property("static_materials")
    for s in slots:
        s.set_editor_property("material_interface", sword_mat)
    sword.set_editor_property("static_materials", slots)
    assets.save_loaded_asset(sword, False)
    log(f"Assigned M_EW_Sword to EW_Sword ({len(slots)} slots)")

log("ALL HERO MATERIALS SUCCESSFULLY ENHANCED")
