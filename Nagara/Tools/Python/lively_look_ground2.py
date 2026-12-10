"""NAGARA - lively look pass step 2b (2026-12-10, lead review): the far tint read as a flat bright lime lawn in sun.
Rewrites the code of the two wrapper Custom nodes that lively_look_ground.py inserted (found through the BaseColor / Roughness inputs):
the tint now goes mostly where canopy shade is (FarTintCanopy = how much is KEPT in open sun, 0.2), is broken into patches by Macro3,
and its colour is the ferns' shaded colour. Run after lively_look_ground.py. Idempotent."""
import unreal
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
m = assets.load_asset("/Game/World/Materials/M_NagaraGroundV2")
common = ("float d = distance(P, C); float ramp = smoothstep(S, E, d); float shade = saturate(VA * 2.0); "
          "float far25 = smoothstep(2500.0, 4500.0, d); float m3 = (M3.g - 0.5) * 2.0; "
          "float patch = lerp(1.0, smoothstep(-0.5, 0.35, m3), saturate(M3S)); "
          "float w = saturate(Amt * ramp * lerp(Can, 1.0, shade) * patch); ")
base = mel.get_material_property_input_node(m, MP.MP_BASE_COLOR)
rough = mel.get_material_property_input_node(m, MP.MP_ROUGHNESS)
assert base.get_editor_property("description") == "FarTintColour" and rough.get_editor_property("description") == "FarTintRoughness"
base.set_editor_property("code", common + "float3 c = lerp(Base, Tint, w); return c * (1.0 + m3 * M3S * far25 * 0.25);")
rough.set_editor_property("code", common + "float r = lerp(Base, Rg, w * 0.8); return saturate(r + m3 * M3S * far25 * 0.12);")
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
mi = assets.load_asset("/Game/World/Materials/MI_Ground_World1")
mel.set_material_instance_scalar_parameter_value(mi, "FarTintAmount", 0.8)
mel.set_material_instance_scalar_parameter_value(mi, "FarTintCanopy", 0.2)
mel.set_material_instance_vector_parameter_value(mi, "FarTintColour", unreal.LinearColor(0.055, 0.08, 0.03, 1.0))
mel.update_material_instance(mi)
assets.save_loaded_asset(mi, False)
unreal.log("NAGARA: far tint v2 applied")
