"""NAGARA - read only: how much the front skirt bones move in the hero clips, next to the thighs. Nothing is saved.
A skirt bone that swings as far as the thigh (or further) is following the legs, which makes it pop."""
import unreal

a = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lib = unreal.AnimationLibrary
DST = "/Game/Characters/EternalWarrior/Anims/"
BONES = ["skirt_f_01", "skirt_f_02", "skirt_f_03", "thigh_l", "pelvis"]
CLIPS = ["EW_MM_Idle", "EW_MF_Unarmed_Walk_Fwd", "EW_MF_Unarmed_Jog_Fwd", "EW_MM_Jump", "EW_MM_Fall_Loop"]

def rot_range(d, bone, n):
    qs = [lib.get_bone_pose_for_frame(d, bone, k, False).rotation for k in range(n)]
    base = qs[0]
    best = 0.0
    for q in qs:
        # angle between this rotation and the first frame's, in degrees
        dot = abs(base.x * q.x + base.y * q.y + base.z * q.z + base.w * q.w)
        dot = min(1.0, dot)
        best = max(best, 2.0 * (180.0 / 3.14159265) * __import__("math").acos(dot))
    return best

for c in CLIPS:
    path = DST + c
    d = a.load_asset(path)
    if d is None:
        unreal.log("NAGARA: SKIRT %s missing" % c)
        continue
    n = lib.get_num_frames(d)
    parts = []
    for b in BONES:
        try:
            parts.append("%s %.1f" % (b, rot_range(d, b, n)))
        except Exception as e:
            parts.append("%s ERR %s" % (b, e))
    unreal.log("NAGARA: SKIRT %-24s frames %d | %s" % (c, n, " | ".join(parts)))
unreal.log("NAGARA: SKIRT DONE")
