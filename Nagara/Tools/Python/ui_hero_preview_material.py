"""NAGARA UI - M_UI_HeroPreview: turns the inventory's HDR film of the hero (NagaraHeroPreview.cpp) into a picture with soft edges.
Colour = the film tone-mapped; opacity = 1 - the film's alpha (a scene capture writes how empty a pixel is there), faded at the feet.
Run: UnrealEditor-Cmd Nagara.uproject -run=pythonscript -script=<this>"""
import unreal
PATH, NAME = "/Game/UI/Materials", "M_UI_HeroPreview"
A, L = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
if A.does_asset_exist(f"{PATH}/{NAME}"):
    A.delete_asset(f"{PATH}/{NAME}")
m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, PATH, unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)


def node(cls, x, y, **props):
    e = L.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def custom(code, out, pins, y):
    ins = []
    for p in pins:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", p)
        ins.append(i)
    return node(unreal.MaterialExpressionCustom, -350, y, code=code, output_type=out, inputs=ins)


tex = node(unreal.MaterialExpressionTextureSampleParameter2D, -700, 0, parameter_name="Tex",
           texture=A.load_asset("/Engine/EngineResources/Black"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
uv = node(unreal.MaterialExpressionTextureCoordinate, -700, 400)
exposure = node(unreal.MaterialExpressionScalarParameter, -700, 260, parameter_name="Exposure", default_value=1.0)
col = custom("float3 x = max(RGB, 0) * E; return saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14));",
             unreal.CustomMaterialOutputType.CMOT_FLOAT3, ["RGB", "E"], 0)
opa = custom("return saturate(1 - A) * smoothstep(1.0, 0.93, UV.y);", unreal.CustomMaterialOutputType.CMOT_FLOAT1, ["A", "UV"], 220)
for ok in (L.connect_material_expressions(tex, "RGB", col, "RGB"), L.connect_material_expressions(exposure, "", col, "E"),
           L.connect_material_expressions(tex, "A", opa, "A"), L.connect_material_expressions(uv, "", opa, "UV"),
           L.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
           L.connect_material_property(opa, "", unreal.MaterialProperty.MP_OPACITY)):
    if not ok:
        unreal.log_error(f"NAGARA: {NAME}: a node did not connect")
L.recompile_material(m)
A.save_loaded_asset(m)
unreal.log(f"NAGARA: built {PATH}/{NAME}")
