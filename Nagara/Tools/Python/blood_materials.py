"""NAGARA - procedural blood materials (combat-souls, 2026-11-30; owner priority "blood splashes", no download):
  /Game/Combat/Materials/M_BloodDrop   lit droplet: Color (red) as base colour, moderate roughness and specular (a mirror-wet drop read white)
  /Game/Combat/Materials/M_BloodSplat  deferred decal: a round splat broken up by world-space noise, Color param, wet roughness,
                                       faded by the decal's own lifetime (DecalLifetimeOpacity), so SetFadeIn/SetFadeOut work
Used by ANagaraBloodBurst. Run headless: Tools/run_game.ps1 -Script blood_materials.py
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
DIR = "/Game/Combat/Materials"
BLOOD = unreal.LinearColor(0.09, 0.004, 0.004, 1.0)


def log(m):
    unreal.log("NAGARA: " + m)


def fresh(name):
    path = DIR + "/" + name
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    return tools.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew()), path


def node(m, cls, x, y):
    return mel.create_material_expression(m, cls, x, y)


def colour_param(m, x, y):
    c = node(m, unreal.MaterialExpressionVectorParameter, x, y)
    c.set_editor_property("parameter_name", "Color")
    c.set_editor_property("default_value", BLOOD)
    rgb = node(m, unreal.MaterialExpressionComponentMask, x + 200, y)
    for ch in "rgba":
        rgb.set_editor_property(ch, ch in "rgb")
    mel.connect_material_expressions(c, "", rgb, "")
    return rgb


def const(m, v, x, y):
    k = node(m, unreal.MaterialExpressionConstant, x, y)
    k.set_editor_property("r", v)
    return k


# ---- the droplet
m, path = fresh("M_BloodDrop")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
# the droplets are instances of one mesh: without this flag the game falls back to the default grey material (seen 2026-11-30)
m.set_editor_property("used_with_instanced_static_meshes", True)
rgb = colour_param(m, -600, 0)
mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_BASE_COLOR)
# 2026-11-30 round 4: at roughness 0.18 / specular 0.8 small drops mirrored the bright sky and read white
mel.connect_material_property(const(m, 0.42, -300, 150), "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(const(m, 0.3, -300, 250), "", unreal.MaterialProperty.MP_SPECULAR)
mel.layout_material_expressions(m)
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
log("BLOOD material built: " + path)

# ---- the splat decal
m, path = fresh("M_BloodSplat")
m.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
rgb = colour_param(m, -900, -200)
mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(const(m, 0.15, -500, -60), "", unreal.MaterialProperty.MP_ROUGHNESS)

# radial: 1 at the centre of the decal, 0 at its edge
uv = node(m, unreal.MaterialExpressionTextureCoordinate, -1500, 200)
centred = node(m, unreal.MaterialExpressionSubtract, -1300, 200)
centred.set_editor_property("const_b", 0.5)
mel.connect_material_expressions(uv, "", centred, "A")
dot = node(m, unreal.MaterialExpressionDotProduct, -1120, 200)
mel.connect_material_expressions(centred, "", dot, "A")
mel.connect_material_expressions(centred, "", dot, "B")
dist = node(m, unreal.MaterialExpressionSquareRoot, -960, 200)
mel.connect_material_expressions(dot, "", dist, "")
dist2 = node(m, unreal.MaterialExpressionMultiply, -800, 200)
dist2.set_editor_property("const_b", 2.0)
mel.connect_material_expressions(dist, "", dist2, "A")
radial = node(m, unreal.MaterialExpressionOneMinus, -640, 200)
mel.connect_material_expressions(dist2, "", radial, "")

# breakup: world-space noise, so no two splats share an edge
noise = node(m, unreal.MaterialExpressionNoise, -900, 380)
noise.set_editor_property("scale", 0.045)
noise.set_editor_property("levels", 4)
noise.set_editor_property("output_min", 0.0)
noise.set_editor_property("output_max", 1.0)

# shape = saturate((radial * 1.8 + noise * 0.75 - 0.95) * 5)
r18 = node(m, unreal.MaterialExpressionMultiply, -460, 200)
r18.set_editor_property("const_b", 1.8)
mel.connect_material_expressions(radial, "", r18, "A")
n75 = node(m, unreal.MaterialExpressionMultiply, -640, 380)
n75.set_editor_property("const_b", 0.75)
mel.connect_material_expressions(noise, "", n75, "A")
add = node(m, unreal.MaterialExpressionAdd, -300, 260)
mel.connect_material_expressions(r18, "", add, "A")
mel.connect_material_expressions(n75, "", add, "B")
bias = node(m, unreal.MaterialExpressionAdd, -160, 260)
bias.set_editor_property("const_b", -0.95)
mel.connect_material_expressions(add, "", bias, "A")
sharp = node(m, unreal.MaterialExpressionMultiply, -20, 260)
sharp.set_editor_property("const_b", 5.0)
mel.connect_material_expressions(bias, "", sharp, "A")
shape = node(m, unreal.MaterialExpressionSaturate, 120, 260)
mel.connect_material_expressions(sharp, "", shape, "")

fade = node(m, unreal.MaterialExpressionDecalLifetimeOpacity, 120, 420)
opacity = node(m, unreal.MaterialExpressionMultiply, 300, 300)
mel.connect_material_expressions(shape, "", opacity, "A")
mel.connect_material_expressions(fade, "", opacity, "B")
mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
mel.layout_material_expressions(m)
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
log("BLOOD material built: " + path)
