import unreal
for n in ("NE_attack01", "NE_attack03", "NE_attack05"):
    s = unreal.load_asset("/Game/Knife_light/VFX/" + n)
    unreal.log("NAGARA_AUDIT %s %s" % (n, s))
    try:
        for p in s.get_exposed_parameters() if hasattr(s, "get_exposed_parameters") else []:
            unreal.log("NAGARA_AUDIT   param %s" % p)
    except Exception as e:
        unreal.log("NAGARA_AUDIT   params ERR %s" % e)
    try:
        unreal.log("NAGARA_AUDIT   fixed bounds=%s warmup=%s" % (s.get_editor_property("fixed_bounds"), s.get_editor_property("warmup_time")))
    except Exception as e:
        unreal.log("NAGARA_AUDIT   bounds ERR %s" % e)
for m in ("Materials/Master/M_excessive", "Materials/Slash01/MI_mid01", "Materials/Slash01/MI_out01"):
    mat = unreal.load_asset("/Game/Knife_light/" + m)
    unreal.log("NAGARA_AUDIT %s" % mat.get_name())
    try:
        mi = mat
        if hasattr(mi, "get_editor_property"):
            for k in ("scalar_parameter_values", "vector_parameter_values"):
                for v in mi.get_editor_property(k):
                    unreal.log("NAGARA_AUDIT   %s %s = %s" % (k[:6], v.get_editor_property("parameter_info").get_editor_property("name"), v.get_editor_property("parameter_value")))
    except Exception as e:
        unreal.log("NAGARA_AUDIT   ERR %s" % e)
sm = unreal.load_asset("/Game/Knife_light/Mesh/SM_slash")
b = sm.get_bounds(); unreal.log("NAGARA_AUDIT SM_slash bounds origin=%s extent=%s" % (b.origin, b.box_extent))
