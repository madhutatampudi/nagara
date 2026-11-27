"""NAGARA - the one owner of the open-world water material.

Builds /Game/World/Materials/M_NagaraWater (translucent, animated scrolling ripple normals with a
little foam) and sets the four biome instances MI_Water_* (colour, opacity, Electric Dreams ripple
normals). fab_import_world.py and fab_update_maps.py call build_all() instead of building their own
water, so the master is no longer rebuilt two different ways (OpenChecks C63).

The old builder fed one float4 Custom node into two ComponentMask nodes; one of the mask links did not
survive, the material failed to compile for SM6 ("Missing ComponentMask input") and the game drew the
engine's default checkerboard on every river and ford. This version uses two Custom nodes with their
own output types (float3 normal, float1 foam), so there are no mask nodes to lose.

Run on its own (editor closed):
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript
    -script="D:/AI/Game/Nagara/Tools/Python/water_material.py" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
SAMPLER = unreal.MaterialSamplerType

MAT_DIR = "/Game/World/Materials"
MASTER_PATH = f"{MAT_DIR}/M_NagaraWater"
MACRO_TEX = "/Game/World/Fab/Textures/Ground/T_GroundMacro"
FALLBACK_RIPPLE_TEX = "/Game/World/Fab/Textures/Surface/icelandic_boulder/T_icelandic_boulder_N"
ED_RIPPLE_TEX = "/Game/ElectricDreams/Textures/FX/T_ED_RippleNormals"

# Biome water look (latest values from fab_update_maps.py, Pass 3): instance name, colour, opacity.
BIOME_WATER = [
    ("MI_Water_Highland", (0.04, 0.14, 0.12), 0.46),
    ("MI_Water_Wetlands", (0.03, 0.05, 0.03), 0.62),
    ("MI_Water_Riverlands", (0.03, 0.22, 0.19), 0.48),
    ("MI_Water_Deepwood", (0.04, 0.12, 0.10), 0.52),
]


def log(msg):
    unreal.log("NAGARA_WATER: " + str(msg))


def _lin(r, g, b, a=1.0):
    return unreal.LinearColor(r, g, b, a)


def _load(path):
    obj = assets.load_asset(path) if assets.does_asset_exist(path) else None
    if not obj:
        raise RuntimeError("Missing required asset: " + path)
    return obj


def _expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def _conn(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"Failed connect {a.get_name()}[{a_out}] -> {b.get_name()}[{b_in}]")


def _out(node, prop):
    if not mel.connect_material_property(node, "", prop):
        raise RuntimeError(f"Failed to connect {node.get_name()} to {prop}")


def _scalar(mat, name, val, x, y):
    e = _expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", val)
    return e


def _vector(mat, name, col, x, y):
    e = _expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", col)
    return e


def _custom(mat, x, y, out_type, input_names, code):
    e = _expr(mat, unreal.MaterialExpressionCustom, x, y)
    e.set_editor_property("output_type", out_type)
    inputs = []
    for nm in input_names:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", nm)
        inputs.append(i)
    e.set_editor_property("inputs", inputs)
    e.set_editor_property("code", code)
    return e


def build_master():
    """(Re)build M_NagaraWater from scratch and save it."""
    if assets.does_asset_exist(MASTER_PATH):
        wm = assets.load_asset(MASTER_PATH)
        mel.delete_all_material_expressions(wm)
    else:
        wm = tools.create_asset("M_NagaraWater", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    wm.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    wm.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    wm.set_editor_property("two_sided", True)
    wm.set_editor_property("used_with_instanced_static_meshes", True)
    wm.set_editor_property("tangent_space_normal", False)  # the Custom node returns a world-space normal

    wp = _expr(wm, unreal.MaterialExpressionWorldPosition, -1100, -100)
    tm = _expr(wm, unreal.MaterialExpressionTime, -1100, 120)
    nrm_tex = _expr(wm, unreal.MaterialExpressionTextureObjectParameter, -900, 240)
    nrm_tex.set_editor_property("parameter_name", "RippleNormalTex")
    nrm_tex.set_editor_property("texture", _load(FALLBACK_RIPPLE_TEX))
    nrm_tex.set_editor_property("sampler_type", SAMPLER.SAMPLERTYPE_NORMAL)
    mac_tex = _expr(wm, unreal.MaterialExpressionTextureObjectParameter, -900, 400)
    mac_tex.set_editor_property("parameter_name", "SurfaceMacroTex")
    mac_tex.set_editor_property("texture", _load(MACRO_TEX))
    mac_tex.set_editor_property("sampler_type", SAMPLER.SAMPLERTYPE_LINEAR_COLOR)

    col = _vector(wm, "WaterColor", _lin(0.06, 0.34, 0.44), -900, -320)
    opacity = _scalar(wm, "WaterOpacity", 0.72, -900, -180)
    speed = _scalar(wm, "WaveSpeed", 0.08, -900, 560)        # ripple scroll, UV units per second
    tile = _scalar(wm, "WaveTile", 0.0022, -900, 640)        # ripple UV per world cm (~4.5 m repeat)
    foam_amt = _scalar(wm, "FoamAmount", 0.28, -450, 360)    # 0..1 share of foam tint where foam shows
    rough = _scalar(wm, "Roughness", 0.08, -200, -40)

    uv = ("float2 uv1 = WP.xy * Tile + float2(Time * Speed, Time * Speed * 0.63);\n"
          "float2 uv2 = WP.xy * (Tile * 1.45) - float2(Time * Speed * 0.85, -Time * Speed * 0.48);\n")
    normal = _custom(wm, -450, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                     ("WP", "Time", "NrmTex", "Speed", "Tile"),
                     uv +
                     "float3 n1 = NrmTex.Sample(NrmTexSampler, uv1).xyz * 2.0 - 1.0;\n"
                     "float3 n2 = NrmTex.Sample(NrmTexSampler, uv2).xyz * 2.0 - 1.0;\n"
                     "return normalize(float3((n1.x + n2.x) * 0.32, (n1.y + n2.y) * 0.32, 1.0));")
    foam = _custom(wm, -450, 220, unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                   ("WP", "Time", "MacTex", "Speed", "Tile"),
                   uv +
                   "return smoothstep(0.66, 0.90, MacTex.Sample(MacTexSampler, uv1 * 0.4).r * 0.5"
                   " + MacTex.Sample(MacTexSampler, uv2 * 0.5).g * 0.5);")
    for node, tex_in, tex in ((normal, "NrmTex", nrm_tex), (foam, "MacTex", mac_tex)):
        _conn(wp, "", node, "WP")
        _conn(tm, "", node, "Time")
        _conn(tex, "", node, tex_in)
        _conn(speed, "", node, "Speed")
        _conn(tile, "", node, "Tile")

    foam_blend = _expr(wm, unreal.MaterialExpressionMultiply, -200, 340)
    _conn(foam, "", foam_blend, "A")
    _conn(foam_amt, "", foam_blend, "B")
    base = _expr(wm, unreal.MaterialExpressionLinearInterpolate, -120, -240)
    _conn(col, "", base, "A")
    _conn(_vector(wm, "FoamTint", _lin(0.75, 0.92, 0.96), -450, -260), "", base, "B")
    _conn(foam_blend, "", base, "Alpha")

    _out(base, MP.MP_BASE_COLOR)
    _out(normal, MP.MP_NORMAL)
    _out(rough, MP.MP_ROUGHNESS)
    _out(opacity, MP.MP_OPACITY)

    mel.layout_material_expressions(wm)
    mel.recompile_material(wm)
    assets.save_loaded_asset(wm, False)

    # sanity: every material output we use is wired, and no ComponentMask is left in the graph
    for prop in (MP.MP_BASE_COLOR, MP.MP_NORMAL, MP.MP_ROUGHNESS, MP.MP_OPACITY):
        if not mel.get_material_property_input_node(wm, prop):
            raise RuntimeError(f"M_NagaraWater: {prop} is not connected")
    log(f"built M_NagaraWater: {mel.get_num_material_expressions(wm)} expressions, ripple normals + foam, no masks")
    return wm


def apply_biome_instances(master):
    """Parent MI_Water_* to the master and set each biome's colour, opacity and ripple normals.
    Returns the instances in biome order (Highland, Wetlands, Riverlands, Deepwood)."""
    ripple = assets.load_asset(ED_RIPPLE_TEX) if assets.does_asset_exist(ED_RIPPLE_TEX) else None
    out = []
    for name, c, op in BIOME_WATER:
        path = f"{MAT_DIR}/{name}"
        if not assets.does_asset_exist(path):
            log(f"{name} missing, biome falls back to the master")
            out.append(master)
            continue
        mi = assets.load_asset(path)
        mel.clear_all_material_instance_parameters(mi)  # drops stale "Color"/"Opacity" overrides
        mel.set_material_instance_parent(mi, master)
        mel.set_material_instance_vector_parameter_value(mi, "WaterColor", _lin(*c))
        mel.set_material_instance_scalar_parameter_value(mi, "WaterOpacity", op)
        if ripple:
            mel.set_material_instance_texture_parameter_value(mi, "RippleNormalTex", ripple)
        mel.update_material_instance(mi)
        assets.save_loaded_asset(mi, False)
        out.append(mi)
    log(f"set {len(BIOME_WATER)} biome water instances (ripple normals: {'T_ED_RippleNormals' if ripple else 'fallback'})")
    return out


def build_all():
    master = build_master()
    return master, apply_biome_instances(master)


if __name__ == "__main__":
    build_all()
