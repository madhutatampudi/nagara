"""Author a World 1 foliage master from the existing atlas graph."""
import unreal as ue

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
graph = ue.MaterialEditingLibrary
folder = "/Game/World/Materials"
path = f"{folder}/M_Master_Foliage_AAA"
source = "/Game/World/Cards/M_CardFoliage"
wind = assets.load_asset(f"{folder}/MPC_GlobalWind")
if wind is None or not assets.does_asset_exist(source):
    raise RuntimeError("Existing card master and MPC_GlobalWind must be available")
if assets.does_asset_exist(path):
    raise RuntimeError("M_Master_Foliage_AAA already exists; preserve editor-authored changes")
master = assets.duplicate_asset(source, path)
prop = ue.MaterialProperty


def node(kind):
    return graph.create_material_expression(master, kind)


def existing(output):
    return (graph.get_material_property_input_node(master, output),
            graph.get_material_property_input_node_output_name(master, output))


def wire(output, expression, pin):
    if not graph.connect_material_expressions(output[0], output[1], expression, pin):
        raise RuntimeError(f"Could not connect {pin}")


def custom(code, output_type, inputs, output):
    expression = node(ue.MaterialExpressionCustom)
    expression.set_editor_property("code", code)
    expression.set_editor_property("output_type", output_type)
    pins = []
    for key in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    expression.set_editor_property("inputs", pins)
    for key, value in inputs.items():
        wire(value, expression, key)
    if not graph.connect_material_property(expression, "", output):
        raise RuntimeError(f"Could not connect {output}")


def wind_input(name):
    expression = node(ue.MaterialExpressionCollectionParameter)
    expression.set_editor_property("collection", wind)
    expression.set_editor_property("parameter_name", name)
    return expression, ""


world = node(ue.MaterialExpressionWorldPosition), ""
random = node(ue.MaterialExpressionPerInstanceRandom), ""
clock = node(ue.MaterialExpressionTime), ""
local = node(ue.MaterialExpressionTransformPosition)
local.set_editor_property("transform_source_type", ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
local.set_editor_property("transform_type", ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE)
wire(world, local, "Input")
height = local, ""
color = existing(prop.MP_BASE_COLOR)
roughness = existing(prop.MP_ROUGHNESS)
custom("float n=0.5+0.5*sin(dot(World.xy,float2(0.0019,0.0027)));"
       "return Color.rgb*lerp(float3(0.82,0.94,0.84),float3(1.12,1.04,0.82),saturate(n*0.55+Random*0.45));",
       ue.CustomMaterialOutputType.CMOT_FLOAT3, {"World":world,"Color":color,"Random":random}, prop.MP_BASE_COLOR)
custom("return clamp(Roughness+(Random-0.5)*0.10+0.06*sin(dot(World.xy,float2(0.0019,0.0027))),0.45,0.85);",
       ue.CustomMaterialOutputType.CMOT_FLOAT1, {"World":world,"Roughness":roughness,"Random":random}, prop.MP_ROUGHNESS)
custom("float2 q=(World.xy-Direction.xy*Seconds*180.0)*0.002;"
       "float wave=saturate(0.5+0.28*sin(q.x+q.y)+0.20*sin(q.x*0.7-q.y*1.2));"
       "float tip=saturate(Local.z/65.0);"
       "float gust=saturate(Strength+Gust*wave*(0.5+0.5*sin(Seconds*6.2831853*Frequency)));"
       "return float3(Direction.xy*gust*tip*tip*11,0);",
       ue.CustomMaterialOutputType.CMOT_FLOAT3,
       {"World":world,"Local":height,"Seconds":clock,"Direction":wind_input("WindDirection"),
        "Strength":wind_input("WindStrength"),"Frequency":wind_input("GustFrequency"),"Gust":wind_input("GustStrength")},
       prop.MP_WORLD_POSITION_OFFSET)
graph.layout_material_expressions(master)
graph.recompile_material(master)
if not assets.save_loaded_asset(master, False):
    raise RuntimeError("Could not save foliage master")
for plant in ("Fern", "Grass"):
    imported = f"/Game/World/Cards/MI_Card_{plant}"
    variant = f"{folder}/MI_AAA_Card_{plant}"
    if not assets.does_asset_exist(variant):
        instance = assets.duplicate_asset(imported, variant)
        if instance is None:
            raise RuntimeError(f"Could not create {variant}")
        graph.set_material_instance_parent(instance, master)
        if not assets.save_loaded_asset(instance, False):
            raise RuntimeError(f"Could not save {variant}")
ue.log("NAGARA: authored M_Master_Foliage_AAA")
