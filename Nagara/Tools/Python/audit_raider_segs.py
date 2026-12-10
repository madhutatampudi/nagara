import unreal
for n in ("AM_Raider_Combo", "AM_Raider_Charged"):
    m = unreal.load_asset("/Game/Combat/EnemyAnims/" + n)
    for sg in m.get_editor_property("slot_anim_tracks")[0].get_editor_property("anim_track").get_editor_property("anim_segments"):
        unreal.log("NAGARA_AUDIT %s start=%.3f a0=%.3f a1=%.3f rate=%.3f %s" % (n, sg.get_editor_property("start_pos"), sg.get_editor_property("anim_start_time"), sg.get_editor_property("anim_end_time"), sg.get_editor_property("anim_play_rate"), sg.get_editor_property("anim_reference").get_name()))
