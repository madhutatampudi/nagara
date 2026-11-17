"""Build /Game/Maps/Test/Lvl_HeroShowcase: the hero on a floor in studio-style lights, playing a retargeted clip, with a camera.
Run headless: run_game.ps1 -Script hero_showcase.py   Look: UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_HeroShowcase
Tunable at the top: which clip plays, light strengths.
"""
import unreal

CLIP = "/Game/Characters/EternalWarrior/Anims/EW_MM_Idle"
MAP = "/Game/Maps/Test/Lvl_HeroShowcase"
eas = unreal.EditorActorSubsystem()
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lvl = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def log(msg):
    unreal.log("NAGARA: " + msg)


if assets.does_asset_exist(MAP):
    assets.delete_asset(MAP)
lvl.new_level(MAP)


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0)):
    return eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))


# floor: a flat dark slab
floor = spawn(unreal.StaticMeshActor, (0, 0, -2))
floor.static_mesh_component.set_static_mesh(assets.load_asset("/Engine/BasicShapes/Plane"))
floor.set_actor_scale3d(unreal.Vector(20, 20, 1))
# hero
hero = spawn(unreal.SkeletalMeshActor, (0, 0, 0), (0, 0, 0))
comp = hero.skeletal_mesh_component
comp.set_skeletal_mesh_asset(assets.load_asset("/Game/Characters/EternalWarrior/EW_Hero_Body"))
anim = assets.load_asset(CLIP)
if anim:
    comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
    comp.set_animation(anim)
    comp.play(True)
    log("playing " + CLIP)
else:
    log("clip not found: " + CLIP)
hero.set_actor_label("EW_Hero")
# lights: key (warm, side), fill (cool, weak), rim (emerald-teal, behind), soft sky
key = spawn(unreal.DirectionalLight, (0, 0, 400), (-35, 40, 0))
key.light_component.set_editor_property("intensity", 5.0)
key.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
key.light_component.set_editor_property("light_color", unreal.Color(255, 226, 190, 255))
for loc, color, inten in (((-250, -250, 200), unreal.Color(140, 190, 255, 255), 600.0), ((200, 300, 220), unreal.Color(255, 235, 200, 255), 900.0)):
    pl = spawn(unreal.PointLight, loc)
    pl.light_component.set_editor_property("intensity", inten)
    pl.light_component.set_editor_property("light_color", color)
    pl.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    pl.light_component.set_editor_property("attenuation_radius", 1200.0)
sky = spawn(unreal.SkyLight, (0, 0, 300))
sky.light_component.set_editor_property("intensity", 1.0)
sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
# fixed exposure so the lights do not auto-brighten the scene
ppv = spawn(unreal.PostProcessVolume, (0, 0, 0))
ppv.set_editor_property("unbound", True)
st = ppv.settings
for flag, val in (("override_auto_exposure_method", None), ("override_auto_exposure_min_brightness", None), ("override_auto_exposure_max_brightness", None), ("override_auto_exposure_bias", None)):
    st.set_editor_property(flag, True)
st.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
st.set_editor_property("auto_exposure_min_brightness", 1.0)
st.set_editor_property("auto_exposure_max_brightness", 1.0)
st.set_editor_property("auto_exposure_bias", 0.0)
ppv.settings = st
# camera: in front, slightly below the face, looking at the chest
cam = spawn(unreal.CameraActor, (0, 330, 140), (0, 0, -90))
cam.camera_component.set_editor_property("field_of_view", 40.0)
cam.set_editor_property("auto_activate_for_player", unreal.AutoReceiveInput.PLAYER0)
cam.set_actor_rotation(unreal.Rotator(0, 0, -90), False)
spawn(unreal.PlayerStart, (-3000, 0, 100))   # far away so the default pawn is out of the shot
lvl.save_current_level()
log("DONE " + MAP)
