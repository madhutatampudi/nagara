"""The hero's skeleton starts with an extra bone (EW_Rig, the Blender armature) above 'root'. Unreal takes root motion from the first bone only, so the
forward step of every heavy stayed in the pose: the body lunged 75-125 cm away from the character and slid back when the swing ended.
This moves the travel of 'root' onto EW_Rig. Safe to run again: a clip whose root no longer travels is skipped."""
import unreal
A = unreal.EditorAssetLibrary; L = unreal.AnimationLibrary; D = "/Game/Characters/EternalWarrior/Anims/"
for n in ("EW_MM_Sword_Charged", "EW_MM_ChargedAttack", "EW_MM_Sword_Heavy", "EW_MM_Sword_Finisher", "EW_MM_Sword_Cleave", "EW_MM_Sword_Earthshaker", "EW_MM_Sword_Skyfall"):
    a = A.load_asset(D + n); keys = L.get_num_keys(a) if hasattr(L, "get_num_keys") else L.get_num_frames(a) + 1
    first = [L.get_bone_pose_for_frame(a, "EW_Rig", k, False) for k in range(keys)]; root = [L.get_bone_pose_for_frame(a, "root", k, False) for k in range(keys)]
    base = root[0].translation; go = [r.translation - base for r in root]; far = max(v.length() for v in go)
    if far < 5: unreal.log(f"NAGARA_RM {n}: nothing to move"); continue
    c = a.get_editor_property("controller") if False else L.get_animation_data_controller(a) if hasattr(L, "get_animation_data_controller") else a.controller
    one = unreal.Vector(1, 1, 1)
    c.open_bracket("root travel to the first bone", False)
    ok = c.set_bone_track_keys("EW_Rig", go, [f.rotation for f in first], [one] * keys, False)
    ok2 = c.set_bone_track_keys("root", [base] * keys, [r.rotation for r in root], [one] * keys, False)
    c.close_bracket(False)
    e = [L.get_bone_pose_for_frame(a, b, keys - 1, False).translation for b in ("EW_Rig", "root")]
    unreal.log(f"NAGARA_RM {n}: {keys} keys, {far:.0f} cm, set {ok} {ok2}, end EW_Rig {e[0].y:.0f} root {e[1].y:.0f}, saved {A.save_loaded_asset(a, False) if ok and ok2 else 'NO'}")
