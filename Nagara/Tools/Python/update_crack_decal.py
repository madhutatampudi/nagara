"""NAGARA - Rebuild M_AstraCrackDecal cleanly without DeleteAllMaterialExpressions commandlet issues
and assign it onto BP_Astra_* CDOs without touching maps or other materials.
Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty

BP_DIR = "/Game/Combat/Blueprints"
MAT_DIR = "/Game/Combat/Materials"
DECAL_NAME = "M_AstraCrackDecal"
DECAL_PATH = f"{MAT_DIR}/{DECAL_NAME}"
EMERALD = (0.04, 1.0, 0.38)
BPS = [
    f"{BP_DIR}/BP_Astra_VajraBreaker",
    f"{BP_DIR}/BP_Astra_SerpentsReach",
    f"{BP_DIR}/BP_Astra_DivineBastion",
    f"{BP_DIR}/BP_Astra_VajraStorm",
]


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def lin(rgb, a=1.0):
    return unreal.LinearColor(rgb[0], rgb[1], rgb[2], a)


def save(asset):
    assets.save_loaded_asset(asset, False)


# Step 1: Detach old decal material from BP CDOs so M_AstraCrackDecal can be cleanly replaced
loaded_bps = []
for bp_path in BPS:
    if assets.does_asset_exist(bp_path):
        bp = assets.load_asset(bp_path)
        cdo = unreal.get_default_object(bp.generated_class())
        cdo.set_editor_property("decal_material", None)
        bp.modify()
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        save(bp)
        loaded_bps.append((bp, cdo))

unreal.SystemLibrary.collect_garbage()

# Step 2: Recreate M_AstraCrackDecal fresh (falls back to M_AstraCrackDecal_v2 if asset remains locked in memory)
target_name = DECAL_NAME
target_path = DECAL_PATH
if assets.does_asset_exist(target_path):
    if not assets.delete_asset(target_path):
        target_name = "M_AstraCrackDecal_v2"
        target_path = f"{MAT_DIR}/{target_name}"
        if assets.does_asset_exist(target_path):
            assets.delete_asset(target_path)

m = tools.create_asset(target_name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
if not m:
    raise RuntimeError(f"Failed to create {target_path}")

m.set_editor_property("material_domain", unreal.MaterialDomain.MD_SURFACE)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("two_sided", True)

y = [0]


def node(cls, x=-600):
    y[0] += 110
    return mel.create_material_expression(m, cls, x, y[0])


def link(a, out, b, inp):
    if not mel.connect_material_expressions(a, out, b, inp):
        raise RuntimeError(f"Connect failed {a.get_name()} -> {b.get_name()}")


def const(v):
    e = node(unreal.MaterialExpressionConstant, -1400)
    e.set_editor_property("r", v)
    return e


def op(cls, a, b):
    e = node(cls, -900)
    link(a, "", e, "A")
    link(b, "", e, "B")
    return e


def mul(a, b):
    return op(unreal.MaterialExpressionMultiply, a, b)


uv = node(unreal.MaterialExpressionTextureCoordinate, -1800)
centre = node(unreal.MaterialExpressionConstant2Vector, -1800)
centre.set_editor_property("r", 0.5)
centre.set_editor_property("g", 0.5)
offset_uv = op(unreal.MaterialExpressionSubtract, uv, centre)
dist = op(unreal.MaterialExpressionDistance, uv, centre)


def mask_comp(vec, ch_r, ch_g):
    cm = node(unreal.MaterialExpressionComponentMask, -1200)
    cm.set_editor_property("r", ch_r)
    cm.set_editor_property("g", ch_g)
    cm.set_editor_property("b", False)
    cm.set_editor_property("a", False)
    link(vec, "", cm, "")
    return cm


du = mask_comp(offset_uv, True, False)
dv = mask_comp(offset_uv, False, True)


def ring_band(rad, sharpness):
    off = op(unreal.MaterialExpressionSubtract, dist, const(rad))
    ab = node(unreal.MaterialExpressionAbs, -900)
    link(off, "", ab, "")
    raw = op(unreal.MaterialExpressionSubtract, const(1.0), mul(ab, const(sharpness)))
    sat = node(unreal.MaterialExpressionSaturate, -800)
    link(raw, "", sat, "")
    return sat


def scalar_line(expr, sharpness):
    ab = node(unreal.MaterialExpressionAbs, -900)
    link(expr, "", ab, "")
    raw = op(unreal.MaterialExpressionSubtract, const(1.0), mul(ab, const(sharpness)))
    sat = node(unreal.MaterialExpressionSaturate, -800)
    link(raw, "", sat, "")
    return sat


rings = op(unreal.MaterialExpressionMax, ring_band(0.36, 15.0), ring_band(0.16, 18.0))
s0 = scalar_line(du, 18.0)
s1 = scalar_line(dv, 18.0)
s2 = scalar_line(mul(op(unreal.MaterialExpressionAdd, du, dv), const(0.7071)), 18.0)
s3 = scalar_line(mul(op(unreal.MaterialExpressionSubtract, du, dv), const(0.7071)), 18.0)
spokes = op(unreal.MaterialExpressionMax, op(unreal.MaterialExpressionMax, s0, s1), op(unreal.MaterialExpressionMax, s2, s3))
cracks = op(unreal.MaterialExpressionMax, rings, spokes)

edge = op(unreal.MaterialExpressionSubtract, const(0.48), dist)
edge_s = node(unreal.MaterialExpressionSaturate, -700)
link(mul(edge, const(8.0)), "", edge_s, "")
shape = mul(cracks, edge_s)

alpha_fade = node(unreal.MaterialExpressionScalarParameter, -1400)
alpha_fade.set_editor_property("parameter_name", "AlphaFade")
alpha_fade.set_editor_property("default_value", 1.0)

opacity = node(unreal.MaterialExpressionSaturate, -500)
link(mul(mul(shape, const(1.15)), alpha_fade), "", opacity, "")

col_p = node(unreal.MaterialExpressionVectorParameter, -1200)
col_p.set_editor_property("parameter_name", "Color")
col_p.set_editor_property("default_value", lin(EMERALD))

glow_p = node(unreal.MaterialExpressionScalarParameter, -1200)
glow_p.set_editor_property("parameter_name", "Glow")
glow_p.set_editor_property("default_value", 4.0)

mel.connect_material_property(opacity, "", MP.MP_OPACITY)
mel.connect_material_property(mul(mul(col_p, glow_p), mul(shape, alpha_fade)), "", MP.MP_EMISSIVE_COLOR)

mel.layout_material_expressions(m)
mel.recompile_material(m)
save(m)
log(f"built {target_path}")

# Step 3: Wire into all BP_Astra_* CDOs cleanly (compile first, then set CDO & save)
for bp, _ in loaded_bps:
    bp.modify()
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("decal_material", m)
    save(bp)
log("DONE update_crack_decal")
