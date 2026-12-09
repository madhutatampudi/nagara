"""Read only: find the Export nodes inside each Megaplant PVE graph and print their export settings."""
import unreal
PVES = ["/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/PVE_Rowan_Tree_01"]
cls = getattr(unreal, "PVExportSettings", None)
unreal.log(f"NAGARA_MP: PVExportSettings exposed={cls is not None}")
for p in PVES:
    a = unreal.load_asset(p)
    unreal.log(f"NAGARA_MP: {p} -> {type(a).__name__}; attrs: " + ", ".join(x for x in dir(a) if not x.startswith('_') and 'graph' in x.lower()))
if cls:
    n = 0
    for o in unreal.ObjectIterator(cls):
        if "Megaplant" in o.get_path_name():
            s = o.get_editor_property("export_settings")
            unreal.log(f"NAGARA_MP: node {o.get_path_name()} type={s.get_editor_property('export_mesh_type')} name={s.get_editor_property('mesh_name')}")
            n += 1
    unreal.log(f"NAGARA_MP: {n} export nodes loaded")
