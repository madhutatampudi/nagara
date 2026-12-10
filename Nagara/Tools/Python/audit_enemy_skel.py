import unreal
def sk(a):
    try: return a.get_editor_property("skeleton").get_path_name()
    except Exception as e: return "ERR %s" % e
for p in ["/Game/Variant_Combat/Anims/AM_ComboAttack", "/Game/Combat/EnemyAnims/AM_Raider_Combo", "/Game/Combat/EnemyAnims/EN_EW_MM_Sword_Light01", "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01", "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"]:
    a = unreal.load_asset(p)
    unreal.log("NAGARA_AUDIT %s skeleton=%s" % (p.split("/")[-1], sk(a) if "SKM" not in p else a.get_editor_property("skeleton").get_path_name()))
m = unreal.load_asset("/Game/Combat/EnemyAnims/AM_Raider_Combo")
for t in m.get_editor_property("slot_anim_tracks"):
    unreal.log("NAGARA_AUDIT slot name=%s" % t.get_editor_property("slot_name"))
b = unreal.load_asset("/Game/Combat/Blueprints/BP_ForestRaider"); cdo = unreal.get_default_object(b.generated_class())
unreal.log("NAGARA_AUDIT raider mesh=%s abp=%s" % (cdo.get_editor_property("mesh").get_editor_property("skeletal_mesh_asset").get_path_name(), cdo.get_editor_property("mesh").get_editor_property("anim_class")))
