"""Nagara - dump sections, notifies, segments of the enemy attack montages (read only). 2026-12-10."""
import unreal
def g(o, n):
    try:
        return o.get_editor_property(n)
    except Exception as e:
        return "?"
for p in ["/Game/Variant_Combat/Anims/AM_ComboAttack", "/Game/Variant_Combat/Anims/AM_ChargedAttack"]:
    m = unreal.load_asset(p)
    unreal.log(f"NAGARA_AUDIT {p} len={m.get_play_length():.3f} rate={g(m,'rate_scale')} blend_in={g(g(m,'blend_in'),'blend_time')} blend_out={g(g(m,'blend_out'),'blend_time')} bo_trig={g(m,'blend_out_trigger_time')}")
    for t in m.get_editor_property("slot_anim_tracks"):
        unreal.log(f"NAGARA_AUDIT  slot={g(t,'slot_name')}")
        for sg in t.get_editor_property("anim_track").get_editor_property("anim_segments"):
            r = g(sg, "anim_reference")
            unreal.log(f"NAGARA_AUDIT   seg start={g(sg,'start_pos')} a0={g(sg,'anim_start_time')} a1={g(sg,'anim_end_time')} rate={g(sg,'anim_play_rate')} loops={g(sg,'looping_count')} ref={r.get_path_name() if r != '?' and r else r} len={r.get_play_length() if r != '?' and r else 0}")
    for i in range(m.get_num_sections()):
        try:
            se = m.get_section_start_and_end_time(i)
        except Exception as e:
            se = str(e)
        unreal.log(f"NAGARA_AUDIT  section[{i}] {m.get_section_name(i)} {se}")
    for n in unreal.AnimationLibrary.get_animation_notify_events(m):
        unreal.log(f"NAGARA_AUDIT  notify name={n.get_editor_property('notify_name')} t={unreal.AnimationLibrary.get_anim_notify_event_trigger_time(n)} dur={unreal.AnimationLibrary.get_anim_notify_event_duration(n)} cls={g(n,'notify_state_class')} {g(n,'notify')}")
