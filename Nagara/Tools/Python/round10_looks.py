"""NAGARA round 10: water tone-down and wet shoreline for world 1 (MI params only). Run headless: run_game.ps1 -Script round10_looks.py"""
import unreal
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mel = unreal.MaterialEditingLibrary
def log(m): unreal.log("NAGARA: " + str(m))
def lin(r, g, b): return unreal.LinearColor(r, g, b, 1.0)

# waterfall foam ring and chute: white foam read as a bright blob; deeper water colour, grey-teal foam, no glow
for name, foam, water in (("MI_Nagara_WaterfallFoam", (0.46, 0.60, 0.62), (0.03, 0.17, 0.21)), ("MI_Nagara_WaterfallChute", (0.52, 0.66, 0.68), (0.04, 0.20, 0.24))):
    mi = assets.load_asset(f"/Game/World/Fab/Materials/{name}")
    mel.set_material_instance_vector_parameter_value(mi, "FoamColor", lin(*foam))
    mel.set_material_instance_vector_parameter_value(mi, "WaterColor", lin(*water))
    mel.set_material_instance_scalar_parameter_value(mi, "FoamEmissive", 0.02)
    mel.update_material_instance(mi); assets.save_loaded_asset(mi, False); log("toned " + name)
# river water: less foam share, darker foam tint
for name in ("MI_Water_Highland",):   # round 10b: world 1 only (world 2-4 keep their foam)
    p = f"/Game/World/Materials/{name}"
    if assets.does_asset_exist(p):
        mi = assets.load_asset(p)
        mel.set_material_instance_scalar_parameter_value(mi, "FoamAmount", 0.10)
        mel.set_material_instance_vector_parameter_value(mi, "FoamTint", lin(0.40, 0.55, 0.58))
        mel.update_material_instance(mi); assets.save_loaded_asset(mi, False); log("toned " + name)
# wet shoreline band of the world 1 ground: darker and glossier (roughness about 0.15)
g = assets.load_asset("/Game/World/Materials/MI_Ground_World1")
mel.set_material_instance_scalar_parameter_value(g, "W_Roughness", 0.15)
mel.set_material_instance_scalar_parameter_value(g, "W_SheenStrength", 1.0)
mel.set_material_instance_scalar_parameter_value(g, "W_Darken", 0.5)
mel.update_material_instance(g); assets.save_loaded_asset(g, False); log("wet band set on MI_Ground_World1")

# round 10b: the plunge-pool foam ring still read pale white-cyan: much darker foam and water, a little reflection stays (roughness)
for name, foam, water in (("MI_Nagara_WaterfallFoam", (0.11, 0.20, 0.22), (0.01, 0.07, 0.09)), ("MI_Nagara_WaterfallChute", (0.20, 0.30, 0.32), (0.015, 0.09, 0.11))):
    mi = assets.load_asset(f"/Game/World/Fab/Materials/{name}")
    mel.set_material_instance_vector_parameter_value(mi, "FoamColor", lin(*foam))
    mel.set_material_instance_vector_parameter_value(mi, "WaterColor", lin(*water))
    mel.set_material_instance_scalar_parameter_value(mi, "FoamEmissive", 0.0)
    mel.update_material_instance(mi); assets.save_loaded_asset(mi, False); log("darkened " + name)

# round 10b: world 1 river water darker (more opaque, deeper colour), still a little reflection
mi = assets.load_asset("/Game/World/Materials/MI_Water_Highland")
mel.set_material_instance_vector_parameter_value(mi, "WaterColor", lin(0.015, 0.075, 0.075))
mel.set_material_instance_scalar_parameter_value(mi, "WaterOpacity", 0.7)
mel.update_material_instance(mi); assets.save_loaded_asset(mi, False); log("darkened MI_Water_Highland")
