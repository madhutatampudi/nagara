"""NAGARA Phase 2 - build the physics test arena.

Creates colour materials, Blueprint subclasses of the C++ physics actors (content set here, logic in C++),
and the level /Game/Maps/Test/Lvl_PhysicsArena with the seven test stations and a benchmark actor.
Re-runnable: Blueprints/materials are reused, the map is rebuilt from scratch.

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

BP_DIR = "/Game/Physics/Blueprints"
MAT_DIR = "/Game/Physics/Materials"
MAP_PATH = "/Game/Maps/Test/Lvl_PhysicsArena"

CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")          # 100 cm, pivot at centre
SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")      # 100 cm diameter
CYLINDER = unreal.load_asset("/Engine/BasicShapes/Cylinder")  # 100 x 100 cm


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


# ------------------------------------------------------------------ materials

GRID_FALLBACK = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray")
FLAT_PARENT = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")


def color_material(name, rgb):
    path = f"{MAT_DIR}/{name}"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    try:
        params = unreal.MaterialEditingLibrary.get_vector_parameter_names(FLAT_PARENT)
        if not params:
            raise RuntimeError("M_FlatCol has no vector parameters")
        mi = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        unreal.MaterialEditingLibrary.set_material_instance_parent(mi, FLAT_PARENT)
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, params[0], unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        assets.save_loaded_asset(mi, False)
        log(f"material {name} ({params[0]}={rgb})")
        return mi
    except Exception as e:  # keep building with a neutral material rather than failing the whole arena
        log(f"material {name} fallback to grid: {e}")
        return GRID_FALLBACK


MAT_STONE = color_material("MI_Nagara_Stone", (0.18, 0.17, 0.16))
MAT_GOLD = color_material("MI_Nagara_Gold", (0.83, 0.62, 0.18))      # puzzle pieces / rewards
MAT_EMERALD = color_material("MI_Nagara_Emerald", (0.05, 0.6, 0.3))  # switches / interactables
MAT_RED = color_material("MI_Nagara_Danger", (0.6, 0.08, 0.06))      # breakables / hazards
MAT_FLOOR = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02") or GRID_FALLBACK


# ------------------------------------------------------------------ blueprints

def blueprint(name, parent_class):
    path = f"{BP_DIR}/{name}"
    if assets.does_asset_exist(path):
        bp = assets.load_asset(path)
    else:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", parent_class)
        bp = tools.create_asset(name, BP_DIR, unreal.Blueprint, factory)
        log(f"created {name}")
    return bp, unreal.get_default_object(bp.generated_class())


def setup_mesh(comp, mesh, scale, material, rel_loc=None):
    comp.set_editor_property("static_mesh", mesh)
    comp.set_editor_property("relative_scale3d", scale)
    comp.set_editor_property("override_materials", [material])
    if rel_loc is not None:
        comp.set_editor_property("relative_location", rel_loc)


def finish(bp):
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    except Exception as e:
        log(f"compile skipped for {bp.get_name()}: {e}")
    assets.save_loaded_asset(bp, False)


bp_block, cdo = blueprint("BP_PushableBlock", unreal.NagaraPushableBlock)
setup_mesh(cdo.get_editor_property("mesh"), CUBE, V(1.5, 1.5, 1.5), MAT_GOLD)
finish(bp_block)

bp_crate, cdo = blueprint("BP_Crate", unreal.NagaraPhysicsProp)
setup_mesh(cdo.get_editor_property("mesh"), CUBE, V(0.5, 0.5, 0.5), MAT_STONE)
finish(bp_crate)

bp_boulder, cdo = blueprint("BP_Boulder", unreal.NagaraBoulder)
setup_mesh(cdo.get_editor_property("mesh"), SPHERE, V(0.8, 0.8, 0.8), MAT_STONE)
finish(bp_boulder)

bp_spawner, cdo = blueprint("BP_BoulderSpawner", unreal.NagaraBoulderSpawner)
cdo.set_editor_property("boulder_class", bp_boulder.generated_class())
finish(bp_spawner)

bp_wall, cdo = blueprint("BP_BreakableWall", unreal.NagaraBreakableActor)
setup_mesh(cdo.get_editor_property("intact"), CUBE, V(0.4, 6.0, 3.0), MAT_RED)
finish(bp_wall)

bp_gate, cdo = blueprint("BP_Gate", unreal.NagaraGate)
setup_mesh(cdo.get_editor_property("door"), CUBE, V(0.3, 4.0, 3.0), MAT_STONE, V(0, 0, 150))
finish(bp_gate)

bp_plate, cdo = blueprint("BP_PressurePlate", unreal.NagaraPressurePlate)
# thin, non-colliding disc (collision is off in C++) so the block slides straight over it
setup_mesh(cdo.get_editor_property("plate"), CYLINDER, V(1.8, 1.8, 0.03), MAT_EMERALD, V(0, 0, 1.5))
finish(bp_plate)

bp_door, cdo = blueprint("BP_PhysicsDoor", unreal.NagaraPhysicsDoor)
setup_mesh(cdo.get_editor_property("leaf"), CUBE, V(0.1, 1.2, 2.2), MAT_GOLD)
finish(bp_door)

bp_dummy, cdo = blueprint("BP_RagdollDummy", unreal.NagaraRagdollDummy)
skel = cdo.get_editor_property("mesh")
skel.set_editor_property("skeletal_mesh_asset", unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"))
skel.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_BLUEPRINT)
skel.set_editor_property("anim_class", unreal.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed").generated_class())
skel.set_editor_property("relative_location", V(0, 0, -96))
skel.set_editor_property("relative_rotation", R(yaw=-90))
finish(bp_dummy)


# ------------------------------------------------------------------ level

if assets.does_asset_exist(MAP_PATH):
    # a loaded map can't be deleted; open it and clear it instead
    if not levels.load_level(MAP_PATH):
        raise RuntimeError("could not open " + MAP_PATH)
    old = [a for a in actors.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
    actors.destroy_actors(old)
    log(f"cleared {len(old)} actors from existing map")
elif not levels.new_level(MAP_PATH, False):
    raise RuntimeError("could not create " + MAP_PATH)


def spawn(cls, loc, rot=None, label=None):
    a = actors.spawn_actor_from_class(cls, loc, rot or R())
    if label:
        a.set_actor_label(label)
    return a


def box(label, loc, size, material, rot=None):
    """Static block of `size` cm centred at `loc`."""
    a = spawn(unreal.StaticMeshActor, loc, rot, label)
    smc = a.static_mesh_component
    smc.set_static_mesh(CUBE)
    smc.set_material(0, material)
    a.set_actor_scale3d(V(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    return a


def sign(text, loc, yaw=180.0):
    a = spawn(unreal.TextRenderActor, loc, R(yaw=yaw), "Sign_" + text.split(" ")[0])
    t = a.text_render
    t.set_editor_property("text", text)
    t.set_editor_property("world_size", 60.0)
    t.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    t.set_editor_property("text_render_color", unreal.Color(r=230, g=190, b=60, a=255))
    return a


def movable(a):
    a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return a


# lighting and atmosphere (all movable: Lumen, no baking)
sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 1000), R(yaw=40, pitch=-50), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 8.0)
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 500), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
spawn(unreal.ExponentialHeightFog, V(0, 0, 0), None, "Fog")

# floor 60 x 60 m, top surface at z = 0
box("Floor", V(0, 0, -50), (6000, 6000, 100), MAT_FLOOR)
spawn(unreal.PlayerStart, V(0, 0, 100), R(yaw=0), "PlayerStart")
spawn(unreal.NagaraPhysicsBenchmark, V(0, 0, 0), None, "PhysicsBenchmark")

# --- 1 RAMP & BOULDERS (+Y = -1500 lane): ramp descends toward +X
box("Ramp", V(1200, -1500, 215), (1200, 500, 20), MAT_STONE, R(pitch=-20))
box("RampRail_L", V(1200, -1760, 245), (1200, 20, 80), MAT_STONE, R(pitch=-20))
box("RampRail_R", V(1200, -1240, 245), (1200, 20, 80), MAT_STONE, R(pitch=-20))
spawn(bp_spawner.generated_class(), V(750, -1500, 700), None, "BoulderSpawner")
sign("1 RAMP & BOULDERS", V(1200, -1500, 900))

# --- 5 RAGDOLL DUMMIES in the boulder path
spawn(bp_dummy.generated_class(), V(2100, -1650, 98), R(yaw=180), "RagdollDummy_A")
spawn(bp_dummy.generated_class(), V(2100, -1350, 98), R(yaw=180), "RagdollDummy_B")
sign("5 RAGDOLL", V(2100, -1500, 450))

# --- 3 BREAKABLE WALL at the end of the lane
spawn(bp_wall.generated_class(), V(2700, -1500, 0), None, "BreakableWall")
sign("3 BREAKABLE WALL", V(2700, -1500, 450))

# --- 2 + 7 PUSHABLE BLOCK -> PRESSURE PLATE -> GATE (+Y = 1500 lane)
spawn(bp_block.generated_class(), V(600, 1500, 76), None, "PushableBlock")
sign("2 PUSH THE BLOCK", V(600, 1500, 400))
plate = spawn(bp_plate.generated_class(), V(1300, 1500, 0), None, "PressurePlate")
sign("7 ...ONTO THE PLATE", V(1300, 1500, 400))
gate = spawn(bp_gate.generated_class(), V(2100, 1500, 0), None, "Gate")
box("GateWall_L", V(2100, 1050, 150), (30, 500, 300), MAT_STONE)
box("GateWall_R", V(2100, 1950, 150), (30, 500, 300), MAT_STONE)
box("Reward_Chest", V(2600, 1500, 50), (120, 80, 100), MAT_GOLD)
plate.set_editor_property("targets", [gate])

# --- 4 PHYSICS DOOR in a wall (hinge at y=1440, leaf spans ~1443..1563)
# walls stop 15 cm short of the leaf on both sides so the swinging corners never touch the frame
spawn(bp_door.generated_class(), V(-800, 1440, 0), None, "PhysicsDoor")
box("DoorWall_L", V(-800, 1175, 125), (20, 500, 250), MAT_STONE)   # 925..1425
box("DoorWall_R", V(-800, 1828, 125), (20, 500, 250), MAT_STONE)   # 1578..2078
sign("4 PHYSICS DOOR", V(-800, 1500, 400), yaw=0.0)

# --- 6 WIND ZONE blowing toward +Y, with loose crates
spawn(unreal.NagaraWindZone, V(-1000, -1500, 300), R(yaw=90), "WindZone")
for i in range(8):
    spawn(bp_crate.generated_class(), V(-1300 + (i % 4) * 200, -1750 + (i // 4) * 250, 60), None, f"Crate_Wind_{i}")
sign("6 WIND", V(-1000, -1500, 700), yaw=0.0)

# loose crates near the ramp bottom (rolling boulders scatter them)
for i in range(6):
    spawn(bp_crate.generated_class(), V(1950 + (i % 3) * 120, -1900 + (i // 3) * 120, 30), None, f"Crate_Ramp_{i}")

# play with the template character
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())

levels.save_current_level()
log("arena saved: " + MAP_PATH)
log("DONE")
