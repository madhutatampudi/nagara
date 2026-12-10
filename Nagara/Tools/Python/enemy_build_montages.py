"""NAGARA - build the raiders' armed attack montages. Duplicates the template montages (sections and notifies come along) to
/Game/Combat/EnemyAnims/AM_Raider_Combo / AM_Raider_Charged and swaps ONLY the segments for retargeted sword swings, each stretched
so its strike frame (hero DoAttackTrace time) lands on the template's DoAttackTrace time: slow wind-up, faster strike/tail. Section
starts and notify times are untouched. Then points BP_ForestRaider / BP_CombatEnemy at the copies. 2026-12-10"""
import unreal
A = unreal.EditorAssetLibrary
OUT = "/Game/Combat/EnemyAnims/"
def clip(n): return A.load_asset(OUT + "EN_EW_MM_Sword_" + n)
# (montage start, montage end, clip, clip start, clip end)  clip times in the hero clip; strike times: Light 0.267/0.267/0.333, Charged 0.933
PLANS = {
 "AM_Raider_Combo": ("/Game/Variant_Combat/Anims/AM_ComboAttack", [
    (0.0, 0.467, "Light01", 0.0, 0.267), (0.467, 1.0, "Light01", 0.267, 0.8667),
    (1.0, 1.467, "Light02", 0.0, 0.267), (1.467, 2.0, "Light02", 0.267, 0.8667),
    (2.0, 2.4, "Light03", 0.0, 0.333), (2.4, 3.6667, "Light03", 0.333, 1.0667)]),
 "AM_Raider_Charged": ("/Game/Variant_Combat/Anims/AM_ChargedAttack", [
    (0.0, 0.3333, "Charged", 0.0, 0.16), (0.3333, 0.8, "Charged", 0.60, 0.78),
    (0.8, 1.161, "Charged", 0.78, 0.933), (1.161, 1.8333, "Charged", 0.933, 1.6)]),
}
def log(m): unreal.log("NAGARA: " + m)
for name, (src, plan) in PLANS.items():
    dst = OUT + name
    if A.does_asset_exist(dst): A.delete_asset(dst)
    m = A.duplicate_asset(src, dst)
    tracks = list(m.get_editor_property("slot_anim_tracks"))
    t0 = tracks[0]; at = t0.get_editor_property("anim_track")
    old = list(at.get_editor_property("anim_segments"))[0]
    segs = []
    for (ms, me, cn, c0, c1) in plan:
        sg = unreal.AnimSegment()
        seq = clip(cn); L = seq.get_play_length()
        sg.set_editor_property("anim_reference", seq)
        sg.set_editor_property("anim_start_time", c0)
        sg.set_editor_property("anim_end_time", min(c1, L))
        sg.set_editor_property("anim_play_rate", (min(c1, L) - c0) / (me - ms))
        sg.set_editor_property("looping_count", 1)
        segs.append(sg)
    at.set_editor_property("anim_segments", segs)
    t0.set_editor_property("anim_track", at); tracks[0] = t0
    m.set_editor_property("slot_anim_tracks", tracks)
    m.modify(); A.save_loaded_asset(m)
    r = A.load_asset(dst)
    log("%s len=%.3f segs=%s" % (name, r.get_play_length(), [(round(s.get_editor_property('start_pos'), 3), round(s.get_editor_property('anim_play_rate'), 3)) for s in r.get_editor_property('slot_anim_tracks')[0].get_editor_property('anim_track').get_editor_property('anim_segments')]))
    log("%s sections=%s" % (name, [(str(r.get_section_name(i)), round(unreal.NagaraEnemy.get_montage_section_start_time(r, i), 3)) for i in range(r.get_num_sections())]))
    for e in unreal.AnimationLibrary.get_animation_notify_events(r):
        log("%s notify %s t=%.3f" % (name, e.get_editor_property("notify_name"), unreal.AnimationLibrary.get_anim_notify_event_trigger_time(e)))
for bp, in [("/Game/Combat/Blueprints/BP_ForestRaider",), ("/Game/Variant_Combat/Blueprints/AI/BP_CombatEnemy",)]:
    b = A.load_asset(bp); cdo = unreal.get_default_object(b.generated_class())
    cdo.set_editor_property("combo_attack_montage", A.load_asset(OUT + "AM_Raider_Combo"))
    cdo.set_editor_property("charged_attack_montage", A.load_asset(OUT + "AM_Raider_Charged"))
    unreal.BlueprintEditorLibrary.compile_blueprint(b); A.save_loaded_asset(b, False)
    log("%s montages -> %s / %s" % (bp, cdo.get_editor_property("combo_attack_montage").get_name(), cdo.get_editor_property("charged_attack_montage").get_name()))
log("DONE")
