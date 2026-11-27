"""Export curated static meshes and textures from ElectricDreamsSample cleanly to D:/AI/Game/Downloads/ElectricDreams/_raw/.

Run against ElectricDreamsSample.uproject:
  UnrealEditor-Cmd.exe ".../ElectricDreamsSample.uproject" -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/ed_export_curated.py" -unattended -nullrhi
"""
import json
import os
import pathlib
import unreal

OUT_RAW = pathlib.Path(r"D:\AI\Game\Downloads\ElectricDreams\_raw")

CURATED_MESHES = [
    # Towering cliffs & layered mountain canyon ridges
    ("Cliffs",   "SM_ED_QuarryCliff_01",            "/Game/Megascans/3D_Assets/QuarryCliff/SM_QuarryCliff_01"),
    ("Cliffs",   "SM_ED_QuarryCliff_02",            "/Game/Megascans/3D_Assets/QuarryCliff/SM_QuarryCliff_02"),
    ("Cliffs",   "SM_ED_SandstoneCliff_01",         "/Game/Megascans/3D_Assets/MassiveSandstoneCliff/SM_MassiveSandstoneCliff_01"),
    ("Cliffs",   "SM_ED_SandstoneCliff_04",         "/Game/Megascans/3D_Assets/MassiveSandstoneCliff/SM_MassiveSandstoneCliff_04"),
    ("Cliffs",   "SM_ED_RockShelf_01",              "/Game/Megascans/3D_Assets/ForestRockShelf/SM_ForestRockShelf_01"),
    ("Cliffs",   "SM_ED_RockFormation_05",          "/Game/Megascans/3D_Assets/ForestRockFormation/SM_ForestRockFormation_05"),
    ("Cliffs",   "SM_ED_CanyonRidge_01",            "/Game/Megascans/3D_Assets/CanyonSandstoneRidge/SM_CanyonSandstoneRidge_01"),
    ("Cliffs",   "SM_ED_CanyonRidge_02",            "/Game/Megascans/3D_Assets/CanyonSandstoneRidge/SM_CanyonSandstoneRidge_02"),
    ("Cliffs",   "SM_ED_CanyonRidge_03",            "/Game/Megascans/3D_Assets/CanyonSandstoneRidge/SM_CanyonSandstoneRidge_03"),
    ("Cliffs",   "SM_ED_HugeCliff_01",              "/Game/Megascans/3D_Assets/HugeSandstoneCliff/SM_HugeSandstoneCliff_01"),
    ("Cliffs",   "SM_ED_HugeCliff_03",              "/Game/Megascans/3D_Assets/HugeSandstoneCliff/SM_HugeSandstoneCliff_03"),
    ("Cliffs",   "SM_ED_MossyRockFace_01",          "/Game/Megascans/3D_Assets/MossyRockFace/SM_MossyRockFace_01"),
    ("Cliffs",   "SM_ED_MossyRockFace_02",          "/Game/Megascans/3D_Assets/MossyRockFace/SM_MossyRockFace_02"),
    ("Cliffs",   "SM_ED_MossyRockFace_03",          "/Game/Megascans/3D_Assets/MossyRockFace/SM_MossyRockFace_03"),
    # Creek banks, scree boulders, rubble & roots
    ("Banks",    "SM_ED_MossyEmbankment_01",        "/Game/Megascans/3D_Assets/MossyEmbankment/SM_MossyEmbankment_01"),
    ("Banks",    "SM_ED_MossyEmbankment_02",        "/Game/Megascans/3D_Assets/MossyEmbankment/SM_MossyEmbankment_02"),
    ("Banks",    "SM_ED_ErodedRock_01",             "/Game/Megascans/3D_Assets/ErodedRockyGround/SM_ErodedRockyGround_01"),
    ("Banks",    "SM_ED_CanyonGround_01",           "/Game/Megascans/3D_Assets/CanyonErodedRockyGround/SM_CanyonErodedRockyGround_01"),
    ("Banks",    "SM_ED_MossyBoulder_01",           "/Game/Megascans/3D_Assets/MossyForestBoulder/SM_MossyForestBoulder_01"),
    ("Banks",    "SM_ED_MossyBoulder_03",           "/Game/Megascans/3D_Assets/MossyForestBoulder/SM_MossyForestBoulder_03"),
    ("Banks",    "SM_ED_MossyRock_01",              "/Game/Megascans/3D_Assets/MossyForestRock/SM_MossyForestRock_01"),
    ("Banks",    "SM_ED_MossyRock_02",              "/Game/Megascans/3D_Assets/MossyForestRock/SM_MossyForestRock_02"),
    ("Banks",    "SM_ED_SmallStonesPack_01",        "/Game/Megascans/3D_Assets/SmallStonesPack/SM_SmallStonesPack_01"),
    ("Logs",     "SM_ED_LargeFallenTree_02",        "/Game/Megascans/3D_Assets/LargeFallenTree/SM_LargeFallenTree_02"),
    ("Logs",     "SM_ED_FallenTreeAsm_01",          "/Game/Megascans/3D_Assets/FallenTreeAssembly/SM_FallenTreeAssembly_01"),
    ("Roots",    "SM_ED_MossyRoots_01",             "/Game/Megascans/3D_Assets/MossyForestRoots/SM_MossyForestRoots_01"),
    ("Roots",    "SM_ED_MossyRoots_03",             "/Game/Megascans/3D_Assets/MossyForestRoots/SM_MossyForestRoots_03"),
    # Hanging vines & cliff vines
    ("Vines",    "SM_ED_HangingVine_10",            "/Game/Custom/IvyTest/SM_HangingVine_10"),
    ("Vines",    "SM_ED_HangingVine_11",            "/Game/Custom/IvyTest/SM_HangingVine_11"),
    ("Vines",    "SM_ED_CliffVine_05",              "/Game/Custom/IvyTest/SM_CliffVine_05"),
    ("Vines",    "SM_ED_CliffVine_08",              "/Game/Custom/IvyTest/SM_CliffVine_08"),
    # Full-crown canopy trees, palms & mountain shrubs
    ("Trees",    "SM_ED_Hornbeam_Field_01",         "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Field_01"),
    ("Trees",    "SM_ED_Hornbeam_Field_02",         "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Field_02"),
    ("Trees",    "SM_ED_Hornbeam_Field_03",         "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Field_03"),
    ("Trees",    "SM_ED_Hornbeam_Field_04",         "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Field_04"),
    ("Trees",    "SM_ED_Hornbeam_01",               "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Forest_01"),
    ("Trees",    "SM_ED_Hornbeam_03",               "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Forest_03"),
    ("Trees",    "SM_ED_Hornbeam_06",               "/Game/Megascans/3D_Plants/EuropeanHornbeam/Geometry/SimpleWind/SM_EuropeanHornbeam_Forest_06"),
    ("Trees",    "SM_ED_ArecaPalm_01",              "/Game/Megascans/3D_Plants/ArecaPalm/SM_ArecaPalm_01"),
    ("Trees",    "SM_ED_ArecaPalm_02",              "/Game/Megascans/3D_Plants/ArecaPalm/SM_ArecaPalm_02"),
    # Understory ferns, shrubs, meadow grass & bright wildflowers
    ("Plants",   "SM_ED_Taro_02",                   "/Game/Megascans/3D_Plants/Taro/SM_Taro_02"),
    ("Plants",   "SM_ED_Taro_05",                   "/Game/Megascans/3D_Plants/Taro/SM_Taro_05"),
    ("Plants",   "SM_ED_SilverLadyFern_01",         "/Game/Megascans/3D_Plants/SilverLadyFern/SM_SilverLadyFern_01"),
    ("Plants",   "SM_ED_SilverLadyFern_02",         "/Game/Megascans/3D_Plants/SilverLadyFern/SM_SilverLadyFern_02"),
    ("Plants",   "SM_ED_Elderberry_01",             "/Game/Megascans/3D_Plants/Elderberry/SM_Elderberry_01"),
    ("Plants",   "SM_ED_Elderberry_06",             "/Game/Megascans/3D_Plants/Elderberry/SM_Elderberry_06"),
    ("Plants",   "SM_ED_KikuyuGrass_01",            "/Game/Megascans/3D_Plants/KikuyuGrass/SM_KikuyuGrass_01"),
    ("Plants",   "SM_ED_KikuyuGrass_05",            "/Game/Megascans/3D_Plants/KikuyuGrass/SM_KikuyuGrass_05"),
    ("Plants",   "SM_ED_YellowArchangel_01",        "/Game/Megascans/3D_Plants/YellowArchangel/SM_YellowArchangel_01"),
    ("Plants",   "SM_ED_YellowArchangel_04",        "/Game/Megascans/3D_Plants/YellowArchangel/SM_YellowArchangel_04"),
    ("Plants",   "SM_ED_RedLachenalia_01",          "/Game/Megascans/3D_Plants/RedLachenalia/SM_RedLachenalia_01"),
    ("Plants",   "SM_ED_Fern_01",                   "/Game/Megascans/3D_Plants/Fern/SM_Fern_01"),
]

EXTRA_TEXTURES = [
    ("Surfaces", "JungleGround",     "/Game/Megascans/Surfaces/JungleGround/T_JungleGround_01_BC"),
    ("Surfaces", "JungleGround",     "/Game/Megascans/Surfaces/JungleGround/T_JungleGround_01_N"),
    ("Surfaces", "JungleGround",     "/Game/Megascans/Surfaces/JungleGround/T_JungleGround_01_AoRDp"),
    ("Surfaces", "MossyRockyGround", "/Game/Megascans/Surfaces/MossyRockyGround/T_MossyRockyGround_01_BC"),
    ("Surfaces", "MossyRockyGround", "/Game/Megascans/Surfaces/MossyRockyGround/T_MossyRockyGround_01_N"),
    ("Surfaces", "MossyRockyGround", "/Game/Megascans/Surfaces/MossyRockyGround/T_MossyRockyGround_01_AoRDp"),
    ("Surfaces", "MossyGrass",       "/Game/Megascans/Surfaces/MossyGrass/T_MossyGrass_01_BC"),
    ("Surfaces", "MossyGrass",       "/Game/Megascans/Surfaces/MossyGrass/T_MossyGrass_01_N"),
    ("Surfaces", "MossyGrass",       "/Game/Megascans/Surfaces/MossyGrass/T_MossyGrass_01_AoRDp"),
    ("FX",       "Water",            "/Game/Effects/Environments/PuddleMaterial/T_RippleNormals"),
    ("FX",       "Mist",             "/Game/FX/MistCards/Textures/T_FogCardsNoise"),
    ("FX",       "Mist",             "/Game/FX/MistCards/Textures/T_fogcard_b"),
    ("Foliage",  "HornbeamSummer",   "/Game/Megascans/3D_Plants/EuropeanHornbeam/Textures/TwoSided/Summer/T_EuropeanHornbeam_TwoSided_Summer_Albedo"),
    ("Foliage",  "HornbeamSummer",   "/Game/Megascans/3D_Plants/EuropeanHornbeam/Textures/TwoSided/Summer/T_EuropeanHornbeam_TwoSided_Summer_Mask"),
    ("Foliage",  "HornbeamSummer",   "/Game/Megascans/3D_Plants/EuropeanHornbeam/Textures/TwoSided/Summer/T_EuropeanHornbeam_TwoSided_Summer_Normal"),
]


def export_fbx(obj, out_file):
    out_file.parent.mkdir(parents=True, exist_ok=True)
    opt = unreal.FbxExportOption()
    opt.set_editor_property("ascii", False)
    opt.set_editor_property("level_of_detail", False)
    opt.set_editor_property("collision", False)
    opt.set_editor_property("vertex_color", True)
    opt.set_editor_property("export_morph_targets", False)

    task = unreal.AssetExportTask()
    task.set_editor_property("object", obj)
    task.set_editor_property("filename", str(out_file))
    task.set_editor_property("automated", True)
    task.set_editor_property("prompt", False)
    task.set_editor_property("replace_identical", True)
    task.set_editor_property("options", opt)
    ok = unreal.Exporter.run_asset_export_task(task)
    return ok and out_file.exists()


def export_tga(tex, out_file):
    out_file.parent.mkdir(parents=True, exist_ok=True)
    # Temporarily disable VirtualTextureStreaming in-memory ONLY (do not save package) so ExporterTGA exports cleanly.
    was_vt = False
    try:
        was_vt = bool(tex.get_editor_property("virtual_texture_streaming"))
        if was_vt:
            tex.set_editor_property("virtual_texture_streaming", False)
    except Exception:
        pass
    task = unreal.AssetExportTask()
    task.set_editor_property("object", tex)
    task.set_editor_property("filename", str(out_file))
    task.set_editor_property("automated", True)
    task.set_editor_property("prompt", False)
    task.set_editor_property("replace_identical", True)
    ok = unreal.Exporter.run_asset_export_task(task)
    if not ok or not out_file.exists():
        # Try Exporter.export_to_file fallback or BMP
        bmp_file = out_file.with_suffix(".bmp")
        task.set_editor_property("filename", str(bmp_file))
        ok2 = unreal.Exporter.run_asset_export_task(task)
        return (str(bmp_file) if ok2 and bmp_file.exists() else None)
    return str(out_file)


def collect_mi_textures(mi):
    res = {}
    if not mi:
        return res
    cur = mi
    visited = set()
    while cur and cur.get_path_name() not in visited:
        visited.add(cur.get_path_name())
        if isinstance(cur, unreal.MaterialInstance):
            for tp in cur.get_editor_property("texture_parameter_values"):
                pname = str(tp.get_editor_property("parameter_info").get_editor_property("name"))
                tval = tp.get_editor_property("parameter_value")
                if tval and pname not in res:
                    res[pname] = tval
            cur = cur.get_editor_property("parent")
        else:
            break
    return res


def main():
    OUT_RAW.mkdir(parents=True, exist_ok=True)
    manifest = {"meshes": [], "extra_textures": []}
    exported_tex = {}

    def ensure_tex(cat, group, tex_obj):
        if not tex_obj:
            return None
        pkg = tex_obj.get_outer().get_path_name()
        if pkg in exported_tex:
            return exported_tex[pkg]
        tname = tex_obj.get_name()
        out_path = OUT_RAW / "Textures" / cat / group / f"{tname}.tga"
        res_file = export_tga(tex_obj, out_path)
        info = {
            "pkg": pkg,
            "name": tname,
            "file": res_file,
            "srgb": bool(tex_obj.get_editor_property("srgb")),
            "w": int(tex_obj.blueprint_get_size_x()),
            "h": int(tex_obj.blueprint_get_size_y()),
        }
        exported_tex[pkg] = info
        unreal.log(f"ED_EXP_TEX {tname} ({info['w']}x{info['h']} srgb={info['srgb']}) -> {res_file}")
        return info

    for cat, alias, mesh_path in CURATED_MESHES:
        sm = unreal.load_asset(mesh_path)
        if not sm:
            unreal.log_warning(f"ED_EXP_MISS {mesh_path}")
            continue
        fbx_out = OUT_RAW / "Meshes" / cat / f"{alias}.fbx"
        ok_fbx = export_fbx(sm, fbx_out)
        b = sm.get_bounds()
        orig, ext = b.origin, b.box_extent
        slots = []
        for idx, mslot in enumerate(sm.static_materials):
            mi = mslot.material_interface
            slot_name = str(mslot.material_slot_name)
            texs = collect_mi_textures(mi)
            slot_tex = {}
            for pname, tobj in texs.items():
                tinfo = ensure_tex("MeshTex", alias, tobj)
                if tinfo:
                    slot_tex[pname] = tinfo
            slots.append({
                "index": idx,
                "slot": slot_name,
                "mi": mi.get_name() if mi else "None",
                "textures": slot_tex,
            })
        tris = sm.get_num_triangles(0) if sm.get_num_lods() > 0 else 0
        entry = {
            "category": cat,
            "alias": alias,
            "source_pkg": mesh_path,
            "fbx": str(fbx_out) if ok_fbx else None,
            "tris_lod0": int(tris),
            "size": [round(ext.x * 2, 1), round(ext.y * 2, 1), round(ext.z * 2, 1)],
            "min_z": round(orig.z - ext.z, 1),
            "max_z": round(orig.z + ext.z, 1),
            "slots": slots,
        }
        manifest["meshes"].append(entry)
        unreal.log(f"ED_EXP_MESH {alias} ok={ok_fbx} tris={tris} size={entry['size']} minZ={entry['min_z']} slots={len(slots)}")

    for cat, group, tpath in EXTRA_TEXTURES:
        tex = unreal.load_asset(tpath)
        if not tex:
            unreal.log_warning(f"ED_EXP_MISS_TEX {tpath}")
            continue
        info = ensure_tex(cat, group, tex)
        manifest["extra_textures"].append({"category": cat, "group": group, "info": info})

    man_path = OUT_RAW / "manifest.json"
    man_path.write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    unreal.log(f"ED_EXP_DONE meshes={len(manifest['meshes'])} manifest={man_path}")


if __name__ == "__main__":
    main()
