"""NAGARA Phase 5 - create the open level map /Game/Maps/Lvl_ForestWorld.

The map holds only atmosphere, a nav bounds volume and an ANagaraMapGenerator. The whole level (tiered ground,
cliffs, ramps, rivers, ridges and chunk contents) is built at runtime from the run seed. Also creates the water
and horizon materials. Bake the navmesh afterwards (dynamic, this map only):
  NAGARA_NAV_MAP=/Game/Maps/Lvl_ForestWorld NAGARA_NAV_DYNAMIC=1  build_navmesh.py

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

MAP_PATH = "/Game/Maps/Lvl_ForestWorld"
# NAGARA_WORLD_V2=1 builds Lvl_ForestWorldV2 instead: the continuous generated world (map generation v2), with a
# navigation box that follows the hero. The chunk-grid map above is left as it is until v2 passes its checks.
import os
WORLD_V2 = os.environ.get("NAGARA_WORLD_V2") == "1"
if WORLD_V2:
    MAP_PATH = "/Game/Maps/Lvl_ForestWorldV2"
MAT_DIR = "/Game/World/Materials"


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


def mat(path):
    m = assets.load_asset(path)
    if not m:
        raise RuntimeError("missing material " + path + " (run phase4_forest_route.py and phase5_textures.py first)")
    return m


# ------------------------------------------------------------------ materials

def water_material():
    path = MAT_DIR + "/M_NagaraWater"
    if assets.does_asset_exist(path):
        m = assets.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset("M_NagaraWater", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    m.set_editor_property("used_with_instanced_static_meshes", True)

    def const(value, y):
        e = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -300, y)
        e.set_editor_property("r", value)
        return e

    # colour and opacity are parameters, so each biome has its own water (MI_Water_*); defaults are the old water
    color = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -300, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.02, 0.10, 0.11, 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    opacity = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -300, 150)
    opacity.set_editor_property("parameter_name", "Opacity")
    opacity.set_editor_property("default_value", 0.78)
    mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    mel.connect_material_property(const(0.02, 250), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(const(0.92, 350), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(m)
    assets.save_loaded_asset(m, False)
    return m


def flat_instance(name, rgb):
    path = f"{MAT_DIR}/{name}"
    parent = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    params = mel.get_vector_parameter_names(parent)
    mel.set_material_instance_vector_parameter_value(mi, params[0], unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    return mi


MAT_WATER = water_material()

# one water per biome of the journey (values match NagaraBiome.cpp): crystal shallow mirror streams (Electric Dreams style)
BIOME_WATER = [("Highland", (0.04, 0.14, 0.12), 0.46), ("Wetlands", (0.03, 0.05, 0.03), 0.62),
               ("Riverlands", (0.03, 0.22, 0.19), 0.48), ("Deepwood", (0.04, 0.12, 0.10), 0.52)]
MAT_BIOME_WATER = []
for biome, rgb, alpha in BIOME_WATER:
    name = f"MI_Water_{biome}"
    path = f"{MAT_DIR}/{name}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, MAT_WATER)
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Opacity", alpha)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    MAT_BIOME_WATER.append(mi)
# the far Great Tree: a dark, cool tone that the haze turns into a silhouette
MAT_HORIZON = flat_instance("MI_Nagara_Horizon", (0.045, 0.07, 0.075))
log("water and horizon materials ready")

# ------------------------------------------------------------------ map

if assets.does_asset_exist(MAP_PATH):
    if not levels.load_level(MAP_PATH):
        raise RuntimeError("could not open " + MAP_PATH)
    old = [a for a in actors.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
    actors.destroy_actors(old)
    log(f"cleared {len(old)} actors")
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


sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 3000), R(yaw=-35, pitch=-38), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 8.2)
sun.light_component.set_editor_property("volumetric_scattering_intensity", 1.4)
sun.light_component.set_light_color(unreal.LinearColor(1.0, 0.94, 0.82, 1.0))
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 1500), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
sky.light_component.set_editor_property("intensity", 1.35)
fog = spawn(unreal.ExponentialHeightFog, V(0, 0, -200), None, "ForestFog")
fc = fog.component
fc.set_editor_property("fog_density", 0.012)
fc.set_editor_property("fog_height_falloff", 0.10)   # crisp foreground, soft cerulean haze across distant karst peaks
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.20, 0.30, 0.34, 1.0))
fc.set_volumetric_fog(True)

ppv = spawn(unreal.PostProcessVolume, V(0, 0, 0), None, "Exposure")
ppv.set_editor_property("unbound", True)
pp = ppv.get_editor_property("settings")
pp.set_editor_property("override_auto_exposure_bias", True)
pp.set_editor_property("auto_exposure_bias", -0.15)
ppv.set_editor_property("settings", pp)

spawn(unreal.PlayerStart, V(-300, 0, 150), R(), "PlayerStart")
if WORLD_V2:
    # navigation only inside a 240 m box (80 m tall) that the terrain moves to follow the hero
    nav = spawn(unreal.NavMeshBoundsVolume, V(0, 0, 0), None, "TerrainNavBox")
    nav.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    nav.set_actor_scale3d(V(120, 120, 40))
    nav.set_editor_property("tags", [unreal.Name("TerrainNav")])
else:
    pad = spawn(unreal.StaticMeshActor, V(0, 0, -60), None, "SpawnPad")
    pad.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
    pad.static_mesh_component.set_material(0, mat("/Game/World/Materials/MI_Forest_Moss"))
    pad.set_actor_scale3d(V(20, 20, 1))
    # the level starts at the origin and runs along +X; later levels are a little longer (room for 48 chunks)
    nav = spawn(unreal.NavMeshBoundsVolume, V(70500, -1500, 600), None, "NavBounds")
    nav.set_actor_scale3d(V(735, 330, 14))

gen = spawn(unreal.NagaraMapGenerator, V(0, 0, 0), None, "MapGenerator")
gen.set_editor_property("raider_class", unreal.load_asset("/Game/Combat/Blueprints/BP_ForestRaider").generated_class())
for prop, bp in (("gate_class", "BP_Gate"), ("plate_class", "BP_PressurePlate"), ("block_class", "BP_PushableBlock"), ("breakable_class", "BP_BreakableWall")):
    gen.set_editor_property(prop, unreal.load_asset(f"/Game/Physics/Blueprints/{bp}").generated_class())
for prop, path in (("ground_mat", "/Game/World/Materials/MI_Forest_Moss"), ("path_mat", "/Game/World/Materials/MI_Forest_Path"),
                   ("rock_mat", "/Game/World/Materials/MI_Forest_Rock"), ("ruin_mat", "/Game/World/Materials/MI_Forest_RuinStone"),
                   ("bark_mat", "/Game/World/Materials/MI_Forest_Bark"), ("leaf_mat", "/Game/World/Materials/MI_Forest_Leaves"),
                   ("leaf_dark_mat", "/Game/World/Materials/MI_Forest_LeavesDark"), ("rope_mat", "/Game/World/Materials/MI_Forest_Rope"),
                   ("gold_mat", "/Game/Physics/Materials/MI_Nagara_Gold"), ("danger_mat", "/Game/Physics/Materials/MI_Nagara_Danger")):
    gen.set_editor_property(prop, mat(path))
gen.set_editor_property("water_mat", MAT_WATER)
if WORLD_V2:
    gen.set_editor_property("world_v2", True)
    ground = "/Game/World/Materials/M_NagaraGround"
    if not unreal.EditorAssetLibrary.does_asset_exist(ground):
        raise RuntimeError("M_NagaraGround is missing: run phase5_terrain.py first")
    gen.set_editor_property("terrain_mat", unreal.load_asset(ground))
    gen.set_editor_property("biome_water_mats", MAT_BIOME_WATER)
    # the ground material v2, one instance per biome (part2_ground_material.py); the tinted material stays the fallback
    ground_v2 = [f"/Game/World/Materials/MI_Ground_{b}" for b in ("Highland", "Wetlands", "Riverlands", "Deepwood")]
    if all(unreal.EditorAssetLibrary.does_asset_exist(g) for g in ground_v2):
        gen.set_editor_property("biome_ground_mats", [unreal.load_asset(g) for g in ground_v2])
        log("ground material v2: four biome instances set")
    else:
        log("ground material v2 instances are missing: the old tinted ground is used")
gen.set_editor_property("silhouette_mat", MAT_HORIZON)

# scanned foliage/rocks/cliffs from Fab Quixel Megascans (fab_import_world.py) + tree/root scans
MODEL_LISTS = {
    "tree_meshes": ["island_tree_01", "island_tree_02", "tree_small_02"],
    "pebble_meshes": ["rock_07", "rock_09"],
    "deadwood_meshes": ["tree_stump_01", "dead_tree_trunk_02", "root_cluster_01"],
    "root_meshes": ["root_cluster_01"],
    "log_meshes": ["dead_tree_trunk_02"],
}
_registry = unreal.AssetRegistryHelpers.get_asset_registry()
for prop, folders in MODEL_LISTS.items():
    found = []
    for folder in folders:
        for data in _registry.get_assets_by_path(f"/Game/World/Models/{folder}", recursive=True):
            if str(data.asset_class_path.asset_name) == "StaticMesh":
                found.append(data.get_asset())
    found.sort(key=lambda m: m.get_path_name())
    gen.set_editor_property(prop, found)
    unreal.log(f"NAGARA: {prop}: {len(found)} models")

fab_grass = [unreal.load_asset(f"/Game/World/Fab/Models/Grass/{n}") for n in (
    "SM_Fab_GrassClump_A", "SM_Fab_GrassClump_B", "SM_Fab_WildGrass_A", "SM_Fab_WildGrass_B", "SM_Fab_WildGrass_C")]
fab_tall = [unreal.load_asset(f"/Game/World/Fab/Models/Grass/{n}") for n in ("SM_Fab_TallGrass_A", "SM_Fab_TallGrass_B")]
fab_ferns = [unreal.load_asset(f"/Game/World/Fab/Models/Ferns/{n}") for n in (
    "SM_Fab_LadyFern_A", "SM_Fab_BeechFern_A", "SM_Fab_BeechFern_B", "SM_Fab_BeechFern_C")]
fab_flowers = [unreal.load_asset(f"/Game/World/Fab/Models/Flowers/{n}") for n in (
    "SM_Fab_BlueLupin_A", "SM_Fab_BlueLupin_B", "SM_Fab_BlueLupin_C",
    "SM_Fab_FieldPoppy_A", "SM_Fab_FieldPoppy_B", "SM_Fab_FieldPoppy_C")]
gen.set_editor_property("undergrowth_meshes", [m for m in (fab_grass * 3 + fab_tall + fab_ferns + fab_flowers) if m])
gen.set_editor_property("rock_meshes", [m for m in (
    unreal.load_asset("/Game/World/Fab/Models/Rocks/SM_Fab_Boulder_Icelandic"),
    unreal.load_asset("/Game/World/Fab/Models/Rocks/SM_Fab_Boulder_Mossy")) if m])
gen.set_editor_property("cliff_meshes", [m for m in (
    unreal.load_asset("/Game/World/Fab/Models/Rocks/SM_Fab_Boulder_Icelandic"),
    unreal.load_asset("/Game/World/Fab/Models/Rocks/SM_Fab_Boulder_Mossy")) if m])
gen.set_editor_property("waterfall_chute_mesh", unreal.load_asset("/Game/World/Fab/Models/Waterfalls/SM_Nagara_WaterfallChute"))
gen.set_editor_property("waterfall_foam_mesh", unreal.load_asset("/Game/World/Fab/Models/Waterfalls/SM_Nagara_WaterfallFoamRing"))
# models built in Blender (Tools/Blender, imported by phase5_blender_assets.py); absent ones are simply not placed
for prop, path in (("grand_temple_mesh", "/Game/World/Buildings/SM_GrandTemple/SM_GrandTemple"), ("sacred_tree_mesh", "/Game/World/Buildings/SM_SacredTree/SM_SacredTree")):
    mesh = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    gen.set_editor_property(prop, mesh)
    unreal.log(f"NAGARA: {prop}: {'set' if mesh else 'MISSING'}")


def built(name):
    path = f"/Game/World/Buildings/{name}/{name}"
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None


for prop, name in (("hall_mesh", "SM_GreatHall"), ("market_mesh", "SM_Marketplace"), ("watchtower_mesh", "SM_Watchtower"), ("pavilion_mesh", "SM_Kit_Pavilion")):
    gen.set_editor_property(prop, built(name))
for prop, names in (("ruin_wall_meshes", ("SM_Kit_Wall", "SM_Kit_WallBroken", "SM_Kit_WallBroken")), ("ruin_arch_meshes", ("SM_Kit_Arch", "SM_Kit_ArchBroken")),
                    ("ruin_column_meshes", ("SM_Kit_Column", "SM_Kit_ColumnBroken", "SM_Kit_ColumnBroken")), ("banner_meshes", ("SM_Kit_Banner", "SM_Kit_BannerRed"))):
    found = [m for m in (built(n) for n in names) if m]
    gen.set_editor_property(prop, found)
    unreal.log(f"NAGARA: {prop}: {len(found)} models")


world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())

levels.save_current_level()
log(f"world map saved: {MAP_PATH}. Bake its navmesh next (dynamic).")
log("DONE")
