"""Reimport only the two corrected World 1 grass meshes, retaining their material slots."""

import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
fbx_dir = os.path.join(unreal.Paths.project_saved_dir(), "Review", "world1_grass_fbx")
destination = "/Game/World/Cards"

for name in ("SM_Card_WildGrass_A", "SM_Card_WildGrass_B"):
    path = f"{destination}/{name}"
    original = assets.load_asset(path)
    source = unreal.Paths.convert_relative_path_to_full(os.path.join(fbx_dir, f"{name}.fbx"))
    if original is None or not os.path.isfile(source):
        raise RuntimeError(f"Grass mesh and Blender export are required for {name}: {source}")

    original_material = original.get_material(0)
    task = unreal.AssetImportTask()
    task.filename = source
    task.destination_path = destination
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = False
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_materials = False
    options.import_textures = False
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.generate_lightmap_u_vs = False
    task.options = options
    tools.import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError(f"Unreal failed to import {source}")

    mesh = assets.load_asset(path)
    mesh.set_material(0, original_material)
    if not assets.save_loaded_asset(mesh, False):
        raise RuntimeError(f"Could not save {path}")
    unreal.log(f"NAGARA_GRASS_ATLAS reimported {name} with upright tufts")
