"""Create the shared World 1 wind collection without replacing existing parameters."""
import unreal


def parameter(struct, name, value):
    result = struct()
    result.set_editor_property("parameter_name", name)
    result.set_editor_property("default_value", value)
    return result


folder = "/Game/World/Materials"
name = "MPC_GlobalWind"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
collection = assets.load_asset(f"{folder}/{name}") if assets.does_asset_exist(f"{folder}/{name}") else None
if collection is None:
    collection = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()
    )
if collection is None:
    raise RuntimeError("Could not create MPC_GlobalWind")

for property_name, struct, defaults in (
    ("scalar_parameters", unreal.CollectionScalarParameter,
     {"WindStrength": 0.35, "GustFrequency": 0.18, "GustStrength": 0.45}),
    ("vector_parameters", unreal.CollectionVectorParameter,
     {"WindDirection": unreal.LinearColor(0.8, 0.6, 0.0, 0.0)}),
):
    existing = list(collection.get_editor_property(property_name))
    names = {str(item.get_editor_property("parameter_name")) for item in existing}
    missing = [parameter(struct, key, value) for key, value in defaults.items() if key not in names]
    if missing:
        collection.set_editor_property(property_name, existing + missing)
if not assets.save_loaded_asset(collection, False):
    raise RuntimeError("Could not save MPC_GlobalWind")
unreal.log("NAGARA: verified MPC_GlobalWind parameter names and saved collection")
