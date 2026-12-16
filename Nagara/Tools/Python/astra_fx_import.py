"""NAGARA - imports the Astra effect art (our own: Tools/UIArt/src/fx_art.py, Tools/Blender/build_astra_fx.py) into
/Game/Combat/FX and builds its materials. C++ loads them by path (NagaraAstraEffect.cpp), so an existing material is
rooted and cannot be rebuilt: delete Content/Combat/FX/M_FX_*.uasset before running the "mat" stage. Textures and meshes re-import in place.
Run with -AllowCommandletRendering. NAGARA_FX=tex,mesh,mat picks stages.
  M_FX_Ink       translucent, drawn look: dark outline, coloured body, pale core. Custom data 0 (life 1 -> 0) ERODES the shape.
  M_FX_InkDecal  the same on the ground (a decal follows slopes); "Life" is a parameter
  M_FX_Paint     an upright painted layer (T_FX_P_*, cut by paint_art.py): ripples, appears from the top or foot, burns away ("paint" stage)
  M_FX_PaintMorph  a painted layer on a bending sheet (SM_FX_M_*, paint_morph.py): stage A turns into picture B, swings, ends ("morph" stage)
  M_FX_Obsidian  opaque crystal: near-black facets with light inside, burns away at the end of its life"""
import os
import unreal
ROOT = "D:/AI/Game/Nagara/Tools/UIArt/FX"; FBX = "D:/AI/Game/Downloads/Blender/FX"; DST = "/Game/Combat/FX"
A = unreal.EditorAssetLibrary; T = unreal.AssetToolsHelpers.get_asset_tools(); L = unreal.MaterialEditingLibrary; MP = unreal.MaterialProperty
STAGE = os.environ.get("NAGARA_FX", "tex,mesh,mat"); ONLY = [n for n in os.environ.get("NAGARA_FX_ONLY", "").split(",") if n]   # ONLY: names to bring in, the rest stay as they are


def run(tasks): T.import_asset_tasks(tasks)


def task(path, name, options=None):
    t = unreal.AssetImportTask(); t.filename = path; t.destination_path = DST; t.destination_name = name; t.automated = t.replace_existing = t.save = True
    if options: t.options = options
    return t


if "tex" in STAGE:
    names = sorted(f[:-4] for f in os.listdir(ROOT) if f.endswith(".png") and (not ONLY or f[:-4] in ONLY)); run([task(f"{ROOT}/{n}.png", n) for n in names])
    for n in names:
        x = A.load_asset(f"{DST}/{n}"); x.set_editor_property("srgb", n.startswith("T_FX_P_")); x.set_editor_property("never_stream", True);   # a cast is over before a streamed picture has sharpened
        x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        if n not in ("T_FX_Streak", "T_FX_Bolt", "T_FX_Splash"):
            x.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP); x.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        A.save_loaded_asset(x); unreal.log(f"NAGARA_FX texture {n}")

if "mesh" in STAGE:
    for f in sorted(os.listdir(FBX)):
        if not f.endswith(".fbx") or (ONLY and f[:-4] not in ONLY): continue
        o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = o.import_textures = o.import_animations = False
        d = o.static_mesh_import_data; d.combine_meshes = True; d.auto_generate_collision = False; d.build_nanite = False; d.generate_lightmap_u_vs = False
        run([task(f"{FBX}/{f}", f[:-4], o)]); m = A.load_asset(f"{DST}/{f[:-4]}"); b = m.get_bounding_box()
        unreal.log(f"NAGARA_FX mesh {f[:-4]} min {b.min} max {b.max}")


class G:
    def __init__(s, name):
        p = f"{DST}/{name}"; s.y = 0
        if A.does_asset_exist(p): raise RuntimeError(f"delete {p} first (see the top of this file)")
        s.m = T.create_asset(name, DST, unreal.Material, unreal.MaterialFactoryNew())
    def n(s, c, **k):
        s.y += 120; e = L.create_material_expression(s.m, getattr(unreal, "MaterialExpression" + c), -900, s.y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def sc(s, name, v): return s.n("ScalarParameter", parameter_name=name, default_value=v)
    def vec(s, name, c): return s.n("VectorParameter", parameter_name=name, default_value=unreal.LinearColor(*c))
    def custom(s, code, inputs, kind="CMOT_FLOAT4"):
        e = s.n("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, kind)); pins = []
        for k in inputs: i = unreal.CustomInput(); i.set_editor_property("input_name", k); pins.append(i)
        e.set_editor_property("inputs", pins)
        for k, (src, out) in inputs.items():
            if not L.connect_material_expressions(src, out, e, k): raise RuntimeError(f"pin {k} in {s.m.get_name()}")
        return e
    def mask(s, e, ch):
        k = s.n("ComponentMask", r="r" in ch, g="g" in ch, b="b" in ch, a="a" in ch); L.connect_material_expressions(e, "", k, ""); return k
    def light(s, rgb):                                           # the same brightness on screen in every map, whatever its exposure
        inv = s.n("EyeAdaptationInverse"); m = s.n("Multiply")
        L.connect_material_expressions(rgb, "", m, "A"); L.connect_material_expressions(inv, "", m, "B"); L.connect_material_property(m, "", MP.MP_EMISSIVE_COLOR)
    def done(s): L.recompile_material(s.m); A.save_loaded_asset(s.m); unreal.log(f"NAGARA_FX material {s.m.get_name()}")


# rgb = light, a = opacity. B of the texture says what burns away first; the burning edge glows
INK = """
float life = saturate(Life * Fade);
float left = life * 1.25 - Tex.b;
float keep = saturate(left * 5.0);
float body = smoothstep(0.30, 0.62, Tex.r);
float burn = saturate(1.0 - abs(left - 0.08) * 9.0) * step(life, 0.96) * saturate(Tex.r * 2.0);
float3 rgb = lerp(Color.rgb * Ink, Color.rgb * Glow, body) + lerp(Color.rgb, float3(1, 1, 1), 0.55) * Glow * Core * Tex.g + Color.rgb * Glow * 1.6 * burn;
return float4(rgb, saturate(Tex.r * 1.5) * keep * Opacity);"""


def ink(name, decal):
    g = G(name); m = g.m
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    if decal: m.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    if not decal:
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("two_sided", True); m.set_editor_property("used_with_instanced_static_meshes", True)
    uv = g.n("TextureCoordinate"); tm = g.n("Time"); one = g.n("Constant", r=1.0)
    life = one if decal else g.n("PerInstanceCustomData", data_index=0, const_default_value=1.0); rnd = g.n("Constant", r=0.0) if decal else g.n("PerInstanceCustomData", data_index=1, const_default_value=0.0)
    st = g.custom("return float2(UV.x * TileU + T * PanU + Rnd * step(0.001, TileU - 1.0), UV.y);", {"UV": (uv, ""), "TileU": (g.sc("TileU", 1.0), ""), "PanU": (g.sc("PanU", 0.0), ""), "T": (tm, ""), "Rnd": (rnd, "")}, "CMOT_FLOAT2")
    tex = g.n("TextureSampleParameter2D", parameter_name="Tex", texture=A.load_asset(f"{DST}/T_FX_Streak"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); L.connect_material_expressions(st, "", tex, "UVs")
    out = g.custom(INK, {"Tex": (tex, "RGB"), "Life": (life, ""), "Fade": (g.sc("Life", 1.0), ""), "Color": (g.vec("Color", (0.04, 1, 0.38, 1)), ""), "Glow": (g.sc("Glow", 4.0), ""), "Core": (g.sc("Core", 1.0), ""), "Ink": (g.sc("Ink", 0.03), ""), "Opacity": (g.sc("Opacity", 1.0), "")})
    g.light(g.mask(out, "rgb")); L.connect_material_property(g.mask(out, "a"), "", MP.MP_OPACITY)
    if decal: L.connect_material_property(g.n("Constant3Vector", constant=unreal.LinearColor(0.01, 0.012, 0.011, 1)), "", MP.MP_BASE_COLOR)
    g.done()


PAINT = """
float gone = Reveal > 0 ? UV.y : 1.0 - UV.y;
float left = saturate(Life) * 1.35 - lerp(N.b, gone * 0.8 + N.b * 0.3, abs(Reveal));
float keep = saturate(left * 5.0); float burn = saturate(1.0 - abs(left - 0.1) * 8.0) * step(Life, 0.98);
return float4(Tex.rgb * Glow * (1.0 + 1.5 * burn), Tex.a * keep * Opacity);"""
if "paint" in STAGE:
    g = G("M_FX_Paint"); m = g.m; m.set_editor_property("use_translucency_vertex_fog", False);   # the valley mist would wash the picture out
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("two_sided", True)
    uv = g.n("TextureCoordinate"); tm = g.n("Time")
    st = g.custom("""float up = 0.25 + 0.75 * (1.0 - UV.y); float2 w = float2(sin(UV.y * 9.0 + T * 4.3 + Seed) + 0.6 * sin(UV.y * 23.0 - T * 6.1 + UV.x * 7.0), 0.8 * cos(UV.x * 11.0 + T * 3.7 + Seed));
return saturate(UV + w * Wobble * up);""", {"UV": (uv, ""), "T": (tm, ""), "Wobble": (g.sc("Wobble", 0.008), ""), "Seed": (g.sc("Seed", 0.0), "")}, "CMOT_FLOAT2")
    tex = g.n("TextureSampleParameter2D", parameter_name="Tex", texture=A.load_asset(f"{DST}/T_FX_P_Wave")); L.connect_material_expressions(st, "", tex, "UVs")
    noise = g.n("TextureSampleParameter2D", parameter_name="Noise", texture=A.load_asset(f"{DST}/T_FX_Puff"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); L.connect_material_expressions(uv, "", noise, "UVs")
    out = g.custom(PAINT, {"Tex": (tex, "RGBA"), "N": (noise, "RGB"), "UV": (uv, ""), "Life": (g.sc("Life", 1.0), ""), "Glow": (g.sc("Glow", 1.0), ""), "Opacity": (g.sc("Opacity", 1.0), ""), "Reveal": (g.sc("Reveal", 0.0), "")})
    g.light(g.mask(out, "rgb")); L.connect_material_property(g.mask(out, "a"), "", MP.MP_OPACITY); g.done()

MORPH = """
float3 fl = Texture2DSample(Flow, FlowSampler, UV).rgb; float2 f = (fl.rg * 2 - 1) * fl.b * FlowAmt;
float p0 = frac(T * FlowSpeed + Seed), p1 = frac(p0 + 0.5), k = abs(p0 * 2 - 1);
#define PIC(X, U, P) float4(Texture2DSample(X, X##Sampler, U - f * P)) * all(U > 0.001) * all(U < 0.999)
float4 b0 = PIC(TexB, UV, p0), b1 = PIC(TexB, UV, p1), a0 = PIC(TexA, UA, p0), a1 = PIC(TexA, UA, p1);
#undef PIC
b0.rgb *= b0.a; b1.rgb *= b1.a; a0.rgb *= a0.a; a1.rgb *= a1.a;
float4 c = lerp(lerp(a0, a1, k), lerp(b0, b1, k), smoothstep(0.2, 0.8, Morph));
float gone = Reveal > 0 ? UV.y : 1.0 - UV.y; float n = Texture2DSample(Noise, NoiseSampler, UV).b;
float left = saturate(Life) * 1.35 - lerp(n, gone * 0.8 + n * 0.3, abs(Reveal));
float keep = saturate(left * 5.0); float burn = saturate(1.0 - abs(left - 0.1) * 8.0) * step(Life, 0.98);
return float4(c.rgb / max(c.a, 0.02) * Glow * (1.0 + burn), c.a * keep * Opacity);"""
if "morph" in STAGE:
    g = G("M_FX_PaintMorph"); m = g.m; m.set_editor_property("use_translucency_vertex_fog", False)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("two_sided", True)
    uv = [g.n("TextureCoordinate", coordinate_index=i) for i in range(6)]; mo = g.sc("Morph", 1.0)
    obj = lambda name, t, kind: g.n("TextureObjectParameter", parameter_name=name, texture=A.load_asset(f"{DST}/{t}"), sampler_type=getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + kind))
    out = g.custom(MORPH, {"UV": (uv[0], ""), "UA": (uv[1], ""), "TexA": (obj("TexA", "T_FX_P_Curl", "COLOR"), ""), "TexB": (obj("Tex", "T_FX_P_Wave", "COLOR"), ""), "Flow": (obj("Flow", "T_FX_F_Wave", "LINEAR_COLOR"), ""), "Noise": (obj("Noise", "T_FX_Puff", "LINEAR_COLOR"), ""),
        "T": (g.n("Time"), ""), "Morph": (mo, ""), "FlowAmt": (g.sc("FlowAmt", 0.05), ""), "FlowSpeed": (g.sc("FlowSpeed", 1.3), ""), "Seed": (g.sc("Seed", 0.0), ""), "Life": (g.sc("Life", 1.0), ""), "Reveal": (g.sc("Reveal", 0.0), ""), "Glow": (g.sc("Glow", 2.0), ""), "Opacity": (g.sc("Opacity", 1.0), "")})
    g.light(g.mask(out, "rgb")); L.connect_material_property(g.mask(out, "a"), "", MP.MP_OPACITY)
    go = g.custom("return float3(((PA - PB) * (1 - Morph) + (PC - PB) * C + (PD - PB) * D + (PE - PB) * E) * 100, 0);", {"PB": (uv[0], ""), "PA": (uv[2], ""), "PC": (uv[3], ""), "PD": (uv[4], ""), "PE": (uv[5], ""), "Morph": (mo, ""), "C": (g.sc("SwingC", 0.0), ""), "D": (g.sc("SwingD", 0.0), ""), "E": (g.sc("End", 0.0), "")}, "CMOT_FLOAT3")
    tr = g.n("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); L.connect_material_expressions(go, "", tr, ""); L.connect_material_property(tr, "", MP.MP_WORLD_POSITION_OFFSET); g.done()

if "mat" in STAGE:
    ink("M_FX_Ink", False); ink("M_FX_InkDecal", True)
    g = G("M_FX_Obsidian"); m = g.m; m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED); m.set_editor_property("used_with_instanced_static_meshes", True); m.set_editor_property("two_sided", True)
    life = g.n("PerInstanceCustomData", data_index=0, const_default_value=1.0); fr = g.n("Fresnel", exponent=4.5, base_reflect_fraction=0.0); uv = g.n("TextureCoordinate")
    tex = g.n("TextureSampleParameter2D", parameter_name="Tex", texture=A.load_asset(f"{DST}/T_FX_Puff"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    L.connect_material_expressions(uv, "", tex, "UVs")
    f = g.sc("Life", 1.0)
    e = g.custom("""float life = saturate(Life * Fade); float left = life * 1.6 - Tex.b; float burn = saturate(1.0 - abs(left - 0.06) * 10.0);
float root = saturate(UV.y * 1.5 - 0.5);
return float4(Color.rgb * Glow * (Fr * 0.22 + root * root * root * 1.1 + burn * 0.9), saturate(left * 20.0));""",
        {"Tex": (tex, "RGB"), "Life": (life, ""), "Fade": (f, ""), "Fr": (fr, ""), "UV": (uv, ""), "Color": (g.vec("Color", (0.04, 1, 0.38, 1)), ""), "Glow": (g.sc("Glow", 4.0), "")})
    g.light(g.mask(e, "rgb")); L.connect_material_property(g.mask(e, "a"), "", MP.MP_OPACITY_MASK)
    L.connect_material_property(g.n("Constant3Vector", constant=unreal.LinearColor(0.012, 0.016, 0.015, 1)), "", MP.MP_BASE_COLOR)
    L.connect_material_property(g.n("Constant", r=0.22), "", MP.MP_ROUGHNESS); L.connect_material_property(g.n("Constant", r=0.7), "", MP.MP_SPECULAR); g.done()
unreal.log("NAGARA_FX done")
