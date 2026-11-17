"""Compare root-motion flags of the Mannequin clips with the hero's retargeted clips (and fix the hero's to match).
Run headless: run_game.ps1 -Script hero_rootmotion_check.py     Set FIX = True to copy the flags.
"""
import unreal

FIX = True
a = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lib = unreal.AnimationLibrary
SRC_ROOTS = ("/Game/Characters/Mannequins/Anims/Unarmed", "/Game/Characters/Mannequins/Anims/Death", "/Game/Characters/Mannequins/Anims/Rifle/HitReact")
DST = "/Game/Characters/EternalWarrior/Anims/"


def log(m):
    unreal.log("NAGARA: " + m)


def flags(anim):
    return (bool(anim.get_editor_property("enable_root_motion")), str(anim.get_editor_property("root_motion_root_lock")), bool(anim.get_editor_property("force_root_lock")))


src = {}
for root in SRC_ROOTS:
    for p in a.list_assets(root, recursive=True, include_folder=False):
        obj = p.split(".")[0]
        asset = a.load_asset(obj)
        if asset and asset.get_class().get_name() == "AnimSequence":
            src[obj.split("/")[-1]] = asset
changed = same = missing = 0
for name, s in src.items():
    d = a.load_asset(DST + "EW_" + name)
    if d is None:
        missing += 1
        continue
    fs, fd = flags(s), flags(d)
    if fs == fd:
        same += 1
        continue
    log("%-34s source %s  hero %s" % (name, fs, fd))
    if FIX:
        d.set_editor_property("enable_root_motion", fs[0])
        d.set_editor_property("root_motion_root_lock", s.get_editor_property("root_motion_root_lock"))
        d.set_editor_property("force_root_lock", fs[2])
        a.save_loaded_asset(d, False)
        changed += 1
log("clips: same %d, changed %d, missing %d" % (same, changed, missing))
