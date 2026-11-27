"""NAGARA - re-run the retarget pipeline after the Fix 3 manual pose/chain fixes.
DO NOT RUN THIS until the manual work in IMPLEMENTATION.md Fix 3 steps 1-3 is
done in the editor: retarget pose checked by eye in RTG_Mannequin_to_EW,
IK Rig chains hand-checked (arms, fingers), and the Spatially Aware
Retargeting question answered (it is experimental, documented for 5.7, and
UNVERIFIED in 5.8 - check the installed engine before enabling anything).
Order inside this script (same scripts, same order as the original pipeline):
  1. hero_retarget_anims.py - rebuild RTG_Mannequin_to_EW and batch-retarget
     (self-check: retargeted jog must move >= 12 bones)
  2. hero_fix_rootmotion.py - move root travel out of the pelvis, ONLY for
     locomotion clips. WARNING: this script as written fixes every clip whose
     source root travels, including attacks. Before running step 2, check its
     source: the root-motion clips (EW_MM_Sword_Heavy, Finisher, Charged,
     EW_MM_Dash, EW_MM_Astra_*) must keep their root travel. If the script
     would strip it, skip step 2 for those clips by hand (see IMPLEMENTATION.md
     Fix 3 step 4) - do not let this runner do it blindly.
  3. hero_rootmotion_check.py (FIX = True) - copy EnableRootMotion /
     RootMotionRootLock / ForceRootLock flags from the Mannequin sources.
     NOTE: this overwrites the per-action flags set by
     hero_rootmotion_per_action.py. Run hero_rootmotion_per_action.py with
     APPLY = True AFTER this script, never before.
  4. hero_lock_root.py - NOT run by this script, on purpose. It holds the
     root at its first frame in every clip that travels > 20 cm, which would
     delete the root travel the root-motion clips need. If locomotion still
     needs locking after step 2, run hero_lock_root.py by hand and confirm
     it skips the ROOT_MOTION list in hero_rootmotion_per_action.py.
DRY_RUN = True (default): prints the commands in order and stops. Set
DRY_RUN = False to run them. The runner uses
unreal.PythonScriptLibrary.execute_python_script, which is UNVERIFIED in this
engine build - if a step fails with an attribute error, run that step by hand:
  run_game.ps1 -Script <step>.py
Rollback: restore Content/Characters/EternalWarrior/Anims from the backup
folder (run hero_backup.py first), then re-run hero_player_swap.py.
"""
import unreal

DRY_RUN = True
STEPS = (
    "D:/AI/Game/Nagara/Tools/Python/hero_retarget_anims.py",
    "D:/AI/Game/Nagara/Tools/Python/hero_fix_rootmotion.py",
    "D:/AI/Game/Nagara/Tools/Python/hero_rootmotion_check.py",
)


def log(msg):
    unreal.log("NAGARA: " + msg)


for i, step in enumerate(STEPS, 1):
    log("step %d: %s" % (i, step))
    if step.endswith("hero_fix_rootmotion.py"):
        log("  WARNING: check this script strips root travel only from locomotion clips, not from the root-motion clips (see header).")
    if step.endswith("hero_rootmotion_check.py"):
        log("  NOTE: this overwrites per-action root-motion flags - run hero_rootmotion_per_action.py APPLY=True afterwards.")
if DRY_RUN:
    log("DRY RUN only, nothing ran. Set DRY_RUN = False to run the pipeline.")
else:
    for step in STEPS:
        try:
            unreal.PythonScriptLibrary.execute_python_script(step)
            log("ran " + step)
        except Exception as e:
            log("FAILED %s: %s - run it by hand: run_game.ps1 -Script %s" % (step, e, step))
            break
    log("DONE - next: hero_rootmotion_per_action.py with APPLY = True, then the Fix 5 watch pass.")
