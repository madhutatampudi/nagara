"""NAGARA - the loot drop's light beam (loot core task 3, 2026-11-30): /Game/World/Loot/M_LootBeam.

Unlit, translucent (an additive beam washed to white over bright ground), two-sided: Color (the tier colour) x Intensity, fading out toward the top of the beam (object space
height), so a drop reads from far away as a column of light in its tier colour (grey, blue, gold, pale gold, teal-white).
Run headless: Tools/run_game.ps1 -Script loot_materials.py
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
DIR = "/Game/World/Loot"
PATH = DIR + "/M_LootBeam"


def log(m):
    unreal.log("NAGARA: " + m)


if assets.does_asset_exist(PATH):
    assets.delete_asset(PATH)
m = tools.create_asset("M_LootBeam", DIR, unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
# translucent, not additive: an additive beam over bright grass or sky sums to white and loses its tier colour
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("two_sided", True)


def e(cls, x, y):
    return mel.create_material_expression(m, cls, x, y)


col = e(unreal.MaterialExpressionVectorParameter, -900, 0)
col.set_editor_property("parameter_name", "Color")
col.set_editor_property("default_value", unreal.LinearColor(1.0, 0.76, 0.24, 1.0))
inten = e(unreal.MaterialExpressionScalarParameter, -900, 200)
inten.set_editor_property("parameter_name", "Intensity")
inten.set_editor_property("default_value", 6.0)
# fade with height: local position z (cube/cylinder from -50 to +50 cm) -> 1 at the bottom, 0 at the top
lp = e(unreal.MaterialExpressionLocalPosition, -1100, 400)
zmask = e(unreal.MaterialExpressionComponentMask, -900, 400)
for c in "rgba":
    zmask.set_editor_property(c, c == "b")
mel.connect_material_expressions(lp, "", zmask, "")
div = e(unreal.MaterialExpressionDivide, -700, 400)
div.set_editor_property("const_b", 100.0)
mel.connect_material_expressions(zmask, "", div, "A")
sub = e(unreal.MaterialExpressionOneMinus, -550, 400)
add = e(unreal.MaterialExpressionAdd, -620, 480)
add.set_editor_property("const_b", 0.5)
mel.connect_material_expressions(div, "", add, "A")
mel.connect_material_expressions(add, "", sub, "")
pw = e(unreal.MaterialExpressionPower, -400, 400)
pw.set_editor_property("const_exponent", 1.6)
sat = e(unreal.MaterialExpressionSaturate, -480, 400)
mel.connect_material_expressions(sub, "", sat, "")
mel.connect_material_expressions(sat, "", pw, "Base")
rgb = e(unreal.MaterialExpressionComponentMask, -700, 0)
for c in "rgba":
    rgb.set_editor_property(c, c in "rgb")
mel.connect_material_expressions(col, "", rgb, "")
mul1 = e(unreal.MaterialExpressionMultiply, -500, 100)
mel.connect_material_expressions(rgb, "", mul1, "A")
mel.connect_material_expressions(inten, "", mul1, "B")
mul2 = e(unreal.MaterialExpressionMultiply, -250, 200)
mel.connect_material_expressions(mul1, "", mul2, "A")
mel.connect_material_expressions(pw, "", mul2, "B")
mel.connect_material_property(mul2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
opa = e(unreal.MaterialExpressionScalarParameter, -400, 600)
opa.set_editor_property("parameter_name", "Opacity")
opa.set_editor_property("default_value", 0.7)
mulo = e(unreal.MaterialExpressionMultiply, -250, 500)
mel.connect_material_expressions(pw, "", mulo, "A")
mel.connect_material_expressions(opa, "", mulo, "B")
mel.connect_material_property(mulo, "", unreal.MaterialProperty.MP_OPACITY)
mel.layout_material_expressions(m)
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
log("LOOT beam material built: " + PATH)
