"""NAGARA - bake the navmesh of a test map. Must run inside the full editor (the commandlet locks nav builds):
  UnrealEditor.exe Nagara.uproject -ExecutePythonScript="<abs path>/build_navmesh.py" -unattended
Map defaults to the combat arena; override with env var NAGARA_NAV_MAP.
Waits some editor frames after loading so the async-load navigation lock is released before building.
"""
import os
import unreal

MAP = os.environ.get("NAGARA_NAV_MAP", "/Game/Maps/Test/Lvl_CombatArena")
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

state = {"frames": 0, "phase": "load", "handle": None}


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def tick(delta):
    state["frames"] += 1
    f = state["frames"]
    if state["phase"] == "load" and f > 30:
        levels.load_level(MAP)
        state["phase"] = "build"
        state["frames"] = 0
    elif state["phase"] == "build" and f > 120:
        # switch phase first: BUILDPATHS pumps Slate while it works, which re-enters this callback; with the
        # phase still "build" each re-entry started another bake until the stack overflowed (2026-11-15)
        state["phase"] = "wait"
        state["frames"] = 0
        unreal.SystemLibrary.execute_console_command(world(), "BUILDPATHS")
    elif state["phase"] == "wait" and f > 60:
        nav_sys = unreal.NavigationSystemV1.get_navigation_system(world())
        building = nav_sys.is_navigation_being_built(world()) if nav_sys else False
        if building and f < 3000:
            return
        navs = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.RecastNavMesh)]
        if os.environ.get("NAGARA_NAV_DYNAMIC") == "1":
            # procedural maps: rebuild tiles at runtime around geometry spawned during play (this map only)
            for n in navs:
                n.set_editor_property("runtime_generation", unreal.RuntimeGenerationType.DYNAMIC)
            unreal.log("NAGARA: runtime generation set to Dynamic on %d navmesh actor(s)" % len(navs))
        # probe: can we project the arena centre onto the navmesh?
        loc = unreal.NavigationSystemV1.project_point_to_navigation(world(), unreal.Vector(0, 0, 0), None, None, unreal.Vector(100, 100, 300))
        unreal.log("NAGARA: navmesh actors %s, projection of (0,0,0): %s" % ([n.get_name() for n in navs], loc))
        levels.save_current_level()
        unreal.log("NAGARA: navmesh saved in " + MAP)
        unreal.unregister_slate_post_tick_callback(state["handle"])
        unreal.SystemLibrary.quit_editor()


state["handle"] = unreal.register_slate_post_tick_callback(tick)
