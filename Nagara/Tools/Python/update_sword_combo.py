"""NAGARA - rebuild DA_SwordCombo from the code default moveset and re-assign the placeholder montages.
Run after changing NagaraCombat::MakeDefaultSwordCombo (does not touch the arena map / navmesh):
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
AM_COMBO = unreal.load_asset("/Game/Variant_Combat/Anims/AM_ComboAttack")
AM_CHARGED = unreal.load_asset("/Game/Variant_Combat/Anims/AM_ChargedAttack")

combo = assets.load_asset("/Game/Combat/Data/DA_SwordCombo")
combo.reset_to_default_combo()

steps = []
for s in combo.get_editor_property("steps"):  # elements are copies: edit, collect, write back
    s.set_editor_property("montage", AM_CHARGED if str(s.get_editor_property("section")) == "Attack" else AM_COMBO)
    steps.append(s)
combo.set_editor_property("steps", steps)
combo.set_editor_property("charge_montage", AM_CHARGED)
combo.modify()
assets.save_loaded_asset(combo, False)

unreal.log("NAGARA: DA_SwordCombo %d steps: %s" % (len(steps), ", ".join(
    f"{s.get_editor_property('name')}:{s.get_editor_property('section')}" for s in steps)))
unreal.log("NAGARA: openers sprint=%d dodge=%d riposte=%d" % (
    combo.get_editor_property("sprint_step"), combo.get_editor_property("dodge_counter_step"), combo.get_editor_property("riposte_step")))
