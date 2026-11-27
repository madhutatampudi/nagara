"""NAGARA Story Setup - wire IA_Interact / IA_Pause inputs and configure Lvl_Mission1 for playable Story Act I.

Idempotent. Run headless after building C++:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal


def log(msg):
    unreal.log("NAGARA: " + str(msg))


ASSETS = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def get_or_create_action(name, value_type):
    path = f"/Game/Input/Actions/{name}"
    if ASSETS.does_asset_exist(path):
        act = ASSETS.load_asset(path)
    else:
        factory = unreal.InputAction_Factory() if hasattr(unreal, "InputAction_Factory") else None
        act = TOOLS.create_asset(name, "/Game/Input/Actions", unreal.InputAction, factory)
    act.set_editor_property("value_type", value_type)
    ASSETS.save_loaded_asset(act, False)
    return act


def make_key(name):
    k = unreal.Key()
    k.import_text(name)
    return k


def existing_pairs(imc):
    pairs = set()
    mappings = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
    for m in mappings:
        act = m.get_editor_property("action")
        key = m.get_editor_property("key")
        pairs.add((act.get_name() if act else "", key.export_text()))
    return pairs


def set_prop_any(obj, names, value):
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return name
        except Exception:
            pass
    raise RuntimeError(f"Could not set any of {names} on {obj.get_name()}")


# 1. Input actions + IMC_Default + BP_ThirdPersonCharacter CDO
ia_interact = get_or_create_action("IA_Interact", unreal.InputActionValueType.BOOLEAN)
ia_pause = get_or_create_action("IA_Pause", unreal.InputActionValueType.BOOLEAN)

imc = ASSETS.load_asset("/Game/Input/IMC_Default")
have = existing_pairs(imc)
for action, key_name in (
    (ia_interact, "R"),
    (ia_interact, "Gamepad_FaceButton_Top"),
    (ia_pause, "Escape"),
    (ia_pause, "Gamepad_Special_Right"),
):
    key = make_key(key_name)
    if (action.get_name(), key.export_text()) not in have:
        imc.map_key(action, key)
        log(f"mapped {action.get_name()} <- {key_name}")
ASSETS.save_loaded_asset(imc, False)

bp = ASSETS.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("interact_action", ia_interact)
cdo.set_editor_property("pause_action", ia_pause)
bp.modify()
ASSETS.save_loaded_asset(bp, False)
log("BP_ThirdPersonCharacter wired with IA_Interact & IA_Pause")

# 2. Configure Lvl_Mission1 MapGenerator for Story Act I
MAP = "/Game/Maps/Lvl_Mission1"
LES.load_level(MAP)
gen_cls = unreal.load_class(None, "/Script/Nagara.NagaraMapGenerator")
gens = [a for a in ACTORS.get_all_level_actors() if a.get_class() == gen_cls]
if not gens:
    raise RuntimeError(f"No ANagaraMapGenerator found in {MAP}")

for g in gens:
    p_story = set_prop_any(g, ("bStoryMode", "story_mode"), True)
    p_fixed = set_prop_any(g, ("bFixedRoute", "fixed_route"), True)
    p_v2 = set_prop_any(g, ("bWorldV2", "world_v2"), True)
    p_seed = set_prop_any(g, ("FixedSeed", "fixed_seed"), 1234)
    raider = g.get_editor_property("raider_class")
    gate = g.get_editor_property("gate_class")
    log(f"{g.get_actor_label()}: {p_story}=True {p_fixed}=True {p_v2}=True {p_seed}=1234 raider={bool(raider)} gate={bool(gate)}")

LES.save_current_level()
log("DONE")
