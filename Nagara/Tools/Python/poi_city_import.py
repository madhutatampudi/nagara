"""NAGARA - world 1 hill city layout data asset (plan 2026-12-01-world1-hill-city-plan.md task 5; PLACEHOLDER names).

Reads   D:/AI/Game/Downloads/Blender/POI/world1_city_layout.json (Tools/Blender/build_poi_city_layout.py): Unreal city frame
        (NagaraTerrain::CityLocalFrame), loc_cm in cm, yaw in Unreal degrees.
Writes  /Game/World/City/DA_World1City (UNagaraCityLayout): one FNagaraCityPiece per entry, in the JSON's order. Kit pieces
        point at /Game/World/City/<Name>/<Name>, the temple at /Game/World/POI/SM_POI_GrandTemple/SM_POI_GrandTemple; markers
        (mesh "": street_<i>, climb_spawn, boss_add, door_back) keep a null Mesh.
Run after poi_import.py (which imports the SM_City_* meshes), editor closed (PowerShell):
  Tools/run_game.ps1 -Script poi_city_import.py
Log: NAGARA: POI_CITY_DA pieces=<n> meshes=<n> markers=<n> json=<n>; NAGARA: POI_CITY_DA FAIL <reason>.
"""
import json
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

JSON = "D:/AI/Game/Downloads/Blender/POI/world1_city_layout.json"
CITY = "/Game/World/City"
DA = "DA_World1City"


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def mesh_path(name):
    if name.startswith("SM_City_"):
        return f"{CITY}/{name}/{name}"
    return f"/Game/World/POI/{name}/{name}"


def main():
    with open(JSON, encoding="utf-8") as fh:
        entries = json.load(fh)
    path = f"{CITY}/{DA}"
    da = assets.load_asset(path) if assets.does_asset_exist(path) else \
        tools.create_asset(DA, CITY, unreal.NagaraCityLayout, unreal.DataAssetFactory())
    if da is None:
        log("POI_CITY_DA FAIL could not create " + path)
        return
    pieces, cache, fails = [], {}, 0
    for e in entries:
        p = unreal.NagaraCityPiece()
        if e["mesh"]:
            if e["mesh"] not in cache:
                cache[e["mesh"]] = assets.load_asset(mesh_path(e["mesh"]))
            sm = cache[e["mesh"]]
            if sm is None:
                fails += 1
                log("POI_CITY_DA FAIL missing mesh " + mesh_path(e["mesh"]))
                continue
            p.set_editor_property("mesh", sm)
        x, y, z = e["loc_cm"]
        s = float(e.get("scale", 1.0))
        p.set_editor_property("local", unreal.Transform(location=unreal.Vector(x, y, z),
                                                        rotation=unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(e["yaw"])),
                                                        scale=unreal.Vector(s, s, s)))
        p.set_editor_property("tag", unreal.Name(e["tag"]))
        pieces.append(p)
    da.set_editor_property("pieces", pieces)
    assets.save_loaded_asset(da, False)
    meshes = sum(1 for e in entries if e["mesh"])
    log(f"POI_CITY_DA pieces={len(pieces)} meshes={meshes} markers={len(entries) - meshes} json={len(entries)} fails={fails}")


main()
