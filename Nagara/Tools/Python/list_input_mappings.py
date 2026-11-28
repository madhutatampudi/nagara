"""NAGARA - print every key mapping in every Input Mapping Context under /Game (to find key clashes).
Run: Tools/run_game.ps1 -Script list_input_mappings.py"""
import unreal
reg = unreal.AssetRegistryHelpers.get_asset_registry()
assets = reg.get_assets_by_class(unreal.TopLevelAssetPath("/Script/EnhancedInput", "InputMappingContext"), True)
for a in assets:
    imc = a.get_asset()
    try:
        mappings = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
    except Exception:
        try:
            mappings = imc.get_editor_property("mappings")
        except Exception as e:
            unreal.log(f"NAGARA_IMC {a.package_name}: cannot read mappings ({e})")
            continue
    for m in mappings:
        action = m.get_editor_property("action")
        key = m.get_editor_property("key")
        unreal.log(f"NAGARA_IMC {a.package_name} | {action.get_name() if action else None} | {key.get_editor_property('key_name')}")
