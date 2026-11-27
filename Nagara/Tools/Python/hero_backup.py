"""NAGARA - back up the hero animation work before any Fix 1-5 change.
Copies Content/Characters/EternalWarrior and Tools/Python into a timestamped
folder next to the project: D:\\AI\\Game\\Nagara\\_backup_heroanim_YYYYMMDD_HHMM\\
Run headless: run_game.ps1 -Script hero_backup.py
Safety: DRY_RUN = True by default, it only prints what it would copy. Set
DRY_RUN = False in this file to actually copy. Rollback: the backup folder IS
the rollback - copy its contents back over the project folder. Nothing in the
project is touched by this script.
"""
import os
import shutil
import time
import unreal

DRY_RUN = True
PROJECT = "D:/AI/Game/Nagara"
STAMP = time.strftime("%Y%m%d_%H%M")
DEST = os.path.join(PROJECT, "_backup_heroanim_" + STAMP)
COPY = ("Content/Characters/EternalWarrior", "Tools/Python")


def log(m):
    unreal.log("NAGARA: " + str(m))


log("backup destination: " + DEST)
for rel in COPY:
    src = os.path.join(PROJECT, rel)
    dst = os.path.join(DEST, rel.replace("/", os.sep))
    if not os.path.isdir(src):
        log("MISSING, skipped: " + src)
        continue
    n = sum(len(fs) for _, _, fs in os.walk(src))
    log("would copy %s (%d files) -> %s" % (src, n, dst))
    if not DRY_RUN:
        shutil.copytree(src, dst)
        log("copied %s" % rel)
if DRY_RUN:
    log("DRY RUN only, nothing copied. Set DRY_RUN = False to copy.")
else:
    log("DONE backup at " + DEST)
