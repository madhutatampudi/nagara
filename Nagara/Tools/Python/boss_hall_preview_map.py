"""NAGARA boss hall kit look-dev map: /Game/World/City/BossHall/Lvl_BossHallPreview (PLACEHOLDER; only touches new assets).

A stone wall and floor, two wall torches with their flame cards and warm point lights, a brazier, a banner, a relief, a grate, a
chain and the dais, lit only by the fire plus a faint sky fill. Cameras POICam_Boss_<view> for Tools/Python/poi_shot_editor.py:
  UnrealEditor.exe Nagara.uproject /Game/World/City/BossHall/Lvl_BossHallPreview "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/poi_shot_editor.py"
  (env POI_SHOT_FILTER=Boss)  -> Saved/Screenshots/WindowsEditor/poi_ue_Boss_<view>.png
Run this script headless first (PowerShell):  Tools/run_game.ps1 -Script boss_hall_preview_map.py
Blender (x, y, z) m -> Unreal (100x, -100y, 100z) cm.
Light values (the placement pass should use the same): torch point light 12 cd, 2200 K, attenuation 700 cm, source radius 5 cm,
no shadow, at SOCKET_Light; brazier 35 cd, attenuation 1100 cm.
"""
import unreal

MAP = "/Game/World/City/BossHall/Lvl_BossHallPreview"
B = "/Game/World/City/BossHall"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lvl = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
V = unreal.Vector
R = unreal.Rotator


def mesh(name):
    return assets.load_asset(f"{B}/{name}/{name}")


def spawn_mesh(sm, loc, yaw=0.0, scale=(1, 1, 1), label=None, mat=None):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, V(*loc), R(0, yaw, 0))
    comp = a.static_mesh_component
    comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    comp.set_static_mesh(sm)
    a.set_actor_scale3d(V(*scale))
    if mat:
        comp.set_material(0, mat)
    if label:
        a.set_actor_label(label)
    return a


def fire_light(loc, cd, radius, label):
    a = eas.spawn_actor_from_class(unreal.PointLight, V(*loc))
    c = a.point_light_component
    c.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    c.set_editor_property("intensity", cd)
    c.set_editor_property("use_temperature", True)
    c.set_editor_property("temperature", 2200.0)
    c.set_editor_property("attenuation_radius", radius)
    c.set_editor_property("source_radius", 5.0)
    c.set_editor_property("cast_shadows", False)
    a.set_actor_label(label)


def camera(label, eye, target):
    cam = eas.spawn_actor_from_class(unreal.CameraActor, V(*eye))
    d = V(target[0] - eye[0], target[1] - eye[1], target[2] - eye[2])
    cam.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(V(*eye), V(*target)), False)
    cam.set_actor_label(label)


if assets.does_asset_exist(MAP):
    assets.delete_asset(MAP)
lvl.new_level(MAP)
cube = unreal.load_asset("/Engine/BasicShapes/Cube")
stone = assets.load_asset("/Game/World/City/Materials/MI_City_StoneTrim")
spawn_mesh(cube, (-1000, 0, -10), 0, (30, 24, 0.2), "BossFloor", stone)
spawn_mesh(cube, (25, 0, 600), 0, (0.5, 24, 12), "BossWall", stone)

torch, flame = mesh("SM_Boss_Torch_Wall_A"), mesh("SM_Boss_FlameCard")
for i, y in enumerate((-300, 300)):
    spawn_mesh(torch, (0, y, 230), 0, label=f"BossTorch{i}")
    spawn_mesh(flame, (-46.6, y, 230 + 60.7), 37.0 * i, label=f"BossFlame{i}")
    fire_light((-58.1, y, 230 + 78.8 + 12), 12.0, 700.0, f"BossTorchLight{i}")
brazier = mesh("SM_Boss_Brazier_Tall_A")
spawn_mesh(brazier, (-450, 0, 0), 0, label="BossBrazier")
spawn_mesh(flame, (-450, 0, 127), 20.0, (1.4, 1.4, 1.4), "BossBrazierFlame")
fire_light((-450, 0, 180), 35.0, 1100.0, "BossBrazierLight")
spawn_mesh(mesh("SM_Boss_Banner_Torn_A"), (0, 0, 520), 0, label="BossBanner")
spawn_mesh(mesh("SM_Boss_WallRelief_A"), (0, -650, 0), 0, label="BossReliefA")
spawn_mesh(mesh("SM_Boss_WallRelief_B"), (0, 650, 0), 0, label="BossReliefB")
spawn_mesh(mesh("SM_Boss_Grate_BackDoor_A"), (0, -1000, 0), 0, label="BossGrate")
spawn_mesh(mesh("SM_Boss_Chain_Hang_A"), (-200, 250, 800), 0, label="BossChain")
spawn_mesh(mesh("SM_Boss_Dais_Altar_A"), (-1200, 0, 0), 0, label="BossDais")
spawn_mesh(mesh("SM_Boss_Rubble_A"), (-120, -450, 0), 0, label="BossRubble")

sky = eas.spawn_actor_from_class(unreal.SkyLight, V(0, 0, 800))
sky.light_component.set_editor_property("intensity", 0.25)
sky.light_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property("real_time_capture", True)
unreal.log("NAGARA: BOSS_PREVIEW map actors spawned")

camera("POICam_Boss_torch", (-250, -150, 260), (-40, 0, 262))
camera("POICam_Boss_hall", (-1700, 0, 260), (0, 0, 330))
camera("POICam_Boss_brazier", (-900, -250, 150), (-450, 0, 120))
lvl.save_current_level()
unreal.log(f"NAGARA: BOSS_PREVIEW saved {MAP}")
