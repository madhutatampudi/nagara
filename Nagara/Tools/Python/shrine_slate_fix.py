"""NAGARA - lively look 5b: only MI_Shrine_Stone (slate, not brown). Same values as poi_import.shrine_materials."""
import unreal
a = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mel = unreal.MaterialEditingLibrary
mi = None
for p in ("/Game/World/POI/Materials/MI_Shrine_Stone",):
    mi = a.load_asset(p) or mi
if mi is None:
    for p in a.list_assets("/Game", recursive=True, include_folder=False):
        if p.split(".")[0].endswith("/MI_Shrine_Stone"):
            mi = a.load_asset(p.split(".")[0])
for k, v in (("Desaturation", 1.0), ("Brightness", 0.5), ("BaseMoss", 0.25)):
    mel.set_material_instance_scalar_parameter_value(mi, k, v)
mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(0.40, 0.46, 0.56, 1))
mel.set_material_instance_vector_parameter_value(mi, "DirtTint", unreal.LinearColor(0.45, 0.47, 0.50, 1))
mel.update_material_instance(mi)
a.save_loaded_asset(mi, False)
unreal.log("NAGARA: shrine stone slate applied to " + mi.get_path_name())
