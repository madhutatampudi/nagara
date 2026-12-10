"""NAGARA - round 10 step 3: import the crossed-card plants (FBX from Tools/Blender/cards_build.py) as /Game/World/Cards/SM_Card_*,
build M_CardFoliage (masked, two-sided foliage, per-instance tint, distance dither fade) and its two instances over the existing Fab
atlases (lady_fern, wild_grass), and put the cards into world 1's plant list on Lvl_ForestWorldV2.
Run headless (no editor open): run_game.ps1 -Script cards_import.py. Set CARDS_SKIP_IMPORT=1 to rebuild materials only."""
import os
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
SAMP = unreal.MaterialSamplerType
DEST = "/Game/World/Cards"
FBX = "D:/AI/Game/Nagara/Saved/Review/cards/fbx"
TEX = "/Game/World/Fab/Textures/Foliage"
MAP = "/Game/Maps/Lvl_ForestWorldV2"
MESHES = ["SM_Card_LadyFern_A", "SM_Card_LadyFern_B", "SM_Card_LadyFern_C", "SM_Card_WildGrass_A", "SM_Card_WildGrass_B"]


def log(m):
    unreal.log("NAGARA: " + str(m))


def link(a, ao, b, bi):
    if not mel.connect_material_expressions(a, ao, b, bi):
        raise RuntimeError(f"connect failed {a.get_name()}[{ao}] -> {b.get_name()}[{bi}]")


def import_meshes():
    tasks = []
    for n in MESHES:
        t = unreal.AssetImportTask()
        t.filename = f"{FBX}/{n}.fbx"
        t.destination_path = DEST
        t.destination_name = n
        t.automated = True
        t.replace_existing = True
        t.save = True
        opt = unreal.FbxImportUI()
        opt.import_mesh = True
        opt.import_materials = False
        opt.import_textures = False
        opt.import_as_skeletal = False
        opt.static_mesh_import_data.combine_meshes = True
        opt.static_mesh_import_data.generate_lightmap_u_vs = False
        t.options = opt
        tasks.append(t)
    tools.import_asset_tasks(tasks)
    for n in MESHES:
        if not assets.does_asset_exist(f"{DEST}/{n}"):
            raise RuntimeError("import failed " + n)
    log("imported " + ", ".join(MESHES))


def build_master():
    path = f"{DEST}/M_CardFoliage"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset("M_CardFoliage", DEST, unreal.Material, unreal.MaterialFactoryNew())
    y = [0]

    def e(cls):
        y[0] += 140
        return mel.create_material_expression(m, cls, -1400, y[0])

    def tex(name, sampler, default):
        t = e(unreal.MaterialExpressionTextureSampleParameter2D)
        t.set_editor_property("parameter_name", name)
        t.set_editor_property("sampler_type", sampler)
        t.set_editor_property("texture", assets.load_asset(default))
        return t

    def vec(name, rgb):
        p = e(unreal.MaterialExpressionVectorParameter)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        return p

    def sca(name, v):
        p = e(unreal.MaterialExpressionScalarParameter)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", v)
        return p

    def mul(a, ao, b, bo):
        n = e(unreal.MaterialExpressionMultiply)
        link(a, ao, n, "A"); link(b, bo, n, "B")
        return n

    bo = tex("BO", SAMP.SAMPLERTYPE_COLOR, f"{TEX}/lady_fern/T_lady_fern_BO")
    nm = tex("N", SAMP.SAMPLERTYPE_NORMAL, f"{TEX}/lady_fern/T_lady_fern_N")
    ort = tex("ORT", SAMP.SAMPLERTYPE_MASKS, f"{TEX}/lady_fern/T_lady_fern_ORT")
    # colour: atlas x lerp(TintA, TintB, per-instance random) x Brightness
    rnd = e(unreal.MaterialExpressionPerInstanceRandom)
    lerp = e(unreal.MaterialExpressionLinearInterpolate)
    link(vec("TintA", (0.50, 0.72, 0.52)), "", lerp, "A")
    link(vec("TintB", (0.68, 0.80, 0.56)), "", lerp, "B")
    link(rnd, "", lerp, "Alpha")
    col = mul(mul(bo, "RGB", lerp, ""), "", sca("Brightness", 0.78), "")
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(ort, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(ort, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    sub = mul(col, "", sca("Translucency", 0.55), "")
    mel.connect_material_property(sub, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    # distance fade: dithered (TAA smooths it) between FadeStart and FadeStart + FadeLen
    pd = e(unreal.MaterialExpressionPixelDepth)
    sb = e(unreal.MaterialExpressionSubtract)
    link(pd, "", sb, "A"); link(sca("FadeStart", 2500.0), "", sb, "B")
    dv = e(unreal.MaterialExpressionDivide)
    link(sb, "", dv, "A"); link(sca("FadeLen", 1300.0), "", dv, "B")
    sat = e(unreal.MaterialExpressionSaturate)
    link(dv, "", sat, "")
    one = e(unreal.MaterialExpressionOneMinus)
    link(sat, "", one, "")
    # Dither: the stock DitherTemporalAA node is not exposed to Python, so the same idea in a Custom node: interleaved gradient
    # noise that shifts every frame (TAA averages it), A > noise -> 1
    dith = e(unreal.MaterialExpressionCustom)
    dith.set_editor_property("code", "float2 p = Parameters.SvPosition.xy; float n = frac(52.9829189 * frac(dot(p + 5.588238 * float(ResolvedView.FrameNumber % 16), float2(0.06711056, 0.00583715)))); return A > n ? 1.0 : 0.0;")
    dith.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", "A")
    dith.set_editor_property("inputs", [ci])
    link(one, "", dith, "A")
    mask = mul(bo, "A", dith, "")
    mel.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    m.set_editor_property("opacity_mask_clip_value", 0.4)
    for flag in ("used_with_instanced_static_meshes", "used_with_nanite"):
        try:
            m.set_editor_property(flag, flag != "used_with_nanite")
        except Exception:
            pass
    mel.layout_material_expressions(m)
    mel.recompile_material(m)
    assets.save_loaded_asset(m, False)
    log("master built")
    return m


def build_instance(name, master, folder, stem, tint_a, tint_b, bright):
    path = f"{DEST}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    mi = tools.create_asset(name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    for p, suf in (("BO", "BO"), ("N", "N"), ("ORT", "ORT")):
        mel.set_material_instance_texture_parameter_value(mi, p, assets.load_asset(f"{TEX}/{folder}/T_{stem}_{suf}"))
    mel.set_material_instance_vector_parameter_value(mi, "TintA", unreal.LinearColor(*tint_a, 1.0))
    mel.set_material_instance_vector_parameter_value(mi, "TintB", unreal.LinearColor(*tint_b, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", bright)
    assets.save_loaded_asset(mi, False)
    return mi


if not os.environ.get("CARDS_SKIP_IMPORT"):
    import_meshes()
master = build_master()
fern_mi = build_instance("MI_Card_Fern", master, "lady_fern", "lady_fern", (0.34, 0.58, 0.44), (0.46, 0.64, 0.44), 0.70)
grass_mi = build_instance("MI_Card_Grass", master, "wild_grass", "wild_grass", (0.50, 0.68, 0.42), (0.66, 0.74, 0.44), 0.78)
for n in MESHES:
    mesh = assets.load_asset(f"{DEST}/{n}")
    mesh.set_material(0, fern_mi if "Fern" in n else grass_mi)
    assets.save_loaded_asset(mesh, False)

if not levels.load_level(MAP):
    raise RuntimeError("could not load " + MAP)
done = 0
for a in actors_sub.get_all_level_actors():
    if a.get_class().get_name() == "NagaraMapGenerator":
        was = list(a.get_editor_property("world_assets"))
        w1 = was[0]
        cards = [assets.load_asset(f"{DEST}/{n}") for n in MESHES]
        w1.set_editor_property("plants", cards)
        a.set_editor_property("world_assets", was)
        done += 1
if done != 1:
    raise RuntimeError(f"expected one NagaraMapGenerator, found {done}")
levels.save_current_level()
log("world 1 plants = the 5 cards; saved " + MAP)
