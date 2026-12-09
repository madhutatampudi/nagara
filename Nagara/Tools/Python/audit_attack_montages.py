"""
Nagara - dump every animation asset assigned on the hero, the combo data and the enemy blueprints, so unarmed punches
(Variant_Combat's EW_AM_ComboAttack / ChargedAttack / EW_MM_Attack_*) can be found. Read only. 2026-12-10.
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script=<this> -unattended -nullrhi
"""
import unreal

def anim_vals(obj, label):
    for n in dir(obj):
        if n.startswith("_"):
            continue
        try:
            v = getattr(obj, n)
        except Exception:
            continue
        items = []
        if isinstance(v, unreal.AnimationAsset):
            items = [v]
        elif isinstance(v, (list, tuple)) or type(v).__name__ in ("Array",):
            try:
                items = [x for x in v if isinstance(x, unreal.AnimationAsset)]
            except Exception:
                items = []
        for a in items:
            unreal.log(f"NAGARA_AUDIT {label}.{n} = {a.get_path_name()}")

def bp(path):
    c = unreal.load_object(None, path + "_C")
    return unreal.get_default_object(c) if c else None

for path in ["/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter",
             "/Game/Combat/Blueprints/BP_ForestRaider.BP_ForestRaider",
             "/Game/Variant_Combat/Blueprints/AI/BP_CombatEnemy.BP_CombatEnemy"]:
    cdo = bp(path)
    unreal.log(f"NAGARA_AUDIT ---- {path} cdo={cdo}")
    if not cdo:
        continue
    anim_vals(cdo, path.split('.')[-1])
    for comp_cls in (unreal.NagaraCombatComponent,):
        try:
            comp = cdo.get_component_by_class(comp_cls)
            if comp:
                anim_vals(comp, path.split('.')[-1] + ".Combat")
        except Exception as e:
            unreal.log(f"NAGARA_AUDIT no component read: {e}")

combo = unreal.load_asset("/Game/Combat/Data/DA_SwordCombo")
steps = combo.get_editor_property("steps")
for s in steps:
    m = s.get_editor_property("montage")
    unreal.log(f"NAGARA_AUDIT combo step {s.get_editor_property('name')} montage={m.get_path_name() if m else None}")
cm = combo.get_editor_property("charge_montage")
unreal.log(f"NAGARA_AUDIT combo charge_montage={cm.get_path_name() if cm else None}")

def seg_refs(mpath):
    m = unreal.load_asset(mpath)
    if not m:
        return None
    out = []
    for t in m.get_editor_property("slot_anim_tracks"):
        for sg in t.get_editor_property("anim_track").get_editor_property("anim_segments"):
            r = sg.get_editor_property("anim_reference")
            out.append(r.get_path_name() if r else None)
    return out

for path in ["/Game/Combat/Blueprints/BP_ForestRaider.BP_ForestRaider", "/Game/Variant_Combat/Blueprints/AI/BP_CombatEnemy.BP_CombatEnemy"]:
    cdo = bp(path)
    for prop in ("combo_attack_montage", "charged_attack_montage"):
        try:
            mm = cdo.get_editor_property(prop)
            unreal.log(f"NAGARA_AUDIT enemy {path.split('.')[-1]}.{prop} = {mm.get_path_name() if mm else None} segs={seg_refs(mm.get_path_name()) if mm else None}")
        except Exception as e:
            unreal.log(f"NAGARA_AUDIT enemy {prop}: {e}")
for n in ("EW_AM_ChargedAttack", "EW_AM_ComboAttack", "EW_AM_Sword_Heavy"):
    unreal.log(f"NAGARA_AUDIT montage {n} segs={seg_refs('/Game/Characters/EternalWarrior/Anims/' + n)}")
