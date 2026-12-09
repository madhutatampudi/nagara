"""NAGARA - measure the hero's locomotion clips (read only; 2026-11-30, foot-sliding fix approved by the owner).
For the blend space the hero uses (EW_BS_Idle_Walk_Run1) it logs the axes and every sample, then for each sample's clip
the real ground speed its planted feet imply: while a foot is down (within PLANT_BAND of its lowest height in the clip)
it moves backwards under the body at the speed the clip was authored for. A sample placed at a different speed on the
blend space's Speed axis is what makes the feet slide in game (Docs/Research/2026-11-30-hero-animation-diagnosis.md).
Changes nothing. Run headless: Tools/run_game.ps1 -Script hero_gait_speeds.py
Log lines: NAGARA_GAITSPEED ..."""
import math
import unreal

BS = "/Game/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run1"
FEET = ("foot_l", "foot_r", "ball_l", "ball_r")
RATE = 120.0          # samples per second through each clip
PLANT_BAND = 3.0      # cm above the foot's lowest point that still counts as planted
SPREAD = {}          # (clip, bone) -> 10th / 50th / 90th percentile planted speed (cm/s): uneven = the clip itself slides


def log(m):
    unreal.log("NAGARA_GAITSPEED " + m)


def median(v):
    v = sorted(v)
    return v[len(v) // 2] if v else 0.0


def measure(seq):
    length = unreal.AnimationLibrary.get_sequence_length(seq)
    n = max(8, int(length * RATE))
    times = [length * i / n for i in range(n + 1)]
    opts = unreal.AnimPoseEvaluationOptions()
    try:
        opts.set_editor_property("extract_root_motion", False)
    except Exception:
        pass
    poses = [unreal.AnimPoseExtensions.get_anim_pose_at_time(seq, t, opts) for t in times]
    names = [str(b) for b in unreal.AnimPoseExtensions.get_bone_names(poses[0])]
    out = {}
    for bone in FEET:
        if bone not in names:
            continue
        pts = [unreal.AnimPoseExtensions.get_bone_pose(p, bone, unreal.AnimPoseSpaces.WORLD).translation for p in poses]
        zmin = min(p.z for p in pts)
        speeds, vx, vy, frames = [], 0.0, 0.0, 0
        for i in range(1, len(pts)):
            a, b = pts[i - 1], pts[i]
            if a.z - zmin < PLANT_BAND and b.z - zmin < PLANT_BAND:
                dt = times[i] - times[i - 1]
                dx, dy = (b.x - a.x) / dt, (b.y - a.y) / dt
                speeds.append(math.hypot(dx, dy))
                vx += dx; vy += dy; frames += 1
        if frames:
            out[bone] = (median(speeds), math.degrees(math.atan2(-vy / frames, -vx / frames)), frames / RATE)
            q = sorted(speeds)
            SPREAD[(seq.get_name(), bone)] = (q[len(q) // 10], q[len(q) // 2], q[(len(q) * 9) // 10])
    root = [unreal.AnimPoseExtensions.get_bone_pose(p, "root", unreal.AnimPoseSpaces.WORLD).translation for p in (poses[0], poses[-1])] if "root" in names else None
    root_move = math.hypot(root[1].x - root[0].x, root[1].y - root[0].y) if root else -1.0
    return length, out, root_move


def report():
    bs = unreal.load_asset(BS)
    if bs is None:
        raise RuntimeError("blend space missing: " + BS)
    axes = list(bs.get_editor_property("blend_parameters"))
    for i, a in enumerate(axes):
        log("axis %d name=%s min=%.1f max=%.1f grid=%d snap=%s" % (i, a.get_editor_property("display_name"), a.get_editor_property("min"),
            a.get_editor_property("max"), a.get_editor_property("grid_num"), a.get_editor_property("snap_to_grid")))
    for prop in ("axis_to_scale_animation", "interpolate_using_grid", "preferred_triangulation_direction"):
        try:
            log("%s=%s" % (prop, bs.get_editor_property(prop)))
        except Exception as e:
            log("%s unreadable (%s)" % (prop, e))

    seen = {}
    for i, s in enumerate(bs.get_editor_property("sample_data")):
        seq = s.get_editor_property("animation")
        v = s.get_editor_property("sample_value")
        name = seq.get_name() if seq else "none"
        log("sample %d anim=%s value=(%.1f, %.1f) rate=%.2f" % (i, name, v.x, v.y, s.get_editor_property("rate_scale")))
        if seq and name not in seen:
            seen[name] = seq

    for name, seq in seen.items():
        length, feet, root_move = measure(seq)
        rm = seq.get_editor_property("enable_root_motion")
        parts = ["%s=%.0fcm/s@%.0fdeg(%.2fs)" % (b, sp, ang, dur) for b, (sp, ang, dur) in feet.items()]
        best = median([sp for b, (sp, ang, dur) in feet.items() if b.startswith("foot")]) if feet else 0.0
        log("clip %s len=%.2f rate=%.2f rootmotion=%s rootmove=%.1f plantspeed=%.0f %s" % (
            name, length, seq.get_editor_property("rate_scale"), rm, root_move, best, " ".join(parts)))
        log("spread %s %s" % (name, " ".join("%s=%.0f/%.0f/%.0f" % ((b,) + SPREAD[(name, b)]) for b in FEET if (name, b) in SPREAD)))
    log("DONE")


# hero_gait_fix.py imports measure(); run the report only when this file is the script being run
if __name__ != "hero_gait_speeds":
    report()
