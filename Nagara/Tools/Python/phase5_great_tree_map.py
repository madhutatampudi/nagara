"""NAGARA - Asset 001, the Great Tree: a review map for the blockout (Test/Lvl_GreatTree).

Creates the large-scale bark materials (the scanned maps tiled again for close-up detail, a little more moss) and
a bare map with the tree, sun, sky and a ground plane, so its proportions and materials can be judged on their own.
Run after phase5_import_models.py and phase5_model_materials.py.

  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
Views: UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_GreatTree -game -NagaraTreeShot -windowed
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
mel = unreal.MaterialEditingLibrary

MAP_PATH = "/Game/Maps/Test/Lvl_GreatTree"
MODELS = "/Game/World/Models"
OUT = "/Game/World/Models/_GreatTree"
# model folder -> how many times its maps repeat across a part (about how much larger the part is than the scan)
TILING = {"island_tree_01": 11.0, "island_tree_02": 11.0, "tree_small_02": 11.0, "root_cluster_01": 3.0, "dead_tree_trunk_02": 4.0}
DETAIL_AMOUNT = 0.55
MOSS_AMOUNT = 0.9      # the old tree carries more moss than the forest around it
MOSS_THRESHOLD = 0.85


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


def of_class(path, cls):
    found = [d.get_asset() for d in registry.get_assets_by_path(path, recursive=True) if str(d.asset_class_path.asset_name) == cls]
    found.sort(key=lambda a: a.get_path_name())
    return found


def instance(name, parent):
    path = f"{OUT}/{name}"
    mi = unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, OUT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    return mi


# ---------------------------------------------------------------- large-scale materials
large = {}
for model, tiling in TILING.items():
    for mi in of_class(f"{MODELS}/{model}", "MaterialInstanceConstant"):
        parent = mi.get_editor_property("parent")
        if not parent or parent.get_name() != "M_NagaraBark":
            continue
        big = instance("MI_GreatTree_" + mi.get_name(), mi)   # a child of the scan's own material: same maps and colours
        mel.set_material_instance_scalar_parameter_value(big, "DetailTiling", tiling)
        mel.set_material_instance_scalar_parameter_value(big, "DetailAmount", DETAIL_AMOUNT)
        mel.set_material_instance_scalar_parameter_value(big, "MossAmount", MOSS_AMOUNT)
        mel.set_material_instance_scalar_parameter_value(big, "MossThreshold", MOSS_THRESHOLD)
        mel.set_material_instance_scalar_parameter_value(big, "MossBrightness", 0.22)   # dark green even in full sun
        mel.update_material_instance(big)
        assets.save_loaded_asset(big, False)
        large[mi] = big
if not large:
    raise RuntimeError("no bark materials found: run phase5_model_materials.py first")
no_leaves = instance("MI_GreatTree_NoLeaves", unreal.load_asset("/Game/World/Materials/M_NagaraFoliage"))
mel.set_material_instance_scalar_parameter_value(no_leaves, "Coverage", 0.0)
mel.update_material_instance(no_leaves)
assets.save_loaded_asset(no_leaves, False)
log(f"{len(large)} large-scale bark materials")

# ---------------------------------------------------------------- the map
if assets.does_asset_exist(MAP_PATH):
    levels.load_level(MAP_PATH)
    old = [a for a in actors.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
    for a in old:
        actors.destroy_actor(a)
elif not levels.new_level(MAP_PATH, False):
    raise RuntimeError("could not create " + MAP_PATH)


def spawn(cls, loc, rot=None, label=None):
    a = actors.spawn_actor_from_class(cls, loc, rot or R())
    if label:
        a.set_actor_label(label)
    return a


def movable(a):
    a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return a


sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 3000), R(yaw=38, pitch=-42), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 5.0)
sun.light_component.set_light_color(unreal.LinearColor(1.0, 0.9, 0.74, 1.0))
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 1500), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
sky.light_component.set_editor_property("intensity", 1.0)
fog = spawn(unreal.ExponentialHeightFog, V(0, 0, -200), None, "Haze")
fog.component.set_editor_property("fog_density", 0.004)
fog.component.set_editor_property("fog_height_falloff", 0.05)
ppv = spawn(unreal.PostProcessVolume, V(0, 0, 0), None, "Exposure")
ppv.set_editor_property("unbound", True)
pp = ppv.get_editor_property("settings")
pp.set_editor_property("override_auto_exposure_bias", True)
pp.set_editor_property("auto_exposure_bias", -0.6)
ppv.set_editor_property("settings", pp)

ground = spawn(unreal.StaticMeshActor, V(0, 0, -50), None, "Ground")
ground.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
ground.static_mesh_component.set_material(0, unreal.load_asset("/Game/World/Materials/MI_Forest_Moss"))
ground.set_actor_scale3d(V(1200, 1200, 1))   # 1.2 km square
spawn(unreal.PlayerStart, V(-5200, 0, 150), R(), "PlayerStart")

tree = spawn(unreal.NagaraGreatTree, V(0, 0, 0), None, "GreatTree")
trees = []
for folder in ("island_tree_01", "island_tree_02", "tree_small_02"):
    trees += of_class(f"{MODELS}/{folder}", "StaticMesh")
tree.set_editor_property("tree_meshes", trees)
tree.set_editor_property("root_meshes", of_class(f"{MODELS}/root_cluster_01", "StaticMesh"))
tree.set_editor_property("limb_meshes", of_class(f"{MODELS}/dead_tree_trunk_02", "StaticMesh"))
tree.set_editor_property("large_scale_materials", large)
tree.set_editor_property("hidden_leaf_material", no_leaves)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())
levels.save_current_level()
log(f"Great Tree review map saved: {MAP_PATH}")
log("DONE")
