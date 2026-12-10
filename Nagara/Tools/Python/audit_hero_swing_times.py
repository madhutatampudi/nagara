"""NAGARA - read-only: notify times, play rate and length of the hero sword montages (strike time per swing). 2026-12-10"""
import unreal
for n in ["EW_AM_Sword_Light01", "EW_AM_Sword_Light02", "EW_AM_Sword_Light03", "EW_AM_Sword_Heavy", "EW_AM_ChargedAttack"]:
    m = unreal.load_asset("/Game/Characters/EternalWarrior/Anims/" + n)
    segs = [(str(sg.get_editor_property("anim_reference").get_name()), sg.get_editor_property("anim_start_time"), sg.get_editor_property("anim_end_time"), sg.get_editor_property("anim_play_rate")) for t in m.get_editor_property("slot_anim_tracks") for sg in t.get_editor_property("anim_track").get_editor_property("anim_segments")]
    unreal.log(f"NAGARA_AUDIT {n} len={m.get_play_length():.3f} segs={segs} sections={[str(m.get_section_name(i)) for i in range(m.get_num_sections())]}")
    for e in unreal.AnimationLibrary.get_animation_notify_events(m):
        unreal.log(f"NAGARA_AUDIT   {n} notify {e.get_editor_property('notify_name')} t={unreal.AnimationLibrary.get_anim_notify_event_trigger_time(e):.3f}")
