"""NAGARA - lively look pass step 2 (2026-12-10): in-place edit of M_NagaraGroundV2 and M_CardFoliage, no full rebuild.
Ground: a far "fern floor" tint (15-35 m, strongest under canopy) and a third, larger macro scale on colour and roughness past 25 m,
all driven by params that default to OFF (FarTintAmount 0, Macro3Strength 0) so other worlds do not change; MI_Ground_World1 turns them on.
Cards: fade window 25-38 m (FadeStart 2500, FadeLen 1300) as the new defaults of M_CardFoliage (cards_import.py defaults changed to match).
If part2_ground_material.py is ever re-run it rebuilds the master: run this script again afterwards. Idempotent.
Run: UnrealEditor-Cmd Nagara.uproject -run=pythonscript -script=<this> -unattended -AllowCommandletRendering -nosplash"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
MAT = "/Game/World/Materials"
G = "LivelyLook"


def log(s):
    unreal.log(f"NAGARA: {s}")


m = assets.load_asset(f"{MAT}/M_NagaraGroundV2")
names = list(mel.get_scalar_parameter_names(m))
if "FarTintAmount" in [str(n) for n in names]:
    log("ground already has FarTintAmount: skipping the master edit")
else:
    def node(cls, x=0, y=0):
        return mel.create_material_expression(m, cls, x, y)

    def sparam(name, val):
        n = node(unreal.MaterialExpressionScalarParameter)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", val)
        n.set_editor_property("group", G)
        return n

    amt, st, en = sparam("FarTintAmount", 0.0), sparam("FarTintStart", 1500.0), sparam("FarTintEnd", 3500.0)
    can, rgh = sparam("FarTintCanopy", 0.6), sparam("FarTintRoughness", 0.85)
    m3t, m3s = sparam("Macro3Tile", 52000.0), sparam("Macro3Strength", 0.0)
    tint = node(unreal.MaterialExpressionVectorParameter)
    tint.set_editor_property("parameter_name", "FarTintColour")
    tint.set_editor_property("default_value", unreal.LinearColor(0.10, 0.15, 0.025, 1.0))
    tint.set_editor_property("group", G)
    wp = node(unreal.MaterialExpressionWorldPosition)
    cam = node(unreal.MaterialExpressionCameraPositionWS)
    vc = node(unreal.MaterialExpressionVertexColor)
    tex = node(unreal.MaterialExpressionTextureSampleParameter2D)
    tex.set_editor_property("parameter_name", "MacroTex")
    tex.set_editor_property("texture", assets.load_asset("/Game/World/Fab/Textures/Ground/T_GroundMacro"))
    tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    tex.set_editor_property("group", G)
    uv = node(unreal.MaterialExpressionCustom)
    uv.set_editor_property("description", "Macro3UV")
    uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    uv.set_editor_property("code", "return P.xy / max(T, 1.0) + float2(0.31, 0.77);")

    def cin(*names_):
        out = []
        for n in names_:
            c = unreal.CustomInput()
            c.set_editor_property("input_name", n)
            out.append(c)
        return out
    uv.set_editor_property("inputs", cin("P", "T"))
    mel.connect_material_expressions(wp, "", uv, "P")
    mel.connect_material_expressions(m3t, "", uv, "T")
    mel.connect_material_expressions(uv, "", tex, "UVs")

    def wrap(prop, desc, code, extra):
        """Insert a Custom node between the current input of `prop` and the property. extra = [(input name, node, output)]"""
        old = mel.get_material_property_input_node(m, prop)
        oldout = mel.get_material_property_input_node_output_name(m, prop)
        c = node(unreal.MaterialExpressionCustom)
        c.set_editor_property("description", desc)
        c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3 if prop == MP.MP_BASE_COLOR else unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        c.set_editor_property("code", code)
        c.set_editor_property("inputs", cin("Base", *[e[0] for e in extra]))
        mel.connect_material_expressions(old, oldout, c, "Base")
        for nm, src, out in extra:
            mel.connect_material_expressions(src, out, c, nm)
        mel.connect_material_property(c, "", prop)

    common = ("float d = distance(P, C); float ramp = smoothstep(S, E, d); "
              "float w = saturate(Amt * ramp * (1.0 + Can * saturate(VA * 2.0))); "
              "float far25 = smoothstep(2500.0, 4500.0, d); float m3 = (M3.g - 0.5) * 2.0; ")
    ex = [("P", wp, ""), ("C", cam, ""), ("S", st, ""), ("E", en, ""), ("Amt", amt, ""), ("Can", can, ""), ("VA", vc, "A"),
          ("M3", tex, "RGB"), ("M3S", m3s, "")]
    wrap(MP.MP_BASE_COLOR, "FarTintColour", common + "float3 c = lerp(Base, Tint * lerp(0.85, 1.0, Base.g / max(Base.g + 0.05, 0.05)), w); "
         "return c * (1.0 + m3 * M3S * far25 * 0.35);", ex + [("Tint", tint, "")])
    wrap(MP.MP_ROUGHNESS, "FarTintRoughness", common + "float r = lerp(Base, Rg, w * 0.8); return saturate(r + m3 * M3S * far25 * 0.12);",
         ex + [("Rg", rgh, "")])
    mel.recompile_material(m)
    assets.save_loaded_asset(m, False)
    log("M_NagaraGroundV2: far tint and macro3 added (default off)")

mi = assets.load_asset(f"{MAT}/MI_Ground_World1")
for k, v in (("FarTintAmount", 0.7), ("FarTintStart", 1500.0), ("FarTintEnd", 3500.0), ("Macro3Strength", 1.0), ("FarTintRoughness", 0.85)):
    mel.set_material_instance_scalar_parameter_value(mi, k, v)
mel.set_material_instance_vector_parameter_value(mi, "FarTintColour", unreal.LinearColor(0.10, 0.15, 0.025, 1.0))
mel.update_material_instance(mi)
assets.save_loaded_asset(mi, False)
log("MI_Ground_World1: far tint on")

# the master's own defaults are not writable from Python (protected expressions): override on the two card instances
for name in ("MI_Card_Fern", "MI_Card_Grass"):
    cmi = assets.load_asset(f"/Game/World/Cards/{name}")
    mel.set_material_instance_scalar_parameter_value(cmi, "FadeStart", 2500.0)
    mel.set_material_instance_scalar_parameter_value(cmi, "FadeLen", 1300.0)
    mel.update_material_instance(cmi)
    assets.save_loaded_asset(cmi, False)
log("card instances: fade 25-38 m")
log("DONE")
