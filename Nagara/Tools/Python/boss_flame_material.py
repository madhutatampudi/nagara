"""NAGARA boss hall flame: /Game/World/City/BossHall/M_BossFlame, a flipbook torch flame for SM_Boss_FlameCard (crossed cards).

Uses the project's own flame sheet /Game/A_Surface_Footstep/Niagara_FX/Textures/T_Flame_00000_6x6 (6 x 6 frames). Unlit, two sided,
ADDITIVE (flame sheets are colour on black): emissive = sheet RGB x warm amber tint x EmissiveScale, faded by DepthFade where the
card meets the torch head. The sheet is a one-shot burst, so frames 6..12 (the upright fire) play forward and back (FlipFps, default 12) and starts at a different frame per placed card
(object position), so a row of torches does not flicker in step. Hand-made flipbook maths: no engine Flipbook function pins to guess.
Scalar parameters (a material instance can tune them): EmissiveScale 2.0, FlipFps 14, FadeDistance 12. Vector: FlameTint.
Run (PowerShell, editor closed):  Tools/run_game.ps1 -Script boss_flame_material.py
Log: NAGARA: BOSS_FLAME ...
"""
import unreal

mel = unreal.MaterialEditingLibrary
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
DEST = "/Game/World/City/BossHall"
NAME = "M_BossFlame"
TEX = "/Game/A_Surface_Footstep/Niagara_FX/Textures/T_Flame_00000_6x6"


def log(msg):
    unreal.log("NAGARA: BOSS_FLAME " + str(msg))


path = f"{DEST}/{NAME}"
if assets.does_asset_exist(path):
    assets.delete_asset(path)
mat = tools.create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)
tex = assets.load_asset(TEX)
if tex is None:
    raise RuntimeError("flame sheet missing: " + TEX)

X = [-1400]


def node(cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def scalar(name, value, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def const(value, x, y):
    n = node(unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", value)
    return n


def link(a, b, b_in, a_out=""):
    mel.connect_material_expressions(a, a_out, b, b_in)


def binop(cls, a, b, x, y, a_out="", b_out=""):
    n = node(cls, x, y)
    link(a, n, "A", a_out)
    link(b, n, "B", b_out)
    return n


def mask(src, chan, x, y):
    n = node(unreal.MaterialExpressionComponentMask, x, y)
    n.set_editor_property("r", chan == "r")
    n.set_editor_property("g", chan == "g")
    n.set_editor_property("b", chan == "b")
    n.set_editor_property("a", chan == "a")
    link(src, n, "")
    return n


M, A, D = unreal.MaterialExpressionMultiply, unreal.MaterialExpressionAdd, unreal.MaterialExpressionDivide

# ---- frame index = ping-pong over frames 6..12 of Time * fps + phase; phase per placed card from the object position
time = node(unreal.MaterialExpressionTime, -1400, 0)
fps = scalar("FlipFps", 12.0, -1400, 100)
tf = binop(M, time, fps, -1200, 0)
objpos = node(unreal.MaterialExpressionObjectPositionWS, -1400, 200)
px, py = mask(objpos, "r", -1250, 200), mask(objpos, "g", -1250, 280)
sx = binop(M, px, const(0.0137, -1250, 340), -1100, 200)
sy = binop(M, py, const(0.0191, -1250, 400), -1100, 280)
ph = node(unreal.MaterialExpressionFrac, -950, 240)
link(binop(A, sx, sy, -1000, 240), ph, "")
ph14 = binop(M, ph, const(14.0, -950, 340), -800, 240)
# the sheet is a one-shot burst (frames 0-5 grow, 6-11 an upright fire, then it breaks up): play frames 6..12 forward and back
sawt = binop(unreal.MaterialExpressionFmod, binop(A, tf, ph14, -800, 80), const(14.0, -800, 160), -650, 100)
tri = node(unreal.MaterialExpressionAbs, -520, 100)
link(binop(unreal.MaterialExpressionSubtract, sawt, const(7.0, -650, 200), -580, 100), tri, "")
frame_f = node(unreal.MaterialExpressionFloor, -400, 100)
link(binop(unreal.MaterialExpressionSubtract, const(7.0, -520, 220), tri, -460, 100), frame_f, "")
frame = binop(A, frame_f, const(6.0, -400, 200), -300, 100)
col = binop(unreal.MaterialExpressionFmod, frame, const(6.0, -300, 220), -200, 60)
row = node(unreal.MaterialExpressionFloor, -200, 160)
link(binop(D, frame, const(6.0, -300, 300), -250, 160), row, "")
cr = node(unreal.MaterialExpressionAppendVector, -100, 100)
link(col, cr, "A")
link(row, cr, "B")
uv = node(unreal.MaterialExpressionTextureCoordinate, -350, -100)
# crop the cell round the upright fire (u 0.1-0.9, v 0.2-0.9: the card's bottom edge is the flame's base)
crop_s = node(unreal.MaterialExpressionConstant2Vector, -350, -20)
crop_s.set_editor_property("r", 0.8)
crop_s.set_editor_property("g", 0.7)
crop_o = node(unreal.MaterialExpressionConstant2Vector, -350, 40)
crop_o.set_editor_property("r", 0.1)
crop_o.set_editor_property("g", 0.2)
uv_crop = binop(A, binop(M, uv, crop_s, -200, -60), crop_o, -120, -40)
uv_sum = binop(A, uv_crop, cr, -50, 0)
uv_cell = binop(D, uv_sum, const(6.0, -50, 120), 100, 0)

# ---- sample, tint, fade
ts = node(unreal.MaterialExpressionTextureSample, 250, 0)
ts.set_editor_property("texture", tex)
link(uv_cell, ts, "UVs")
tint = node(unreal.MaterialExpressionVectorParameter, 250, 200)
tint.set_editor_property("parameter_name", "FlameTint")
tint.set_editor_property("default_value", unreal.LinearColor(1.0, 0.72, 0.38, 1.0))
gain = scalar("EmissiveScale", 2.0, 250, 320)
rgba = binop(M, ts, ts, 380, -80, a_out="RGB", b_out="A")          # colour x alpha: clean edges on black
lit = binop(M, binop(M, rgba, tint, 450, 0), gain, 600, 0)
fade = node(unreal.MaterialExpressionDepthFade, 450, 200)
fade.set_editor_property("fade_distance_default", 12.0)
link(const(1.0, 300, 420), fade, "Opacity")
fd = scalar("FadeDistance", 12.0, 250, 480)
link(fd, fade, "FadeDistance")
final = binop(M, lit, fade, 750, 0)
mel.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
mat.set_editor_property("two_sided", True)
mel.recompile_material(mat)
assets.save_loaded_asset(mat, False)
log(f"created {path} frame sheet {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()} additive unlit")
