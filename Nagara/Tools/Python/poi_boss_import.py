"""NAGARA boss hall kit import: Downloads/Blender/POI/SM_Boss_*.fbx -> /Game/World/City/BossHall/<Name>/<Name>.

Own script on purpose (poi_import.py rebuilds the shared MI_POI_/MI_City_ materials on load): this one only LOADS the role materials
(MI_City_<Role>, MI_POI_Gold, MI_POI_Ivy; never saves them) and the flame material /Game/World/City/BossHall/M_BossFlame (made by
boss_flame_material.py). Nanite on everywhere except the flame card (translucent/additive materials do not render on Nanite);
UCX_ collision kept; none on Torch_Wall, Banner_Torn, Chain_Hang and FlameCard (the import is told not to generate any, then the
convex count is checked). The FBX SOCKET_* empties arrive as static mesh sockets "Flame" / "Light"; when they do not, they are added
here from the same numbers (Blender m -> Unreal cm, Y mirrored).
Run (PowerShell, editor closed):  Tools/run_game.ps1 -Script poi_boss_import.py     env POI_ONLY=a,b limits the meshes.
Log: NAGARA: BOSS_IMPORT <mesh> ...; NAGARA: BOSS_IMPORT FAIL <reason>; NAGARA: BOSS_IMPORT DONE fails=<n>.
"""
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

FBX_DIR = "D:/AI/Game/Downloads/Blender/POI"
DEST = "/Game/World/City/BossHall"
CITY_MAT = "/Game/World/City/Materials"
POI_MAT = "/Game/World/POI/Materials"
ROLE = {"Stone": f"{CITY_MAT}/MI_City_Stone", "StoneTrim": f"{CITY_MAT}/MI_City_StoneTrim", "Rock": f"{CITY_MAT}/MI_City_Rock",
        "Wood": f"{CITY_MAT}/MI_City_Wood", "Cloth": f"{CITY_MAT}/MI_City_Cloth", "Rust": f"{CITY_MAT}/MI_City_Rust",
        "Gold": f"{POI_MAT}/MI_POI_Gold", "Ivy": f"{POI_MAT}/MI_POI_Ivy", "Flame": f"{DEST}/M_BossFlame", "Fungus": f"{DEST}/M_BossFungusGlow", "BannerCloth": f"{DEST}/MI_Boss_Cloth"}
NO_COLLISION = ("Torch_Wall", "Banner_Torn", "Chain_Hang", "Chain_Anchor", "Bones_", "Fungus_", "FlameCard")
SOCKETS = {"SM_Boss_Torch_Wall_A": {"Flame": (-0.4662, 0.0, 0.6072), "Light": (-0.5814, 0.0, 0.7878)},
           "SM_Boss_Brazier_Tall_A": {"Flame": (0.0, 0.0, 1.27), "Light": (0.0, 0.0, 1.80)},
           "SM_Boss_Fungus_B": {"Light": (0.0, 0.0, 0.7)}, "SM_Boss_Throne": {"Light": (-0.3, 0.0, 1.9)}}
FAILS = []


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def fail(msg):
    FAILS.append(msg)
    log("BOSS_IMPORT FAIL " + str(msg))


def import_mesh(name):
    flame = name == "SM_Boss_FlameCard"
    opt = unreal.FbxImportUI()
    opt.set_editor_property("import_mesh", True)
    opt.set_editor_property("import_materials", False)
    opt.set_editor_property("import_textures", False)
    opt.set_editor_property("import_animations", False)
    smd = opt.get_editor_property("static_mesh_import_data")
    smd.set_editor_property("combine_meshes", True)
    smd.set_editor_property("auto_generate_collision", not any(k in name for k in NO_COLLISION))
    smd.set_editor_property("build_nanite", not flame)
    smd.set_editor_property("generate_lightmap_u_vs", False)
    smd.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    smd.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    smd.set_editor_property("import_uniform_scale", 1.0)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", f"{FBX_DIR}/{name}.fbx")
    task.set_editor_property("destination_path", f"{DEST}/{name}")
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", opt)
    tools.import_asset_tasks([task])
    return assets.load_asset(f"{DEST}/{name}/{name}")


def convex_count(sm):
    try:
        agg = sm.get_editor_property("body_setup").get_editor_property("agg_geom")
        return len(agg.get_editor_property("convex_elems"))
    except Exception:
        return unreal.EditorStaticMeshLibrary.get_convex_collision_count(sm)


def place(name, mats):
    if not os.path.exists(f"{FBX_DIR}/{name}.fbx"):
        fail(f"{name} fbx missing")
        return
    sm = import_mesh(name)
    if not sm:
        fail(f"{name} import produced no mesh")
        return
    roles = []
    for idx, slot in enumerate(sm.get_editor_property("static_materials")):
        role = str(slot.get_editor_property("material_slot_name")).split(".")[0]
        roles.append(role)
        if role == "Cloth" and "Banner_Torn" in name and "BannerCloth" in mats:
            sm.set_material(idx, mats["BannerCloth"])       # dark, desaturated banners
        elif role in mats:
            sm.set_material(idx, mats[role])
        else:
            fail(f"{name} slot '{role}' has no material")
    flame = name == "SM_Boss_FlameCard"
    ns = sm.get_editor_property("nanite_settings")
    ns.set_editor_property("enabled", not flame)
    sm.set_editor_property("nanite_settings", ns)
    hulls = convex_count(sm)
    none_wanted = any(k in name for k in NO_COLLISION)
    if none_wanted and hulls:
        unreal.EditorStaticMeshLibrary.remove_collisions(sm)
        hulls = convex_count(sm)
    if none_wanted and hulls:
        fail(f"{name} still has {hulls} collision shapes")
    if not none_wanted and hulls == 0:
        fail(f"{name} has no UCX_ collision")
    for sname, loc in SOCKETS.get(name, {}).items():
        found = sm.find_socket(sname)
        if not found:
            try:
                s = unreal.StaticMeshSocket(outer=sm)
                s.set_editor_property("socket_name", sname)
                s.set_editor_property("relative_location", unreal.Vector(loc[0] * 100, -loc[1] * 100, loc[2] * 100))
                sm.add_socket(s)
                log(f"BOSS_IMPORT {name} socket {sname} added by hand")
            except Exception as err:
                fail(f"{name} socket {sname} not found and not addable: {err}")
        else:
            p = found.get_editor_property("relative_location")
            log(f"BOSS_IMPORT {name} socket {sname} from FBX at ({p.x:.1f},{p.y:.1f},{p.z:.1f}) cm")
    assets.save_loaded_asset(sm, False)
    box = sm.get_bounding_box()
    sz = box.max - box.min
    log(f"BOSS_IMPORT {name} nanite={0 if flame else 1} collision={hulls} slots={','.join(roles)} size={sz.x:.0f}x{sz.y:.0f}x{sz.z:.0f}cm "
        f"tris={sm.get_num_triangles(0)}")


mats = {}
for r, p in ROLE.items():
    a = assets.load_asset(p) if assets.does_asset_exist(p) else None
    if a:
        mats[r] = a
    elif r not in ("Flame", "Fungus", "BannerCloth"):
        fail(f"role material {r} missing: {p}")
if "Flame" not in mats:
    log("BOSS_IMPORT note: M_BossFlame not found; the flame card keeps the default material")
only = [s for s in os.environ.get("POI_ONLY", "").split(",") if s]
names = only or sorted(f[:-4] for f in os.listdir(FBX_DIR) if f.startswith("SM_Boss_") and f.lower().endswith(".fbx"))
for n in names:
    place(n, mats)
log("BOSS_IMPORT DONE fails=%d" % len(FAILS))
