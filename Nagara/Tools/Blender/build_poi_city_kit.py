"""NAGARA - build and export every world 1 hill city kit piece (PLACEHOLDER names; STAND-IN meshes until the Meshy art is
swapped in under the same names). Builders and the contract values: poi_city_kit.py. Exports
Downloads/Blender/POI/SM_City_<Family>_<Variant>.fbx (with UCX_ hulls), pivot on the ground, front along -X.

Headless:  Tools/Blender/run_poi.ps1 -Build build_poi_city_kit.py -Check SM_City_*
One piece: set NAGARA_CITY_ONLY=<glob> (e.g. SM_City_House_*) to build only matching pieces.
"""
import fnmatch
import importlib
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import poi_kit  # noqa: E402
import poi_fort  # noqa: E402
import poi_city_kit  # noqa: E402

importlib.reload(poi_kit)
importlib.reload(poi_fort)
importlib.reload(poi_city_kit)


def build():
    # only the kit's own objects are cleared, so a run that built the temple first (run_poi.ps1 -Build
    # build_poi_temple.py,build_poi_city_kit.py) can still check it afterwards
    for o in list(poi_kit.bpy.data.objects):
        if o.name.startswith("SM_City_") or o.name.startswith("UCX_SM_City_"):
            poi_kit.bpy.data.objects.remove(o, do_unlink=True)
    only = os.environ.get("NAGARA_CITY_ONLY", "")
    out = []
    for name, fn in poi_city_kit.pieces():
        if only and not fnmatch.fnmatchcase(name, only):
            continue
        t0 = time.time()
        obj = poi_city_kit.finish(fn(name))
        obj.data.calc_loop_triangles()
        hulls = sum(1 for o in poi_kit.bpy.data.objects if o.name.startswith(f"UCX_{name}_"))
        pts = [v.co for v in obj.data.vertices]
        size = [max(p[i] for p in pts) - min(p[i] for p in pts) for i in range(3)]
        print(f"POI_BUILD {name} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]} "
              f"hulls={hulls} size={size[0]:.1f}x{size[1]:.1f}x{size[2]:.1f} t={time.time() - t0:.1f}s")
        poi_kit.export_poi(obj)
        out.append(obj)
    return out


if __name__ == "__main__":
    build()
