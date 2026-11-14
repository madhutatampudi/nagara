"""NAGARA map generation v2 - the ground material and the terrain test map.

M_NagaraGround blends the project's scanned ground sets by the vertex colour the terrain tiles carry:
R = bare rock (steep slopes), G = trodden earth (pads), B = wet (near water), A = height 0..1.
Grass is sampled at two scales and varied by soft noise, so no tiling pattern shows over open land.

Test/Lvl_TerrainTest: sun, sky, fog, a navigation box that follows the hero, and an ANagaraTerrain that builds
seed 1234 when play begins. Bake its navmesh dynamic afterwards:
  run_game.ps1 -Script phase5_terrain.py
  run_game.ps1 -Nav /Game/Maps/Test/Lvl_TerrainTest -Dynamic
  run_game.ps1 -Check /Game/Maps/Test/Lvl_TerrainTest -Flag NagaraTerrainCheck
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MP = unreal.MaterialProperty

MAT_DIR = "/Game/World/Materials"
TEX = "/Game/World/Textures"
MAP_PATH = "/Game/Maps/Test/Lvl_TerrainTest"


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x=0.0, y=0.0, z=0.0):
    return unreal.Vector(x, y, z)


def R(pitch=0.0, yaw=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


# ------------------------------------------------------------------ M_NagaraGround

PATH = MAT_DIR + "/M_NagaraGround"
if assets.does_asset_exist(PATH):
    m = unreal.load_asset(PATH)
    mel.delete_all_material_expressions(m)
else:
    m = tools.create_asset("M_NagaraGround", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


def node(cls, x, y):
    return mel.create_material_expression(m, cls, x, y)


def link(a, out, b, inp):
    if not mel.connect_material_expressions(a, out, b, inp):
        raise RuntimeError(f"could not connect {a.get_name()}[{out}] -> {b.get_name()}[{inp}]")


def scalar(name, value, x=-2400, y=0):
    e = node(unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


def colour(name, rgb, x=-2400, y=0):
    e = node(unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    return e


def binary(cls, a, b, x, y, a_out="", b_out=""):
    e = node(cls, x, y)
    link(a, a_out, e, "A")
    link(b, b_out, e, "B")
    return e


def lerp(a, b, alpha, x, y, alpha_out=""):
    e = node(unreal.MaterialExpressionLinearInterpolate, x, y)
    link(a, "", e, "A")
    link(b, "", e, "B")
    link(alpha, alpha_out, e, "Alpha")
    return e


world = node(unreal.MaterialExpressionWorldPosition, -2800, 0)
xy = node(unreal.MaterialExpressionComponentMask, -2600, 0)
for c, on in (("r", True), ("g", True), ("b", False), ("a", False)):
    xy.set_editor_property(c, on)
link(world, "", xy, "")


def uv(tile_param, x, y):
    return binary(unreal.MaterialExpressionDivide, xy, tile_param, x, y)


def sample(tex_name, uvs, sampler, x, y):
    e = node(unreal.MaterialExpressionTextureSample, x, y)
    e.set_editor_property("texture", unreal.load_asset(f"{TEX}/{tex_name}"))
    e.set_editor_property("sampler_type", sampler)
    link(uvs, "", e, "UVs")
    return e


COL = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
NRM = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
MSK = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS

uv_grass = uv(scalar("GrassTile", 380.0, y=-900), -2200, -900)
uv_grass_far = uv(scalar("GrassTileFar", 1430.0, y=-800), -2200, -800)
uv_dirt = uv(scalar("DirtTile", 320.0, y=-300), -2200, -300)
uv_rock = uv(scalar("RockTile", 520.0, y=300), -2200, 300)

grass_d = sample("T_forest_floor_D", uv_grass, COL, -1900, -1000)
grass_far_d = sample("T_forest_floor_D", uv_grass_far, COL, -1900, -800)
grass_n = sample("T_forest_floor_N", uv_grass, NRM, -1900, -600)
grass_arm = sample("T_forest_floor_ARM", uv_grass, MSK, -1900, -450)
dirt_d = sample("T_stony_dirt_path_D", uv_dirt, COL, -1900, -300)
dirt_n = sample("T_stony_dirt_path_N", uv_dirt, NRM, -1900, -150)
dirt_arm = sample("T_stony_dirt_path_ARM", uv_dirt, MSK, -1900, 0)
rock_d = sample("T_mossy_rock_D", uv_rock, COL, -1900, 200)
rock_n = sample("T_mossy_rock_N", uv_rock, NRM, -1900, 350)
rock_arm = sample("T_mossy_rock_ARM", uv_rock, MSK, -1900, 500)

# soft variation over tens of metres: two greens, and a little light and dark
noise = node(unreal.MaterialExpressionNoise, -1900, -1300)
noise.set_editor_property("scale", 0.0012)
noise.set_editor_property("levels", 3)
noise.set_editor_property("output_min", 0.0)
noise.set_editor_property("output_max", 1.0)  # with nothing plugged in, the noise reads the world position

grass_mix = lerp(grass_d, grass_far_d, scalar("FarGrassShare", 0.45, y=-700), -1600, -900)
grass_desat = node(unreal.MaterialExpressionDesaturation, -1450, -900)
link(grass_mix, "", grass_desat, "")
link(scalar("GrassDesaturation", 0.35, y=-650), "", grass_desat, "Fraction")
tint = lerp(colour("GrassTintA", (0.36, 0.50, 0.27), y=-1200), colour("GrassTintB", (0.44, 0.50, 0.24), y=-1100), noise, -1450, -1150)
grass = binary(unreal.MaterialExpressionMultiply, grass_desat, tint, -1250, -900)
dirt = binary(unreal.MaterialExpressionMultiply, dirt_d, scalar("DirtBrightness", 0.75, y=-250), -1600, -300)
mud = binary(unreal.MaterialExpressionMultiply, dirt_d, colour("MudTint", (0.30, 0.25, 0.20), y=-200), -1600, -200)
rock = binary(unreal.MaterialExpressionMultiply, rock_d, scalar("RockBrightness", 0.9, y=250), -1600, 200)

vc = node(unreal.MaterialExpressionVertexColor, -1300, -50)
base = lerp(grass, dirt, vc, -1000, -600, "G")
wet_amount = binary(unreal.MaterialExpressionMultiply, vc, scalar("WetStrength", 0.85, y=-100), -1150, -100, a_out="B")
base = lerp(base, mud, wet_amount, -850, -500)
base = lerp(base, rock, vc, -700, -400, "R")
shade = lerp(scalar("ShadeLow", 0.85, y=-1350), scalar("ShadeHigh", 1.1, y=-1300), noise, -900, -1250)
base = binary(unreal.MaterialExpressionMultiply, base, shade, -500, -400)
mel.connect_material_property(base, "", MP.MP_BASE_COLOR)

nrm = lerp(grass_n, dirt_n, vc, -1000, 0, "G")
nrm = lerp(nrm, rock_n, vc, -800, 50, "R")
mel.connect_material_property(nrm, "", MP.MP_NORMAL)


def channel(tex, ch, x, y):
    e = node(unreal.MaterialExpressionComponentMask, x, y)
    for c in ("r", "g", "b", "a"):
        e.set_editor_property(c, c == ch)
    link(tex, "", e, "")
    return e


rough = lerp(channel(grass_arm, "g", -1300, 400), channel(dirt_arm, "g", -1300, 450), vc, -1000, 400, "G")
rough = lerp(rough, channel(rock_arm, "g", -1300, 500), vc, -800, 450, "R")
# wet ground shines a little
rough = lerp(rough, scalar("WetRoughness", 0.35, y=600), wet_amount, -650, 450)
mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
ao = lerp(channel(grass_arm, "r", -1300, 700), channel(rock_arm, "r", -1300, 750), vc, -1000, 700, "R")
mel.connect_material_property(ao, "", MP.MP_AMBIENT_OCCLUSION)

mel.layout_material_expressions(m)
mel.recompile_material(m)
assets.save_loaded_asset(m, False)
log("M_NagaraGround built")

# ------------------------------------------------------------------ the test map

if assets.does_asset_exist(MAP_PATH):
    if not levels.load_level(MAP_PATH):
        raise RuntimeError("could not open " + MAP_PATH)
    old = [a for a in actors.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
    actors.destroy_actors(old)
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


sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 3000), R(yaw=-35, pitch=-34), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 5.0)
sun.light_component.set_light_color(unreal.LinearColor(1.0, 0.89, 0.71, 1.0))
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 1500), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
sky.light_component.set_editor_property("intensity", 0.8)
fog = spawn(unreal.ExponentialHeightFog, V(0, 0, -200), None, "Fog")
fog.component.set_editor_property("fog_density", 0.006)
fog.component.set_editor_property("fog_height_falloff", 0.08)
ppv = spawn(unreal.PostProcessVolume, V(0, 0, 0), None, "Exposure")
ppv.set_editor_property("unbound", True)
pp = ppv.get_editor_property("settings")
pp.set_editor_property("override_auto_exposure_bias", True)
pp.set_editor_property("auto_exposure_bias", -0.9)
ppv.set_editor_property("settings", pp)

# the hero starts high and is put on the start pad once the ground exists
spawn(unreal.PlayerStart, V(9000, 0, 6000), R(), "PlayerStart")

# navigation is built only inside this box; the terrain moves it to follow the hero (240 m across, 80 m tall)
nav = movable(spawn(unreal.NavMeshBoundsVolume, V(9000, 0, 0), None, "TerrainNavBox"))
nav.set_actor_scale3d(V(120, 120, 40))
nav.set_editor_property("tags", [unreal.Name("TerrainNav")])

terrain = spawn(unreal.NagaraTerrain, V(0, 0, 0), None, "Terrain")
terrain.set_editor_property("ground_mat", m)
terrain.set_editor_property("water_mat", unreal.load_asset(MAT_DIR + "/M_NagaraWater"))
terrain.set_editor_property("standalone_seed", 1234)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())
levels.save_current_level()
log(f"terrain test map saved: {MAP_PATH}. Bake its navmesh next (dynamic).")
log("DONE")
