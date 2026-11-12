"""NAGARA Phase 1 - create sprint/zoom input actions, map keys, wire them into the player Blueprint.

Idempotent: safe to run more than once.
Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path to this file>" -unattended -nullrhi
"""
import unreal

ACTIONS_DIR = "/Game/Input/Actions"
IMC_PATH = "/Game/Input/IMC_Default"
BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("NAGARA: " + msg)


def get_or_create_action(name, value_type):
    path = f"{ACTIONS_DIR}/{name}"
    if assets.does_asset_exist(path):
        action = assets.load_asset(path)
        log(f"{name} exists")
    else:
        factory = unreal.InputAction_Factory() if hasattr(unreal, "InputAction_Factory") else None
        action = tools.create_asset(name, ACTIONS_DIR, unreal.InputAction, factory)
        log(f"{name} created")
    action.set_editor_property("value_type", value_type)
    assets.save_loaded_asset(action, False)
    return action


def make_key(name):
    key = unreal.Key()
    key.import_text(name)
    return key


def existing_pairs(imc):
    pairs = set()
    # UE 5.8 stores mappings in DefaultKeyMappings; the old 'mappings' property is deprecated and empty
    mappings = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
    for m in mappings:
        act = m.get_editor_property("action")
        key = m.get_editor_property("key")
        pairs.add((act.get_name() if act else "", key.export_text()))
    return pairs


sprint = get_or_create_action("IA_Sprint", unreal.InputActionValueType.BOOLEAN)
zoom = get_or_create_action("IA_Zoom", unreal.InputActionValueType.AXIS1D)

imc = assets.load_asset(IMC_PATH)
have = existing_pairs(imc)
log(f"IMC_Default has {len(have)} mappings before edit")
for action, key_name in ((sprint, "LeftShift"), (sprint, "Gamepad_LeftThumbstick"), (zoom, "MouseWheelAxis")):
    key = make_key(key_name)
    if (action.get_name(), key.export_text()) in have:
        log(f"mapping {action.get_name()} <- {key_name} already present")
        continue
    imc.map_key(action, key)
    log(f"mapped {action.get_name()} <- {key.export_text()}")
assets.save_loaded_asset(imc, False)
log(f"IMC_Default has {len(existing_pairs(imc))} mappings after edit")

bp = assets.load_asset(BP_PATH)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("sprint_action", sprint)
cdo.set_editor_property("zoom_action", zoom)
bp.modify()
assets.save_loaded_asset(bp, False)
log(f"BP sprint_action={cdo.get_editor_property('sprint_action').get_name()} zoom_action={cdo.get_editor_property('zoom_action').get_name()}")

# Report effective values so Blueprint overrides of the new C++ defaults are visible
boom = cdo.get_editor_property("camera_boom")
move = cdo.get_editor_property("character_movement")
log("BP effective camera: arm=%s socket_offset=%s lag=%s lag_speed=%s rot_lag=%s collision=%s" % (
    boom.get_editor_property("target_arm_length"), boom.get_editor_property("socket_offset"),
    boom.get_editor_property("enable_camera_lag"), boom.get_editor_property("camera_lag_speed"),
    boom.get_editor_property("enable_camera_rotation_lag"), boom.get_editor_property("do_collision_test")))
log("BP effective movement: max_walk=%s min_analog=%s rotation_rate=%s max_accel=%s braking=%s" % (
    move.get_editor_property("max_walk_speed"), move.get_editor_property("min_analog_walk_speed"),
    move.get_editor_property("rotation_rate"), move.get_editor_property("max_acceleration"),
    move.get_editor_property("braking_deceleration_walking")))
log("DONE")
