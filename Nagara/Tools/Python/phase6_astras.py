"""NAGARA Phase 6 - the four Astras: input actions + key mappings (E = selected Astra, 1-4 / D-pad = each Astra),
emissive emerald / gold particle materials, the barrier and crack-ring materials, BP_Astra_* effect Blueprints,
hero wiring (Astra specs: animations + effect classes, legacy Agni burst off) and /Game/Maps/Test/Lvl_AstraArena
(crates, stacks, passive dummies, a breakable wall, a ragdoll dummy and an Astra-only CombatCheck).

Needs the C++ from the Astra delivery compiled first (NagaraAstraTypes / NagaraAstraEffect / NagaraAstraEffects).
Idempotent: assets are reused, materials are rebuilt, the map is refilled. Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import math
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty

ACTIONS_DIR = "/Game/Input/Actions"
IMC_PATH = "/Game/Input/IMC_Default"
HERO_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
COMBAT_DIR = "/Game/Combat"
BP_DIR = COMBAT_DIR + "/Blueprints"
MAT_DIR = COMBAT_DIR + "/Materials"
MAP_PATH = "/Game/Maps/Test/Lvl_AstraArena"
ANIMS = "/Game/Characters/Mannequins/Anims"

CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
GRID = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02")
MAT_STONE = unreal.load_asset("/Game/Physics/Materials/MI_Nagara_Stone")

EMERALD = (0.04, 1.0, 0.38)
GOLD = (1.0, 0.7, 0.18)


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


def lin(rgb, a=1.0):
    return unreal.LinearColor(rgb[0], rgb[1], rgb[2], a)


def save(asset):
    assets.save_loaded_asset(asset, False)


def compile_and_save(bp):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(bp)


for cls_name in ("NagaraAstra_VajraBreaker", "NagaraAstra_SerpentsReach", "NagaraAstra_DivineBastion", "NagaraAstra_VajraStorm"):
    if not hasattr(unreal, cls_name):
        raise RuntimeError(f"unreal.{cls_name} missing: build the Astra C++ first (Tools/build_and_test.ps1)")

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


# hero property -> (action, keys). E / RB (IA_Astra) casts the selected Astra and is created by phase3.
ACTIONS = {
    "astra_action": ("IA_Astra", ["E", "Gamepad_RightShoulder"]),
    "astra_vajra_breaker_action": ("IA_Astra1", ["One", "Gamepad_DPad_Up"]),
    "astra_serpents_reach_action": ("IA_Astra2", ["Two", "Gamepad_DPad_Right"]),
    "astra_divine_bastion_action": ("IA_Astra3", ["Three", "Gamepad_DPad_Down"]),
    "astra_vajra_storm_action": ("IA_Astra4", ["Four", "Gamepad_DPad_Left"]),
}

imc = assets.load_asset(IMC_PATH)


def existing_pairs():
    pairs = set()
    for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        a = m.get_editor_property("action")
        pairs.add((a.get_name() if a else "", m.get_editor_property("key").export_text()))
    return pairs


have = existing_pairs()
used_by = {}
for (a_name, k) in have:
    used_by.setdefault(k, []).append(a_name)
action_assets = {}
for prop, (name, keys) in ACTIONS.items():
    action = get_or_create_action(name)
    action_assets[prop] = action
    for key_name in keys:
        key = make_key(key_name)
        k = key.export_text()
        if (name, k) in have:
            continue
        if k in used_by:
            log(f"WARNING key {k} already used by {used_by[k]}; mapping {name} anyway (check for clashes)")
        imc.map_key(action, key)
        log(f"mapped {name} <- {k}")
save(imc)
log(f"IMC_Default now has {len(existing_pairs())} mappings")

# ------------------------------------------------------------------ materials
# All particle pools are instanced static meshes. Per-instance custom data float 0 is the fade (1 -> 0), and the
# effect sets "Color" and "Glow" on a dynamic instance. Additive unlit keeps it cheap on mobile (no lighting, no
# sorting) and a faded particle simply goes black = invisible, so nothing ever pops.


class Graph:
    def __init__(self, material):
        self.m = material
        self.y = 0

    def node(self, cls, x=-600):
        self.y += 110
        return mel.create_material_expression(self.m, cls, x, self.y)

    def link(self, a, out, b, inp):
        if not mel.connect_material_expressions(a, out, b, inp):
            raise RuntimeError(f"could not connect {a.get_name()}[{out}] -> {b.get_name()}[{inp}] in {self.m.get_name()}")

    def scalar(self, name, value):
        e = self.node(unreal.MaterialExpressionScalarParameter, -1200)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("default_value", value)
        return e

    def vector(self, name, rgb):
        e = self.node(unreal.MaterialExpressionVectorParameter, -1200)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("default_value", lin(rgb))
        return e

    def const(self, value):
        e = self.node(unreal.MaterialExpressionConstant, -1200)
        e.set_editor_property("r", value)
        return e

    def op(self, cls, a, b, out_a="", out_b=""):
        e = self.node(cls)
        self.link(a, out_a, e, "A")
        self.link(b, out_b, e, "B")
        return e

    def mul(self, a, b, out_a="", out_b=""):
        return self.op(unreal.MaterialExpressionMultiply, a, b, out_a, out_b)


def fresh_material(name):
    path = f"{MAT_DIR}/{name}"
    if assets.does_asset_exist(path):
        m = unreal.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
        log(f"created {name}")
    return m


def finish_material(m):
    mel.layout_material_expressions(m)
    mel.recompile_material(m)
    save(m)
    log(f"material {m.get_name()} built")


def instance_fade(g):
    """Per-instance custom data 0 (fade). Defaults to 1 on a plain static mesh so the same material works there."""
    fade = g.node(unreal.MaterialExpressionPerInstanceCustomData, -1200)
    fade.set_editor_property("data_index", 0)
    try:
        fade.set_editor_property("const_default_value", 1.0)
    except Exception:
        one = g.const(1.0)  # older property layout: feed the default through the DefaultValue pin
        g.link(one, "", fade, "DefaultValue")
    return fade


# --- M_AstraEnergy: emissive particles (sparks, shards, rings, crack segments, pillars, runes)
m = fresh_material("M_AstraEnergy")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
m.set_editor_property("two_sided", True)
m.set_editor_property("used_with_instanced_static_meshes", True)
g = Graph(m)
glow = g.mul(g.vector("Color", EMERALD), g.scalar("Glow", 10.0))
emissive = g.mul(glow, instance_fade(g))
mel.connect_material_property(emissive, "", MP.MP_EMISSIVE_COLOR)
finish_material(m)
M_ENERGY = m

# --- M_AstraBarrier: Divine Bastion dome / Vajra Storm flash. Fresnel rim, faint core, additive
m = fresh_material("M_AstraBarrier")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
m.set_editor_property("two_sided", True)
m.set_editor_property("used_with_instanced_static_meshes", True)
g = Graph(m)
fres = g.node(unreal.MaterialExpressionFresnel)
fres.set_editor_property("exponent", 3.0)
fres.set_editor_property("base_reflect_fraction", 0.08)
rim = g.op(unreal.MaterialExpressionAdd, g.mul(fres, g.scalar("RimStrength", 1.0)), g.scalar("Core", 0.12))
col = g.mul(g.vector("Color", EMERALD), g.scalar("Glow", 5.0))
emissive = g.mul(g.mul(col, rim), instance_fade(g))
mel.connect_material_property(emissive, "", MP.MP_EMISSIVE_COLOR)
finish_material(m)
M_BARRIER = m

# --- M_AstraCrackDecal: crisp emerald fissure pattern (outer + inner rings + 4 intersecting radial cracks)
M_DECAL = None
try:
    m = fresh_material("M_AstraCrackDecal")
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_SURFACE)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    g = Graph(m)
    uv = g.node(unreal.MaterialExpressionTextureCoordinate, -1800)
    centre = g.node(unreal.MaterialExpressionConstant2Vector, -1800)
    centre.set_editor_property("r", 0.5)
    centre.set_editor_property("g", 0.5)
    offset_uv = g.op(unreal.MaterialExpressionSubtract, uv, centre)
    dist = g.op(unreal.MaterialExpressionDistance, uv, centre)

    def mask_comp(vec, ch_r, ch_g):
        cm = g.node(unreal.MaterialExpressionComponentMask, -1200)
        cm.set_editor_property("r", ch_r)
        cm.set_editor_property("g", ch_g)
        cm.set_editor_property("b", False)
        cm.set_editor_property("a", False)
        g.link(vec, "", cm, "")
        return cm

    du = mask_comp(offset_uv, True, False)
    dv = mask_comp(offset_uv, False, True)

    def ring_band(rad, sharpness):
        off = g.op(unreal.MaterialExpressionSubtract, dist, g.const(rad))
        ab = g.node(unreal.MaterialExpressionAbs)
        g.link(off, "", ab, "")
        raw = g.op(unreal.MaterialExpressionSubtract, g.const(1.0), g.mul(ab, g.const(sharpness)))
        sat = g.node(unreal.MaterialExpressionSaturate)
        g.link(raw, "", sat, "")
        return sat

    def scalar_line(expr, sharpness):
        ab = g.node(unreal.MaterialExpressionAbs)
        g.link(expr, "", ab, "")
        raw = g.op(unreal.MaterialExpressionSubtract, g.const(1.0), g.mul(ab, g.const(sharpness)))
        sat = g.node(unreal.MaterialExpressionSaturate)
        g.link(raw, "", sat, "")
        return sat

    ring_outer = ring_band(0.36, 15.0)
    ring_inner = ring_band(0.16, 18.0)
    rings = g.op(unreal.MaterialExpressionMax, ring_outer, ring_inner)
    s0 = scalar_line(du, 18.0)
    s1 = scalar_line(dv, 18.0)
    s2 = scalar_line(g.mul(g.op(unreal.MaterialExpressionAdd, du, dv), g.const(0.7071)), 18.0)
    s3 = scalar_line(g.mul(g.op(unreal.MaterialExpressionSubtract, du, dv), g.const(0.7071)), 18.0)
    spokes = g.op(unreal.MaterialExpressionMax, g.op(unreal.MaterialExpressionMax, s0, s1), g.op(unreal.MaterialExpressionMax, s2, s3))
    cracks = g.op(unreal.MaterialExpressionMax, rings, spokes)

    # Full strength across 0..0.40, smooth falloff to 0 by radius 0.48 so square corners never clip harshly
    edge = g.op(unreal.MaterialExpressionSubtract, g.const(0.48), dist)
    edge_s = g.node(unreal.MaterialExpressionSaturate)
    g.link(g.mul(edge, g.const(8.0)), "", edge_s, "")
    shape = g.mul(cracks, edge_s)
    alpha_fade = g.scalar("AlphaFade", 1.0)
    opacity = g.node(unreal.MaterialExpressionSaturate)
    g.link(g.mul(g.mul(shape, g.const(1.15)), alpha_fade), "", opacity, "")
    mel.connect_material_property(opacity, "", MP.MP_OPACITY)
    mel.connect_material_property(g.mul(g.mul(g.vector("Color", EMERALD), g.scalar("Glow", 4.0)), g.mul(shape, alpha_fade)), "", MP.MP_EMISSIVE_COLOR)
    finish_material(m)
    M_DECAL = m
except Exception as e:  # decals are optional: the effects skip the decal when no material is set
    log(f"WARNING crack decal material not built ({e}); ground rings still show the impact")


def instance(name, parent, rgb, glow_value):
    path = f"{MAT_DIR}/{name}"
    if assets.does_asset_exist(path):
        mi = assets.load_asset(path)
    else:
        mi = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        log(f"created {name}")
    mel.set_material_instance_parent(mi, parent)
    mel.set_material_instance_vector_parameter_value(mi, "Color", lin(rgb))
    mel.set_material_instance_scalar_parameter_value(mi, "Glow", glow_value)
    save(mi)
    return mi


MI_EMERALD = instance("MI_Astra_Emerald", M_ENERGY, EMERALD, 10.0)
MI_GOLD = instance("MI_Astra_Gold", M_ENERGY, GOLD, 8.0)
MI_BARRIER = instance("MI_Astra_Barrier", M_BARRIER, EMERALD, 5.0)

# --- M_AstraRing: crisp hollow ground shockwave ring (transparent center & outer clip so floor & hero stay clear)
m = fresh_material("M_AstraRing")
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("two_sided", True)
m.set_editor_property("used_with_instanced_static_meshes", True)
g = Graph(m)
r_uv = g.node(unreal.MaterialExpressionTextureCoordinate, -1800)
r_c = g.node(unreal.MaterialExpressionConstant2Vector, -1800)
r_c.set_editor_property("r", 0.5)
r_c.set_editor_property("g", 0.5)
r_dist = g.op(unreal.MaterialExpressionDistance, r_uv, r_c)
r_off = g.op(unreal.MaterialExpressionSubtract, r_dist, g.const(0.43))
r_abs = g.node(unreal.MaterialExpressionAbs)
g.link(r_off, "", r_abs, "")
r_band_raw = g.op(unreal.MaterialExpressionSubtract, g.const(1.0), g.mul(r_abs, g.const(16.0)))
r_band = g.node(unreal.MaterialExpressionSaturate)
g.link(r_band_raw, "", r_band, "")
r_alpha = g.mul(r_band, instance_fade(g))
mel.connect_material_property(g.mul(g.mul(g.vector("Color", EMERALD), g.scalar("Glow", 4.0)), r_alpha), "", MP.MP_EMISSIVE_COLOR)
mel.connect_material_property(g.mul(r_alpha, g.scalar("RingOpacity", 0.85)), "", MP.MP_OPACITY)
finish_material(m)
M_RING = m

# ------------------------------------------------------------------ effect Blueprints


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


EFFECTS = [
    ("BP_Astra_VajraBreaker", unreal.NagaraAstra_VajraBreaker),
    ("BP_Astra_SerpentsReach", unreal.NagaraAstra_SerpentsReach),
    ("BP_Astra_DivineBastion", unreal.NagaraAstra_DivineBastion),
    ("BP_Astra_VajraStorm", unreal.NagaraAstra_VajraStorm),
]
effect_classes = []
for name, cls in EFFECTS:
    bp, cdo = blueprint(name, cls)
    cdo.set_editor_property("energy_material", MI_EMERALD)
    cdo.set_editor_property("gold_material", MI_GOLD)
    cdo.set_editor_property("stone_material", MAT_STONE)
    cdo.set_editor_property("shape_material", MI_BARRIER)
    cdo.set_editor_property("ring_material", M_RING)
    if M_DECAL is not None:
        cdo.set_editor_property("decal_material", M_DECAL)
    bp.modify()
    compile_and_save(bp)
    effect_classes.append(bp.generated_class())

# ------------------------------------------------------------------ hero wiring


def find_anim(candidates):
    for rel in candidates:
        path = rel if rel.startswith("/") else f"{ANIMS}/{rel}"
        if assets.does_asset_exist(path):
            return unreal.load_asset(path), rel
    return None, None


log("mannequin attack anims: %s" % [p.split("/")[-1].split(".")[0] for p in assets.list_assets(ANIMS + "/Unarmed/Attack", recursive=False)])

# slot order: Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm. First existing file wins.
# The hero now uses the Eternal Warrior skeleton (2026-11-17), so the retargeted EW_ copies come first: a Mannequin-skeleton
# sequence cannot play as a montage on his mesh. The Mannequin paths stay as fallbacks for the old Manny hero.
EW = "/Game/Characters/EternalWarrior/Anims"
ANIM_CHOICES = [
    [f"{EW}/EW_MM_Attack_02", f"{EW}/EW_MM_Attack_03", "Unarmed/Attack/MM_Attack_02", "Unarmed/Attack/MM_Attack_03"],  # overhead slam
    [f"{EW}/EW_MM_Attack_01", f"{EW}/EW_MM_Attack_03", "Unarmed/Attack/MM_Attack_01", "Unarmed/Attack/MM_Attack_03"],  # fast cross slash
    [f"{EW}/EW_MM_Land", f"{EW}/EW_MM_Attack_01", "Unarmed/Jump/MM_Land", "Unarmed/Attack/MM_Attack_01"],             # planted stance
    [f"{EW}/EW_MM_Attack_03", f"{EW}/EW_MM_Attack_02", "Unarmed/Attack/MM_Attack_03", "Unarmed/Attack/MM_Attack_02"],  # rise + ground slam
]

hero_bp = assets.load_asset(HERO_PATH)
hero = unreal.get_default_object(hero_bp.generated_class())
for prop, action in action_assets.items():
    hero.set_editor_property(prop, action)

combat = hero.get_editor_property("combat")
specs = list(combat.get_editor_property("astra_specs"))  # copies: edit, collect, write back
if len(specs) != 4:
    raise RuntimeError(f"hero has {len(specs)} Astra specs, expected 4 (C++ defaults come from NagaraAstra::MakeDefaultSpecs)")
new_specs = []
for i, s in enumerate(specs):
    a, rel = find_anim(ANIM_CHOICES[i])
    if a is None:
        raise RuntimeError("no animation found for Astra %d among %s" % (i + 1, ANIM_CHOICES[i]))
    s.set_editor_property("anim", a)
    s.set_editor_property("effect_class", effect_classes[i])
    new_specs.append(s)
    log(f"Astra {i + 1} {s.get_editor_property('name')}: anim {rel}, effect {effect_classes[i].get_name()}")
combat.set_editor_property("astra_specs", new_specs)
combat.set_editor_property("use_legacy_agni_astra", False)
hero_bp.modify()
compile_and_save(hero_bp)
log("hero wired: %d Astra specs, legacy Agni=%s" % (len(combat.get_editor_property("astra_specs")), combat.get_editor_property("use_legacy_agni_astra")))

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
    t.set_editor_property("text_render_color", unreal.Color(r=60, g=230, b=120, a=255))
    return a


def movable(a):
    a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return a


sun = movable(spawn(unreal.DirectionalLight, V(0, 0, 1000), R(yaw=-30, pitch=-40), "Sun"))
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.light_component.set_editor_property("intensity", 6.0)   # a little dimmer so the emerald glow reads
spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "SkyAtmosphere")
sky = movable(spawn(unreal.SkyLight, V(0, 0, 500), None, "SkyLight"))
sky.light_component.set_editor_property("real_time_capture", True)
spawn(unreal.ExponentialHeightFog, V(0, 0, 0), None, "Fog")

# 50 x 50 m floor (top at z=0) with low walls
box("Floor", V(0, 0, -50), (5000, 5000, 100), GRID)
for i, (x, y, sx, sy) in enumerate([(2500, 0, 40, 5000), (-2500, 0, 40, 5000), (0, 2500, 5000, 40), (0, -2500, 5000, 40)]):
    box(f"Wall_{i}", V(x, y, 100), (sx, sy, 200), MAT_STONE)
spawn(unreal.PlayerStart, V(0, 0, 100), R(yaw=0), "PlayerStart")
nav_vol = spawn(unreal.NavMeshBoundsVolume, V(0, 0, 100), None, "NavBounds")
nav_vol.set_actor_scale3d(V(50, 50, 4))

crate_cls = unreal.load_asset("/Game/Physics/Blueprints/BP_Crate").generated_class()
wall_cls = unreal.load_asset("/Game/Physics/Blueprints/BP_BreakableWall").generated_class()
ragdoll_cls = unreal.load_asset("/Game/Physics/Blueprints/BP_RagdollDummy").generated_class()
raider_bp = unreal.load_asset(BP_DIR + "/BP_ForestRaider")
raider_cls = raider_bp.generated_class() if raider_bp else None

# the CombatCheck spot: a ring of 8 crates around the start (Breaker hits the ones ahead, Storm all of them)
props = []
for i in range(8):
    ang = i * math.pi / 4.0
    props.append(spawn(crate_cls, V(math.cos(ang) * 320, math.sin(ang) * 320, 30), None, f"AstraCrate_{i}"))

# 1. Vajra Breaker lane (+X): a crate stack, a passive dummy and the breakable wall at the end of the cone
for row in range(3):
    for col in range(3 - row):
        spawn(crate_cls, V(1100, -60 + col * 60 + row * 30, 30 + row * 60), None, f"BreakerStack_{row}_{col}")
if raider_cls:
    d = spawn(raider_cls, V(800, 250, 100), R(yaw=180), "BreakerDummy")
    d.set_editor_property("passive", True)
spawn(wall_cls, V(1500, 0, 0), R(yaw=0), "BreakerWall")
sign("1  VAJRA BREAKER", V(1500, 0, 450))

# 2. Serpent's Reach lane (+Y): dummies in a line for the pierce, crates beside the path for the side knock
if raider_cls:
    for i, y in enumerate((600, 950, 1300)):
        d = spawn(raider_cls, V(-60 + 60 * (i % 2), y, 100), R(yaw=-90), f"SerpentDummy_{i}")
        d.set_editor_property("passive", True)
for i in range(4):
    spawn(crate_cls, V(150, 700 + i * 220, 30), None, f"SerpentCrate_{i}")
sign("2  SERPENT'S REACH", V(0, 1700, 400), yaw=270.0)

# 3. Divine Bastion corner (-Y): an active raider pair to attack you inside the dome
if raider_cls:
    spawn(raider_cls, V(-300, -1300, 100), R(yaw=90), "BastionRaider_A")
    spawn(raider_cls, V(300, -1300, 100), R(yaw=90), "BastionRaider_B")
sign("3  DIVINE BASTION", V(0, -1700, 400), yaw=90.0)

# 4. Vajra Storm field (-X): a crowd of crates, dummies and the ragdoll dummy for the strikes to find
for i in range(10):
    ang = i * 2.399963  # golden angle
    r = 250 + 60 * i
    spawn(crate_cls, V(-1400 + math.cos(ang) * r, math.sin(ang) * r, 30), None, f"StormCrate_{i}")
if raider_cls:
    for i in range(3):
        ang = i * 2.0 * math.pi / 3.0
        d = spawn(raider_cls, V(-1400 + math.cos(ang) * 450, math.sin(ang) * 450, 100), R(yaw=0), f"StormDummy_{i}")
        d.set_editor_property("passive", True)
spawn(ragdoll_cls, V(-1400, 0, 98), R(yaw=0), "StormRagdoll")
sign("4  VAJRA STORM", V(-2100, 0, 450), yaw=0.0)

check = spawn(unreal.NagaraCombatCheck, V(0, 0, 0), None, "AstraCheck")
if raider_cls:
    check.set_editor_property("enemy_class", raider_cls)
check.set_editor_property("astra_props", props)
check.set_editor_property("astra_only", True)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm.generated_class())

unreal.SystemLibrary.execute_console_command(world, "BUILDPATHS")
navs = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.RecastNavMesh)]
if not navs:
    log("WARNING no RecastNavMesh in the map; the Bastion raiders will not path-find")

levels.save_current_level()
log("arena saved: " + MAP_PATH)
log("DONE")
