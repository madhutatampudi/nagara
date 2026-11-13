"""NAGARA Phase 5 - import the Poly Haven (CC0) nature models and turn on Nanite for them.

Imports every glTF under D:/AI/Game/Downloads/PolyHaven/models/<name>/ into /Game/World/Models/<name>/ and
prints one line per static mesh (triangles, size, materials) so the level generator's lists can be chosen.
Re-runnable: a model that already has static meshes in its folder is skipped unless NAGARA_REIMPORT=1.

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import glob
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
registry = unreal.AssetRegistryHelpers.get_asset_registry()
mesh_tools = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)

SRC = "D:/AI/Game/Downloads/PolyHaven/models"
DST = "/Game/World/Models"
REIMPORT = os.environ.get("NAGARA_REIMPORT") == "1"


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def static_meshes_in(path):
    out = []
    for data in registry.get_assets_by_path(path, recursive=True):
        if str(data.asset_class_path.asset_name) == "StaticMesh":
            out.append(data.get_asset())
    return out


names = sorted(d for d in os.listdir(SRC) if os.path.isdir(os.path.join(SRC, d)))
log(f"{len(names)} model folders")
for name in names:
    dest = f"{DST}/{name}"
    meshes = static_meshes_in(dest)
    if not meshes or REIMPORT:
        gltfs = glob.glob(os.path.join(SRC, name, "*.gltf"))
        if not gltfs:
            log(f"{name}: no .gltf found, skipped")
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", gltfs[0].replace("\\", "/"))
        task.set_editor_property("destination_path", dest)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tools.import_asset_tasks([task])
        meshes = static_meshes_in(dest)

    for sm in meshes:
        try:
            settings = sm.get_editor_property("nanite_settings")
            if not settings.get_editor_property("enabled"):
                settings.set_editor_property("enabled", True)
                # leaves are thin cards: keep their area as they simplify, or distant trees go bald
                settings.set_editor_property("preserve_area", True)
                mesh_tools.set_nanite_settings(sm, settings, True)
                assets.save_loaded_asset(sm, False)
        except Exception as e:
            log(f"{name}: could not enable Nanite on {sm.get_name()}: {e}")
        box = sm.get_bounding_box()
        size = box.max - box.min
        tris = sm.get_num_triangles(0)
        log(f"MESH {name} | {sm.get_path_name()} | tris {tris} | size {size.x:.0f} x {size.y:.0f} x {size.z:.0f} cm | "
            f"min z {box.min.z:.0f} | materials {len(sm.static_materials)}")

# The level draws these models as instanced, Nanite meshes. Outside the editor a material without the matching
# usage flags is replaced by the grey default material. The imported materials are instances of the engine's glTF
# materials, which lack those flags and are not ours to edit, so copy that parent chain into the project once,
# set the flags on the copy, and point the imported instances at it.
MASTERS = f"{DST}/_Masters"
mel = unreal.MaterialEditingLibrary
_copies = {}


def local_copy(material):
    path = material.get_path_name()
    if path.startswith("/Game/"):
        return material
    if path in _copies:
        return _copies[path]
    target = f"{MASTERS}/{material.get_name()}"
    copy = unreal.load_asset(target) if assets.does_asset_exist(target) else assets.duplicate_asset(path.split(".")[0], target)
    if isinstance(copy, unreal.MaterialInstanceConstant):
        mel.set_material_instance_parent(copy, local_copy(copy.get_editor_property("parent")))
        mel.update_material_instance(copy)
    else:
        for flag in ("used_with_instanced_static_meshes", "used_with_nanite"):
            copy.set_editor_property(flag, True)
        mel.recompile_material(copy)
    assets.save_loaded_asset(copy, False)
    _copies[path] = copy
    return copy


fixed = 0
for data in registry.get_assets_by_path(DST, recursive=True):
    if str(data.asset_class_path.asset_name) != "MaterialInstanceConstant" or str(data.package_path).startswith(MASTERS):
        continue
    instance = data.get_asset()
    parent = instance.get_editor_property("parent")
    if parent and not parent.get_path_name().startswith("/Game/"):
        mel.set_material_instance_parent(instance, local_copy(parent))
        mel.update_material_instance(instance)
        assets.save_loaded_asset(instance, False)
        fixed += 1
log(f"{fixed} materials moved onto project copies of their parents: {sorted(c.get_name() for c in _copies.values())}")

# Leaves need more than this: run phase5_model_materials.py next (cut-out maps, higher-resolution maps, leaf and bark materials).

log("DONE")
