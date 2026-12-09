"""Read-only probe for the crossed-card plants: export the foliage BO textures to PNG and list mesh stats."""
import unreal
OUT = "D:/AI/Game/Nagara/Saved/Review/cards"
def log(m): unreal.log("NAGARA: " + str(m))
texs = ["/Game/World/Fab/Textures/Foliage/lady_fern/T_lady_fern_BO", "/Game/World/Fab/Textures/Foliage/wild_grass/T_wild_grass_BO",
        "/Game/World/Fab/Textures/Foliage/grass_clumps/T_grass_clumps_BO", "/Game/World/Fab/Textures/Foliage/tall_grass/T_tall_grass_BO",
        "/Game/World/Fab/Textures/Foliage/beech_fern/T_beech_fern_BO",
        "/Game/ElectricDreams/Textures/Foliage/T_MI_ED_MI_Fern_01_BO", "/Game/ElectricDreams/Textures/Foliage/T_MI_ED_MI_SilverLadyFern_01_BO",
        "/Game/ElectricDreams/Textures/Foliage/T_MI_ED_MI_KikuyuGrass_01_BO"]
for p in texs:
    t = unreal.load_asset(p)
    if not t: log("missing " + p); continue
    log(f"tex {p} {t.blueprint_get_size_x()}x{t.blueprint_get_size_y()}")
    task = unreal.AssetExportTask(); task.object = t; task.filename = f"{OUT}/{p.split('/')[-1]}.png"; task.automated = True; task.replace_identical = True; task.prompt = False
    try:
        task.exporter = unreal.TextureExporterPNG()
    except Exception as e: log("exporter " + str(e))
    log("export " + str(unreal.Exporter.run_asset_export_task(task)))
for p in ["/Game/World/Fab/Ferns/SM_Fab_LadyFern_A", "/Game/ElectricDreams/Meshes/Plants/SM_ED_Fern_01", "/Game/ElectricDreams/Meshes/Plants/SM_ED_SilverLadyFern_01",
          "/Game/World/Fab/Grass/SM_Fab_WildGrass_A", "/Game/World/Fab/Grass/SM_Fab_GrassClump_A"]:
    m = unreal.load_asset(p)
    if not m: log("missing " + p); continue
    b = m.get_bounds()
    log(f"mesh {p.split('/')[-1]} tris={unreal.StaticMeshEditorSubsystem().get_number_triangles(m,0) if hasattr(unreal.StaticMeshEditorSubsystem,'get_number_triangles') else '?'} ext={b.box_extent} mat={[ (x.material_interface.get_path_name() if x.material_interface else None) for x in m.static_materials]}")
