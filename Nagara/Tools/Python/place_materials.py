"""Own textures on the World 1 places: blockwork on the Watchtower, flagstones in the Stone Circle, rock on the Moss Cave
(run poi_import.py with POI_ONLY=SM_POI_MossCave POI_SKIP_MATS=1 first).
Source maps: Tools/UIArt/src/tile_maps.py -> Downloads/OwnTiles. Materials are instances of the POI stone master (M_POIStone),
so moss, dirt and per-piece tone work as on every other ruin. The tower is a copy of the city's, so the city keeps its look.
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -AllowCommandletRendering   (re-runnable)"""
import unreal
A = unreal.EditorAssetLibrary; L = unreal.MaterialEditingLibrary; T = unreal.AssetToolsHelpers.get_asset_tools(); TC = unreal.TextureCompressionSettings
SRC, DST = "D:/AI/Game/Downloads/OwnTiles", "/Game/World/Places"
def tex(n, k):
    name = f"T_{n}_{k}"; t = unreal.AssetImportTask()
    for p, v in dict(filename=f"{SRC}/{name}.png", destination_path=DST, destination_name=name, automated=True, replace_existing=True, save=False).items(): t.set_editor_property(p, v)
    T.import_asset_tasks([t]); a = A.load_asset(f"{DST}/{name}")
    a.set_editor_property("compression_settings", {"N": TC.TC_NORMALMAP, "ARM": TC.TC_MASKS, "D": TC.TC_DEFAULT}[k]); a.set_editor_property("srgb", k == "D")
    A.save_loaded_asset(a, False); return a
def inst(name, n, scalars, tint):
    p = f"{DST}/{name}"; m = A.load_asset(p) if A.does_asset_exist(p) else T.create_asset(name, DST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    L.set_material_instance_parent(m, A.load_asset("/Game/World/POI/Materials/M_POIStone")); L.clear_all_material_instance_parameters(m)
    for k, v in {"MaskGamma": 2.2, "Brightness": 1.0, "Desaturation": 0.1, "PieceVar": 0.2, "MossThreshold": 0.55, "MossBrightness": 0.6, **scalars}.items(): L.set_material_instance_scalar_parameter_value(m, k, v)
    L.set_material_instance_vector_parameter_value(m, "Tint", unreal.LinearColor(*tint, 1)); L.set_material_instance_vector_parameter_value(m, "MossTint", unreal.LinearColor(.30, .44, .18, 1))
    L.set_material_instance_vector_parameter_value(m, "PieceOffset", unreal.LinearColor(0, 0, 0, 1))      # these tiles have their own joints: no shift per block
    for k, v in {"BaseTex": "D", "NormalTex": "N", "ARMTex": "ARM"}.items(): L.set_material_instance_texture_parameter_value(m, k, tex(n, v))
    L.update_material_instance(m); A.save_loaded_asset(m, False); return m
wall = inst("MI_Place_MossyBlocks", "MossyBlocks", {"TileSize": 420.0, "Brightness": .22, "Desaturation": .75, "TopLighten": .1}, (.62, .66, .72))   # graded to the Keep's stone (MI_POI_Stone); .95 tints read cream in the sun
inst("MI_Place_Flagstones", "Flagstones", {"TileSize": 360.0, "MossAmount": .5, "Brightness": .5, "Desaturation": .6}, (.66, .69, .72))
cave = inst("MI_Place_CaveRock", "CaveRock", {"TileSize": 520.0, "Brightness": .5, "Desaturation": .6, "PieceVar": 0.0, "MossAmount": 1.0, "MossThreshold": .42}, (.68, .72, .72))
cloth = inst("MI_Place_RaiderCloth", "Cloth", {"TileSize": 90.0, "Brightness": .55, "Desaturation": .0, "PieceVar": 0.0, "MossAmount": 0.0, "TopLighten": 0.0, "DirtAmount": .4}, (1.0, .42, .34))   # red = enemies
iron = A.load_asset("/Game/World/POI/Materials/MI_POI_Iron")      # same values as poi_import.py
for k, v in {"Metallic": .5, "RoughMin": .5, "RoughMax": .85, "WearGain": 3.0}.items(): L.set_material_instance_scalar_parameter_value(iron, k, v)
for k, v in {"BaseColor": (.045, .042, .04), "GrimeColor": (.014, .011, .009)}.items(): L.set_material_instance_vector_parameter_value(iron, k, unreal.LinearColor(*v, 1))
L.update_material_instance(iron); A.save_loaded_asset(iron, False)
def slots(m): return [(str(s.material_slot_name), s.material_interface.get_name() if s.material_interface else None) for s in m.static_materials]
src = A.load_asset("/Game/World/City/SM_City_Wall_Tower_A/SM_City_Wall_Tower_A") or A.load_asset("/Game/World/City/SM_City_Wall_Tower_A")
p = f"{DST}/SM_Place_Watchtower"; tower = A.load_asset(p) if A.does_asset_exist(p) else A.duplicate_asset(src.get_path_name().split(".")[0], p)
for i, (s, m) in enumerate(slots(src)):
    if m == "MI_City_Stone": tower.set_material(i, wall)
A.save_loaded_asset(tower, False)
m = A.load_asset("/Game/World/POI/SM_POI_MossCave/SM_POI_MossCave")
for i, (s, _) in enumerate(slots(m)):
    if s.startswith("Rock"): m.set_material(i, cave)
b = A.load_asset("/Game/World/POI/SM_POI_Raider_Banner/SM_POI_Raider_Banner")
for i, (s, _) in enumerate(slots(b)):
    if s.startswith("Cloth"): b.set_material(i, cloth)
A.save_loaded_asset(b, False); unreal.log(f"NAGARA_PLACE banner {slots(b)}")
A.save_loaded_asset(m, False); unreal.log(f"NAGARA_PLACE cave {slots(m)}")
for n in ("SM_City_Paving_A", "SM_City_Paving_B"):
    m = A.load_asset(f"/Game/World/City/{n}/{n}") or A.load_asset(f"/Game/World/City/{n}"); unreal.log(f"NAGARA_PLACE {n} {slots(m)}")
unreal.log(f"NAGARA_PLACE tower {slots(src)} -> {slots(tower)}"); unreal.log("NAGARA_PLACE done")
