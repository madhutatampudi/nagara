"""NAGARA - Fix 5 watch pass: screenshot every hero clip in Lvl_HeroShowcase.
Same tick-callback pattern as the existing hero_shot_editor.py, extended to a
clip list: for each clip, set the showcase hero to play it, take front / close /
back shots from the editor viewport, then move to the next clip and quit.
Run: UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_HeroShowcase "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/hero_qa_shots.py"
Output: Saved/Screenshots/WindowsEditor/heroqa_<clip>_<view>.png
Env vars: HERO_QA_CLIPS = comma-separated clip names (no path, e.g.
  EW_MM_Idle,EW_MM_Attack_01). Default: the full 45-asset watch list.
  HERO_QA_PREFIX = filename prefix (default heroqa).
  HERO_QA_VIEWS = comma-separated views (default front,close,back).
Check first: run hero_showcase_fix.py, then open Lvl_HeroShowcase and confirm
the hero is visible in the viewport. If a clip name is wrong the script logs
MISSING and moves on - it never stops the run.
Rollback: screenshots only, nothing in the project is changed.
"""
import os
import unreal

PREFIX = os.environ.get("HERO_QA_PREFIX", "heroqa")
DEFAULT_CLIPS = (
    "EW_MM_Idle,EW_MM_Jump,EW_MM_Land,EW_MM_Fall_Loop,EW_MM_WallJump,EW_MM_Dash,"
    "EW_MM_Attack_01,EW_MM_Attack_02,EW_MM_Attack_03,EW_MM_ChargedAttack,"
    "EW_MM_HitReact_Front_Lgt_01,EW_MM_HitReact_Front_Lgt_02,EW_MM_HitReact_Front_Lgt_03,"
    "EW_MM_HitReact_Front_Lgt_04,EW_MM_HitReact_Front_Med_01,EW_MM_HitReact_Front_Med_02,"
    "EW_MM_HitReact_Front_Hvy_01,EW_MM_HitReact_Back_Med_01,"
    "EW_MM_Death_Front_01,EW_MM_Death_Front_02,EW_MM_Death_Front_03,"
    "EW_MM_Death_Back_01,EW_MM_Death_Left_01,EW_MM_Death_Right_01,"
    "EW_MF_Unarmed_Walk_Fwd,EW_MF_Unarmed_Walk_Bwd,EW_MF_Unarmed_Jog_Fwd,EW_MF_Unarmed_Jog_Bwd"
)
CLIPS = [c.strip() for c in os.environ.get("HERO_QA_CLIPS", DEFAULT_CLIPS).split(",") if c.strip()]
VIEWS = {
    "front": (unreal.Vector(0, 260, 125), unreal.Rotator(0, 0, -90)),
    "close": (unreal.Vector(0, 150, 135), unreal.Rotator(0, 0, -90)),
    "back": (unreal.Vector(0, -260, 125), unreal.Rotator(0, 0, 90)),
}
WANT_VIEWS = [v.strip() for v in os.environ.get("HERO_QA_VIEWS", "front,close,back").split(",") if v.strip() in VIEWS]
BASE = "/Game/Characters/EternalWarrior/Anims/"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
eas = unreal.EditorActorSubsystem()

hero = None
for actor in eas.get_all_level_actors():
    if actor.get_actor_label() == "EW_Hero":
        hero = actor
        break
if hero is None:
    unreal.log("NAGARA: no actor labelled EW_Hero in this map - open Lvl_HeroShowcase first")
else:
    unreal.log("NAGARA: hero found, %d clips, views %s" % (len(CLIPS), WANT_VIEWS))

events = []
t = 900  # ticks to let shaders compile and textures stream in
for clip in CLIPS:
    events.append((t, "clip", clip))
    t += 300
    for view in WANT_VIEWS:
        events.append((t, "cam", view))
        events.append((t + 400, "shot", clip + "_" + view))
        t += 700
events.append((t, "quit", None))
state = {"tick": 0}


def on_tick(dt):
    state["tick"] += 1
    while events and state["tick"] >= events[0][0]:
        _, kind, v = events.pop(0)
        if kind == "clip":
            anim = assets.load_asset(BASE + v)
            if anim is None:
                unreal.log("NAGARA: MISSING clip, skipped: " + v)
            else:
                comp = hero.skeletal_mesh_component
                comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
                comp.set_animation(anim)
                comp.play(True)
                unreal.log("NAGARA: playing " + v)
        elif kind == "cam":
            loc, rot = VIEWS[v]
            unreal.EditorLevelLibrary.set_level_viewport_camera_info(loc, rot)
        elif kind == "shot":
            unreal.SystemLibrary.execute_console_command(None, "HighResShot 1600x900 filename=" + PREFIX + "_" + v)
            unreal.log("NAGARA: shot " + PREFIX + "_" + v)
        else:
            unreal.log("NAGARA: QA shots done")
            unreal.unregister_slate_post_tick_callback(handle)
            unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")


handle = unreal.register_slate_post_tick_callback(on_tick)
unreal.log("NAGARA: QA shot script registered")
