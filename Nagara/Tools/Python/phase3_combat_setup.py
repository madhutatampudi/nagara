"""NAGARA Phase 3 - combat content: input actions + key mappings, sword combo data asset, effect Blueprints,
hero wiring (sword, guard, animations), the Forest Raider enemy Blueprint and /Game/Maps/Test/Lvl_CombatArena.

Idempotent: assets are reused, the map is refilled. Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

ACTIONS_DIR = "/Game/Input/Actions"
IMC_PATH = "/Game/Input/IMC_Default"
HERO_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
COMBAT_DIR = "/Game/Combat"
BP_DIR = COMBAT_DIR + "/Blueprints"
DATA_DIR = COMBAT_DIR + "/Data"
MAT_DIR = COMBAT_DIR + "/Materials"
MAP_PATH = "/Game/Maps/Test/Lvl_CombatArena"
ANIMS = "/Game/Characters/Mannequins/Anims"

CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
CYLINDER = unreal.load_asset("/Engine/BasicShapes/Cylinder")
FLAT_PARENT = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
GRID = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02")


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


def anim(path):
    a = unreal.load_asset(f"{ANIMS}/{path}")
    if a is None:
        raise RuntimeError("missing animation " + path)
    return a


def save(asset):
    assets.save_loaded_asset(asset, False)


def compile_and_save(bp):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(bp)


# ------------------------------------------------------------------ input

def get_or_create_action(name):
    path = f"{ACTIONS_DIR}/{name}"
    if assets.does_asset_exist(path):
        action = assets.load_asset(path)
    else:
        action = tools.create_asset(name, ACTIONS_DIR, unreal.InputAction, unreal.InputAction_Factory())
        log(f"created {name}")
    action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
    save(action)
    return action


def make_key(name):
    key = unreal.Key()
    key.import_text(name)
    return key


ACTIONS = {
    "light_attack_action": ("IA_LightAttack", ["LeftMouseButton", "Gamepad_FaceButton_Left"]),
    "heavy_attack_action": ("IA_HeavyAttack", ["F", "Gamepad_FaceButton_Top"]),
    "block_action": ("IA_Block", ["RightMouseButton", "Gamepad_LeftTrigger"]),
    "dodge_action": ("IA_Dodge", ["LeftControl", "Gamepad_FaceButton_Right"]),
    "astra_action": ("IA_Astra", ["E", "Gamepad_RightShoulder"]),
}

imc = assets.load_asset(IMC_PATH)


def existing_pairs():
    pairs = set()
    for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        a = m.get_editor_property("action")
        pairs.add((a.get_name() if a else "", m.get_editor_property("key").export_text()))
    return pairs


have = existing_pairs()
used_keys = {k for (_, k) in have}
action_assets = {}
for prop, (name, keys) in ACTIONS.items():
    action = get_or_create_action(name)
    action_assets[prop] = action
    for key_name in keys:
        key = make_key(key_name)
        k = key.export_text()
        if (name, k) in have:
            continue
        if k in used_keys:
            log(f"WARNING key {k} already used by another action; mapping anyway")
        imc.map_key(action, key)
        log(f"mapped {name} <- {k}")
save(imc)
log(f"IMC_Default now has {len(existing_pairs())} mappings")

# ------------------------------------------------------------------ materials


def color_material(name, rgb, folder=MAT_DIR):
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    params = unreal.MaterialEditingLibrary.get_vector_parameter_names(FLAT_PARENT)
    mi = tools.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    unreal.MaterialEditingLibrary.set_material_instance_parent(mi, FLAT_PARENT)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, params[0], unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    save(mi)
    log(f"material {name}")
    return mi


MAT_GOLD = unreal.load_asset("/Game/Physics/Materials/MI_Nagara_Gold")
MAT_STONE = unreal.load_asset("/Game/Physics/Materials/MI_Nagara_Stone")
MAT_FIRE = color_material("MI_Nagara_Fire", (1.0, 0.32, 0.04))
MAT_BLADE = color_material("MI_Nagara_Blade", (0.75, 0.78, 0.8))
MAT_RAIDER = color_material("MI_Nagara_Raider", (0.14, 0.11, 0.09))   # dark weathered umber-slate (emerald reserved for player/Astra)

# ------------------------------------------------------------------ combo data

AM_COMBO = unreal.load_asset("/Game/Variant_Combat/Anims/AM_ComboAttack")
AM_CHARGED = unreal.load_asset("/Game/Variant_Combat/Anims/AM_ChargedAttack")

combo_path = f"{DATA_DIR}/DA_SwordCombo"
if assets.does_asset_exist(combo_path):
    combo = assets.load_asset(combo_path)
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.NagaraComboData)
    combo = tools.create_asset("DA_SwordCombo", DATA_DIR, unreal.NagaraComboData, factory)
    log("created DA_SwordCombo")

combo.reset_to_default_combo()  # full moveset from code (see update_sword_combo.py)
new_steps = []
for s in combo.get_editor_property("steps"):  # elements are copies: edit, collect, write back
    section = str(s.get_editor_property("section"))
    s.set_editor_property("montage", AM_CHARGED if section == "Attack" else AM_COMBO)
    new_steps.append(s)
combo.set_editor_property("steps", new_steps)
combo.set_editor_property("charge_montage", AM_CHARGED)
save(combo)
log("DA_SwordCombo steps: " + ", ".join(f"{s.get_editor_property('name')}={s.get_editor_property('montage').get_name()}:{s.get_editor_property('section')}" for s in combo.get_editor_property("steps")))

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


def setup_mesh(comp, mesh, scale, material, rel_loc=None, rel_rot=None):
    comp.set_editor_property("static_mesh", mesh)
    comp.set_editor_property("relative_scale3d", scale)
    comp.set_editor_property("override_materials", [material])
    if rel_loc is not None:
        comp.set_editor_property("relative_location", rel_loc)
    if rel_rot is not None:
        comp.set_editor_property("relative_rotation", rel_rot)


bp_astra, cdo = blueprint("BP_AgniAstraBurst", unreal.NagaraAstraBurst)
setup_mesh(cdo.get_editor_property("ring"), CYLINDER, V(1, 1, 0.04), MAT_FIRE)
compile_and_save(bp_astra)

bp_flash, cdo = blueprint("BP_PerfectBlockFlash", unreal.NagaraAstraBurst)
setup_mesh(cdo.get_editor_property("ring"), CYLINDER, V(1, 1, 0.04), MAT_GOLD)
cdo.set_editor_property("duration", 0.25)
cdo.set_editor_property("flash_intensity", 25000.0)
compile_and_save(bp_flash)

# --- hero
hero_bp = assets.load_asset(HERO_PATH)
hero = unreal.get_default_object(hero_bp.generated_class())
for prop, action in action_assets.items():
    hero.set_editor_property(prop, action)

combat = hero.get_editor_property("combat")
combat.set_editor_property("combo_data", combo)
combat.set_editor_property("dodge_anim", anim("Unarmed/Jump/MM_Dash"))
combat.set_editor_property("light_hit_reacts", [anim("Rifle/HitReact/MM_HitReact_Front_Lgt_01"), anim("Rifle/HitReact/MM_HitReact_Front_Lgt_02")])
combat.set_editor_property("heavy_hit_react", anim("Rifle/HitReact/MM_HitReact_Front_Hvy_01"))
combat.set_editor_property("death_anim", anim("Death/MM_Death_Front_01"))
combat.set_editor_property("astra_anim", anim("Unarmed/Attack/MM_Attack_03"))
combat.set_editor_property("astra_fx_class", bp_astra.generated_class())
combat.set_editor_property("perfect_block_fx_class", bp_flash.generated_class())

# placeholder blade on hand_r: 6 x 2 cm cross-section, 110 cm long, gripped near one end
SWORD_LOC = V(-2.0, 55.0, 2.0)
SWORD_ROT = R(yaw=0.0, pitch=0.0, roll=90.0)
setup_mesh(hero.get_editor_property("sword"), CUBE, V(0.06, 0.02, 1.1), MAT_BLADE, SWORD_LOC, SWORD_ROT)
setup_mesh(hero.get_editor_property("guard_shield"), CYLINDER, V(1.1, 1.1, 0.02), MAT_GOLD, V(55, 0, 10), R(pitch=90))
hero_bp.modify()
compile_and_save(hero_bp)
log("hero wired: combo=%s sword=%s" % (combat.get_editor_property("combo_data").get_name(), hero.get_editor_property("sword").get_editor_property("static_mesh").get_name()))

# --- Forest Raider
# The template StateTree (ST_CombatEnemy) requires its context actor to be a BP_CombatEnemy, so the template
# enemy Blueprint is reparented onto ANagaraEnemy (a subclass of ACombatEnemy) and the Raider is a child of it.
template_enemy = assets.load_asset("/Game/Variant_Combat/Blueprints/AI/BP_CombatEnemy")
if not isinstance(unreal.get_default_object(template_enemy.generated_class()), unreal.NagaraEnemy):
    unreal.BlueprintEditorLibrary.reparent_blueprint(template_enemy, unreal.NagaraEnemy)
    log("reparented BP_CombatEnemy onto NagaraEnemy")
compile_and_save(template_enemy)

raider_path = f"{BP_DIR}/BP_ForestRaider"
raider_bp = assets.load_asset(raider_path) if assets.does_asset_exist(raider_path) else None
if raider_bp is not None and not unreal.MathLibrary.class_is_child_of(raider_bp.generated_class(), template_enemy.generated_class()):
    # an earlier version was a full duplicate of the template enemy; replace it with a clean child Blueprint
    raider_bp = None
    assets.delete_asset(raider_path)
    log("deleted old BP_ForestRaider (duplicate)")
if raider_bp is None:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", template_enemy.generated_class())
    raider_bp = tools.create_asset("BP_ForestRaider", BP_DIR, unreal.Blueprint, factory)
    log("created BP_ForestRaider (child of BP_CombatEnemy)")
unreal.BlueprintEditorLibrary.compile_blueprint(raider_bp)
raider = unreal.get_default_object(raider_bp.generated_class())
raider.set_editor_property("max_hp", 90.0)
raider.set_editor_property("light_hit_reacts", [anim("Rifle/HitReact/MM_HitReact_Front_Lgt_01"), anim("Rifle/HitReact/MM_HitReact_Front_Lgt_03")])
raider.set_editor_property("heavy_hit_react", anim("Rifle/HitReact/MM_HitReact_Front_Hvy_01"))
setup_mesh(raider.get_editor_property("guard_shield"), CYLINDER, V(1.1, 1.1, 0.02), MAT_STONE, V(55, 0, 10), R(pitch=90))
raider_mesh = raider.get_editor_property("mesh")
n_mats = len(raider_mesh.get_editor_property("skeletal_mesh_asset").get_editor_property("materials"))
raider_mesh.set_editor_property("override_materials", [MAT_RAIDER] * n_mats)
raider_bp.modify()
compile_and_save(raider_bp)
log("BP_ForestRaider is NagaraEnemy=%s max_hp=%s" % (isinstance(raider, unreal.NagaraEnemy), raider.get_editor_property("max_hp")))

# ------------------------------------------------------------------ arena map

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


def box(label, loc, size, material, rot=None):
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
    t.set_editor_property("world_size", 55.0)
    t.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    t.set_editor_property("text_render_color", unreal.Color(r=230, g=190, b=60, a=255))
    return a


def movable(a):
    a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return a


sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 1000), R(yaw=-30, pitch=-45), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 8.0)
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 500), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
spawn(unreal.ExponentialHeightFog, V(0, 0, 0), None, "Fog")

# 40 x 40 m floor (top at z=0) with low walls
box("Floor", V(0, 0, -50), (4000, 4000, 100), GRID)
for i, (x, y, sx, sy) in enumerate([(2000, 0, 40, 4000), (-2000, 0, 40, 4000), (0, 2000, 4000, 40), (0, -2000, 4000, 40)]):
    box(f"Wall_{i}", V(x, y, 100), (sx, sy, 200), MAT_STONE)
spawn(unreal.PlayerStart, V(0, 0, 100), R(yaw=0), "PlayerStart")

# navigation: bounds + a navmesh that builds at runtime (no editor nav build needed)
nav_vol = spawn(unreal.NavMeshBoundsVolume, V(0, 0, 100), None, "NavBounds")
nav_vol.set_actor_scale3d(V(40, 40, 4))
# (navmesh is built at the end, after all geometry is placed)

# fighting pit: two active raiders ahead
raider_cls = raider_bp.generated_class()
spawn(raider_cls, V(1100, -250, 100), R(yaw=180), "ForestRaider_A")
spawn(raider_cls, V(1300, 250, 100), R(yaw=180), "ForestRaider_B")
sign("FOREST RAIDERS", V(1500, 0, 350))

# training dummy raider (never attacks) to the left
dummy = spawn(raider_cls, V(300, -900, 100), R(yaw=90), "TrainingRaider")
dummy.set_editor_property("passive", True)
sign("TRAINING (passive)", V(300, -1150, 330), yaw=90.0)

# breakable wall + ragdoll dummy for heavy / Astra physics (right side)
spawn(unreal.load_asset("/Game/Physics/Blueprints/BP_BreakableWall").generated_class(), V(600, 1200, 0), R(yaw=90), "BreakableWall")
sign("CHARGED HEAVY BREAKS THIS", V(600, 1450, 400), yaw=270.0)
spawn(unreal.load_asset("/Game/Physics/Blueprints/BP_RagdollDummy").generated_class(), V(200, 1000, 98), R(yaw=-90), "RagdollDummy")

# Astra test ring: crates around a spot behind the start
crate_cls = unreal.load_asset("/Game/Physics/Blueprints/BP_Crate").generated_class()
import math
astra_spot = V(-1100, 0, 0)
props = []
for i in range(8):
    ang = i * math.pi / 4.0
    props.append(spawn(crate_cls, V(astra_spot.x + math.cos(ang) * 320, astra_spot.y + math.sin(ang) * 320, 30), None, f"AstraCrate_{i}"))
sign("AGNI ASTRA [E]", V(-1100, 0, 350), yaw=180.0)

check = spawn(unreal.NagaraCombatCheck, V(0, 0, 0), None, "CombatCheck")
check.set_editor_property("enemy_class", raider_cls)
check.set_editor_property("astra_props", props)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())

# editor "Build Paths": creates the RecastNavMesh and bakes it into the level (static arena)
unreal.SystemLibrary.execute_console_command(world, "BUILDPATHS")
navs = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.RecastNavMesh)]
log("navmesh actors after BUILDPATHS: %s" % [n.get_name() for n in navs])
if not navs:
    log("WARNING no RecastNavMesh in the map; enemies will not path-find")

levels.save_current_level()
log("arena saved: " + MAP_PATH)
log("DONE")
