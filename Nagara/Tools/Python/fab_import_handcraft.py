"""Import Nagara handcrafted Blender environment FBXs into UE5 (100% Fab/Build materials, zero PH).

Imports D:/AI/Game/Downloads/Fab/_prepared/Models/Handcraft/*.fbx into:
  /Game/World/Handcraft/Meshes/SM_Nagara_*

Assigns Fab rock/moss and Build dark-basalt/gold material instances by slot name,
enables Nanite on rock/cave/walkway meshes, sets ComplexAsSimple collision on
concave caves/cliffs/steps so cave tunnels never get plugged by convex hulls,
and verifies zero /Game/World/Textures/ (Poly Haven) dependencies.
"""
import glob
import os
import unreal


FBX_DIR = r"D:/AI/Game/Downloads/Fab/_prepared/Models/Handcraft"
DST_DIR = "/Game/World/Handcraft/Meshes"

SLOT_MATERIALS = {
    "Rock": "/Game/World/Fab/Materials/MI_Fab_Cliff_Granite",
    "MossCap": "/Game/World/Materials/MI_Forest_Moss",
    "Stone": "/Game/World/Buildings/Materials/MI_Build_Stone",
    "Gold": "/Game/World/Buildings/Materials/MI_Build_Gold",
    "Bark": "/Game/World/Materials/MI_Forest_Bark",
    "Leaf": "/Game/World/Fab/Materials/MI_Fab_BeechFern",
}

NANITE_MESHES = {
    "SM_Nagara_Cliff_Stratified_A",
    "SM_Nagara_Cliff_Stratified_B",
    "SM_Nagara_Cave_Grotto_A",
    "SM_Nagara_Cave_Temple_A",
    "SM_Nagara_Walkway_Pavers_A",
    "SM_Nagara_Walkway_Steps_A",
    "SM_Nagara_KarstSpire_A",
    "SM_Nagara_CliffOverhang_A",
    "SM_Nagara_FallenLog_A",
}

COMPLEX_AS_SIMPLE_MESHES = {
    "SM_Nagara_Cliff_Stratified_A",
    "SM_Nagara_Cliff_Stratified_B",
    "SM_Nagara_Cave_Grotto_A",
    "SM_Nagara_Cave_Temple_A",
    "SM_Nagara_Walkway_Steps_A",
    "SM_Nagara_CliffOverhang_A",
}


def log(msg):
    unreal.log(f"[NAGARA_HANDCRAFT] {msg}")


assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
registry = unreal.AssetRegistryHelpers.get_asset_registry()


def clean_slot_name(raw_name):
    s = str(raw_name)
    # Strip trailing .001 or FBX suffixes
    for key in SLOT_MATERIALS:
        if s == key or s.startswith(key + ".") or s.startswith(key + "_"):
            return key
    return s


def ensure_nanite_and_ism_flags(mat_inst):
    base = mat_inst.get_base_material() if hasattr(mat_inst, "get_base_material") else None
    if base is None:
        return
    changed = False
    for prop in ("used_with_nanite", "used_with_instanced_static_meshes"):
        if not base.get_editor_property(prop):
            base.set_editor_property(prop, True)
            changed = True
    if changed:
        mel.recompile_material(base)
        assets.save_loaded_asset(base, False)
        log(f"Enabled Nanite/ISM usage flags on base material: {base.get_name()}")


loaded_mats = {}
for key, path in SLOT_MATERIALS.items():
    if not assets.does_asset_exist(path):
        raise RuntimeError(f"Missing required material asset: {path}")
    mi = assets.load_asset(path)
    ensure_nanite_and_ism_flags(mi)
    loaded_mats[key] = mi


fbx_files = sorted(glob.glob(os.path.join(FBX_DIR, "*.fbx")))
if not fbx_files:
    raise RuntimeError(f"No FBX files found in {FBX_DIR}")

imported = []
for fbx_path in fbx_files:
    name = os.path.splitext(os.path.basename(fbx_path))[0]
    pkg = f"{DST_DIR}/{name}"

    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    sm_data = opts.get_editor_property("static_mesh_import_data")
    sm_data.set_editor_property("import_uniform_scale", 1.0)
    sm_data.set_editor_property("combine_meshes", True)
    sm_data.set_editor_property("auto_generate_collision", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx_path.replace("\\", "/"))
    task.set_editor_property("destination_path", DST_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", opts)
    tools.import_asset_tasks([task])

    sm = assets.load_asset(pkg)
    if not sm:
        raise RuntimeError(f"Failed importing {pkg}")

    # Assign exact Fab/Build materials by slot name
    slots = sm.get_editor_property("static_materials") or []
    for idx, slot in enumerate(slots):
        slot_key = clean_slot_name(slot.get_editor_property("material_slot_name"))
        mi = loaded_mats.get(slot_key, loaded_mats["Rock"])
        sm.set_material(idx, mi)

    # Configure Nanite
    use_nanite = name in NANITE_MESHES
    nanite = sm.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", use_nanite)
    sm.set_editor_property("nanite_settings", nanite)

    # Configure ComplexAsSimple on concave caves / cliffs / steps so interiors stay walkable
    body = sm.get_editor_property("body_setup")
    if body:
        body.modify()
        if name in COMPLEX_AS_SIMPLE_MESHES:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        else:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_DEFAULT)

    sm.modify()
    assets.save_loaded_asset(sm, False)

    bounds = sm.get_bounding_box()
    sz = bounds.max - bounds.min
    log(
        f"Imported {name}: {sz.x:.0f}x{sz.y:.0f}x{sz.z:.0f} cm | "
        f"Nanite={use_nanite} | ComplexColl={name in COMPLEX_AS_SIMPLE_MESHES} | Slots={len(slots)}"
    )
    imported.append(pkg)

# Strict audit: verify zero PH /Game/World/Textures/ dependencies on imported assets + materials
opts_dep = unreal.AssetRegistryDependencyOptions()
ph_leaks = []
for pkg in list(SLOT_MATERIALS.values()) + imported:
    for dep in (registry.get_dependencies(pkg, opts_dep) or []):
        ds = str(dep)
        if ds.startswith("/Game/World/Textures/"):
            ph_leaks.append(f"{pkg} -> {ds}")

if ph_leaks:
    raise RuntimeError("PH texture leak detected in handcrafted assets:\n" + "\n".join(ph_leaks))

log(f"HANDCRAFT_IMPORT_OK count={len(imported)} zero_ph_leaks=True")
