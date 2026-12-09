"""NAGARA - humanized locomotion asset settings (Grok Bot, 2026-11-17). Reproducible; safe to re-run.
Locomotion blend space the hero's anim blueprint actually uses (EW_BS_Idle_Walk_Run1):
  - Speed/Direction input smoothing (no snapping when the stick or speed changes),
  - Axis To Scale Animation = Speed: above the top sample the clips play faster in proportion, so sprinting at
    700 cm/s scales the jog instead of clamping it. (2026-11-30: hero_gait_fix.py moved the jog row from 600 to the
    clip's real 481 cm/s and ended the Speed axis there; this script leaves the samples alone.)
The walk/jog clips already carry L/R foot sync markers, so samples blend foot-in-phase.
Also logs the hero Blueprint's movement values so we can confirm the C++ defaults reach it."""
import unreal
def log(m): unreal.log("NAGARA: " + str(m))
BS = "/Game/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run1"
bs = unreal.load_asset(BS)
if bs is None:
    raise RuntimeError("blend space missing: " + BS)
axes = list(bs.get_editor_property("blend_parameters"))
names = [str(a.get_editor_property("display_name")) for a in axes]
log("blend space axes %s ranges %s" % (names, [(a.get_editor_property("min"), a.get_editor_property("max")) for a in axes]))
interp = list(bs.get_editor_property("interpolation_param"))
want = {"Direction": 0.15, "Speed": 0.20}
etype = getattr(unreal.FilterInterpolationType, "BSIT_EXP_DECAY", None)
for i, n in enumerate(names):
    if n in want and i < len(interp):
        interp[i].set_editor_property("interpolation_time", want[n])
        if etype is not None:
            interp[i].set_editor_property("interpolation_type", etype)
bs.set_editor_property("interpolation_param", interp)
speed_axis = names.index("Speed") if "Speed" in names else 1
axis_enum = [unreal.BlendSpaceAxis.BSA_X, unreal.BlendSpaceAxis.BSA_Y][speed_axis]
try:
    bs.set_editor_property("axis_to_scale_animation", axis_enum)
except Exception as e:
    log("axis_to_scale_animation not settable: %s" % e)
bs.set_editor_property("target_weight_interpolation_speed_per_sec", 5.0)
unreal.EditorAssetLibrary.save_loaded_asset(bs, False)
ip = bs.get_editor_property("interpolation_param")
log("blend space saved: interp %s, axis_to_scale_animation %s, weight speed %s" % (
    [(round(ip[i].get_editor_property("interpolation_time"), 2), str(ip[i].get_editor_property("interpolation_type"))) for i in range(len(names))],
    bs.get_editor_property("axis_to_scale_animation"), bs.get_editor_property("target_weight_interpolation_speed_per_sec")))
bp = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
mv = unreal.get_default_object(bp.generated_class()).get_editor_property("character_movement")
log("hero movement: " + ", ".join("%s=%s" % (n, mv.get_editor_property(n)) for n in
    ["max_acceleration", "braking_deceleration_walking", "ground_friction", "braking_friction_factor", "rotation_rate", "gravity_scale", "jump_z_velocity", "air_control"]))
log("DONE")
