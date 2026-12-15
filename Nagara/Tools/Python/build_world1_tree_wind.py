"""Build World 1 wind variants while preserving the shared hornbeam materials."""

import unreal as ue

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
graph = ue.MaterialEditingLibrary
folder = "/Game/World/Materials"
wind = assets.load_asset(f"{folder}/MPC_GlobalWind")
if wind is None:
    raise RuntimeError("MPC_GlobalWind is required")


def make_master(source, name, foliage):
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    material = assets.duplicate_asset(source, path)
    if material is None:
        raise RuntimeError(f"Could not clone {source}")
    material.set_editor_property("max_world_position_offset_displacement", 60.0)

    def node(kind):
        return graph.create_material_expression(material, kind)

    def wire(output, target, pin):
        if not graph.connect_material_expressions(output, "", target, pin):
            raise RuntimeError(f"Could not connect {pin} on {name}")

    position = node(ue.MaterialExpressionWorldPosition)
    position.set_editor_property("world_position_shader_offset", ue.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    zero = node(ue.MaterialExpressionConstant3Vector)
    origin = node(ue.MaterialExpressionTransformPosition)
    origin.set_editor_property("transform_source_type", ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE)
    origin.set_editor_property("transform_type", ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    wire(zero, origin, "Input")
    inputs = {"P": position, "Root": origin, "Seconds": node(ue.MaterialExpressionTime)}
    for parameter in ("WindDirection", "WindStrength", "GustFrequency", "GustStrength"):
        expression = node(ue.MaterialExpressionCollectionParameter)
        expression.set_editor_property("collection", wind)
        expression.set_editor_property("parameter_name", parameter)
        inputs[parameter] = expression

    # Trunk and branches share the same displacement in both materials, so their silhouettes stay joined.
    wpo = node(ue.MaterialExpressionCustom)
    wpo.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for parameter in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", parameter)
        pins.append(pin)
    wpo.set_editor_property("inputs", pins)
    wpo.set_editor_property("code", """
float2 direction = WindDirection.xy;
float3 offset = P.xyz - Root.xyz;
float height = saturate(offset.z / 1050.0);
float trunk = height * height;
float branch = smoothstep(250.0, 850.0, offset.z) * saturate(length(offset.xy) / 330.0);
float phase = dot(Root.xy, direction) * 0.0014 - Seconds * GustFrequency * 6.2831853;
float gust = WindStrength + GustStrength * (0.5 + 0.5 * sin(phase));
float bend = gust * (trunk * (14.0 + 10.0 * sin(phase)) + branch * (7.0 + 9.0 * sin(phase - 0.85)));
""" + ("""
bend += gust * branch * (3.8 * sin(Seconds * 8.5 + dot(offset.xy, float2(0.014, 0.017))));
""" if foliage else "") + """
return float3(direction * bend, -0.10 * bend * trunk);
""")
    for parameter, expression in inputs.items():
        wire(expression, wpo, parameter)
    if not graph.connect_material_property(wpo, "", ue.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        raise RuntimeError(f"Could not connect WPO on {name}")
    graph.layout_material_expressions(material)
    graph.recompile_material(material)
    if not assets.save_loaded_asset(material, False):
        raise RuntimeError(f"Could not save {name}")
    return material


masters = {}
for source in assets.list_assets("/Game/ElectricDreams/Materials", recursive=False):
    if not source.rsplit(".", 1)[-1].startswith("MI_ED_MI_EuropeanHornbeam"):
        continue
    original = assets.load_asset(source)
    parent = original.get_editor_property("parent")
    parent_path = parent.get_path_name()
    foliage = parent.get_name() == "M_FabFoliage"
    if parent_path not in masters:
        masters[parent_path] = make_master(
            parent_path, "M_World1TreeLeavesWind" if foliage else "M_World1TreeBarkWind", foliage
        )
    name = f"MI_World1Wind_{original.get_name()}"
    target = f"{folder}/{name}"
    if assets.does_asset_exist(target):
        continue
    instance = assets.duplicate_asset(source, target)
    if instance is None:
        raise RuntimeError(f"Could not clone {source}")
    graph.set_material_instance_parent(instance, masters[parent_path])
    graph.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError(f"Could not save {name}")
    ue.log(f"NAGARA_TREE_WIND saved {name}")
if not masters:
    raise RuntimeError("No hornbeam materials matched")

for name, flags in (
    ("M_BossFlame", ("used_with_instanced_static_meshes",)),
    ("M_BossFungusGlow", ("used_with_instanced_static_meshes", "used_with_nanite")),
):
    material = assets.load_asset(f"/Game/World/City/BossHall/{name}")
    if material is None:
        raise RuntimeError(f"Missing temple material {name}")
    changed = False
    for flag in flags:
        if not material.get_editor_property(flag):
            material.set_editor_property(flag, True)
            changed = True
    if changed:
        graph.recompile_material(material)
        if not assets.save_loaded_asset(material, False):
            raise RuntimeError(f"Could not save temple material {name}")
    ue.log(f"NAGARA_TEMPLE validated material usage for {name}")
