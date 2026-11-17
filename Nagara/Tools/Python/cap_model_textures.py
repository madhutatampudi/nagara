"""Cap the scanned model textures (trees, roots, rocks, plants) at 2K drawn size on the dev laptop.

Why (C30, 2026-11-16): the game ran 30-87 MB over the 3.1 GB video memory budget Windows gives it on the RTX 3050 Ti.
`rhi.DumpResourceMemory` showed the scanned tree textures drawn at full 4K (21 MB per normal map), while only the
ground textures carried the 2K cap. The 4K source stays in each asset; only MaxTextureSize is set, as for the ground
(part2_ground_import.py). A stronger PC raises it by re-running with NAGARA_MODEL_MAX=0 (no cap) or another size.

Run headless:
  run_game.ps1 -Script cap_model_textures.py
"""
import os
import unreal

ROOT = "/Game/World/Models"
CAP = int(os.environ.get("NAGARA_MODEL_MAX", "2048"))

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
found = registry.get_assets_by_path(ROOT, recursive=True)

changed = kept = 0
for data in found:
    if str(data.asset_class_path.asset_name) != "Texture2D":
        continue
    tex = assets.load_asset(str(data.package_name))
    if not tex:
        continue
    biggest = max(tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
    want = CAP if (CAP and biggest > CAP) else 0
    if tex.get_editor_property("max_texture_size") != want:
        tex.set_editor_property("max_texture_size", want)
        assets.save_loaded_asset(tex, False)
        changed += 1
    else:
        kept += 1
unreal.log(f"NAGARA: model textures under {ROOT}: cap {CAP or 'none'} set on {changed}, already right on {kept}")
unreal.log("NAGARA: DONE")
