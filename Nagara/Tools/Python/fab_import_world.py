"""NAGARA Map Update - Import prepared Fab PBR textures, StaticMeshes, and build Fab + Waterfall materials.

Imports 100% Fab assets prepared by Tools/Blender/prep_fab_world_assets.py from
D:/AI/Game/Downloads/Fab/_prepared into /Game/World/Fab/...:
  - 13 Ground DH+NRA texture sets (2K cap) + T_GroundMacro (replaces 100% PH Ground sets)
  - 13 Surface B+N+ORM texture sets (2K cap) (replaces 100% PH Surface sets)
  - 7 Foliage BO+N+ORT texture sets (1K cap)
  - M_FabFoliage (two-sided foliage, wind sway anchored at base Z=0, PerInstanceRandom tint, SSS)
  - M_FabRock (boulder/cliff PBR + moss top-blend, Nanite-ready)
  - M_NagaraWaterfall (scrolling multi-layer turquoise cascade + bright white foam crest)
  - 21 StaticMeshes (Grass, Ferns, Flowers, Rocks, Cliffs, Waterfalls) wired cleanly to their MIs.

Run headless:
  D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe Nagara.uproject
    -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/fab_import_world.py" -unattended -nullrhi
"""
import os
import random
import struct

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

PREP = "D:/AI/Game/Downloads/Fab/_prepared"
FAB_TEX = "/Game/World/Fab/Textures"
FAB_MAT = "/Game/World/Fab/Materials"
FAB_MDL = "/Game/World/Fab/Models"
REIMPORT = os.environ.get("NAGARA_REIMPORT") == "1"

MP = unreal.MaterialProperty
TC = unreal.TextureCompressionSettings
SAMPLER = unreal.MaterialSamplerType

GROUND_SETS = [
    "wild_grass", "uncut_grass", "forest_floor", "mossy_forest_floor",
    "pine_forest_floor", "moist_fallen_leaves", "forest_path",
    "trampled_forest_path", "gravel_on_soil", "rocky_forest_floor",
    "granite_cliff", "icelandic_boulder", "mossy_boulder",
]

FOLIAGE_SPECIES = [
    ("grass_clumps", "MI_Fab_GrassClumps", (0.30, 0.68, 0.16), (0.44, 0.84, 0.24), 0.94, 0.24),
    ("wild_grass", "MI_Fab_WildGrass", (0.32, 0.68, 0.16), (0.46, 0.84, 0.24), 0.94, 0.24),
    ("tall_grass", "MI_Fab_TallGrass", (0.30, 0.66, 0.16), (0.44, 0.82, 0.22), 0.92, 0.22),
    ("lady_fern", "MI_Fab_LadyFern", (0.26, 0.64, 0.16), (0.40, 0.78, 0.22), 0.90, 0.26),
    ("beech_fern", "MI_Fab_BeechFern", (0.28, 0.66, 0.18), (0.42, 0.80, 0.24), 0.90, 0.26),
    ("blue_lupin", "MI_Fab_BlueLupin", (0.72, 0.84, 1.12), (0.86, 0.94, 1.22), 1.08, 0.30),
    ("field_poppy", "MI_Fab_FieldPoppy", (1.12, 0.68, 0.56), (1.24, 0.80, 0.66), 1.08, 0.30),
]

ROCK_SPECIES = [
    ("granite_cliff", "MI_Fab_Cliff_Granite", (0.34, 0.38, 0.36), 0.72, 0.32),
    ("icelandic_boulder", "MI_Fab_Boulder_Icelandic", (0.36, 0.40, 0.38), 0.74, 0.34),
    ("mossy_boulder", "MI_Fab_Boulder_Mossy", (0.38, 0.48, 0.36), 0.82, 0.30),
]

MESH_GROUPS = [
    ("Grass", [
        ("SM_Fab_GrassClump_A", "MI_Fab_GrassClumps"),
        ("SM_Fab_GrassClump_B", "MI_Fab_GrassClumps"),
        ("SM_Fab_WildGrass_A", "MI_Fab_WildGrass"),
        ("SM_Fab_WildGrass_B", "MI_Fab_WildGrass"),
        ("SM_Fab_WildGrass_C", "MI_Fab_WildGrass"),
        ("SM_Fab_TallGrass_A", "MI_Fab_TallGrass"),
        ("SM_Fab_TallGrass_B", "MI_Fab_TallGrass"),
    ], False),
    ("Ferns", [
        ("SM_Fab_LadyFern_A", "MI_Fab_LadyFern"),
        ("SM_Fab_BeechFern_A", "MI_Fab_BeechFern"),
        ("SM_Fab_BeechFern_B", "MI_Fab_BeechFern"),
        ("SM_Fab_BeechFern_C", "MI_Fab_BeechFern"),
    ], False),
    ("Flowers", [
        ("SM_Fab_BlueLupin_A", "MI_Fab_BlueLupin"),
        ("SM_Fab_BlueLupin_B", "MI_Fab_BlueLupin"),
        ("SM_Fab_BlueLupin_C", "MI_Fab_BlueLupin"),
        ("SM_Fab_FieldPoppy_A", "MI_Fab_FieldPoppy"),
        ("SM_Fab_FieldPoppy_B", "MI_Fab_FieldPoppy"),
        ("SM_Fab_FieldPoppy_C", "MI_Fab_FieldPoppy"),
    ], False),
    ("Rocks", [
        ("SM_Fab_Boulder_Icelandic", "MI_Fab_Boulder_Icelandic"),
        ("SM_Fab_Boulder_Mossy", "MI_Fab_Boulder_Mossy"),
    ], True),
    ("Cliffs", [
        ("SM_Fab_Cliff_Granite", "MI_Fab_Cliff_Granite"),
    ], True),
    ("Waterfalls", [
        ("SM_Nagara_WaterfallChute", "MI_Nagara_WaterfallChute"),
        ("SM_Nagara_WaterfallFoamRing", "MI_Nagara_WaterfallFoam"),
    ], False),
]


def log(msg):
    unreal.log("NAGARA_FAB: " + str(msg))


def lin(r, g, b, a=1.0):
    return unreal.LinearColor(r, g, b, a)


def import_tex(src_file, dest_dir, name, compression, srgb, max_size):
    pkg_path = f"{dest_dir}/{name}"
    if not REIMPORT and assets.does_asset_exist(pkg_path):
        tex = assets.load_asset(pkg_path)
    else:
        if not os.path.exists(src_file):
            raise RuntimeError("Missing prepared texture: " + src_file)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", src_file)
        task.set_editor_property("destination_path", dest_dir)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tools.import_asset_tasks([task])
        tex = assets.load_asset(pkg_path)
    if not tex:
        raise RuntimeError("Failed importing texture: " + pkg_path)
    tex.set_editor_property("compression_settings", compression)
    tex.set_editor_property("srgb", srgb)
    if max_size > 0:
        tex.set_editor_property("max_texture_size", max_size)
    assets.save_loaded_asset(tex, False)
    return tex


def write_macro_tga(path, size=256):
    def noise_plane(base_period, octaves, seed):
        rng = random.Random(seed)
        out = [0.0] * (size * size)
        amp, period = 1.0, base_period
        for _ in range(octaves):
            cell = size / period
            lat = [rng.random() for _ in range(period * period)]
            for y in range(size):
                fy = y / cell
                y0 = int(fy) % period
                y1 = (y0 + 1) % period
                ty = fy - int(fy)
                ty = ty * ty * (3 - 2 * ty)
                for x in range(size):
                    fx = x / cell
                    x0 = int(fx) % period
                    x1 = (x0 + 1) % period
                    tx = fx - int(fx)
                    tx = tx * tx * (3 - 2 * tx)
                    a = lat[y0 * period + x0] * (1 - tx) + lat[y0 * period + x1] * tx
                    b = lat[y1 * period + x0] * (1 - tx) + lat[y1 * period + x1] * tx
                    out[y * size + x] += (a * (1 - ty) + b * ty) * amp
            amp *= 0.5
            period *= 2
        lo, hi = min(out), max(out)
        return [int(round(255 * (v - lo) / max(hi - lo, 1e-6))) for v in out]

    r = noise_plane(4, 3, 11)
    g = noise_plane(4, 3, 23)
    b = noise_plane(8, 3, 37)
    a = noise_plane(32, 2, 51)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, size, size, 32, 0x28))
        px = bytearray()
        for i in range(size * size):
            px += bytes((b[i], g[i], r[i], a[i]))
        f.write(px)


# ------------------------------------------------------------------ 1. Import all Textures

ground_dir = f"{PREP}/Textures/Ground"
for s in GROUND_SETS:
    dst = f"{FAB_TEX}/Ground/{s}"
    import_tex(f"{ground_dir}/{s}/T_{s}_DH.png", dst, f"T_{s}_DH", TC.TC_DEFAULT, True, 2048)
    import_tex(f"{ground_dir}/{s}/T_{s}_NRA.png", dst, f"T_{s}_NRA", TC.TC_BC7, False, 2048)
log(f"Imported {len(GROUND_SETS) * 2} ground DH/NRA textures")

macro_tga = f"{PREP}/Textures/T_GroundMacro.tga"
if REIMPORT or not os.path.exists(macro_tga):
    write_macro_tga(macro_tga)
macro_tex = import_tex(macro_tga, f"{FAB_TEX}/Ground", "T_GroundMacro", TC.TC_BC7, False, 0)

surf_dir = f"{PREP}/Textures/Surface"
surf_tex = {}
for s in GROUND_SETS:
    dst = f"{FAB_TEX}/Surface/{s}"
    surf_tex[s] = {
        "B": import_tex(f"{surf_dir}/{s}/T_{s}_B.png", dst, f"T_{s}_B", TC.TC_DEFAULT, True, 2048),
        "N": import_tex(f"{surf_dir}/{s}/T_{s}_N.png", dst, f"T_{s}_N", TC.TC_NORMALMAP, False, 2048),
        "ORM": import_tex(f"{surf_dir}/{s}/T_{s}_ORM.png", dst, f"T_{s}_ORM", TC.TC_MASKS, False, 2048),
    }
log(f"Imported {len(GROUND_SETS) * 3} surface B/N/ORM textures")

fol_dir = f"{PREP}/Textures/Foliage"
fol_tex = {}
for sp, _, _, _, _, _ in FOLIAGE_SPECIES:
    dst = f"{FAB_TEX}/Foliage/{sp}"
    fol_tex[sp] = {
        "BO": import_tex(f"{fol_dir}/{sp}/T_{sp}_BO.png", dst, f"T_{sp}_BO", TC.TC_DEFAULT, True, 1024),
        "N": import_tex(f"{fol_dir}/{sp}/T_{sp}_N.png", dst, f"T_{sp}_N", TC.TC_NORMALMAP, False, 1024),
        "ORT": import_tex(f"{fol_dir}/{sp}/T_{sp}_ORT.png", dst, f"T_{sp}_ORT", TC.TC_MASKS, False, 1024),
    }
log(f"Imported {len(FOLIAGE_SPECIES) * 3} foliage BO/N/ORT textures")


# ------------------------------------------------------------------ Material Builders Helpers

def open_master(name):
    path = f"{FAB_MAT}/{name}"
    if assets.does_asset_exist(path):
        m = assets.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(name, FAB_MAT, unreal.Material, unreal.MaterialFactoryNew())
    return m


def make_expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def conn(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"Failed connect {a.get_name()}[{a_out}] -> {b.get_name()}[{b_in}]")


def out_prop(mat, node, node_out, prop):
    if not mel.connect_material_property(mat, prop, node, node_out) if False else not mel.connect_material_property(node, node_out, prop):
        raise RuntimeError(f"Failed output {prop}")


def scalar_p(mat, name, val, x, y):
    e = make_expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", val)
    return e


def vec_p(mat, name, col, x, y):
    e = make_expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", col)
    return e


def tex_p(mat, name, tex, sampler, x, y):
    e = make_expr(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("texture", tex)
    e.set_editor_property("sampler_type", sampler)
    return e


def custom_wind_wpo(mat, x, y):
    """Gentle sunlit meadow breeze anchored firmly at each plant's base (WorldPos.Z - ObjectPos.Z)."""
    c = make_expr(mat, unreal.MaterialExpressionCustom, x, y)
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property("description", "MeadowWindWPO")
    # Inputs: WP (WorldPosition), OP (ObjectPosition), Time, Speed, Amp
    inputs = []
    for nm in ("WP", "OP", "Time", "Speed", "Amp"):
        inp = unreal.CustomInput()
        inp.set_editor_property("input_name", nm)
        inputs.append(inp)
    c.set_editor_property("inputs", inputs)
    c.set_editor_property(
        "code",
        "float h = saturate((WP.z - OP.z) / 55.0);\n"
        "float phase = Time * Speed + WP.x * 0.012 + WP.y * 0.009;\n"
        "float swayX = sin(phase) + 0.45 * sin(phase * 2.3 + 1.1);\n"
        "float swayY = cos(phase * 0.85 + 0.7) * 0.6;\n"
        "return float3(swayX, swayY, -abs(swayX) * 0.12) * (Amp * h * h);"
    )
    wp = make_expr(mat, unreal.MaterialExpressionWorldPosition, x - 350, y - 80)
    op = make_expr(mat, unreal.MaterialExpressionObjectPositionWS, x - 350, y + 20)
    tm = make_expr(mat, unreal.MaterialExpressionTime, x - 350, y + 110)
    sp = scalar_p(mat, "WindSpeed", 2.1, x - 350, y + 190)
    am = scalar_p(mat, "WindAmplitude", 5.5, x - 350, y + 260)
    conn(wp, "", c, "WP")
    conn(op, "", c, "OP")
    conn(tm, "", c, "Time")
    conn(sp, "", c, "Speed")
    conn(am, "", c, "Amp")
    return c


# ------------------------------------------------------------------ 2. M_FabFoliage

fol_master = open_master("M_FabFoliage")
fol_master.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
fol_master.set_editor_property("opacity_mask_clip_value", 0.34)
fol_master.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
fol_master.set_editor_property("two_sided", True)
fol_master.set_editor_property("used_with_instanced_static_meshes", True)
fol_master.set_editor_property("used_with_nanite", True)

sample_fol = fol_tex["grass_clumps"]
bo_n = tex_p(fol_master, "BaseOpacityTex", sample_fol["BO"], SAMPLER.SAMPLERTYPE_COLOR, -900, -350)
nr_n = tex_p(fol_master, "NormalTex", sample_fol["N"], SAMPLER.SAMPLERTYPE_NORMAL, -900, 0)
or_n = tex_p(fol_master, "ORTTex", sample_fol["ORT"], SAMPLER.SAMPLERTYPE_MASKS, -900, 350)

ta = vec_p(fol_master, "TintA", lin(0.94, 1.08, 0.84), -900, -700)
tb = vec_p(fol_master, "TintB", lin(1.12, 1.16, 0.90), -900, -550)
pr = make_expr(fol_master, unreal.MaterialExpressionPerInstanceRandom, -900, -430)
tint_lerp = make_expr(fol_master, unreal.MaterialExpressionLinearInterpolate, -600, -560)
conn(ta, "", tint_lerp, "A")
conn(tb, "", tint_lerp, "B")
conn(pr, "", tint_lerp, "Alpha")

mul_col = make_expr(fol_master, unreal.MaterialExpressionMultiply, -380, -380)
conn(bo_n, "RGB", mul_col, "A")
conn(tint_lerp, "", mul_col, "B")
mul_br = make_expr(fol_master, unreal.MaterialExpressionMultiply, -200, -380)
conn(mul_col, "", mul_br, "A")
conn(scalar_p(fol_master, "Brightness", 1.05, -380, -220), "", mul_br, "B")

sss_mul = make_expr(fol_master, unreal.MaterialExpressionMultiply, -200, -140)
conn(mul_br, "", sss_mul, "A")
conn(scalar_p(fol_master, "SubsurfaceBoost", 0.35, -380, -110), "", sss_mul, "B")

wind_wpo = custom_wind_wpo(fol_master, -250, 620)

mel.connect_material_property(mul_br, "", MP.MP_BASE_COLOR)
mel.connect_material_property(nr_n, "RGB", MP.MP_NORMAL)
mel.connect_material_property(or_n, "G", MP.MP_ROUGHNESS)
mel.connect_material_property(or_n, "R", MP.MP_AMBIENT_OCCLUSION)
mel.connect_material_property(bo_n, "A", MP.MP_OPACITY_MASK)
mel.connect_material_property(sss_mul, "", MP.MP_SUBSURFACE_COLOR)
mel.connect_material_property(wind_wpo, "", MP.MP_WORLD_POSITION_OFFSET)
mel.layout_material_expressions(fol_master)
mel.recompile_material(fol_master)
assets.save_loaded_asset(fol_master, False)

fol_mis = {}
for sp, mi_name, c_a, c_b, br, sss in FOLIAGE_SPECIES:
    mi_path = f"{FAB_MAT}/{mi_name}"
    mi = assets.load_asset(mi_path) if assets.does_asset_exist(mi_path) else tools.create_asset(mi_name, FAB_MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, fol_master)
    mel.set_material_instance_texture_parameter_value(mi, "BaseOpacityTex", fol_tex[sp]["BO"])
    mel.set_material_instance_texture_parameter_value(mi, "NormalTex", fol_tex[sp]["N"])
    mel.set_material_instance_texture_parameter_value(mi, "ORTTex", fol_tex[sp]["ORT"])
    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(*c_a))
    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(*c_b))
    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", br)
    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", sss)
    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 6.5 if "grass" in sp else 4.0)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    fol_mis[mi_name] = mi
log(f"Built M_FabFoliage + {len(fol_mis)} foliage MIs")


# ------------------------------------------------------------------ 3. M_FabRock

rock_master = open_master("M_FabRock")
rock_master.set_editor_property("used_with_instanced_static_meshes", True)
rock_master.set_editor_property("used_with_nanite", True)

sample_rock = surf_tex["granite_cliff"]
moss_tex = surf_tex["mossy_forest_floor"]["B"]
rb = tex_p(rock_master, "BaseColorTex", sample_rock["B"], SAMPLER.SAMPLERTYPE_COLOR, -900, -300)
rn = tex_p(rock_master, "NormalTex", sample_rock["N"], SAMPLER.SAMPLERTYPE_NORMAL, -900, 0)
ro = tex_p(rock_master, "ORMTex", sample_rock["ORM"], SAMPLER.SAMPLERTYPE_MASKS, -900, 300)

# World-aligned top moss overlay so cliffs/boulders sit naturally inside lush forest & clearings
wp_r = make_expr(rock_master, unreal.MaterialExpressionWorldPosition, -1350, -680)
xy_r = make_expr(rock_master, unreal.MaterialExpressionComponentMask, -1180, -680)
xy_r.set_editor_property("r", True); xy_r.set_editor_property("g", True); xy_r.set_editor_property("b", False); xy_r.set_editor_property("a", False)
conn(wp_r, "", xy_r, "")
moss_uv = make_expr(rock_master, unreal.MaterialExpressionDivide, -1020, -680)
conn(xy_r, "", moss_uv, "A")
conn(scalar_p(rock_master, "MossTile", 340.0, -1180, -560), "", moss_uv, "B")
rmoss = tex_p(rock_master, "MossOverlayTex", moss_tex, SAMPLER.SAMPLERTYPE_COLOR, -860, -680)
conn(moss_uv, "", rmoss, "UVs")

vn = make_expr(rock_master, unreal.MaterialExpressionVertexNormalWS, -1180, -450)
vn_z = make_expr(rock_master, unreal.MaterialExpressionComponentMask, -1020, -450)
vn_z.set_editor_property("r", False); vn_z.set_editor_property("g", False); vn_z.set_editor_property("b", True); vn_z.set_editor_property("a", False)
conn(vn, "", vn_z, "")

moss_calc = make_expr(rock_master, unreal.MaterialExpressionCustom, -680, -470)
moss_calc.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
inps = []
for nm in ("NZ", "Thresh", "Amt"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", nm)
    inps.append(i)
moss_calc.set_editor_property("inputs", inps)
moss_calc.set_editor_property("code", "return saturate((NZ - Thresh) * 4.5) * Amt;")
conn(vn_z, "", moss_calc, "NZ")
conn(scalar_p(rock_master, "MossThreshold", 0.50, -860, -420), "", moss_calc, "Thresh")
conn(scalar_p(rock_master, "MossAmount", 0.45, -860, -340), "", moss_calc, "Amt")

rtinted = make_expr(rock_master, unreal.MaterialExpressionMultiply, -600, -280)
conn(rb, "RGB", rtinted, "A")
conn(vec_p(rock_master, "RockTint", lin(0.95, 0.96, 0.96), -860, -220), "", rtinted, "B")
r_with_moss = make_expr(rock_master, unreal.MaterialExpressionLinearInterpolate, -320, -360)
conn(rtinted, "", r_with_moss, "A")
conn(rmoss, "RGB", r_with_moss, "B")
conn(moss_calc, "", r_with_moss, "Alpha")

rough_base = make_expr(rock_master, unreal.MaterialExpressionMax, -520, 240)
conn(ro, "G", rough_base, "A")
conn(scalar_p(rock_master, "MinRoughness", 0.82, -800, 260), "", rough_base, "B")
rough_moss = make_expr(rock_master, unreal.MaterialExpressionLinearInterpolate, -320, 260)
conn(rough_base, "", rough_moss, "A")
conn(scalar_p(rock_master, "MossRoughness", 0.92, -600, 350), "", rough_moss, "B")
conn(moss_calc, "", rough_moss, "Alpha")

mel.connect_material_property(r_with_moss, "", MP.MP_BASE_COLOR)
mel.connect_material_property(rn, "RGB", MP.MP_NORMAL)
mel.connect_material_property(rough_moss, "", MP.MP_ROUGHNESS)
mel.connect_material_property(scalar_p(rock_master, "Specular", 0.20, -320, 420), "", MP.MP_SPECULAR)
mel.connect_material_property(ro, "R", MP.MP_AMBIENT_OCCLUSION)
mel.layout_material_expressions(rock_master)
mel.recompile_material(rock_master)
assets.save_loaded_asset(rock_master, False)

rock_mis = {}
for s, mi_name, rtint, mamt, mth in ROCK_SPECIES:
    mi_path = f"{FAB_MAT}/{mi_name}"
    mi = assets.load_asset(mi_path) if assets.does_asset_exist(mi_path) else tools.create_asset(mi_name, FAB_MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, rock_master)
    mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", surf_tex[s]["B"])
    mel.set_material_instance_texture_parameter_value(mi, "NormalTex", surf_tex[s]["N"])
    mel.set_material_instance_texture_parameter_value(mi, "ORMTex", surf_tex[s]["ORM"])
    mel.set_material_instance_texture_parameter_value(mi, "MossOverlayTex", moss_tex)
    mel.set_material_instance_vector_parameter_value(mi, "RockTint", lin(*rtint))
    mel.set_material_instance_scalar_parameter_value(mi, "MossAmount", mamt)
    mel.set_material_instance_scalar_parameter_value(mi, "MossThreshold", mth)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    rock_mis[mi_name] = mi
log(f"Built M_FabRock + {len(rock_mis)} rock/cliff MIs")


# ------------------------------------------------------------------ 4. M_NagaraWaterfall

wf_master = open_master("M_NagaraWaterfall")
wf_master.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
wf_master.set_editor_property("two_sided", True)
wf_master.set_editor_property("used_with_instanced_static_meshes", True)

wf_uv = make_expr(wf_master, unreal.MaterialExpressionTextureCoordinate, -1100, -100)
wf_tm = make_expr(wf_master, unreal.MaterialExpressionTime, -1100, 120)
wf_noise = make_expr(wf_master, unreal.MaterialExpressionTextureObjectParameter, -900, 260)
wf_noise.set_editor_property("parameter_name", "FlowNoiseTex")
wf_noise.set_editor_property("texture", macro_tex)
wf_noise.set_editor_property("sampler_type", SAMPLER.SAMPLERTYPE_LINEAR_COLOR)

# Procedural HLSL waterfall shader returning float4(RGB, Opacity) cleanly from two scrolling channels + foam
wf_hlsl = make_expr(wf_master, unreal.MaterialExpressionCustom, -450, 0)
wf_hlsl.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
wf_inps = []
for nm in ("Tex", "UV", "Time", "FlowSpeed", "WaterCol", "FoamCol", "TileU", "TileV", "IsRing"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", nm)
    wf_inps.append(i)
wf_hlsl.set_editor_property("inputs", wf_inps)
wf_hlsl.set_editor_property(
    "code",
    "float2 uv1 = float2(UV.x * TileU, UV.y * TileV - Time * FlowSpeed);\n"
    "float2 uv2 = float2(UV.x * (TileU * 1.65) + 0.31, UV.y * (TileV * 0.72) - Time * (FlowSpeed * 1.45));\n"
    "float4 n1 = Tex.Sample(TexSampler, uv1);\n"
    "float4 n2 = Tex.Sample(TexSampler, uv2);\n"
    "float streak = saturate(0.55 * n1.r + 0.45 * n2.b);\n"
    "float foamCrest = smoothstep(0.46, 0.78, streak);\n"
    "// Chute fades gently at side rims & top lip, intensifies white plunge spray at bottom V->1\n"
    "float edgeFade = (IsRing > 0.5) ? (sin(saturate(UV.y) * 3.14159)) : (saturate(sin(saturate(UV.x) * 3.14159) * 1.45) * smoothstep(0.0, 0.08, UV.y));\n"
    "float bottomSpray = (IsRing > 0.5) ? smoothstep(0.15, 0.75, 1.0 - UV.y) : smoothstep(0.58, 0.98, UV.y);\n"
    "float foam = saturate(foamCrest * 0.85 + bottomSpray * (0.45 + 0.55 * n2.a));\n"
    "float3 col = lerp(WaterCol.rgb, FoamCol.rgb, foam);\n"
    "float alpha = saturate((0.52 + 0.44 * foam) * edgeFade);\n"
    "return float4(col, alpha);"
)
conn(wf_noise, "", wf_hlsl, "Tex")
conn(wf_uv, "", wf_hlsl, "UV")
conn(wf_tm, "", wf_hlsl, "Time")
conn(scalar_p(wf_master, "FlowSpeed", 1.35, -900, 420), "", wf_hlsl, "FlowSpeed")
conn(vec_p(wf_master, "WaterColor", lin(0.16, 0.62, 0.78), -900, 520), "", wf_hlsl, "WaterCol")
conn(vec_p(wf_master, "FoamColor", lin(0.92, 0.98, 1.00), -900, 660), "", wf_hlsl, "FoamCol")
conn(scalar_p(wf_master, "TileU", 2.8, -900, 800), "", wf_hlsl, "TileU")
conn(scalar_p(wf_master, "TileV", 1.6, -900, 880), "", wf_hlsl, "TileV")
conn(scalar_p(wf_master, "IsRing", 0.0, -900, 960), "", wf_hlsl, "IsRing")

wf_rgb = make_expr(wf_master, unreal.MaterialExpressionComponentMask, -200, -100)
wf_rgb.set_editor_property("r", True); wf_rgb.set_editor_property("g", True); wf_rgb.set_editor_property("b", True); wf_rgb.set_editor_property("a", False)
conn(wf_hlsl, "", wf_rgb, "")
wf_a = make_expr(wf_master, unreal.MaterialExpressionComponentMask, -200, 120)
wf_a.set_editor_property("r", False); wf_a.set_editor_property("g", False); wf_a.set_editor_property("b", False); wf_a.set_editor_property("a", True)
conn(wf_hlsl, "", wf_a, "")
wf_em = make_expr(wf_master, unreal.MaterialExpressionMultiply, -200, -240)
conn(wf_rgb, "", wf_em, "A")
conn(scalar_p(wf_master, "FoamEmissive", 0.16, -450, -240), "", wf_em, "B")

mel.connect_material_property(wf_rgb, "", MP.MP_BASE_COLOR)
mel.connect_material_property(wf_em, "", MP.MP_EMISSIVE_COLOR)
mel.connect_material_property(scalar_p(wf_master, "Roughness", 0.14, -200, 240), "", MP.MP_ROUGHNESS)
mel.connect_material_property(wf_a, "", MP.MP_OPACITY)
mel.layout_material_expressions(wf_master)
mel.recompile_material(wf_master)
assets.save_loaded_asset(wf_master, False)

wf_mis = {}
for mi_name, ring_flag, spd, tu, tv in [
    ("MI_Nagara_WaterfallChute", 0.0, 1.45, 3.0, 1.8),
    ("MI_Nagara_WaterfallFoam", 1.0, 0.85, 2.2, 1.2),
]:
    mi_path = f"{FAB_MAT}/{mi_name}"
    mi = assets.load_asset(mi_path) if assets.does_asset_exist(mi_path) else tools.create_asset(mi_name, FAB_MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, wf_master)
    mel.set_material_instance_texture_parameter_value(mi, "FlowNoiseTex", macro_tex)
    mel.set_material_instance_scalar_parameter_value(mi, "IsRing", ring_flag)
    mel.set_material_instance_scalar_parameter_value(mi, "FlowSpeed", spd)
    mel.set_material_instance_scalar_parameter_value(mi, "TileU", tu)
    mel.set_material_instance_scalar_parameter_value(mi, "TileV", tv)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    wf_mis[mi_name] = mi
log("Built M_NagaraWaterfall + Chute & Foam MIs")


# ------------------------------------------------------------------ 4b. Upgrade M_NagaraWater (sunlit animated turquoise)

water_mat_path = "/Game/World/Materials/M_NagaraWater"
if assets.does_asset_exist(water_mat_path):
    wm = assets.load_asset(water_mat_path)
    mel.delete_all_material_expressions(wm)
else:
    wm = tools.create_asset("M_NagaraWater", "/Game/World/Materials", unreal.Material, unreal.MaterialFactoryNew())
wm.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
wm.set_editor_property("two_sided", True)
wm.set_editor_property("used_with_instanced_static_meshes", True)

w_wp = make_expr(wm, unreal.MaterialExpressionWorldPosition, -1100, -100)
w_tm = make_expr(wm, unreal.MaterialExpressionTime, -1100, 120)
w_nrm_tex = make_expr(wm, unreal.MaterialExpressionTextureObjectParameter, -900, 240)
w_nrm_tex.set_editor_property("parameter_name", "RippleNormalTex")
w_nrm_tex.set_editor_property("texture", surf_tex["icelandic_boulder"]["N"])
w_nrm_tex.set_editor_property("sampler_type", SAMPLER.SAMPLERTYPE_NORMAL)
w_mac_tex = make_expr(wm, unreal.MaterialExpressionTextureObjectParameter, -900, 400)
w_mac_tex.set_editor_property("parameter_name", "SurfaceMacroTex")
w_mac_tex.set_editor_property("texture", macro_tex)
w_mac_tex.set_editor_property("sampler_type", SAMPLER.SAMPLERTYPE_LINEAR_COLOR)

w_col_param = vec_p(wm, "WaterColor", lin(0.06, 0.34, 0.44), -900, -320)
w_op_param = scalar_p(wm, "WaterOpacity", 0.72, -900, -180)
w_spd = scalar_p(wm, "WaveSpeed", 0.08, -900, 560)
w_tile = scalar_p(wm, "WaveTile", 0.0022, -900, 640)

w_hlsl = make_expr(wm, unreal.MaterialExpressionCustom, -450, 0)
w_hlsl.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
w_inps = []
for nm in ("WP", "Time", "NrmTex", "MacTex", "Speed", "Tile"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", nm)
    w_inps.append(i)
w_hlsl.set_editor_property("inputs", w_inps)
w_hlsl.set_editor_property(
    "code",
    "float2 uv1 = WP.xy * Tile + float2(Time * Speed, Time * Speed * 0.63);\n"
    "float2 uv2 = WP.xy * (Tile * 1.45) - float2(Time * Speed * 0.85, -Time * Speed * 0.48);\n"
    "float3 n1 = NrmTex.Sample(NrmTexSampler, uv1).xyz * 2.0 - 1.0;\n"
    "float3 n2 = NrmTex.Sample(NrmTexSampler, uv2).xyz * 2.0 - 1.0;\n"
    "float3 wsN = normalize(float3((n1.x + n2.x) * 0.32, (n1.y + n2.y) * 0.32, 1.0));\n"
    "float foam = smoothstep(0.66, 0.90, MacTex.Sample(MacTexSampler, uv1 * 0.4).r * 0.5 + MacTex.Sample(MacTexSampler, uv2 * 0.5).g * 0.5);\n"
    "return float4(wsN, foam);"
)
conn(w_wp, "", w_hlsl, "WP")
conn(w_tm, "", w_hlsl, "Time")
conn(w_nrm_tex, "", w_hlsl, "NrmTex")
conn(w_mac_tex, "", w_hlsl, "MacTex")
conn(w_spd, "", w_hlsl, "Speed")
conn(w_tile, "", w_hlsl, "Tile")

w_nrm_out = make_expr(wm, unreal.MaterialExpressionComponentMask, -200, 120)
w_nrm_out.set_editor_property("r", True); w_nrm_out.set_editor_property("g", True); w_nrm_out.set_editor_property("b", True); w_nrm_out.set_editor_property("a", False)
conn(w_hlsl, "", w_nrm_out, "")
w_foam_out = make_expr(wm, unreal.MaterialExpressionComponentMask, -200, 260)
w_foam_out.set_editor_property("r", False); w_foam_out.set_editor_property("g", False); w_foam_out.set_editor_property("b", False); w_foam_out.set_editor_property("a", True)
conn(w_hlsl, "", w_foam_out, "")

w_foam_blend = make_expr(wm, unreal.MaterialExpressionMultiply, -200, 340)
conn(w_foam_out, "", w_foam_blend, "A")
conn(scalar_p(wm, "FoamAmount", 0.28, -450, 360), "", w_foam_blend, "B")
w_base_mix = make_expr(wm, unreal.MaterialExpressionLinearInterpolate, -120, -240)
conn(w_col_param, "", w_base_mix, "A")
conn(vec_p(wm, "FoamTint", lin(0.75, 0.92, 0.96), -450, -260), "", w_base_mix, "B")
conn(w_foam_blend, "", w_base_mix, "Alpha")

mel.connect_material_property(w_base_mix, "", MP.MP_BASE_COLOR)
mel.connect_material_property(w_nrm_out, "", MP.MP_NORMAL)
mel.connect_material_property(scalar_p(wm, "Roughness", 0.08, -200, -40), "", MP.MP_ROUGHNESS)
mel.connect_material_property(w_op_param, "", MP.MP_OPACITY)
wm.set_editor_property("tangent_space_normal", False)
mel.layout_material_expressions(wm)
mel.recompile_material(wm)
assets.save_loaded_asset(wm, False)
log("Upgraded M_NagaraWater -> sunlit scrolling normal ripples + turquoise clarity")


# ------------------------------------------------------------------ 5. Import All Prepared Meshes

all_mis = {}
all_mis.update(fol_mis)
all_mis.update(rock_mis)
all_mis.update(wf_mis)

imported_count = 0
for cat, entries, is_rock in MESH_GROUPS:
    dst_dir = f"{FAB_MDL}/{cat}"
    for mesh_name, mi_name in entries:
        pkg = f"{dst_dir}/{mesh_name}"
        if REIMPORT or not assets.does_asset_exist(pkg):
            fbx = f"{PREP}/Models/{cat}/{mesh_name}.fbx"
            if not os.path.exists(fbx):
                raise RuntimeError("Missing FBX: " + fbx)
            opts = unreal.FbxImportUI()
            opts.set_editor_property("import_mesh", True)
            opts.set_editor_property("import_materials", False)
            opts.set_editor_property("import_textures", False)
            sm_data = opts.get_editor_property("static_mesh_import_data")
            sm_data.set_editor_property("import_uniform_scale", 1.0)
            sm_data.set_editor_property("combine_meshes", True)
            sm_data.set_editor_property("auto_generate_collision", is_rock)
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", fbx)
            task.set_editor_property("destination_path", dst_dir)
            task.set_editor_property("destination_name", mesh_name)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", False)
            task.set_editor_property("options", opts)
            tools.import_asset_tasks([task])

        sm = assets.load_asset(pkg)
        if not sm:
            raise RuntimeError("Failed loading mesh: " + pkg)
        mi = all_mis[mi_name]
        mats = sm.get_editor_property("static_materials")
        if mats:
            for idx in range(len(mats)):
                sm.set_material(idx, mi)
        nanite = sm.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", bool(is_rock))
        sm.set_editor_property("nanite_settings", nanite)
        assets.save_loaded_asset(sm, False)
        imported_count += 1
        sz = sm.get_bounding_box().max - sm.get_bounding_box().min
        log(f"Mesh {cat}/{mesh_name}: {sz.x:.0f}x{sz.y:.0f}x{sz.z:.0f} cm | MI={mi_name} | Nanite={is_rock}")

log(f"DONE: {imported_count} Fab/Waterfall meshes + materials ready")
