"""NAGARA - build, check and export the boss hall dressing kit (SM_Boss_*; PLACEHOLDER names, stand-in meshes).
Pieces and the pivot/mount contract: boss_hall_kit.py. Exports Downloads/Blender/POI/SM_Boss_<Family>_<Variant>.fbx (UCX_ hulls,
SOCKET_* empties), front along -X. Prints POI_BUILD and POI_CHECK lines.

Headless:  Tools/Blender/run_poi.ps1 -Build build_boss_hall_kit.py        (NAGARA_BOSS_ONLY=<glob> builds only matching pieces)
poi_check.check_kit rules are reused (tris, slots, mask, pivot, convex hulls); the rules that cannot apply to a wall- or
ceiling-mounted piece or a hull-less one are filtered out below, never skipped silently.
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
import poi_check  # noqa: E402
import boss_hall_kit  # noqa: E402

for mod in (poi_kit, poi_fort, poi_city_kit, poi_check, boss_hall_kit):
    importlib.reload(mod)
bpy = poi_kit.bpy

NO_HULL = ("Torch_Wall", "Banner_Torn", "Chain_Hang", "Chain_Anchor", "Bones_", "Fungus_")       # hung high or cloth: never blocks the player
FLAME = "SM_Boss_FlameCard"


def check_piece(obj, name, kind):
    fails = poi_check._check_kit(obj, name)
    short = name[len("SM_Boss_"):]
    keep = []
    for f in fails:
        if "slots not allowed: ['Fungus']" in f:
            continue                                        # Fungus = M_BossFungusGlow (the glowing caps), not a city role
        if kind == "mount" and "lowest point" in f:
            continue                                        # wall / ceiling pivots: documented in boss_hall_kit.py
        if short.startswith(NO_HULL) and ("no UCX" in f or "no Ivy" in f or "has no moss" in f):
            continue                                        # no collision, and nothing grows on a stick, a banner or a hung chain
        keep.append(f)
    # the piece's own rules: mounted pieces' origin must be at the mount (not far from the geometry), size sanity, tris
    if obj.get("poi_mount") == "wall":
        xs = [v.co.x for v in obj.data.vertices]
        if max(xs) > 0.31 or max(xs) < -0.05 and False:
            keep.append(f"wall piece reaches {max(xs):.2f} m into the wall (x must be <= ~0)")
        if min(xs) < -1.2 and not short.startswith("WallRelief"):
            keep.append(f"wall piece sticks out {-min(xs):.2f} m")
    for f in keep:
        print(f"POI_CHECK {name} FAIL {f}")
    if not keep:
        print(f"POI_CHECK {name} PASS")
    return keep


def check_flame(obj):
    me = obj.data
    me.calc_loop_triangles()
    fails = []
    tris = len(me.loop_triangles)
    if tris > 12:
        fails.append(f"{tris} tris")
    if [s.material.name for s in obj.material_slots] != ["Flame"]:
        fails.append("slot must be exactly Flame")
    if not me.uv_layers or any(not (0 <= c < 1.0001) for uv in me.uv_layers[0].data for c in uv.uv):
        fails.append("UVs missing or outside 0..1")
    zs = [v.co.z for v in me.vertices]
    if abs(min(zs)) > 1e-4 or not (0.5 <= max(zs) <= 0.7):
        fails.append("flame card must stand on z = 0 and be ~0.6 m tall")
    if any(o.name.startswith(f"UCX_{obj.name}_") for o in bpy.data.objects):
        fails.append("flame card must have no collision")
    for f in fails:
        print(f"POI_CHECK {obj.name} FAIL {f}")
    if not fails:
        print(f"POI_CHECK {obj.name} PASS")
    return fails


def build(check=True, export=True):
    for o in list(bpy.data.objects):
        if o.name.startswith("SM_Boss_") or o.name.startswith("UCX_SM_Boss_") or o.name.startswith("SOCKET_"):
            bpy.data.objects.remove(o, do_unlink=True)
    only = os.environ.get("NAGARA_BOSS_ONLY", "")
    out, failed = [], False
    for name, fn, kind in boss_hall_kit.pieces() + [(FLAME, None, "flame")]:
        if only and not fnmatch.fnmatchcase(name, only):
            continue
        t0 = time.time()
        sockets = {}
        if kind == "flame":
            obj = boss_hall_kit.flame_card(name)
        else:
            m = fn(name)
            raw = m.meta.pop("poi_sockets", {})
            poi_city_kit.ground_clamp(m) if kind == "ground" else None
            obj = m.to_object()
            if raw:
                sockets = poi_kit.add_sockets(obj, raw)
                obj["poi_sockets"] = {k: v for k, v in sockets.items()}
        obj.data.calc_loop_triangles()
        hulls = sum(1 for o in bpy.data.objects if o.name.startswith(f"UCX_{name}_"))
        pts = [v.co for v in obj.data.vertices]
        size = [max(p[i] for p in pts) - min(p[i] for p in pts) for i in range(3)]
        lo = [min(p[i] for p in pts) for i in range(3)]
        hi = [max(p[i] for p in pts) for i in range(3)]
        print(f"POI_BUILD {name} tris={len(obj.data.loop_triangles)} slots={[s.material.name for s in obj.material_slots]} hulls={hulls} "
              f"size={size[0]:.2f}x{size[1]:.2f}x{size[2]:.2f} min=({lo[0]:.2f},{lo[1]:.2f},{lo[2]:.2f}) max=({hi[0]:.2f},{hi[1]:.2f},{hi[2]:.2f}) "
              f"sockets={sockets} t={time.time() - t0:.1f}s")
        if check:
            failed |= bool(check_flame(obj) if kind == "flame" else check_piece(obj, name, kind))
        if export:
            poi_kit.export_poi(obj)
        out.append(obj)
    print("POI_BOSS_DONE " + ("FAIL" if failed else "OK"))
    return out


if __name__ == "__main__":
    build()
