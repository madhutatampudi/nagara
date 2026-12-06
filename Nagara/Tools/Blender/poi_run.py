"""NAGARA - headless driver for the POI model scripts (owner asked for headless Blender, 2026-11-29).

    blender.exe -b --factory-startup --python-exit-code 1 --python poi_run.py -- [--build build_poi_x.py] [--check SM_POI_X ...]
                [--render SM_POI_X ...] [--out <dir>]

--city runs the hill city layout checks (poi_check.check_city) on the scene build_poi_city_layout.py made.
--kit SM_City_X ... checks hill city kit pieces with poi_check.check_kit (also what --check does for SM_City_* names).
--build runs a build script (it resets the scene, builds and exports); --check measures models against poi_check.SPECS;
--render writes preview renders with poi_render. Exits with code 1 when any check fails, so callers can tell.
Use Tools/Blender/run_poi.ps1 rather than calling this by hand.
"""
import importlib
import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)


def _args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opts = {"build": [], "check": [], "kit": [], "render": [], "city": False, "out": "D:/AI/Game/Nagara/Saved/Review/poi"}
    key = None
    for a in argv:
        if a.startswith("--"):
            key = a[2:]
            opts["city"] |= key == "city"     # hill city layout checks (poi_check.check_city), after the builds
            continue
        if key == "out":
            opts["out"] = a
        elif key in opts:
            # powershell -File passes "a,b" as one string: split it (2026-12-01)
            opts[key] += [x for x in a.split(",") if x]
    return opts


def main():
    opts = _args()
    for script in opts["build"]:
        path = script if os.path.isabs(script) else os.path.join(HERE, script)
        print(f"POI_RUN build {path}")
        runpy.run_path(path, run_name="__main__")
    failed = False
    if opts["check"]:
        import poi_check
        importlib.reload(poi_check)
        for name in opts["check"]:
            failed |= bool(poi_check.check(name))
    if opts["kit"]:
        # hill city kit rules (poi_check.check_kit); SM_City_* names given to --check get them too. Wildcards allowed.
        import poi_check
        importlib.reload(poi_check)
        for name in opts["kit"]:
            failed |= bool(poi_check.check(name) if any(c in name for c in "*?[") else poi_check.check_kit(name))
    if opts["city"]:
        import poi_check
        importlib.reload(poi_check)
        failed |= bool(poi_check.check_city())
    if opts["render"]:
        import poi_render
        importlib.reload(poi_render)
        for name in opts["render"]:
            for path in poi_render.render_views(name, opts["out"]):
                print(f"POI_RUN render {path}")
    print("POI_RUN done " + ("FAIL" if failed else "OK"))
    if failed:
        sys.exit(1)


main()
