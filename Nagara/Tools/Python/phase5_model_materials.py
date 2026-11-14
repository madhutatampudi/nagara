"""NAGARA Phase 5 - materials for the scanned trees, plants and deadwood, to the owner's material direction.

Why this exists:
  * Poly Haven's glTF packages store leaf colour as JPG, which has no alpha channel, so the cut-out shape of every
    leaf is lost on import (and the tree leaves, marked translucent, are not drawn by Nanite at all). The cut-out maps
    are separate files.
  * The imported materials are plain copies of the scans. The direction asks for more: aged dark-brown bark with grey
    undertones and deep-brown grooves, dark green moss, rich forest-green leaves with subtle variation, natural green
    new growth, and 4K bark / 2K leaf maps.

What it does:
  * imports the cut-out maps (Downloads/PolyHaven/models/<name>/alpha) and higher-resolution maps (<name>/hires)
  * builds M_NagaraFoliage (cut-out, two-sided foliage, tint that varies per plant) and M_NagaraBark (graded bark,
    darkened grooves, moss on upward faces and in patches)
  * moves every leaf and wood material of the scanned models onto them

Run after phase5_import_models.py. Re-runnable.
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import glob
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
registry = unreal.AssetRegistryHelpers.get_asset_registry()
mel = unreal.MaterialEditingLibrary

SRC = "D:/AI/Game/Downloads/PolyHaven/models"
DST = "/Game/World/Models"
FOLIAGE = "/Game/World/Materials/M_NagaraFoliage"
BARK = "/Game/World/Materials/M_NagaraBark"
WOOD_MODELS = ("island_tree_01", "island_tree_02", "tree_small_02", "root_cluster_01", "dead_tree_trunk_02", "tree_stump_01")
TREE_MODELS = ("island_tree_01", "island_tree_02", "tree_small_02")

# ---- the owner's colour direction (linear RGB multipliers over the scanned colour)
LEAF_CLIP = 0.33                              # leaf pixels with less coverage than this are cut away
TREE_LEAF_TINTS = ((0.50, 0.80, 0.36), (0.70, 0.92, 0.42))    # rich forest green, varied per tree
NEW_GROWTH_TINTS = ((0.78, 1.00, 0.55), (1.00, 1.00, 0.68))   # natural green for ferns, grass, shrubs
TRUNK_TINT = (0.82, 0.67, 0.56)               # aged dark brown
TRUNK_GREY = 0.40                             # how far the scan is pulled toward grey before tinting
GROOVE_TINT = (0.42, 0.27, 0.17)              # deep brown in the crevices
GROOVE_DEPTH = 2.2                            # higher = only the deepest crevices darken
MOSS_TINT = (0.060, 0.115, 0.035)             # dark green
MOSS_AMOUNT = 0.85


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def of_class(path, cls):
    return [d.get_asset() for d in registry.get_assets_by_path(path, recursive=True) if str(d.asset_class_path.asset_name) == cls]


def import_map(src, dest, kind):
    """kind: D colour, N normal (OpenGL convention in the source), ARM packed AO/roughness/metal, A cut-out"""
    name = "T_" + os.path.splitext(os.path.basename(src))[0]
    path = f"{dest}/{name}"
    if not assets.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", src.replace("\\", "/"))
        task.set_editor_property("destination_path", dest)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not tex:
        raise RuntimeError("import failed for " + src)
    if kind == "N":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("flip_green_channel", True)
    elif kind in ("ARM", "A"):
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
    else:
        tex.set_editor_property("srgb", True)
    assets.save_loaded_asset(tex, False)
    return tex


def find_file(model, stems, suffix):
    """the best file for one map: higher-resolution folder first, then the cut-out folder"""
    for folder in ("hires", "alpha"):
        for stem in stems:
            hits = sorted(glob.glob(os.path.join(SRC, model, folder, f"{stem}_{suffix}_*")))
            if hits:
                return hits[-1]
    return None


def old_texture(mi, *names):
    for n in names:
        try:
            t = mel.get_material_instance_texture_parameter_value(mi, n)
        except Exception:
            t = None
        if t:
            return t
    return None


def sampler_for(tex):
    comp = tex.get_editor_property("compression_settings")
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if comp == unreal.TextureCompressionSettings.TC_MASKS:
        return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR


# ---------------------------------------------------------------- collect the materials and their maps
jobs = []  # (kind, model, material instance, {param: texture})
for mi in of_class(DST, "MaterialInstanceConstant"):
    path = mi.get_path_name()
    if "/_Masters/" in path:
        continue
    model = path[len(DST) + 1:].split("/")[0]
    name = mi.get_name()
    parent = mi.get_editor_property("parent")
    parent_name = parent.get_name() if parent else ""
    stems = [name, name.replace("_trunk", ""), name.replace("branches", "branch")]
    leaf = "leaves" in name or parent_name in ("M_NagaraFoliage",) or "Mask" in parent_name or "Blend" in parent_name
    if leaf:
        cut = find_file(model, stems, "alpha") or find_file(model, stems, "opacity")
        if not cut:
            log(f"{name}: no cut-out map, left as it is")
            continue
    elif model not in WOOD_MODELS:
        continue  # rocks keep their scanned materials
    dest = f"{DST}/{model}/Maps"
    maps = {}
    for key, suffix, kind, old in (("BaseColor", "diff", "D", "BaseColorTexture"), ("Normal", "nor_gl", "N", "NormalTexture"), ("ARM", "arm", "ARM", "MetallicRoughnessTexture")):
        src = find_file(model, stems, suffix)
        maps[key] = import_map(src, dest, kind) if src else old_texture(mi, key, old)
    if leaf:
        maps["Alpha"] = import_map(cut, dest, "A")
    if not all(maps.values()):
        log(f"{name}: missing {[k for k, v in maps.items() if not v]}, left as it is")
        continue
    jobs.append(("leaf" if leaf else "wood", model, mi, maps))
if not any(j[0] == "leaf" for j in jobs) or not any(j[0] == "wood" for j in jobs):
    raise RuntimeError("leaf or wood materials not found: run phase5_import_models.py first")

# ---------------------------------------------------------------- graph helpers
master = None


def expr(cls, x, y):
    return mel.create_material_expression(master, cls, x, y)


def link(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"could not connect {a.get_name()}[{a_out}] -> {b.get_name()}[{b_in}]")
    return b


def out(a, a_out, prop):
    if not mel.connect_material_property(a, a_out, prop):
        raise RuntimeError(f"could not connect {a.get_name()}[{a_out}] to {prop}")


def tex(name, default, y):
    e = expr(unreal.MaterialExpressionTextureSampleParameter2D, -1500, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("texture", default)
    e.set_editor_property("sampler_type", sampler_for(default))
    return e


def scalar(name, value, x, y):
    e = expr(unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


def colour(name, rgb, x, y):
    e = expr(unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    return e


def binary(cls, a, a_out, b, b_out, x, y):
    e = expr(cls, x, y)
    link(a, a_out, e, "A")
    link(b, b_out, e, "B")
    return e


def lerp(a, a_out, b, b_out, alpha, alpha_out, x, y):
    e = expr(unreal.MaterialExpressionLinearInterpolate, x, y)
    link(a, a_out, e, "A")
    link(b, b_out, e, "B")
    link(alpha, alpha_out, e, "Alpha")
    return e


def open_master(path, name):
    global master
    if assets.does_asset_exist(path):
        master = unreal.load_asset(path)
        mel.delete_all_material_expressions(master)
    else:
        master = tools.create_asset(name, "/Game/World/Materials", unreal.Material, unreal.MaterialFactoryNew())
    for flag in ("used_with_instanced_static_meshes", "used_with_nanite"):
        master.set_editor_property(flag, True)
    master.set_editor_property("two_sided", True)
    return master


MUL = unreal.MaterialExpressionMultiply
ADD = unreal.MaterialExpressionAdd
MP = unreal.MaterialProperty

# ---------------------------------------------------------------- leaves
sample = next(j for j in jobs if j[0] == "leaf")[3]
foliage = open_master(FOLIAGE, "M_NagaraFoliage")
foliage.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
foliage.set_editor_property("opacity_mask_clip_value", LEAF_CLIP)
foliage.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
base = tex("BaseColor", sample["BaseColor"], -300)
normal = tex("Normal", sample["Normal"], 0)
arm = tex("ARM", sample["ARM"], 300)
cut = tex("Alpha", sample["Alpha"], 600)
# every plant draws its own shade between two tints, so a stand of trees is never one flat green
shade = lerp(colour("LeafTintA", TREE_LEAF_TINTS[0], -1100, -700), "", colour("LeafTintB", TREE_LEAF_TINTS[1], -1100, -500), "",
             expr(unreal.MaterialExpressionPerInstanceRandom, -1100, -300), "", -800, -600)
# Greyness drains the scan's own green before the tint, so the same leaf maps can carry blossom colours
leaf_grey = expr(unreal.MaterialExpressionDesaturation, -800, -350)
link(base, "RGB", leaf_grey, "")
link(scalar("Greyness", 0.0, -1100, -150), "", leaf_grey, "Fraction")
leaf_colour = binary(MUL, leaf_grey, "", shade, "", -500, -450)
out(leaf_colour, "", MP.MP_BASE_COLOR)
out(normal, "RGB", MP.MP_NORMAL)
out(arm, "G", MP.MP_ROUGHNESS)
out(arm, "R", MP.MP_AMBIENT_OCCLUSION)
# Coverage 0 hides the leaves altogether (the Great Tree's trunk stems use it)
out(binary(MUL, cut, "R", scalar("Coverage", 1.0, -1100, 700), "", -800, 650), "", MP.MP_OPACITY_MASK)
# light passing through a leaf carries a share of its colour
through = binary(MUL, leaf_colour, "", scalar("LightThrough", 0.55, -500, -250), "", -250, -300)
out(through, "", MP.MP_SUBSURFACE_COLOR)
mel.recompile_material(foliage)
assets.save_loaded_asset(foliage, False)

# ---------------------------------------------------------------- bark, roots, deadwood
sample = next(j for j in jobs if j[0] == "wood")[3]
bark = open_master(BARK, "M_NagaraBark")
base_far = tex("BaseColor", sample["BaseColor"], -300)
normal_far = tex("Normal", sample["Normal"], 0)
arm_far = tex("ARM", sample["ARM"], 300)
# 0. close-up detail for parts used far larger than they were scanned (the Great Tree): the same maps sampled
#    again, tiled, and mixed in. DetailAmount 0 leaves an ordinary tree untouched.
uv = binary(MUL, expr(unreal.MaterialExpressionTextureCoordinate, -2100, 1300), "", scalar("DetailTiling", 1.0, -2100, 1400), "", -1900, 1300)
detail_amount = scalar("DetailAmount", 0.0, -1500, 1700)


def tiled(name, default, y):
    e = tex(name, default, y)
    link(uv, "", e, "UVs")
    return e


base_near = tiled("BaseColor", sample["BaseColor"], 1200)
normal_near = tiled("Normal", sample["Normal"], 1400)
arm_near = tiled("ARM", sample["ARM"], 1600)
base = lerp(base_far, "RGB", base_near, "RGB", detail_amount, "", -1250, -300)
normal = lerp(normal_far, "RGB", normal_near, "RGB", detail_amount, "", -1250, 0)
ao = lerp(arm_far, "R", arm_near, "R", detail_amount, "", -1250, 200)
rough = lerp(arm_far, "G", arm_near, "G", detail_amount, "", -1250, 420)
# 1. pull the scan toward grey, then tint it: aged dark brown with grey undertones
weights = expr(unreal.MaterialExpressionConstant3Vector, -1500, -550)
weights.set_editor_property("constant", unreal.LinearColor(0.30, 0.59, 0.11, 1.0))
grey = expr(unreal.MaterialExpressionDotProduct, -1250, -500)
link(base, "", grey, "A")
link(weights, "", grey, "B")
aged = lerp(base, "", grey, "", scalar("TrunkGrey", TRUNK_GREY, -1250, -650), "", -1000, -450)
trunk = binary(MUL, aged, "", colour("TrunkTint", TRUNK_TINT, -1000, -700), "", -800, -500)
# 2. grooves: where the scan's ambient occlusion is dark, the bark turns deep brown
depth = expr(unreal.MaterialExpressionPower, -1000, 250)
link(ao, "", depth, "Base")
link(scalar("GrooveDepth", GROOVE_DEPTH, -1250, 330), "", depth, "Exp")
groove = binary(MUL, trunk, "", colour("GrooveTint", GROOVE_TINT, -800, -750), "", -600, -650)
wood = lerp(groove, "", trunk, "", depth, "", -400, -500)
# 3. moss: heavy on faces that look up (root tops, branch tops), and in broken patches elsewhere
noise = expr(unreal.MaterialExpressionNoise, -1250, 800)
noise.set_editor_property("scale", 0.012)
noise.set_editor_property("levels", 3)
noise.set_editor_property("output_min", 0.0)
noise.set_editor_property("output_max", 1.0)
try:
    noise.set_editor_property("noise_function", unreal.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX)
except Exception as e:
    log(f"noise function left at its default: {e}")
up = expr(unreal.MaterialExpressionComponentMask, -1250, 620)
up.set_editor_property("r", False)
up.set_editor_property("g", False)
up.set_editor_property("b", True)
up.set_editor_property("a", False)
link(expr(unreal.MaterialExpressionVertexNormalWS, -1500, 620), "", up, "")
facing = binary(MUL, up, "", scalar("MossOnTop", 1.6, -1250, 720), "", -1000, 640)
patches = binary(MUL, noise, "", scalar("MossPatches", 1.5, -1250, 960), "", -1000, 860)
moss_raw = expr(unreal.MaterialExpressionSubtract, -600, 740)
link(binary(ADD, facing, "", patches, "", -800, 740), "", moss_raw, "A")
link(scalar("MossThreshold", 0.95, -800, 900), "", moss_raw, "B")
moss_sat = expr(unreal.MaterialExpressionSaturate, -450, 740)
link(moss_raw, "", moss_sat, "")
# moss keeps out of the deepest grooves a little, and sharpens toward its edge
moss_mask = binary(MUL, binary(MUL, moss_sat, "", scalar("MossAmount", MOSS_AMOUNT, -450, 880), "", -300, 780), "", scalar("MossSharpness", 2.0, -300, 920), "", -150, 800)
moss_alpha = expr(unreal.MaterialExpressionSaturate, 0, 800)
link(moss_mask, "", moss_alpha, "")
# the moss takes its light and dark from the bark under it, so it sits in the relief
relief = binary(ADD, grey, "", scalar("MossBrightness", 0.55, -1000, -250), "", -800, -280)
moss = binary(MUL, relief, "", colour("MossTint", MOSS_TINT, -800, -120), "", -600, -200)
out(lerp(wood, "", moss, "", moss_alpha, "", -150, -400), "", MP.MP_BASE_COLOR)
out(normal, "", MP.MP_NORMAL)
out(lerp(rough, "", scalar("MossRoughness", 0.92, -300, 420), "", moss_alpha, "", -150, 350), "", MP.MP_ROUGHNESS)
out(ao, "", MP.MP_AMBIENT_OCCLUSION)
mel.recompile_material(bark)
assets.save_loaded_asset(bark, False)

# ---------------------------------------------------------------- move the scanned materials onto them
for kind, model, mi, maps in jobs:
    mel.set_material_instance_parent(mi, foliage if kind == "leaf" else bark)
    for key, texture in maps.items():
        mel.set_material_instance_texture_parameter_value(mi, key, texture)
    if kind == "leaf":
        tints = TREE_LEAF_TINTS if model in TREE_MODELS else NEW_GROWTH_TINTS
        mel.set_material_instance_vector_parameter_value(mi, "LeafTintA", unreal.LinearColor(*tints[0], 1.0))
        mel.set_material_instance_vector_parameter_value(mi, "LeafTintB", unreal.LinearColor(*tints[1], 1.0))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    log(f"{kind.upper()} {model} | {mi.get_name()} | " + ", ".join(f"{k}={v.get_name()} {v.blueprint_get_size_x()}px" for k, v in maps.items()))

# Nanite draws cut-out materials, and the trees (one to two million triangles each) need it: on for every model
switched = 0
for sm in of_class(DST, "StaticMesh"):
    settings = sm.get_editor_property("nanite_settings")
    if not settings.get_editor_property("enabled"):
        settings.set_editor_property("enabled", True)
        sm.set_editor_property("nanite_settings", settings)
        assets.save_loaded_asset(sm, False)
        switched += 1
log(f"{sum(1 for j in jobs if j[0] == 'leaf')} leaf and {sum(1 for j in jobs if j[0] == 'wood')} wood materials done; Nanite switched on for {switched} models")
log("DONE")
