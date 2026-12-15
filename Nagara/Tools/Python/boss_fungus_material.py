"""NAGARA boss hall: /Game/World/City/BossHall/M_BossFungusGlow (glowing teal-green mushroom caps, SM_Boss_Fungus_*, throne) and
MI_Boss_Cloth (the banners' dark, desaturated cloth: a child of MI_City_Cloth with a dark LeafColor; MI_City_Cloth itself is only read).

M_BossFungusGlow: opaque, lit (so Lumen picks the glow up as a faint cold bounce), dark blue-teal base colour, emissive = FungusColor x
EmissiveScale (default 2.5, modest: no bloom blowout) x a slow pulse (0.85..1.0, a different phase per placed object). Nanite safe.
Run (PowerShell, editor closed):  Tools/run_game.ps1 -Script boss_fungus_material.py     Log: NAGARA: BOSS_FUNGUS ...
"""
import unreal

mel = unreal.MaterialEditingLibrary
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
DEST = "/Game/World/City/BossHall"


def log(msg):
    unreal.log("NAGARA: BOSS_FUNGUS " + str(msg))


def fresh(name, cls, factory):
    if assets.does_asset_exist(f"{DEST}/{name}"):
        return assets.load_asset(f"{DEST}/{name}")        # keep the asset: meshes already point at it
    return tools.create_asset(name, DEST, cls, factory)


mat = fresh("M_BossFungusGlow", unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)
mat.set_editor_property("used_with_nanite", True)
mel.delete_all_material_expressions(mat)


def node(cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def const(v, x, y):
    n = node(unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", v)
    return n


def scalar(name, v, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", v)
    return n


def vec(name, rgb, x, y):
    n = node(unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    return n


def op(cls, a, b, x, y):
    n = node(cls, x, y)
    mel.connect_material_expressions(a, "", n, "A")
    mel.connect_material_expressions(b, "", n, "B")
    return n


M, A = unreal.MaterialExpressionMultiply, unreal.MaterialExpressionAdd
color = vec("FungusColor", (0.30, 0.85, 1.0), -600, 0)
gain = scalar("EmissiveScale", 2.5, -600, 140)
time = node(unreal.MaterialExpressionTime, -800, 260)
pos = node(unreal.MaterialExpressionObjectPositionWS, -800, 340)
px = node(unreal.MaterialExpressionComponentMask, -650, 340)
px.set_editor_property("r", True)
px.set_editor_property("g", False)
px.set_editor_property("b", False)
px.set_editor_property("a", False)
mel.connect_material_expressions(pos, "", px, "")
ph = op(M, px, const(0.011, -650, 420), -500, 340)
t = op(M, time, const(0.8, -800, 420), -650, 260)
sine = node(unreal.MaterialExpressionSine, -350, 280)
mel.connect_material_expressions(op(A, t, ph, -500, 260), "", sine, "")
pulse = op(A, op(M, sine, const(0.075, -350, 380), -200, 300), const(0.925, -350, 440), -80, 300)
emis = op(M, op(M, color, gain, -250, 60), pulse, 0, 120)
mel.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.connect_material_property(vec("BaseTint", (0.015, 0.06, 0.09), -300, -120), "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(const(0.35, -300, -40), "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat)
assets.save_loaded_asset(mat, False)
log("M_BossFungusGlow ready")

parent = assets.load_asset("/Game/World/City/Materials/MI_City_Cloth")
mi = fresh("MI_Boss_Cloth", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
mi.set_editor_property("parent", parent)
mel.set_material_instance_vector_parameter_value(mi, "LeafColor", unreal.LinearColor(0.035, 0.04, 0.042, 1.0))
assets.save_loaded_asset(mi, False)
log("MI_Boss_Cloth ready (parent MI_City_Cloth, dark desaturated)")
