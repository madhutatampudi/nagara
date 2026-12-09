"""NAGARA world 1 places: shoot every POICam_* camera in Lvl_POIPreview from inside the editor, then quit.

Run (PowerShell, editor closed; it opens the editor window, do not type while it runs):
  UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_POIPreview "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/poi_shot_editor.py"
Output: Saved/Screenshots/WindowsEditor/poi_ue_<model>_<view>.png. Env POI_SHOT_FILTER=<text> shoots only matching cameras,
POI_SHOT_WAIT=<s> sets the first wait (shaders and Nanite streaming on first open).

One camera at a time: pilot it (so its field of view is used), wait SETTLE seconds for Lumen and streaming, ask for a
HighResShot, and move on only when that file exists (a busy editor services one screenshot request at a time; a second
request before the first is written replaces it). Game view hides the editor icons. Gives up on a camera after 90 s.
"""
import os
import unreal

WAIT_START = float(os.environ.get("POI_SHOT_WAIT", "150"))
SETTLE = 12.0
GIVE_UP = 90.0
OUT = "D:/AI/Game/Nagara/Saved/Screenshots/WindowsEditor"   # absolute: Paths.project_saved_dir() is relative to Binaries
DIAG_CAM = "POICam_SM_POI_GrandTemple_silhouette"           # shot again with r.Nanite 0 (= the fallback mesh), to compare
lvl = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
flt = [f for f in os.environ.get("POI_SHOT_FILTER", "").split(",") if f]   # comma list of label parts
cams = sorted((a for a in eas.get_all_level_actors() if isinstance(a, unreal.CameraActor)
               and a.get_actor_label().startswith("POICam_") and (not flt or any(f in a.get_actor_label() for f in flt))),
              key=lambda a: a.get_actor_label())
diag = [c for c in cams if c.get_actor_label() == DIAG_CAM]
if diag:
    cams.append(diag[0])                         # the last shot runs with Nanite off: named ..._fallback
state = {"time": 0.0, "phase": "start", "at": 0.0, "i": 0, "taken": 0}
for sm_actor in eas.get_all_level_actors():
    if isinstance(sm_actor, unreal.StaticMeshActor) and sm_actor.get_actor_label().startswith("SM_POI_"):
        mesh = sm_actor.static_mesh_component.static_mesh
        ns = mesh.get_editor_property("nanite_settings")
        unreal.log(f"NAGARA: POI_NANITE {mesh.get_name()} enabled={ns.get_editor_property('enabled')} "
                   f"fallback_pct={ns.get_editor_property('fallback_percent_triangles')} "
                   f"fallback_err={ns.get_editor_property('fallback_relative_error')} tris_lod0={mesh.get_num_triangles(0)}")


def is_fallback_shot():
    return bool(diag) and state["i"] == len(cams) - 1


def shot_name(cam):
    label = cam.get_actor_label()[len("POICam_"):]
    label = label[len("SM_POI_"):] if label.startswith("SM_POI_") else label      # POICam_CityKit_<row> keeps its name
    return "poi_ue_" + label + ("_fallback" if is_fallback_shot() else "")


def finish():
    lvl.eject_pilot_level_actor()
    unreal.log(f"NAGARA: POI_SHOT done {state['taken']}/{len(cams)}")
    unreal.unregister_slate_post_tick_callback(handle)
    unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")


def on_tick(dt):
    s = state
    s["time"] += dt
    if s["phase"] == "start":
        if s["time"] >= WAIT_START:
            lvl.editor_set_game_view(True)
            s["phase"], s["at"] = "next", s["time"]
        return
    if s["i"] >= len(cams):
        finish()
        return
    cam = cams[s["i"]]
    path = os.path.join(OUT, shot_name(cam) + ".png")
    if s["phase"] == "next":
        if os.path.exists(path):
            os.remove(path)
        if is_fallback_shot():
            unreal.SystemLibrary.execute_console_command(None, "r.Nanite 0")
        lvl.pilot_level_actor(cam)
        s["phase"], s["at"] = "settle", s["time"]
    elif s["phase"] == "settle" and s["time"] - s["at"] >= SETTLE:
        # re-lock the camera right before the shot: a stray mouse move over the viewport moves the piloted view
        # (2026-11-29: two shots came out from the wrong place although the cameras in the map were right)
        lvl.eject_pilot_level_actor()
        lvl.pilot_level_actor(cam)
        unreal.SystemLibrary.execute_console_command(None, f"HighResShot 1600x900 filename={shot_name(cam)}")
        s["phase"], s["at"] = "wait_file", s["time"]
    elif s["phase"] == "wait_file":
        if os.path.exists(path):
            s["taken"] += 1
            unreal.log("NAGARA: POI_SHOT " + shot_name(cam))
        elif s["time"] - s["at"] < GIVE_UP:
            return
        else:
            unreal.log("NAGARA: POI_SHOT FAIL no file for " + shot_name(cam))
        s["i"] += 1
        s["phase"] = "next"


unreal.SystemLibrary.execute_console_command(None, "r.ScreenPercentage 100")
# NOTE (2026-11-30): run this while nobody is using the PC. When the editor window falls behind other windows its viewport
# stops redrawing and the next HighResShot never completes (the run stalls after one shot). Turning off the editor's
# background throttling did not help (not exposed to Python; the -ini override did not change it).
handle = unreal.register_slate_post_tick_callback(on_tick)
unreal.log(f"NAGARA: POI_SHOT registered {len(cams)} cameras, first shot after {WAIT_START:.0f} s")
