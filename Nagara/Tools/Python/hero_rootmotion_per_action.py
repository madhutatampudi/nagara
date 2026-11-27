"""NAGARA - root motion per action (Fix 4).
Reads the root-bone travel of every hero clip and sets EnableRootMotion /
ForceRootLock per the approved table. Same AnimationLibrary bone-pose calls
as the existing hero_lock_root.py and hero_rootmotion_check.py.
THE TABLE (from the audit + cancel-windows.csv):
  - In-place (EnableRootMotion False, ForceRootLock True): ALL locomotion
    (EW_MF_Unarmed_Walk_*/Jog_*), EW_MM_Idle, EW_MM_Jump, EW_MM_Land,
    EW_MM_Fall_Loop, EW_MM_WallJump, hit reactions, deaths.
  - Root motion (EnableRootMotion True, ForceRootLock False): EW_MM_Sword_Heavy,
    EW_MM_Sword_Finisher, EW_MM_Sword_Charged, EW_MM_Dash, the 4 Astra casts
    (EW_MM_Astra_*). Light attacks stay in-place: they chain fast and the
    capsule movement carries them.
  - NOT in this script: the old punch clips EW_MM_Attack_01/02/03 and
    EW_MM_ChargedAttack - they are being replaced (Fix 1), so their flags
    are left alone and reported only.
SAFETY, READ THIS: hero_lock_root.py previously held the root at its first
frame in every clip whose root travelled > 20 cm, so the travel data in those
clips is GONE. This script REFUSES to enable root motion on a clip whose
measured root travel is under 5 cm and logs NEEDS ROOT TRAVEL: the animator
must author root travel into that clip in Sequencer/Control Rig first (Fix 1
and Fix 3), then re-run this script. Enabling root motion on a clip with no
root travel does nothing except break blending.
Order matters: run this AFTER Fix 3 re-retargets fresh clips (their root
travel is intact) and AFTER the new sword/Astra clips are baked. Do NOT run
hero_lock_root.py again afterwards on the root-motion clips - it would delete
their travel. If it is re-run, it must skip the ROOT_MOTION list below.
APPLY = False (default): report only - prints travel and the flag each clip
would get. APPLY = True: sets the flags and saves. Rollback: re-run with
APPLY = True after editing the table, or restore from the backup folder.
Run headless: run_game.ps1 -Script hero_rootmotion_per_action.py
"""
import unreal

APPLY = False
DST = "/Game/Characters/EternalWarrior/Anims/"
ROOT_MOTION = (
    "EW_MM_Sword_Heavy", "EW_MM_Sword_Finisher", "EW_MM_Sword_Charged",
    "EW_MM_Dash",
    "EW_MM_Astra_VajraBreaker", "EW_MM_Astra_SerpentsReach",
    "EW_MM_Astra_DivineBastion", "EW_MM_Astra_VajraStorm",
)
IN_PLACE_PREFIXES = ("EW_MF_Unarmed_Walk_", "EW_MF_Unarmed_Jog_")
IN_PLACE = (
    "EW_MM_Idle", "EW_MM_Jump", "EW_MM_Land", "EW_MM_Fall_Loop", "EW_MM_WallJump",
    "EW_MM_HitReact_Front_Lgt_01", "EW_MM_HitReact_Front_Lgt_02",
    "EW_MM_HitReact_Front_Lgt_03", "EW_MM_HitReact_Front_Lgt_04",
    "EW_MM_HitReact_Front_Med_01", "EW_MM_HitReact_Front_Med_02",
    "EW_MM_HitReact_Front_Hvy_01", "EW_MM_HitReact_Back_Med_01",
    "EW_MM_Death_Front_01", "EW_MM_Death_Front_02", "EW_MM_Death_Front_03",
    "EW_MM_Death_Back_01", "EW_MM_Death_Left_01", "EW_MM_Death_Right_01",
    "EW_MM_Sword_Light01", "EW_MM_Sword_Light02",
)
a = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lib = unreal.AnimationLibrary


def log(m):
    unreal.log("NAGARA: " + m)


def root_travel(anim):
    n = lib.get_num_frames(anim)
    roots = [lib.get_bone_pose_for_frame(anim, "root", k, False) for k in range(n)]
    return max(abs(r.translation.x - roots[0].translation.x) + abs(r.translation.y - roots[0].translation.y) + abs(r.translation.z - roots[0].translation.z) for r in roots)


changed = refused = reported = 0
for p in a.list_assets(DST, recursive=False, include_folder=False):
    obj = p.split(".")[0]
    d = a.load_asset(obj)
    if d is None or d.get_class().get_name() != "AnimSequence":
        continue
    name = obj.split("/")[-1]
    if name in ROOT_MOTION:
        want_rm, want_lock, group = True, False, "ROOT-MOTION"
    elif name in IN_PLACE or name.startswith(IN_PLACE_PREFIXES):
        want_rm, want_lock, group = False, True, "IN-PLACE"
    else:
        log("%-34s travel %6.1f cm  (not in table, left alone)" % (name, root_travel(d)))
        reported += 1
        continue
    travel = root_travel(d)
    now = (bool(d.get_editor_property("enable_root_motion")), bool(d.get_editor_property("force_root_lock")))
    if want_rm and travel < 5.0:
        log("%-34s travel %6.1f cm  REFUSED: no root travel to drive the capsule - author it in Control Rig first, then re-run" % (name, travel))
        refused += 1
        continue
    log("%-34s %-11s travel %6.1f cm  flags now %s -> want (rm=%s lock=%s)" % (name, group, travel, now, want_rm, want_lock))
    reported += 1
    if APPLY and now != (want_rm, want_lock):
        d.set_editor_property("enable_root_motion", want_rm)
        d.set_editor_property("force_root_lock", want_lock)
        a.save_loaded_asset(d, False)
        changed += 1
log("clips: reported %d, refused (no root travel) %d, flags changed %d, APPLY=%s" % (reported, refused, changed, APPLY))
if not APPLY:
    log("REPORT ONLY. Set APPLY = True to write the flags.")
