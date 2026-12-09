"""NAGARA - foot-sliding fix for the hero's locomotion blend space (2026-11-30; approved by the owner the same day).
Diagnosis (Docs/Research/2026-11-30-hero-animation-diagnosis.md, measured by hero_gait_speeds.py): the walk clips' feet
move at about 255 cm/s and the jog clips' at about 482 cm/s, but EW_BS_Idle_Walk_Run1 placed them at 300 and 600 on its
Speed axis. At the hero's 200 cm/s walk and 450 cm/s jog the blended feet then move slower than the body, so they slide.
What this does (play-rate matching, no plugin):
  - each row of samples (walk, jog) is placed at the real speed of its forward clip;
  - each sample's RateScale evens out the small speed differences between directions (clamped to 0.85-1.15);
  - the Speed axis ends at the jog speed, so faster input (sprint, 700 cm/s) plays the jog faster in proportion
    (the blend space's Axis To Scale Animation = Speed, set by gb_hero_locomotion.py) instead of clamping;
  - the blend space's data is rebuilt (UNagaraEditorLibrary.rebuild_blend_space) and the asset saved.
Rollback: git checkout the asset (Content/Characters/EternalWarrior/Anims/EW_BS_Idle_Walk_Run1.uasset).
Dry run (logs, saves nothing): set NAGARA_DRY_RUN=1. Run headless: Tools/run_game.ps1 -Script hero_gait_fix.py
Log lines: NAGARA: GAITFIX ..."""
import os
import sys
import unreal

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
import hero_gait_speeds as g   # noqa: E402  (measure() only; its report does not run on import)

DRY = os.environ.get("NAGARA_DRY_RUN", "") == "1"
RATE_MIN, RATE_MAX = 0.85, 1.15


def log(m):
    unreal.log("NAGARA: GAITFIX " + m)


def clip_speed(seq):
    """ground speed the clip's planted feet imply (cm/s): the mean of the two feet"""
    _, feet, _ = g.measure(seq)
    v = [feet[b][0] for b in ("foot_l", "foot_r") if b in feet]
    return sum(v) / len(v) if v else 0.0


bs = unreal.load_asset(g.BS)
if bs is None:
    raise RuntimeError("blend space missing: " + g.BS)
samples = list(bs.get_editor_property("sample_data"))
params = list(bs.get_editor_property("blend_parameters"))
SPEED = 1   # axis 1 is Speed (hero_gait_speeds.py: axis 0 Direction, axis 1 Speed)
assert str(params[SPEED].get_editor_property("display_name")) == "Speed", "axis 1 is not Speed"

# rows by the current Speed value: 0 = idle, the rest grouped by value (walk 300, jog 600 before the fix)
speeds = {}
for s in samples:
    seq = s.get_editor_property("animation")
    if seq and seq.get_name() not in speeds:
        speeds[seq.get_name()] = clip_speed(seq)
rows = sorted({round(s.get_editor_property("sample_value").y, 1) for s in samples})
row_speed = {}
for r in rows:
    if r == 0.0:
        row_speed[r] = 0.0
        continue
    # the row's forward clip (direction 0) sets the row's speed
    fwd = [s for s in samples if round(s.get_editor_property("sample_value").y, 1) == r and abs(s.get_editor_property("sample_value").x) < 1.0]
    seq = fwd[0].get_editor_property("animation") if fwd else None
    row_speed[r] = round(speeds.get(seq.get_name(), 0.0), 1) if seq else 0.0
    log("row %.0f -> %.1f cm/s (from %s)" % (r, row_speed[r], seq.get_name() if seq else "none"))
assert all(v > 0.0 for r, v in row_speed.items() if r > 0.0), "a row has no measured forward clip"
top = max(row_speed.values())

new_samples = []
for i, s in enumerate(samples):
    seq = s.get_editor_property("animation")
    v = s.get_editor_property("sample_value")
    r = round(v.y, 1)
    nv = unreal.Vector(v.x, row_speed[r], v.z)
    rate = 1.0
    if r > 0.0 and seq and speeds.get(seq.get_name(), 0.0) > 0.0:
        rate = min(RATE_MAX, max(RATE_MIN, row_speed[r] / speeds[seq.get_name()]))
    log("sample %d %s (%.0f, %.0f) -> (%.0f, %.1f) clip %.0f cm/s rate %.2f -> %.3f" % (
        i, seq.get_name() if seq else "none", v.x, v.y, nv.x, nv.y, speeds.get(seq.get_name(), 0.0) if seq else 0.0,
        s.get_editor_property("rate_scale"), rate))
    s.set_editor_property("sample_value", nv)
    s.set_editor_property("rate_scale", rate)
    new_samples.append(s)

if DRY:
    log("DRY RUN: nothing changed")
else:
    # snapping off first (samples now sit between grid lines), then the samples, then the axis end at the top row
    params[SPEED].set_editor_property("snap_to_grid", False)
    bs.set_editor_property("blend_parameters", params)
    bs.set_editor_property("sample_data", new_samples)
    params = list(bs.get_editor_property("blend_parameters"))
    params[SPEED].set_editor_property("max", top)
    bs.set_editor_property("blend_parameters", params)
    valid = unreal.NagaraEditorLibrary.rebuild_blend_space(bs)
    if valid != len(new_samples):
        raise RuntimeError("only %d of %d samples are valid after the rebuild: not saved" % (valid, len(new_samples)))
    unreal.EditorAssetLibrary.save_loaded_asset(bs, False)
    after = list(bs.get_editor_property("sample_data"))
    p = bs.get_editor_property("blend_parameters")[SPEED]
    log("saved: %d of %d samples valid, speed axis %.1f-%.1f snap=%s, rows now %s" % (
        valid, len(after), p.get_editor_property("min"), p.get_editor_property("max"), p.get_editor_property("snap_to_grid"),
        sorted({round(s.get_editor_property("sample_value").y, 1) for s in after})))
log("DONE")
