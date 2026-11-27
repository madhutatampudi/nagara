"""NAGARA Phase 4 - build the handcrafted Forgotten Forest route.

Builds /Game/Maps/Lvl_ForgottenForest: five room modules along +X, each with a gray-box forest blockout.
  0 Start clearing       x  -1500 ..  1500   shrine lamp, player start
  1 Whispering Path      x   1500 ..  6000   10 m corridor, breakable wall hiding a secret relic alcove
  2 Raider Glade         x   6000 ..  9000   ambush: entry gate locks, 2 raiders, both gates open when cleared
  3 Ruined Courtyard     x   9000 .. 13000   spike plates, swinging log, push block onto plate to open the gate
  4 Forgotten Shrine     x  13000 .. 17000   landmark dais + glowing pillar, elite warden, goal relic behind a gate
Re-runnable: materials are reused, the map is rebuilt from scratch. Bake the navmesh afterwards with
build_navmesh.py (env NAGARA_NAV_MAP=/Game/Maps/Lvl_ForgottenForest).

Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import math
import random

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

MAP_PATH = "/Game/Maps/Lvl_ForgottenForest"
MAT_DIR = "/Game/World/Materials"

CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
CYLINDER = unreal.load_asset("/Engine/BasicShapes/Cylinder")
CONE = unreal.load_asset("/Engine/BasicShapes/Cone")

WALL_H = 700.0
WALL_T = 100.0
GATE_W = 400.0
OPEN_W = 1000.0
rng = random.Random(1947)  # fixed seed: the blockout is identical on every rebuild


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


# ------------------------------------------------------------------ materials

FLAT_PARENT = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
GRID_FALLBACK = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray")


def color_material(name, rgb):
    path = f"{MAT_DIR}/{name}"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    try:
        params = unreal.MaterialEditingLibrary.get_vector_parameter_names(FLAT_PARENT)
        mi = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        unreal.MaterialEditingLibrary.set_material_instance_parent(mi, FLAT_PARENT)
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, params[0], unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        assets.save_loaded_asset(mi, False)
        log(f"material {name}")
        return mi
    except Exception as e:
        log(f"material {name} fallback to grid: {e}")
        return GRID_FALLBACK


MAT_GROUND = color_material("MI_Forest_Moss", (0.06, 0.09, 0.045))
MAT_PATH = color_material("MI_Forest_Path", (0.16, 0.12, 0.08))
MAT_ROCK = color_material("MI_Forest_Rock", (0.10, 0.10, 0.09))
MAT_RUIN = color_material("MI_Forest_RuinStone", (0.33, 0.30, 0.25))
MAT_BARK = color_material("MI_Forest_Bark", (0.09, 0.055, 0.03))
MAT_LEAF = color_material("MI_Forest_Leaves", (0.04, 0.15, 0.045))
MAT_LEAF_DARK = color_material("MI_Forest_LeavesDark", (0.02, 0.08, 0.03))
MAT_ROPE = color_material("MI_Forest_Rope", (0.30, 0.24, 0.14))
MAT_GOLD = assets.load_asset("/Game/Physics/Materials/MI_Nagara_Gold")
MAT_DANGER = assets.load_asset("/Game/Physics/Materials/MI_Nagara_Danger")
MAT_EMERALD = assets.load_asset("/Game/Physics/Materials/MI_Nagara_Emerald")

BP = {name: unreal.load_asset(f"/Game/Physics/Blueprints/{name}").generated_class()
      for name in ("BP_Gate", "BP_PressurePlate", "BP_PushableBlock", "BP_BreakableWall")}
RAIDER = unreal.load_asset("/Game/Combat/Blueprints/BP_ForestRaider").generated_class()

# ------------------------------------------------------------------ level

if assets.does_asset_exist(MAP_PATH):
    if not levels.load_level(MAP_PATH):
        raise RuntimeError("could not open " + MAP_PATH)
    old = [a for a in actors.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
    actors.destroy_actors(old)
    log(f"cleared {len(old)} actors")
elif not levels.new_level(MAP_PATH, False):
    raise RuntimeError("could not create " + MAP_PATH)


def spawn(cls, loc, rot=None, label=None, folder=None):
    a = actors.spawn_actor_from_class(cls, loc, rot or R())
    if label:
        a.set_actor_label(label)
    if folder:
        a.set_folder_path(folder)
    return a


def mesh_actor(label, mesh, loc, scale, material, rot=None, collide=True, folder="Blockout"):
    a = spawn(unreal.StaticMeshActor, loc, rot, label, folder)
    smc = a.static_mesh_component
    smc.set_static_mesh(mesh)
    smc.set_material(0, material)
    a.set_actor_scale3d(scale)
    if not collide:
        smc.set_collision_profile_name("NoCollision")  # set_collision_enabled alone is not saved with the level
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        smc.set_editor_property("can_ever_affect_navigation", False)
    return a


def box(label, x0, x1, y0, y1, z0, z1, material, collide=True, folder="Blockout"):
    return mesh_actor(label, CUBE, V((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                      V((x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0), material, collide=collide, folder=folder)


def no_nav(comp, what):
    """Movable mechanisms must not cut the baked navmesh (it shows the route as it is once they are used)."""
    try:
        comp.set_editor_property("can_ever_affect_navigation", False)
    except Exception as e:
        log(f"could not clear nav flag on {what}: {e}")


wall_count = [0]


def wall_x(x, y0, y1, doors=()):
    """Wall across the route (constant x) from y0 to y1, with door gaps (centre, width)."""
    # 10 cm clearance each side: a gate that exactly fills its doorway scrapes the wall and cannot rise
    cuts = sorted((c - w / 2 - 10, c + w / 2 + 10) for c, w in doors)
    start = y0
    for a, b in cuts + [(y1, y1)]:
        if a > start:
            wall_count[0] += 1
            box(f"Wall_{wall_count[0]}", x - WALL_T / 2, x + WALL_T / 2, start, a, 0, WALL_H, MAT_ROCK)
        start = max(start, b)
    for a, b in cuts:  # lintel above each gap, so the doorway reads as a doorway
        wall_count[0] += 1
        box(f"Lintel_{wall_count[0]}", x - WALL_T / 2, x + WALL_T / 2, a, b, 450, WALL_H, MAT_RUIN, collide=False)


def wall_y(y, x0, x1, doors=()):
    """Wall along the route (constant y) from x0 to x1, with door gaps (centre, width)."""
    # 10 cm clearance each side: a gate that exactly fills its doorway scrapes the wall and cannot rise
    cuts = sorted((c - w / 2 - 10, c + w / 2 + 10) for c, w in doors)
    start = x0
    for a, b in cuts + [(x1, x1)]:
        if a > start:
            wall_count[0] += 1
            box(f"Wall_{wall_count[0]}", start, a, y - WALL_T / 2, y + WALL_T / 2, 0, WALL_H, MAT_ROCK)
        start = max(start, b)
    for a, b in cuts:
        wall_count[0] += 1
        box(f"Lintel_{wall_count[0]}", a, b, y - WALL_T / 2, y + WALL_T / 2, 300, WALL_H, MAT_RUIN, collide=False)


def tree(label, x, y, height, radius, collide=True):
    trunk = mesh_actor(label + "_Trunk", CYLINDER, V(x, y, height / 2), V(radius / 50.0, radius / 50.0, height / 100.0),
                       MAT_BARK, collide=collide, folder="Forest")
    leaf = MAT_LEAF if rng.random() < 0.6 else MAT_LEAF_DARK
    for i in range(2):
        s = rng.uniform(5.0, 8.0) * (1.0 - 0.3 * i)
        mesh_actor(f"{label}_Canopy{i}", SPHERE, V(x + rng.uniform(-80, 80), y + rng.uniform(-80, 80), height - 100 + i * 350),
                   V(s, s, s * 0.7), leaf, collide=False, folder="Forest")
    return trunk


def sign(text, loc, yaw=180.0, size=45.0):
    a = spawn(unreal.TextRenderActor, loc, R(yaw=yaw), "Sign_" + text.split(" ")[0], "Signs")
    t = a.text_render
    t.set_editor_property("text", text)
    t.set_editor_property("world_size", size)
    t.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    t.set_editor_property("text_render_color", unreal.Color(r=230, g=190, b=60, a=255))
    return a


def point_light(label, loc, intensity, color, radius):
    a = spawn(unreal.PointLight, loc, None, label, "Lights")
    lc = a.point_light_component
    lc.set_editor_property("intensity", intensity)
    lc.set_light_color(color)
    lc.set_editor_property("attenuation_radius", radius)
    lc.set_editor_property("volumetric_scattering_intensity", 0.15)
    return a


def movable(a):
    a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return a


def gate(label, x, y):
    g = spawn(BP["BP_Gate"], V(x, y, 0), R(), label, "Mechanisms")
    no_nav(g.get_editor_property("door"), label)
    return g


# ---------------------------------------------------------------- atmosphere (all movable: Lumen, no baking)

sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 2000), R(yaw=-35, pitch=-32), "Sun", "Lights"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 5.0)
sun.light_component.set_editor_property("volumetric_scattering_intensity", 0.4)
sun.light_component.set_editor_property("light_color", unreal.Color(r=255, g=226, b=180, a=255))
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere", "Lights")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 800), None, "SkyLight", "Lights"))
sky.light_component.set_editor_property("real_time_capture", True)
sky.light_component.set_editor_property("intensity", 0.8)
fog = spawn(unreal.ExponentialHeightFog, V(0, 0, -200), None, "ForestFog", "Lights")
fc = fog.component
fc.set_editor_property("fog_density", 0.012)
fc.set_editor_property("fog_height_falloff", 0.35)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.05, 0.07, 0.06, 1.0))
fc.set_volumetric_fog(True)

# exposure: the eye adaptation over-brightens sunlit stone and the shrine flame; pull the whole image down a little
ppv = spawn(unreal.PostProcessVolume, V(0, 0, 0), None, "Exposure", "Lights")
ppv.set_editor_property("unbound", True)
pp = ppv.get_editor_property("settings")
pp.set_editor_property("override_auto_exposure_bias", True)
pp.set_editor_property("auto_exposure_bias", -0.9)
ppv.set_editor_property("settings", pp)

# ---------------------------------------------------------------- ground and walls

box("Ground", -1700, 18400, -2300, 2300, -100, 0, MAT_GROUND, folder="Blockout")
# a worn dirt path down the middle of the route (thin, purely visual)
box("PathStrip", -1200, 17900, -160, 160, 0, 1, MAT_PATH, collide=False)

wall_x(-1500, -1500, 1500)                                    # start west
wall_y(1500, -1500, 1500)
wall_y(-1500, -1500, 1500)
wall_x(1500, -1500, 1500, [(0, OPEN_W)])                      # start -> path (open)
wall_y(500, 1500, 6000, [(3500, GATE_W)])                     # path north, opening to the secret alcove
wall_y(-500, 1500, 6000)
wall_x(3000, 500, 1500)                                       # alcove
wall_x(4000, 500, 1500)
wall_y(1500, 3000, 4000)
wall_x(6000, -1500, 1500, [(0, GATE_W)])                      # path -> glade (lock gate)
wall_y(1500, 6000, 9000)
wall_y(-1500, 6000, 9000)
wall_x(9000, -1500, 1500, [(0, GATE_W)])                      # glade -> courtyard (reward gate)
wall_y(700, 9000, 13000)
wall_y(-700, 9000, 13000)
wall_x(13000, -2000, 2000, [(0, GATE_W)])                     # courtyard -> shrine (puzzle gate)
wall_y(2000, 13000, 17000)
wall_y(-2000, 13000, 17000)
wall_x(17000, -2000, 2000, [(0, GATE_W)])                     # shrine -> goal (reward gate)
wall_y(500, 17000, 18200)
wall_y(-500, 17000, 18200)
wall_x(18200, -500, 500)
log(f"walls: {wall_count[0]} pieces")

# ---------------------------------------------------------------- forest dressing

# a dense ring of tall trees outside the walls (no collision: they are scenery above the wall line)
n_out = 0
x = -1800.0
while x < 18600:
    for side in (-1, 1):
        edge = 1500 if x < 1500 else (500 if x < 6000 else (1500 if x < 9000 else (700 if x < 13000 else (2000 if x < 17000 else 500))))
        for k in range(2):
            y = side * (edge + rng.uniform(250, 1400) + k * 600)
            tree(f"OuterTree_{n_out}", x + rng.uniform(-150, 150), y, rng.uniform(1300, 2200), rng.uniform(45, 80), collide=False)
            n_out += 1
    x += rng.uniform(450, 750)
for i, (tx, ty) in enumerate([(-2200, -900), (-2200, 300), (-2300, 1200), (18800, -300), (18700, 600)]):
    tree(f"EndTree_{i}", tx, ty, rng.uniform(1500, 2200), 70, collide=False)
    n_out += 1

# trees inside the rooms (collide: they are cover and obstacles), kept away from the path and doors
inner = [(-1100, -1100), (-1150, 1050), (900, 1150), (1000, -1150), (-300, 1250), (200, -1250),
         (2300, 330), (2700, -330), (4600, 340), (5300, -320),
         (6500, 1200), (6600, -1150), (8600, 1200), (8500, -1200), (7400, 1300), (7600, -1300),
         (13500, 1600), (13600, -1650), (16500, 1650), (16600, -1600), (14400, 1750), (16000, -1750)]
for i, (tx, ty) in enumerate(inner):
    tree(f"Tree_{i}", tx, ty, rng.uniform(1100, 1700), rng.uniform(40, 60))
log(f"trees: {n_out} outer, {len(inner)} inner")

# fallen logs and boulders on the path for silhouette
mesh_actor("FallenLog_A", CYLINDER, V(2900, -380, 45), V(0.9, 0.9, 4.0), MAT_BARK, R(yaw=20, pitch=90))
mesh_actor("Boulder_A", SPHERE, V(4900, 330, 60), V(1.8, 1.5, 1.2), MAT_ROCK)
mesh_actor("Boulder_B", SPHERE, V(-600, -1200, 60), V(2.2, 1.8, 1.3), MAT_ROCK)

# ---------------------------------------------------------------- room 0: start clearing

spawn(unreal.PlayerStart, V(-1000, 0, 100), R(), "PlayerStart")
box("StartShrine_Base", -250, 250, 900, 1300, 0, 80, MAT_RUIN)
mesh_actor("StartShrine_Pillar", CYLINDER, V(0, 1100, 260), V(0.6, 0.6, 3.6), MAT_RUIN)
mesh_actor("StartShrine_Lamp", SPHERE, V(0, 1100, 470), V(0.45, 0.45, 0.45), MAT_GOLD, collide=False)
point_light("StartShrine_Light", V(0, 1000, 480), 2500.0, unreal.LinearColor(1.0, 0.62, 0.25, 1.0), 1600.0)
sign("THE FORGOTTEN FOREST", V(1300, 0, 520), yaw=180.0, size=60.0)

# ---------------------------------------------------------------- room 1: path + secret alcove

secret_wall = spawn(BP["BP_BreakableWall"], V(3500, 500, 150), R(yaw=90), "SecretWall", "Mechanisms")
# a few cracks of light hint at the secret
point_light("Alcove_Light", V(3500, 1100, 250), 1500.0, unreal.LinearColor(1.0, 0.7, 0.3, 1.0), 800.0)
secret = spawn(unreal.NagaraRouteGoal, V(3500, 1050, 110), R(), "SecretRelic", "Mechanisms")
secret.set_editor_property("is_secret", True)
secret.get_editor_property("relic").set_material(0, MAT_EMERALD)

# ---------------------------------------------------------------- room 2: raider glade

glade_gate_in = gate("Gate_GladeIn", 6000, 0)
glade_gate_out = gate("Gate_GladeOut", 9000, 0)
mesh_actor("Glade_Stone_A", CUBE, V(7300, 600, 60), V(1.6, 1.0, 1.2), MAT_RUIN, R(yaw=25))
mesh_actor("Glade_Stone_B", CUBE, V(7900, -700, 50), V(1.2, 1.4, 1.0), MAT_RUIN, R(yaw=-15))
raider_a = spawn(RAIDER, V(8000, -400, 100), R(yaw=180), "GladeRaider_A", "Enemies")
raider_b = spawn(RAIDER, V(8200, 450, 100), R(yaw=180), "GladeRaider_B", "Enemies")
for r in (raider_a, raider_b):
    r.set_editor_property("passive", True)
glade_enc = spawn(unreal.NagaraEncounter, V(7500, 0, 300), R(), "Encounter_Glade", "Mechanisms")
glade_enc.get_editor_property("trigger").set_editor_property("box_extent", V(900, 1100, 300))
glade_enc.set_editor_property("enemies", [raider_a, raider_b])
glade_enc.set_editor_property("lock_gates", [glade_gate_in])
glade_enc.set_editor_property("reward_gates", [glade_gate_out])

# ---------------------------------------------------------------- room 3: ruined courtyard

spikes = []
for i, yy in enumerate((-450, -150, 150, 450)):
    s = spawn(unreal.NagaraSpikeTrap, V(10000, yy, 80), R(), f"SpikeTrap_{i}", "Traps")
    s.set_editor_property("cycle_offset", 0.85 * i)
    s.get_editor_property("base").set_material(0, MAT_RUIN)
    for spike in s.get_editor_property("spikes"):
        spike.set_material(0, MAT_DANGER)
    spikes.append(s)
swing = spawn(unreal.NagaraSwingTrap, V(11000, 0, 0), R(), "SwingTrap", "Traps")
swing.get_editor_property("log").set_material(0, MAT_BARK)
swing.get_editor_property("rope").set_material(0, MAT_ROPE)
# the beam the log hangs from
box("SwingBeam", 10900, 11100, -700, 700, 640, 700, MAT_BARK)
for i, (px, py) in enumerate([(9500, 520), (10500, -540), (12000, -520), (12700, -540)]):
    h = rng.uniform(250, 520)
    mesh_actor(f"RuinPillar_{i}", CYLINDER, V(px, py, h / 2), V(0.7, 0.7, h / 100.0), MAT_RUIN)

block = spawn(BP["BP_PushableBlock"], V(11900, 300, 76), R(), "PuzzleBlock", "Mechanisms")
no_nav(block.get_editor_property("mesh"), "PuzzleBlock")
puzzle_gate = gate("Gate_Puzzle", 13000, 0)
plate = spawn(BP["BP_PressurePlate"], V(12550, 300, 0), R(), "PuzzlePlate", "Mechanisms")
plate.set_editor_property("targets", [puzzle_gate])
plate.set_editor_property("latch", True)
sign("PUSH THE STONE", V(12550, 300, 260), yaw=180.0, size=35.0)

# ---------------------------------------------------------------- room 4: the forgotten shrine (landmark)

box("Dais", 14600, 15800, -600, 600, 0, 40, MAT_RUIN)
box("Dais_Step", 14450, 14600, -400, 400, 0, 20, MAT_RUIN)
for i, (px, py) in enumerate([(14700, -500), (14700, 500), (15700, -500), (15700, 500)]):
    mesh_actor(f"Shrine_Column_{i}", CYLINDER, V(px, py, 40 + 350), V(0.8, 0.8, 7.0), MAT_RUIN)
box("Shrine_Lintel_N", 14600, 15800, 420, 580, 740, 840, MAT_RUIN)
box("Shrine_Lintel_S", 14600, 15800, -580, -420, 740, 840, MAT_RUIN)
mesh_actor("Shrine_Flame_Pillar", CYLINDER, V(15500, 0, 40 + 300), V(0.9, 0.9, 6.0), MAT_GOLD)
mesh_actor("Shrine_Flame_Orb", SPHERE, V(15500, 0, 720), V(1.2, 1.2, 1.2), MAT_GOLD, collide=False)
point_light("Shrine_Flame_Light", V(15500, 0, 760), 6000.0, unreal.LinearColor(1.0, 0.5, 0.15, 1.0), 3500.0)
mesh_actor("BrokenArch_L", CUBE, V(16300, -900, 400), V(0.8, 0.8, 8.0), MAT_RUIN, R(roll=8))
mesh_actor("BrokenArch_R", CUBE, V(16300, 900, 300), V(0.8, 0.8, 6.0), MAT_RUIN, R(roll=-14))

warden = spawn(RAIDER, V(16200, 0, 130), R(yaw=180), "ShrineWarden", "Enemies")
warden.set_actor_scale3d(V(1.25, 1.25, 1.25))
warden.set_editor_property("passive", True)
for prop, value in (("max_hp", 220.0), ("max_poise", 60.0), ("swing_damage", 18.0), ("charged_swing_damage", 28.0), ("guard_chance", 0.4)):
    warden.set_editor_property(prop, value)
goal_gate = gate("Gate_Goal", 17000, 0)
shrine_enc = spawn(unreal.NagaraEncounter, V(15000, 0, 300), R(), "Encounter_Shrine", "Mechanisms")
shrine_enc.get_editor_property("trigger").set_editor_property("box_extent", V(1200, 1500, 300))
shrine_enc.set_editor_property("enemies", [warden])
shrine_enc.set_editor_property("reward_gates", [goal_gate])
shrine_enc.set_editor_property("start_title", unreal.Text("THE WARDEN AWAKENS"))
shrine_enc.set_editor_property("start_objective", unreal.Text("Defeat the shrine warden"))
shrine_enc.set_editor_property("cleared_objective", unreal.Text("Claim the Ember Relic beyond the shrine"))

goal = spawn(unreal.NagaraRouteGoal, V(17700, 0, 120), R(), "GoalRelic", "Mechanisms")
goal.get_editor_property("relic").set_material(0, MAT_GOLD)

# ---------------------------------------------------------------- room modules (metadata + bounds + sockets)

ROOMS = [
    # index, type, x0, x1, y half-width, entrance x, exit x, name, subtitle, objective, difficulty, tags
    (0, unreal.NagaraRoomType.START, -1500, 1500, 1500, -1000, 1500, "THE FORGOTTEN FOREST", "Moss-covered stones and faded banner staves",
     "Follow the old path east", 1, ["StartShrine"]),
    (1, unreal.NagaraRoomType.PATH, 1500, 6000, 500, 1800, 6000, "WHISPERING PATH", "Cracked stone hides old secrets",
     "Follow the path  (a charged heavy breaks cracked walls)", 1, []),
    (2, unreal.NagaraRoomType.COMBAT, 6000, 9000, 1500, 6400, 9000, "RAIDER GLADE", "Raiders hunt these woods",
     "Cross the glade", 2, []),
    (3, unreal.NagaraRoomType.TRAP_PUZZLE, 9000, 13000, 700, 9300, 13000, "RUINED COURTYARD", "Mind the old traps",
     "Get past the traps, then push the stone onto the plate", 2, []),
    (4, unreal.NagaraRoomType.LANDMARK, 13000, 17000, 2000, 13400, 17000, "THE FORGOTTEN SHRINE", "A flame that never went out",
     "Approach the shrine", 3, ["ForgottenShrine", "Landmark"]),
]
rooms = []
for idx, rtype, x0, x1, hw, ex, xx, name, sub, obj, diff, tags in ROOMS:
    cx = (x0 + x1) / 2.0
    room = spawn(unreal.NagaraRoomModule, V(cx, 0, 400), R(), f"Room_{idx}_{name.title().replace(' ', '')}", "Rooms")
    room.get_editor_property("bounds").set_editor_property("box_extent", V((x1 - x0) / 2.0 - 60, hw - 60, 400))
    room.set_editor_property("route_index", idx)
    room.set_editor_property("room_type", rtype)
    room.set_editor_property("difficulty", diff)
    room.set_editor_property("display_name", unreal.Text(name))
    room.set_editor_property("subtitle", unreal.Text(sub))
    room.set_editor_property("objective", unreal.Text(obj))
    room.set_editor_property("landmark_tags", tags)
    # sockets are relative to the room actor at (cx, 0, 400); X points into (entrance) / out of (exit) the room
    room.set_editor_property("entrances", [unreal.Transform(location=V(ex - cx, 0, -400), rotation=R(), scale=V(1, 1, 1))])
    room.set_editor_property("exits", [unreal.Transform(location=V(xx - cx, 0, -400), rotation=R(), scale=V(1, 1, 1))])
    rooms.append(room)

# ---------------------------------------------------------------- navigation, check, game mode

nav_vol = spawn(unreal.NavMeshBoundsVolume, V(8350, 0, 300), None, "NavBounds")
nav_vol.set_actor_scale3d(V(210, 50, 8))

check = spawn(unreal.NagaraRouteCheck, V(0, 0, 0), None, "RouteCheck")
for prop, value in (("glade_encounter", glade_enc), ("shrine_encounter", shrine_enc), ("puzzle_plate", plate),
                    ("puzzle_block", block), ("puzzle_gate", puzzle_gate), ("secret_wall", secret_wall),
                    ("secret_relic", secret), ("spike_trap", spikes[1]), ("swing_trap", swing), ("goal", goal)):
    check.set_editor_property(prop, value)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())

levels.save_current_level()
total = len(actors.get_all_level_actors())
log(f"route saved: {MAP_PATH} ({total} actors, {len(rooms)} rooms). Bake the navmesh next with build_navmesh.py.")
log("DONE")
