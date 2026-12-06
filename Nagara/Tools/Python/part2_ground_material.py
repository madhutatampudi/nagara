"""NAGARA map pieces part 2, task 2 - the ground material v2 and its four biome instances.
Design: Docs/Design/2026-11-15-ground-master-material.md (sections 3 to 8).

Builds /Game/World/Materials/M_NagaraGroundV2 and MI_Ground_{Highland,Wetlands,Riverlands,Deepwood}.
Five layers, two packed textures each (DH = colour + height, NRA = normal XY + roughness + AO):
  Ground A (main), Ground B (variety, placed by a large noise), Rock (vertex colour R, projected from the side on
  walls), Earth (vertex colour G: pads and paths), Wet (vertex colour B: near water).
A layer whose weight is zero is not sampled (a real branch in a Custom node). Ground A and B take a second,
rotated, larger sample that fades in with distance so the tiling does not show. Layer edges follow the height maps.
The normal is output in world space, so the terrain mesh needs no tangents.

Run after part2_ground_import.py:
  run_game.ps1 -Script part2_ground_material.py
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty

MAT_DIR = "/Game/World/Materials"
TEX = "/Game/World/Fab/Textures/Ground"
PATH = MAT_DIR + "/M_NagaraGroundV2"

COL = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
LIN = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
OUT = unreal.CustomMaterialOutputType


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def tex(set_name, kind):
    t = unreal.load_asset(f"{TEX}/{set_name}/T_{set_name}_{kind}")
    if not t:
        raise RuntimeError(f"missing ground texture {set_name} {kind}: run part2_ground_import.py first")
    return t


def fresh_master_material():
    """Recreate M_NagaraGroundV2 cleanly without stale CachedExpressionData texture refs."""
    if assets.does_asset_exist(PATH):
        fallback = assets.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
        for b in ("Highland", "Wetlands", "Riverlands", "Deepwood", "World1", "World2", "World3", "World4", "World5"):
            mi_p = f"{MAT_DIR}/MI_Ground_{b}"
            if assets.does_asset_exist(mi_p):
                mi_obj = assets.load_asset(mi_p)
                mel.set_material_instance_parent(mi_obj, fallback)
                assets.save_loaded_asset(mi_obj, False)
        levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        for mpath in ("/Game/Maps/Lvl_ForestWorldV2", "/Game/Maps/Lvl_ForestWorld", "/Game/Maps/Lvl_Mission1"):
            if assets.does_asset_exist(mpath) and levels.load_level(mpath):
                changed = False
                for a in actors_sub.get_all_level_actors():
                    if a.get_class().get_name() == "NagaraMapGenerator":
                        if a.get_editor_property("terrain_mat") == assets.load_asset(PATH):
                            a.set_editor_property("terrain_mat", None)
                            changed = True
                if changed:
                    levels.save_current_level()
        # Open a blank map before deleting so loaded world releases package ref
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        if not assets.delete_asset(PATH):
            raise RuntimeError("Could not delete existing M_NagaraGroundV2 cleanly")
    return tools.create_asset("M_NagaraGroundV2", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


m = fresh_master_material()
m.set_editor_property("tangent_space_normal", False)

_y = [0]


def node(cls, x=-2000):
    _y[0] += 90
    return mel.create_material_expression(m, cls, x, _y[0])


def link(a, out, b, inp):
    if not mel.connect_material_expressions(a, out, b, inp):
        raise RuntimeError(f"could not connect {a.get_name()}[{out}] -> {b.get_name()}[{inp}]")


def src(v):
    """An input is an expression, or (expression, output name)."""
    return v if isinstance(v, tuple) else (v, "")


def scalar(name, value, group):
    e = node(unreal.MaterialExpressionScalarParameter, -3200)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    e.set_editor_property("group", group)
    return e


def colour(name, rgb, group):
    e = node(unreal.MaterialExpressionVectorParameter, -3200)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    e.set_editor_property("group", group)
    return (e, "RGB")


def texture_param(name, texture, sampler, group):
    e = node(unreal.MaterialExpressionTextureObjectParameter, -3200)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("texture", texture)
    e.set_editor_property("sampler_type", sampler)
    e.set_editor_property("group", group)
    return e


def const(value):
    e = node(unreal.MaterialExpressionConstant, -2600)
    e.set_editor_property("r", value)
    return e


def const4(r, g, b, a):
    e = node(unreal.MaterialExpressionConstant4Vector, -2600)
    e.set_editor_property("constant", unreal.LinearColor(r, g, b, a))
    return (e, "RGBA")


def binary(cls, a, b):
    e = node(cls)
    link(*src(a), e, "A")
    link(*src(b), e, "B")
    return e


def mul(a, b):
    return binary(unreal.MaterialExpressionMultiply, a, b)


def div(a, b):
    return binary(unreal.MaterialExpressionDivide, a, b)


def lerp(a, b, alpha):
    e = node(unreal.MaterialExpressionLinearInterpolate)
    link(*src(a), e, "A")
    link(*src(b), e, "B")
    link(*src(alpha), e, "Alpha")
    return e


def one_minus(a):
    e = node(unreal.MaterialExpressionOneMinus)
    link(*src(a), e, "")
    return e


def mask(a, channels):
    e = node(unreal.MaterialExpressionComponentMask)
    for c in "rgba":
        e.set_editor_property(c, c in channels)
    link(*src(a), e, "")
    return e


def custom(desc, out_type, code, inputs):
    """A Custom HLSL node; inputs is a list of (name, source)."""
    e = node(unreal.MaterialExpressionCustom, -1200)
    e.set_editor_property("description", desc)
    e.set_editor_property("output_type", out_type)
    e.set_editor_property("code", code)
    ins = []
    for name, _ in inputs:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", name)
        ins.append(ci)
    e.set_editor_property("inputs", ins)
    for name, source in inputs:
        link(*src(source), e, name)
    return e


def switch(name, on, off, group):
    e = node(unreal.MaterialExpressionStaticSwitchParameter)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", True)
    e.set_editor_property("group", group)
    link(*src(on), e, "True")
    link(*src(off), e, "False")
    return e


# ------------------------------------------------------------------ custom node code (design section 5.9)
# Every layer shares the engine's wrap sampler, so the ten layer textures cost no sampler each.
SAMPLER = "View.MaterialTextureBilinearWrapedSampler"

LAYER_SAMPLE = f"""float2 dx = ddx(UV);
float2 dy = ddy(UV);
float4 r = Def;
BRANCH
if (W > 0.004)
{{
    r = Tex.SampleGrad({SAMPLER}, UV, dx, dy);
}}
return r;"""

ROCK_SAMPLE = f"""float3 a = abs(N);
float3 dx = ddx(P);
float3 dy = ddy(P);
float2 uv; float2 gx; float2 gy;
if (a.z > TopCos + Jit)
{{
    uv = P.xy; gx = dx.xy; gy = dy.xy;
}}
else if (a.x > a.y)
{{
    float s = N.x < 0 ? -1.0 : 1.0;
    uv = float2(P.y * s, -P.z); gx = float2(dx.y * s, -dx.z); gy = float2(dy.y * s, -dy.z);
}}
else
{{
    float s = N.y < 0 ? 1.0 : -1.0;
    uv = float2(P.x * s, -P.z); gx = float2(dx.x * s, -dx.z); gy = float2(dy.x * s, -dy.z);
}}
float4 r = Def;
BRANCH
if (W > 0.004)
{{
    r = Tex.SampleGrad({SAMPLER}, uv, gx, gy);
}}
return r;"""

HEIGHT_BLEND = "return saturate(w * (1.0 + 2.0 * S) - S + (hTop - hBase) * S);"

GROUND_NORMAL = """float2 t = TopRG * 2.0 - 1.0;
float3 dTop = float3(t.x, t.y, 0.0);
float2 r = RockRG * 2.0 - 1.0;
float3 a = abs(N);
float3 dRock;
if (a.z > TopCos + Jit)
{
    dRock = float3(r.x, r.y, 0.0);
}
else if (a.x > a.y)
{
    float s = N.x < 0 ? -1.0 : 1.0;
    dRock = float3(0.0, r.x * s, -r.y);
}
else
{
    float s = N.y < 0 ? 1.0 : -1.0;
    dRock = float3(r.x * s, 0.0, -r.y);
}
float3 d = lerp(dTop, dRock, wR);
return normalize(N + d * Strength);"""

# ------------------------------------------------------------------ parameters (design section 4)
G_A, G_B, G_R, G_E, G_W = "01 Ground A", "02 Ground B", "03 Rock", "04 Earth", "05 Wet"
G_BL, G_D, G_M, G_Q = "06 Blend", "07 Distance", "08 Macro", "09 Quality"

a_dh = texture_param("A_DH", tex("wild_grass", "DH"), COL, G_A)
a_nra = texture_param("A_NRA", tex("wild_grass", "NRA"), LIN, G_A)
a_tile, a_tile_far = scalar("A_Tile", 300.0, G_A), scalar("A_TileFar", 1300.0, G_A)
a_tint = colour("A_Tint", (0.96, 1.12, 0.88), G_A)
b_dh = texture_param("B_DH", tex("forest_floor", "DH"), COL, G_B)
b_nra = texture_param("B_NRA", tex("forest_floor", "NRA"), LIN, G_B)
b_tile, b_tile_far = scalar("B_Tile", 300.0, G_B), scalar("B_TileFar", 1300.0, G_B)
b_tint = colour("B_Tint", (1, 1, 1), G_B)
b_threshold, b_softness = scalar("B_Threshold", 0.5, G_B), scalar("B_Softness", 0.25, G_B)
r_dh = texture_param("R_DH", tex("granite_cliff", "DH"), COL, G_R)
r_nra = texture_param("R_NRA", tex("granite_cliff", "NRA"), LIN, G_R)
r_tile = scalar("R_Tile", 500.0, G_R)
r_tint = colour("R_Tint", (1, 1, 1), G_R)
r_top_cos = scalar("R_TopCos", 0.70, G_R)
e_dh = texture_param("E_DH", tex("forest_path", "DH"), COL, G_E)
e_nra = texture_param("E_NRA", tex("forest_path", "NRA"), LIN, G_E)
e_tile = scalar("E_Tile", 300.0, G_E)
e_tint = colour("E_Tint", (1.06, 0.98, 0.86), G_E)
w_dh = texture_param("W_DH", tex("moist_fallen_leaves", "DH"), COL, G_W)
w_nra = texture_param("W_NRA", tex("moist_fallen_leaves", "NRA"), LIN, G_W)
w_tile = scalar("W_Tile", 350.0, G_W)
w_tint = colour("W_Tint", (1, 1, 1), G_W)
w_layer = scalar("W_LayerStrength", 1.0, G_W)
w_darken = scalar("W_Darken", 0.65, G_W)
w_rough = scalar("W_Roughness", 0.35, G_W)
w_sheen = scalar("W_SheenStrength", 0.6, G_W)
height_blend = scalar("HeightBlend", 0.6, G_BL)
normal_strength = scalar("NormalStrength", 1.0, G_BL)
far_start, far_end = scalar("FarStart", 1500.0, G_D), scalar("FarEnd", 6000.0, G_D)
detail_cull = scalar("DetailCull", 15000.0, G_D)
macro_tex = texture_param("MacroTex", unreal.load_asset(f"{TEX}/T_GroundMacro"), LIN, G_M)
macro_tile1, macro_tile2 = scalar("MacroTile1", 6000.0, G_M), scalar("MacroTile2", 23000.0, G_M)
macro_low = colour("MacroTintLow", (0.68, 0.78, 0.66), G_M)
macro_high = colour("MacroTintHigh", (0.88, 0.94, 0.82), G_M)
shade_low, shade_high = scalar("ShadeLow", 0.72, G_M), scalar("ShadeHigh", 0.98, G_M)
# phase 5 (2026-12-07): forest floor under the canopy. The terrain's vertex alpha carries tree density (ANagaraTerrain::SetCanopy, world 1);
# CanopyStrength 0 (the default) keeps the noise-only placement of every other world.
canopy_strength = scalar("CanopyStrength", 0.0, G_B)
canopy_low, canopy_high = scalar("CanopyLow", 0.12, G_B), scalar("CanopyHigh", 0.55, G_B)

# ------------------------------------------------------------------ inputs (5.1)
wp = node(unreal.MaterialExpressionWorldPosition)
xy = mask(wp, "rg")
nv = node(unreal.MaterialExpressionVertexNormalWS)
vc = node(unreal.MaterialExpressionVertexColor)
vc_r, vc_g, vc_b, vc_a = (vc, "R"), (vc, "G"), (vc, "B"), (vc, "A")
cam = node(unreal.MaterialExpressionCameraPositionWS)
dist = custom("Dist", OUT.CMOT_FLOAT1, "return distance(P, C);", [("P", wp), ("C", cam)])
zero = const(0.0)
far_raw = custom("Far", OUT.CMOT_FLOAT1, "return saturate((D - S) / max(E - S, 1.0));",
                 [("D", dist), ("S", far_start), ("E", far_end)])
far = switch("UseFarSamples", far_raw, zero, G_Q)
near = one_minus(far)
detail_on = custom("DetailOn", OUT.CMOT_FLOAT1, "return saturate((C - D) * 0.01);", [("C", detail_cull), ("D", dist)])
xy_rot = custom("Rot37", OUT.CMOT_FLOAT2,
                "return float2(dot(XY, float2(0.7986, -0.6018)), dot(XY, float2(0.6018, 0.7986)));", [("XY", xy)])

# ------------------------------------------------------------------ UVs (5.2)
uv_a, uv_af = div(xy, a_tile), div(xy_rot, a_tile_far)
uv_b, uv_bf = div(xy, b_tile), div(xy_rot, b_tile_far)
uv_e, uv_w = div(xy, e_tile), div(xy, w_tile)
p_r = div(wp, r_tile)

# ------------------------------------------------------------------ macro variation (5.3)


def macro_sample(uvs):
    e = node(unreal.MaterialExpressionTextureSample)
    e.set_editor_property("sampler_type", LIN)
    e.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    link(macro_tex, "", e, "Tex")
    link(*src(uvs), e, "UVs")
    return e


m1 = macro_sample(div(xy, macro_tile1))
m2 = macro_sample(div(xy_rot, macro_tile2))
jit = custom("Jit", OUT.CMOT_FLOAT1, "return (M1.a - 0.5) * 0.15;", [("M1", (m1, "RGBA"))])
wb0_raw = custom("GroundBMask", OUT.CMOT_FLOAT1,
                 "float n = saturate((M2.r + (M1.r - 0.5) * 0.3 - Th) / max(So, 0.01) + 0.5);"
                 "float c = smoothstep(CLo, CHi, Ca);"
                 "return saturate(lerp(n, c * 0.85 + n * 0.15, CS));",
                 [("M1", (m1, "RGBA")), ("M2", (m2, "RGBA")), ("Th", b_threshold), ("So", b_softness),
                  ("Ca", vc_a), ("CS", canopy_strength), ("CLo", canopy_low), ("CHi", canopy_high)])
wb0 = switch("UseGroundB", wb0_raw, zero, G_Q)
colour_var = lerp(macro_low, macro_high, (m2, "G"))
shade = lerp(shade_low, shade_high, (m1, "B"))

# ------------------------------------------------------------------ samples (5.4)
dh_def = const4(0, 0, 0, 0)
nra_def = const4(0.5, 0.5, 0.8, 1.0)


def layer(desc, texture, uvs, gate, default):
    return custom(desc, OUT.CMOT_FLOAT4, LAYER_SAMPLE, [("Tex", texture), ("UV", uvs), ("W", gate), ("Def", default)])


def rock(desc, texture, default):
    return custom(desc, OUT.CMOT_FLOAT4, ROCK_SAMPLE,
                  [("Tex", texture), ("P", p_r), ("N", nv), ("Jit", jit), ("TopCos", r_top_cos), ("W", vc_r), ("Def", default)])


ww0 = mul(vc_b, w_layer)
a_n = layer("A near", a_dh, uv_a, near, dh_def)
a_f = layer("A far", a_dh, uv_af, far, dh_def)
a_det = layer("A detail", a_nra, uv_a, detail_on, nra_def)
b_n = layer("B near", b_dh, uv_b, mul(wb0, near), dh_def)
b_f = layer("B far", b_dh, uv_bf, mul(wb0, far), dh_def)
b_det = layer("B detail", b_nra, uv_b, mul(wb0, detail_on), nra_def)
e_col = layer("Earth", e_dh, uv_e, vc_g, dh_def)
e_det = layer("Earth detail", e_nra, uv_e, mul(vc_g, detail_on), nra_def)
w_col = layer("Wet", w_dh, uv_w, ww0, dh_def)
w_det = layer("Wet detail", w_nra, uv_w, mul(ww0, detail_on), nra_def)
r_col = rock("Rock", r_dh, dh_def)
r_det = rock("Rock detail", r_nra, nra_def)
a_col = lerp(a_n, a_f, far)
b_col = lerp(b_n, b_f, far)

# ------------------------------------------------------------------ weights, height-aware (5.5)


def hblend(desc, h_base, h_top, w):
    return custom(desc, OUT.CMOT_FLOAT1, HEIGHT_BLEND, [("hBase", h_base), ("hTop", h_top), ("w", w), ("S", height_blend)])


a_h, b_h, e_h, w_h, r_h = mask(a_col, "a"), mask(b_col, "a"), mask(e_col, "a"), mask(w_col, "a"), mask(r_col, "a")
w_b = hblend("wB", a_h, b_h, wb0)
h1 = lerp(a_h, b_h, w_b)
w_e = hblend("wE", h1, e_h, vc_g)
h2 = lerp(h1, e_h, w_e)
w_w = hblend("wW", h2, w_h, ww0)
h3 = lerp(h2, w_h, w_w)
w_r = hblend("wR", h3, r_h, vc_r)

# ------------------------------------------------------------------ base colour (5.6)
c = mul(lerp(mul(mask(a_col, "rgb"), a_tint), mul(mask(b_col, "rgb"), b_tint), w_b), colour_var)
c = lerp(c, mul(mask(e_col, "rgb"), e_tint), w_e)
c = lerp(c, mul(mask(w_col, "rgb"), w_tint), w_w)
c = lerp(c, mul(mask(r_col, "rgb"), r_tint), w_r)
one = const(1.0)
c = mul(mul(c, shade), lerp(one, w_darken, vc_b))
mel.connect_material_property(c, "", MP.MP_BASE_COLOR)

# ------------------------------------------------------------------ roughness and AO (5.7)
top = lerp(lerp(lerp(a_det, b_det, w_b), e_det, w_e), w_det, w_w)
rough = lerp(mask(top, "b"), mask(r_det, "b"), w_r)
rough = lerp(rough, w_rough, mul(vc_b, w_sheen))
mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
ao = lerp(mask(top, "a"), mask(r_det, "a"), w_r)
mel.connect_material_property(ao, "", MP.MP_AMBIENT_OCCLUSION)

# ------------------------------------------------------------------ normal, world space (5.8)
normal = custom("GroundNormal", OUT.CMOT_FLOAT3, GROUND_NORMAL,
                [("N", nv), ("TopRG", mask(top, "rg")), ("RockRG", mask(r_det, "rg")), ("wR", w_r), ("Jit", jit),
                 ("TopCos", r_top_cos), ("Strength", normal_strength)])
mel.connect_material_property(normal, "", MP.MP_NORMAL)

mel.layout_material_expressions(m)
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
stats = mel.get_statistics(m)
log(f"M_NagaraGroundV2 built: {mel.get_num_material_expressions(m)} nodes; samplers {stats.num_samplers}, "
    f"pixel instructions {stats.num_pixel_shader_instructions}, pixel texture samples {stats.num_pixel_texture_samples} "
    "(zeros mean the shader was not compiled in this headless run: read them in the editor or the game log)")

# ------------------------------------------------------------------ biome instances (design section 8)
# Order: Highland, Wetlands, Riverlands, Deepwood (the generator's BiomeGroundMats index). Tints are PROPOSED:
# with neutral tints the scanned grass and forest floor read as dry straw, so Riverlands and Deepwood are pulled
# toward green as the old material did. The owner sets the final values from screenshots.
# ------------------------------------------------------------------ biome instances (100% Fab Quixel Megascans)
# Order: Highland, Wetlands, Riverlands, Deepwood (the generator's BiomeGroundMats index).
# Electric Dreams Env look: vibrant mossy forest floor, eroded ochre loam paths/banks (E), damp glossy river cobbles/gravel (W).
BIOMES = {
    "Highland": dict(A="mossy_forest_floor", B="pine_forest_floor", R="granite_cliff", E="trampled_forest_path", W="gravel_on_soil",
                     A_Tile=320, A_TileFar=1450, B_Tile=300, B_TileFar=1350, B_Threshold=0.40, B_Softness=0.34,
                     R_Tile=540, E_Tile=270, W_Tile=280, W_Darken=0.72, W_Roughness=0.08, W_SheenStrength=0.88,
                     A_Tint=(0.56, 0.84, 0.42), B_Tint=(0.58, 0.72, 0.44), E_Tint=(0.78, 0.68, 0.54), R_Tint=(0.64, 0.66, 0.62), W_Tint=(0.62, 0.64, 0.60)),
    "Wetlands": dict(A="mossy_forest_floor", B="moist_fallen_leaves", R="mossy_boulder", E="trampled_forest_path", W="gravel_on_soil",
                     A_Tile=310, A_TileFar=1400, B_Tile=310, B_TileFar=1400, B_Threshold=0.44, B_Softness=0.28,
                     R_Tile=520, E_Tile=270, W_Tile=280, W_Darken=0.68, W_Roughness=0.06, W_SheenStrength=0.92,
                     A_Tint=(0.56, 0.82, 0.46), B_Tint=(0.62, 0.68, 0.46), E_Tint=(0.72, 0.62, 0.48), R_Tint=(0.62, 0.68, 0.60), W_Tint=(0.58, 0.62, 0.56)),
    "Riverlands": dict(A="mossy_forest_floor", B="forest_floor", R="icelandic_boulder", E="trampled_forest_path", W="gravel_on_soil",
                       A_Tile=300, A_TileFar=1350, B_Tile=300, B_TileFar=1300, B_Threshold=0.44, B_Softness=0.30,
                       R_Tile=500, E_Tile=265, W_Tile=270, W_Darken=0.72, W_Roughness=0.06, W_SheenStrength=0.90,
                       A_Tint=(0.58, 0.86, 0.44), B_Tint=(0.60, 0.74, 0.46), E_Tint=(0.80, 0.70, 0.56), R_Tint=(0.66, 0.68, 0.64), W_Tint=(0.64, 0.66, 0.62)),
    "Deepwood": dict(A="mossy_forest_floor", B="pine_forest_floor", R="granite_cliff", E="trampled_forest_path", W="moist_fallen_leaves",
                     A_Tile=330, A_TileFar=1500, B_Tile=310, B_TileFar=1400, B_Threshold=0.40, B_Softness=0.30,
                     R_Tile=540, E_Tile=270, W_Tile=310, W_Darken=0.66, W_Roughness=0.12, W_SheenStrength=0.82,
                     A_Tint=(0.52, 0.80, 0.38), B_Tint=(0.56, 0.68, 0.42), E_Tint=(0.74, 0.64, 0.50), R_Tint=(0.60, 0.64, 0.60), W_Tint=(0.56, 0.60, 0.54)),
}

for w in range(1, 6):      # world instances were parked on the grid material while the master was rebuilt
    wp_ = f"{MAT_DIR}/MI_Ground_World{w}"
    if assets.does_asset_exist(wp_):
        wmi = assets.load_asset(wp_)
        mel.set_material_instance_parent(wmi, m)
        mel.update_material_instance(wmi)
        assets.save_loaded_asset(wmi, False)
        log(f"MI_Ground_World{w} re-parented (re-run world_looks.py and ground_w1_tune.py to restore its look)")

for biome, spec in BIOMES.items():
    name = "MI_Ground_" + biome
    path = f"{MAT_DIR}/{name}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, m)
    for key, value in spec.items():
        if key in ("A", "B", "R", "E", "W"):
            mel.set_material_instance_texture_parameter_value(mi, key + "_DH", tex(value, "DH"))
            mel.set_material_instance_texture_parameter_value(mi, key + "_NRA", tex(value, "NRA"))
        elif isinstance(value, tuple):
            mel.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(value[0], value[1], value[2], 1.0))
        else:
            mel.set_material_instance_scalar_parameter_value(mi, key, float(value))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    log(f"{name}: {spec['A']} / {spec['B']} / {spec['R']} / {spec['E']} / {spec['W']}")
log("DONE")
