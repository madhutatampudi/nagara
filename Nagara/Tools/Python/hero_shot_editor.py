"""Take viewport screenshots of the hero in Lvl_HeroShowcase from inside the editor, then quit.
Run: UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_HeroShowcase "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/hero_shot_editor.py"
Output: Saved/Screenshots/WindowsEditor/<name>.png (names below; env HERO_SHOT_NAME is a prefix).
"""
import os
import unreal

PREFIX = os.environ.get("HERO_SHOT_NAME", "hero")
VIEWS = [
    (PREFIX + "_front", unreal.Vector(0, 260, 125), unreal.Rotator(0, 0, -90)),
    (PREFIX + "_close", unreal.Vector(0, 150, 135), unreal.Rotator(0, 0, -90)),
    (PREFIX + "_back", unreal.Vector(0, -260, 125), unreal.Rotator(0, 0, 90)),
]
events = []
t = 900                      # ticks to let shaders compile and the textures stream in
for v in VIEWS:
    events.append((t, "cam", v))
    events.append((t + 700, "shot", v))
    t += 1000
events.append((t, "quit", None))
state = {"tick": 0}


def on_tick(dt):
    state["tick"] += 1
    while events and state["tick"] >= events[0][0]:
        _, kind, v = events.pop(0)
        if kind == "cam":
            unreal.EditorLevelLibrary.set_level_viewport_camera_info(v[1], v[2])
        elif kind == "shot":
            unreal.SystemLibrary.execute_console_command(None, "HighResShot 1600x900 filename=" + v[0])
            unreal.log("NAGARA: shot " + v[0])
        else:
            unreal.log("NAGARA: shots done")
            unreal.unregister_slate_post_tick_callback(handle)
            unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")


handle = unreal.register_slate_post_tick_callback(on_tick)
unreal.log("NAGARA: shot script registered")
