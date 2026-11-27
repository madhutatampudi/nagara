"""Make every hero clip in-place: where the retargeted root bone travels, hold it at its first-frame value (the capsule moves
the character; a travelling root drags the mesh away from the capsule = rubber-band). Run after hero_retarget_anims.py and
hero_retarget_player.py. Safe to re-run (clips already in place are skipped).
"""
import unreal

a = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lib = unreal.AnimationLibrary
DST = "/Game/Characters/EternalWarrior/Anims/"
# Locomotion only (2026-11-23). Attacks, dash and Astra casts keep their root travel: they are root-motion clips.
LOCO = ("EW_MF_Unarmed_", "EW_MM_Idle", "EW_BS_", "EW_MM_Fall", "EW_MM_Land", "EW_MM_Jump")
fixed = 0
for p in a.list_assets(DST, recursive=False, include_folder=False):
    obj = p.split(".")[0]
    name = obj.split("/")[-1]
    if not name.startswith(LOCO):
        continue
    d = a.load_asset(obj)
    if d is None or d.get_class().get_name() != "AnimSequence":
        continue
    n = lib.get_num_frames(d)
    roots = [lib.get_bone_pose_for_frame(d, "root", k, False) for k in range(n)]
    travel = max(abs(r.translation.x - roots[0].translation.x) + abs(r.translation.y - roots[0].translation.y) + abs(r.translation.z - roots[0].translation.z) for r in roots)
    if travel < 20.0:
        continue
    pos = [unreal.Vector(roots[0].translation.x, roots[0].translation.y, roots[0].translation.z)] * n
    rot = [r.rotation for r in roots]
    scl = [r.scale3d for r in roots]
    c = d.get_editor_property("controller")
    c.open_bracket(unreal.Text("Hold root in place"), True)
    c.set_bone_track_keys("root", pos, rot, scl, True)
    c.close_bracket(True)
    a.save_loaded_asset(d, False)
    fixed += 1
    unreal.log("NAGARA: in-place %-32s root travel was %.0f cm" % (obj.split("/")[-1], travel))
unreal.log("NAGARA: held the root in %d clips" % fixed)
