"""NAGARA Phase 5 - create the procedural run map /Game/Maps/Lvl_ForestRun.

The map holds only atmosphere, a nav bounds volume and an ANagaraRunGenerator. Every room is built at runtime
from the run seed, so no two loops look the same (-NagaraSeed=N reproduces one). The navmesh is set to Dynamic
on this map's RecastNavMesh only (no project-wide setting changes): bake it afterwards with
  NAGARA_NAV_MAP=/Game/Maps/Lvl_ForestRun NAGARA_NAV_DYNAMIC=1  build_navmesh.py

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

MAP_PATH = "/Game/Maps/Lvl_ForestRun"


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


def mat(path):
    m = assets.load_asset(path)
    if not m:
        raise RuntimeError("missing material " + path + " (run phase4_forest_route.py first)")
    return m


# generated rooms are drawn as instanced meshes; the flat-colour parent material must allow that or the
# engine silently falls back to its default material (everything renders cream-white)
flat = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
if not flat.get_editor_property("used_with_instanced_static_meshes"):
    flat.set_editor_property("used_with_instanced_static_meshes", True)
    unreal.MaterialEditingLibrary.recompile_material(flat)
    assets.save_loaded_asset(flat, False)
    log("M_FlatCol: enabled 'Used with Instanced Static Meshes'")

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


# same atmosphere as the handcrafted route (tuned after its lighting pass)
sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 2000), R(yaw=-35, pitch=-32), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 5.0)
sun.light_component.set_editor_property("volumetric_scattering_intensity", 0.4)
sun.light_component.set_light_color(unreal.LinearColor(1.0, 0.89, 0.71, 1.0))
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 800), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
sky.light_component.set_editor_property("intensity", 0.8)
fog = spawn(unreal.ExponentialHeightFog, V(0, 0, -200), None, "ForestFog")
fc = fog.component
fc.set_editor_property("fog_density", 0.012)
fc.set_editor_property("fog_height_falloff", 0.35)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.05, 0.07, 0.06, 1.0))
fc.set_volumetric_fog(True)

# exposure: the eye adaptation over-brightens sunlit stone and the shrine flame; pull the whole image down a little
ppv = spawn(unreal.PostProcessVolume, V(0, 0, 0), None, "Exposure")
ppv.set_editor_property("unbound", True)
pp = ppv.get_editor_property("settings")
pp.set_editor_property("override_auto_exposure_bias", True)
pp.set_editor_property("auto_exposure_bias", -0.9)
ppv.set_editor_property("settings", pp)

# the player starts in room 0; the generator moves the hero to the right spot once the room exists
spawn(unreal.PlayerStart, V(-600, 0, 150), R(), "PlayerStart")
# a small floor under the start so the pawn never falls before the generator runs
floor = spawn(unreal.StaticMeshActor, V(0, 0, -60), None, "SpawnPad")
floor.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
floor.static_mesh_component.set_material(0, mat("/Game/World/Materials/MI_Forest_Moss"))
floor.set_actor_scale3d(V(20, 20, 1))

# rooms are 30 m cells; 24 main rooms max can wander up to 23 cells forward and sideways
nav = spawn(unreal.NavMeshBoundsVolume, V(33000, 0, 300), None, "NavBounds")
nav.set_actor_scale3d(V(380, 380, 8))

gen = spawn(unreal.NagaraRunGenerator, V(0, 0, 0), None, "RunGenerator")
raider = unreal.load_asset("/Game/Combat/Blueprints/BP_ForestRaider").generated_class()
gen.set_editor_property("raider_class", raider)
for prop, bp in (("gate_class", "BP_Gate"), ("plate_class", "BP_PressurePlate"), ("block_class", "BP_PushableBlock"), ("breakable_class", "BP_BreakableWall")):
    gen.set_editor_property(prop, unreal.load_asset(f"/Game/Physics/Blueprints/{bp}").generated_class())
for prop, path in (("ground_mat", "/Game/World/Materials/MI_Forest_Moss"), ("path_mat", "/Game/World/Materials/MI_Forest_Path"),
                   ("wall_mat", "/Game/World/Materials/MI_Forest_Rock"), ("ruin_mat", "/Game/World/Materials/MI_Forest_RuinStone"),
                   ("bark_mat", "/Game/World/Materials/MI_Forest_Bark"), ("leaf_mat", "/Game/World/Materials/MI_Forest_Leaves"),
                   ("leaf_dark_mat", "/Game/World/Materials/MI_Forest_LeavesDark"), ("rope_mat", "/Game/World/Materials/MI_Forest_Rope"),
                   ("gold_mat", "/Game/Physics/Materials/MI_Nagara_Gold"), ("danger_mat", "/Game/Physics/Materials/MI_Nagara_Danger")):
    gen.set_editor_property(prop, mat(path))

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())

levels.save_current_level()
log(f"run map saved: {MAP_PATH}. Bake its navmesh next (dynamic).")
log("DONE")
