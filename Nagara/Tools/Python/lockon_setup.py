"""NAGARA hard target lock: create IA_LockOn, map MiddleMouseButton + Gamepad_RightThumbstick in IMC_Default,
wire BP_ThirdPersonCharacter's LockOnAction. Idempotent. Run after building C++ (Map script command in CLAUDE.md)."""
import unreal


def log(msg):
    unreal.log("NAGARA: " + str(msg))


ASSETS = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

path = "/Game/Input/Actions/IA_LockOn"
if ASSETS.does_asset_exist(path):
    act = ASSETS.load_asset(path)
else:
    act = TOOLS.create_asset("IA_LockOn", "/Game/Input/Actions", unreal.InputAction, unreal.InputAction_Factory())
act.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ASSETS.save_loaded_asset(act, False)

imc = ASSETS.load_asset("/Game/Input/IMC_Default")
keys = ["MiddleMouseButton", "Gamepad_RightThumbstick"]
mappings = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
for m in mappings:
    a = m.get_editor_property("action")
    k = m.get_editor_property("key").export_text()
    log(f"existing mapping {a.get_name() if a else None} <- {k}")
have = {(m.get_editor_property("action").get_name() if m.get_editor_property("action") else "", m.get_editor_property("key").export_text()) for m in mappings}
for kn in keys:
    key = unreal.Key()
    key.import_text(kn)
    if ("IA_LockOn", key.export_text()) not in have:
        imc.map_key(act, key)
        log(f"mapped IA_LockOn <- {kn}")
ASSETS.save_loaded_asset(imc, False)

bp = ASSETS.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("lock_on_action", act)
bp.modify()
ASSETS.save_loaded_asset(bp, False)
log("DONE: BP_ThirdPersonCharacter.lock_on_action = IA_LockOn")
