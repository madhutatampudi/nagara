"""Make the hero's locomotion clips in-place: remove the root-bone travel the retargeter folded into his pelvis.
The IK retargeter folds the Mannequin's root-bone travel into the pelvis; the pelvis cannot be held by Unreal's root lock, so
the mesh runs ahead of the capsule and snaps back at each loop (rubber-band). For every retargeted clip whose source root
travels, move that travel (scaled to his proportions) to his root bone and take it out of his pelvis.
Axes: the root's own keys are in component space (forward +Y, right +X, like the Mannequin's root), the pelvis keys are in the
root's rotated local frame (forward +Z, lateral X, sign measured from the data). Run after hero_retarget_anims.py and
hero_retarget_player.py, on freshly retargeted clips only (it skips clips whose root already travels).
"""
import unreal

a = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lib = unreal.AnimationLibrary
DST = "/Game/Characters/EternalWarrior/Anims/"
SRC_ROOTS = ("/Game/Characters/Mannequins/Anims/Unarmed", "/Game/Characters/Mannequins/Anims/Death", "/Game/Characters/Mannequins/Anims/Rifle/HitReact")


def log(m):
    unreal.log("NAGARA: " + m)


src = {}
for root in SRC_ROOTS:
    for p in a.list_assets(root, recursive=True, include_folder=False):
        obj = p.split(".")[0]
        asset = a.load_asset(obj)
        if asset and asset.get_class().get_name() == "AnimSequence":
            src[obj.split("/")[-1]] = asset
fixed = skipped = 0
for name, s in src.items():
    d = a.load_asset(DST + "EW_" + name)
    if d is None:
        continue
    n = lib.get_num_frames(s)
    if n != lib.get_num_frames(d):
        log("%s frame counts differ (%d vs %d), skipped" % (name, n, lib.get_num_frames(d)))
        continue
    ty = [lib.get_bone_pose_for_frame(s, "root", k, False).translation.y for k in range(n)]
    tx = [lib.get_bone_pose_for_frame(s, "root", k, False).translation.x for k in range(n)]
    ty = [v - ty[0] for v in ty]; tx = [v - tx[0] for v in tx]
    if max(max(abs(v) for v in ty), max(abs(v) for v in tx)) < 20.0:
        skipped += 1
        continue
    roots = [lib.get_bone_pose_for_frame(d, "root", k, False) for k in range(n)]
    if max(abs(r.translation.y - roots[0].translation.y) for r in roots) > 20.0 or max(abs(r.translation.x - roots[0].translation.x) for r in roots) > 20.0:
        skipped += 1                     # already fixed on an earlier run
        continue
    pel = [lib.get_bone_pose_for_frame(d, "pelvis", k, False) for k in range(n)]
    # how far the retargeter moved the pelvis per cm of source travel (least squares): forward in local Z, lateral in local X
    dz = [pel[k].translation.z - pel[0].translation.z for k in range(n)]
    dx = [pel[k].translation.x - pel[0].translation.x for k in range(n)]
    syy = sum(v * v for v in ty); sxx = sum(v * v for v in tx)
    sy = sum(dz[k] * ty[k] for k in range(n)) / syy if syy > 1.0 else 0.0
    sx = sum(dx[k] * tx[k] for k in range(n)) / sxx if sxx > 1.0 else 0.0
    pos_root, rot_root, scl_root, pos_pel, rot_pel, scl_pel = [], [], [], [], [], []
    for k in range(n):
        r, p = roots[k], pel[k]
        # IN-PLACE: the engine's root lock did not hold the root, so the mesh ran ahead of the capsule. The capsule moves him;
        # the clips keep no root travel (root fixed at its first-frame value, the pelvis loses the travel it picked up).
        pos_root.append(unreal.Vector(roots[0].translation.x, roots[0].translation.y, roots[0].translation.z))
        rot_root.append(r.rotation); scl_root.append(r.scale3d)
        pos_pel.append(unreal.Vector(p.translation.x - sx * tx[k], p.translation.y, p.translation.z - sy * ty[k]))
        rot_pel.append(p.rotation); scl_pel.append(p.scale3d)
    c = d.get_editor_property("controller")
    c.open_bracket(unreal.Text("Move root travel from pelvis to root"), True)
    c.set_bone_track_keys("root", pos_root, rot_root, scl_root, True)
    c.set_bone_track_keys("pelvis", pos_pel, rot_pel, scl_pel, True)
    c.close_bracket(True)
    a.save_loaded_asset(d, False)
    fixed += 1
    log("fixed %-34s frames %d  forward %.0f cm (pelvis scale %.2f)  lateral %.0f cm (%.2f)" % (name, n, ty[-1], sy, tx[-1], sx))
log("fixed %d clips, left %d in place" % (fixed, skipped))
