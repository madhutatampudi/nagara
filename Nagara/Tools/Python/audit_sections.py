import unreal
for p in ["/Game/Variant_Combat/Anims/AM_ComboAttack", "/Game/Variant_Combat/Anims/AM_ChargedAttack", "/Game/Characters/EternalWarrior/Anims/EW_AM_ChargedAttack", "/Game/Combat/EnemyAnims/AM_Raider_Combo", "/Game/Combat/EnemyAnims/AM_Raider_Charged"]:
    m = unreal.load_asset(p)
    if not m: continue
    unreal.log("NAGARA_AUDIT %s len=%.3f " % (p.split('/')[-1], m.get_play_length()) + str([(str(m.get_section_name(i)), round(unreal.NagaraEnemy.get_montage_section_start_time(m, i), 3)) for i in range(m.get_num_sections())]))
