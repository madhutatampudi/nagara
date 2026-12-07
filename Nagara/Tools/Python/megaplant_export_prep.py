"""Owner 2026-12-01: world 1 trees from the Quixel Megaplants. Points every Export node of the five Megaplant tree
graphs at a static Nanite mesh in /Game/World/Trees/Megaplants (name SM_MP_<variant>). Only the in-memory graphs change:
do NOT save the PVE_* assets (they are Fab's). Then press Export in each graph's editor (the export is UI only in 5.8)."""
import unreal
OUT = "/Game/World/Trees/Megaplants"
PVES = ["/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/PVE_Rowan_Tree_01",
        "/Game/Megaplant_Library/Tree_Ginkgo/Tree_Ginkgo_01/PVE_Tree_Ginkgo_01",
        "/Game/Megaplant_Library/Tree_Himalayan_Cedar/Tree_Himalayan_Cedar_01/PVE_Himalayan_Cedar_01",
        "/Game/Megaplant_Library/Tree_Utah_Juniper/Tree_Utah_Juniper_01/PVE_Utah_Juniper_01",
        "/Game/Megaplant_Library/Tree_Dead_Pine/Tree_Dead_Pine_01/PVE_Tree_Dead_Pine_01"]
unreal.EditorAssetLibrary.make_directory(OUT)
for p in PVES:
    unreal.load_asset(p)
n = 0
for o in unreal.ObjectIterator(unreal.PVExportSettings):
    path = o.get_path_name()
    if "/Megaplant_Library/" not in path or "/Engine/" in path or "Default__" in path:
        continue
    s = o.get_editor_property("export_settings")
    name = str(s.get_editor_property("mesh_name"))
    if not name.startswith("SM_MP_"):
        name = "SM_MP_" + name
    s.set_editor_property("export_mesh_type", unreal.PVExportMeshType.STATIC_MESH)
    s.set_editor_property("mesh_name", name)
    folder = unreal.DirectoryPath(); folder.set_editor_property("path", OUT)
    s.set_editor_property("content_browser_folder", folder)
    s.set_editor_property("replace_policy", unreal.PVAssetReplacePolicy.REPLACE)
    o.set_editor_property("export_settings", s)
    unreal.log(f"NAGARA_MP: set {path.split('/')[-1]} -> {OUT}/{name} static")
    n += 1
unreal.log(f"NAGARA_MP: {n} export nodes set to static")
