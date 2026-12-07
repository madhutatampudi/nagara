"""NAGARA - five world looks (owner 2026-11-28: "each biome map should look different ... world specific textures").

Builds MI_Ground_World1..5 (children of M_NagaraGroundV2, each with its own scanned ground sets and tints) and sets
the generator's WorldAssets on Lvl_ForestWorldV2: per world its ground, trees, plants, rocks and formation rock.
Light and density per world live in C++ (NagaraWorlds.cpp, GLooks). Only assets already in the project are used.
The table the owner approved on 2026-11-28:
  1 Highland Valley  wild grass        island trees           granite, Icelandic boulders    lupins, poppies   warm gold
  2 Wetland Pools    fallen leaves     hornbeams              mossy boulders, roots          ferns, taro       green mist
  3 River Steps      gravel, riverbank palms, small trees     Rock Pack, Sharp cliff         tall grass        clear, cool
  4 Deepwood Gorge   dark forest floor hornbeams + island     Nordic cliff, mossy boulders   ferns             teal fog
  5 Highland Pass    rocky floor       sparse small trees     sharp cliffs, Rock Pack        wild grass        cold haze
World 4 deviates from the table on purpose: the great and sacred trees are one-off landmark models, so its forest is
hornbeams mixed with island trees (the trees of the owner's 2026-11-26 reference shot).

Run headless (build complete, no editor open):  run_game.ps1 -Script world_looks.py
"""
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
mel = unreal.MaterialEditingLibrary

MAP = "/Game/Maps/Lvl_ForestWorldV2"
MAT_DIR = "/Game/World/Materials"
GROUND_TEX = "/Game/World/Fab/Textures/Ground"
FAB = "/Game/World/Fab/Models"
ED = "/Game/ElectricDreams/Meshes"
KIT = "/Game/World/Kit/Models"
PH = "/Game/World/Models"
HL = "/Game/World/HighlandKit/Meshes"
# 2026-11-30: an own Highland kit (Tools/Blender/build_highland_kit.py) for world 1's rocks, cliffs, arches and columns.
# 2026-12-01 the owner dropped it after in-game shots (boulders read as cracked cubes): off by default; NAGARA_W1_KIT=new
# rebuilds it for comparison only.
W1_KIT = os.environ.get("NAGARA_W1_KIT", "old") == "new"


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def ph(folder, mesh, res="2k"):
    return f"{PH}/{folder}/{folder}_{res}/StaticMeshes/{mesh}"


LOOKS = {
    1: dict(
        biome="Highland",
        ground=dict(A="wild_grass", B="uncut_grass", R="granite_cliff", E="trampled_forest_path", W="gravel_on_soil",
                    A_Tint=(0.62, 0.80, 0.40), B_Tint=(0.72, 0.74, 0.44), E_Tint=(0.74, 0.64, 0.48), R_Tint=(0.70, 0.68, 0.62), W_Tint=(0.66, 0.64, 0.58)),
        trees=[ph("island_tree_01", "island_tree_01_1k", "1k"), ph("island_tree_02", "island_tree_02_1k", "1k")],
        plants=[f"{FAB}/Grass/SM_Fab_WildGrass_A", f"{FAB}/Grass/SM_Fab_WildGrass_B", f"{FAB}/Grass/SM_Fab_WildGrass_C",
                f"{FAB}/Grass/SM_Fab_GrassClump_A", f"{FAB}/Grass/SM_Fab_GrassClump_B",
                f"{FAB}/Flowers/SM_Fab_BlueLupin_A", f"{FAB}/Flowers/SM_Fab_BlueLupin_B",
                f"{FAB}/Flowers/SM_Fab_FieldPoppy_A", f"{FAB}/Flowers/SM_Fab_FieldPoppy_B", f"{ED}/Plants/SM_ED_YellowArchangel_01",
                # texture pass phase 4 (2026-12-07): ferns, so the forest floor reads as a forest floor, not a lawn of grass tufts
                f"{FAB}/Ferns/SM_Fab_BeechFern_A", f"{FAB}/Ferns/SM_Fab_BeechFern_B", f"{FAB}/Ferns/SM_Fab_LadyFern_A", f"{ED}/Plants/SM_ED_Fern_01", f"{ED}/Plants/SM_ED_SilverLadyFern_01"],
        rocks=[f"{FAB}/Rocks/SM_Fab_Boulder_Icelandic", f"{KIT}/SM_Kit_Rock_02", f"{KIT}/SM_Kit_Rock_03", ph("boulder_01", "boulder_01_2k")],
        cliffs=[f"{KIT}/SM_Kit_Cliff_Sharp"],
        boulders=[f"{FAB}/Rocks/SM_Fab_Boulder_Icelandic", f"{KIT}/SM_Kit_Rock_04"]),
    2: dict(
        biome="Wetlands",
        ground=dict(A="moist_fallen_leaves", B="mossy_forest_floor", R="mossy_boulder", E="forest_path", W="gravel_on_soil",
                    A_Tint=(0.62, 0.64, 0.46), B_Tint=(0.50, 0.68, 0.40), E_Tint=(0.62, 0.56, 0.44), R_Tint=(0.58, 0.66, 0.56), W_Tint=(0.50, 0.54, 0.48)),
        trees=[f"{ED}/Trees/SM_ED_Hornbeam_01", f"{ED}/Trees/SM_ED_Hornbeam_03", f"{ED}/Trees/SM_ED_Hornbeam_06",
               f"{ED}/Trees/SM_ED_Hornbeam_Field_01", f"{ED}/Trees/SM_ED_Hornbeam_Field_02"],
        plants=[f"{ED}/Plants/SM_ED_Fern_01", f"{ED}/Plants/SM_ED_SilverLadyFern_01", f"{ED}/Plants/SM_ED_SilverLadyFern_02",
                f"{ED}/Plants/SM_ED_Taro_02", f"{ED}/Plants/SM_ED_Taro_05", f"{ED}/Plants/SM_ED_KikuyuGrass_01", f"{FAB}/Ferns/SM_Fab_LadyFern_A"],
        rocks=[f"{ED}/Banks/SM_ED_MossyBoulder_01", f"{ED}/Banks/SM_ED_MossyBoulder_03", f"{ED}/Banks/SM_ED_MossyRock_01", f"{ED}/Banks/SM_ED_MossyRock_02",
               ph("rock_moss_set_01", "rock_moss_set_01_rock01"), ph("rock_moss_set_01", "rock_moss_set_01_rock02")],
        cliffs=[f"{KIT}/SM_Kit_Cliff_Nordic"],
        boulders=[f"{ED}/Banks/SM_ED_MossyBoulder_01", f"{ED}/Banks/SM_ED_MossyBoulder_03"]),
    3: dict(
        biome="Riverlands",
        ground=dict(A="forest_floor", B="gravel_on_soil", R="icelandic_boulder", E="trampled_forest_path", W="gravel_on_soil",
                    A_Tint=(0.60, 0.74, 0.48), B_Tint=(0.72, 0.70, 0.66), E_Tint=(0.76, 0.68, 0.54), R_Tint=(0.68, 0.70, 0.70), W_Tint=(0.66, 0.68, 0.66)),
        trees=[f"{ED}/Trees/SM_ED_ArecaPalm_01", f"{ED}/Trees/SM_ED_ArecaPalm_02", ph("tree_small_02", "tree_small_02_1k", "1k")],
        plants=[f"{FAB}/Grass/SM_Fab_TallGrass_A", f"{FAB}/Grass/SM_Fab_TallGrass_B", f"{FAB}/Grass/SM_Fab_GrassClump_B",
                f"{ED}/Plants/SM_ED_KikuyuGrass_05", f"{ED}/Plants/SM_ED_Elderberry_01", f"{ED}/Plants/SM_ED_RedLachenalia_01"],
        rocks=[f"{KIT}/SM_Kit_Rock_05", f"{KIT}/SM_Kit_Rock_06", f"{KIT}/SM_Kit_Rock_07", f"{KIT}/SM_Kit_Rock_08", f"{FAB}/Rocks/SM_Fab_Boulder_Icelandic"],
        cliffs=[f"{KIT}/SM_Kit_Cliff_Sharp"],
        boulders=[f"{KIT}/SM_Kit_Rock_02", f"{KIT}/SM_Kit_Rock_03", f"{KIT}/SM_Kit_Rock_11"]),
    4: dict(
        biome="Deepwood",
        ground=dict(A="mossy_forest_floor", B="pine_forest_floor", R="granite_cliff", E="forest_path", W="moist_fallen_leaves",
                    A_Tint=(0.46, 0.64, 0.40), B_Tint=(0.50, 0.56, 0.40), E_Tint=(0.58, 0.52, 0.42), R_Tint=(0.56, 0.62, 0.58), W_Tint=(0.50, 0.54, 0.46)),
        trees=[f"{ED}/Trees/SM_ED_Hornbeam_01", f"{ED}/Trees/SM_ED_Hornbeam_03", ph("island_tree_02", "island_tree_02_1k", "1k")],
        plants=[f"{FAB}/Ferns/SM_Fab_BeechFern_A", f"{FAB}/Ferns/SM_Fab_BeechFern_B", f"{FAB}/Ferns/SM_Fab_BeechFern_C",
                f"{FAB}/Ferns/SM_Fab_LadyFern_A", f"{ED}/Plants/SM_ED_SilverLadyFern_01"],
        rocks=[f"{FAB}/Rocks/SM_Fab_Boulder_Mossy", ph("rock_moss_set_01", "rock_moss_set_01_rock04"),
               ph("rock_moss_set_01", "rock_moss_set_01_rock05"), ph("rock_moss_set_01", "rock_moss_set_01_rock06")],
        cliffs=[f"{KIT}/SM_Kit_Cliff_Nordic"],
        boulders=[f"{FAB}/Rocks/SM_Fab_Boulder_Mossy", f"{KIT}/SM_Kit_Rock_04"]),
    5: dict(
        biome="Highland",
        ground=dict(A="rocky_forest_floor", B="wild_grass", R="granite_cliff", E="gravel_on_soil", W="gravel_on_soil",
                    A_Tint=(0.66, 0.68, 0.62), B_Tint=(0.62, 0.70, 0.46), E_Tint=(0.68, 0.66, 0.62), R_Tint=(0.66, 0.68, 0.70), W_Tint=(0.62, 0.64, 0.64)),
        trees=[ph("tree_small_02", "tree_small_02_1k", "1k"), ph("island_tree_01", "island_tree_01_1k", "1k")],
        plants=[f"{FAB}/Grass/SM_Fab_WildGrass_A", f"{FAB}/Grass/SM_Fab_WildGrass_B", f"{FAB}/Grass/SM_Fab_TallGrass_A",
                f"{FAB}/Grass/SM_Fab_GrassClump_A", f"{ED}/Plants/SM_ED_KikuyuGrass_01"],
        rocks=[f"{KIT}/SM_Kit_Rock_09", f"{KIT}/SM_Kit_Rock_10", f"{KIT}/SM_Kit_Rock_12", f"{FAB}/Rocks/SM_Fab_Boulder_Icelandic", ph("boulder_01", "boulder_01_2k")],
        cliffs=[f"{KIT}/SM_Kit_Cliff_Sharp", f"{KIT}/SM_Kit_Cliff_Nordic"],
        boulders=[f"{KIT}/SM_Kit_Rock_11", f"{KIT}/SM_Kit_Rock_03"]),
}


def load_list(paths, what, world):
    out = []
    for p in paths:
        obj = assets.load_asset(p) if assets.does_asset_exist(p) else None
        if obj:
            out.append(obj)
        else:
            log(f"WARN world {world} {what}: missing {p}")
    if not out:
        raise RuntimeError(f"world {world}: no {what} could be loaded")
    return out


def ground_texture(name, kind):
    t = assets.load_asset(f"{GROUND_TEX}/{name}/T_{name}_{kind}")
    if not t:
        raise RuntimeError(f"missing ground texture {name} {kind}")
    return t


def build_ground(world, spec):
    name = f"MI_Ground_World{world}"
    path = f"{MAT_DIR}/{name}"
    src = f"{MAT_DIR}/MI_Ground_{spec['biome']}"
    if not assets.does_asset_exist(path):
        # start from the biome's instance so tiling, wetness and blend settings carry over
        assets.duplicate_asset(src, path)
    mi = assets.load_asset(path)
    for key, value in spec["ground"].items():
        if key in ("A", "B", "R", "E", "W"):
            mel.set_material_instance_texture_parameter_value(mi, key + "_DH", ground_texture(value, "DH"))
            mel.set_material_instance_texture_parameter_value(mi, key + "_NRA", ground_texture(value, "NRA"))
        else:
            mel.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(value[0], value[1], value[2], 1.0))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    g = spec["ground"]
    log(f"{name}: {g['A']} / {g['B']} / {g['R']} / {g['E']} / {g['W']}")
    return mi


if W1_KIT:
    LOOKS[1].update(
        rocks=[f"{HL}/SM_HL_Boulder_Small", f"{HL}/SM_HL_Boulder_Wedge", f"{HL}/SM_HL_Boulder_Large", f"{KIT}/SM_Kit_Rock_02"],
        cliffs=[f"{HL}/SM_HL_Cliff_Tall"],
        boulders=[f"{HL}/SM_HL_Boulder_Large", f"{HL}/SM_HL_Boulder_Wedge"],
        arches=[f"{HL}/SM_HL_Obsidian_Arch"],
        columns=[f"{HL}/SM_HL_Pillar", f"{HL}/SM_HL_Pillar_Broken"])   # index 0 whole, 1 broken (the generator's convention)

# Owner 2026-12-01: world 1's trees are the Quixel Megaplants, exported as static Nanite meshes from the Procedural
# Vegetation Editor (each PVE_* graph's Export node: Static Mesh, Nanite foliage) into MEGA_TREES. Any static mesh
# there replaces the island trees; until the export is done the island trees stay.
MEGA_TREES = "/Game/World/Trees/Megaplants"
_mega = sorted(str(a.package_name) for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path(MEGA_TREES, recursive=True)
               if str(a.asset_class_path.asset_name) == "StaticMesh")
if _mega:
    LOOKS[1]["trees"] = _mega
    log(f"world 1 trees: {len(_mega)} Megaplants from {MEGA_TREES}")

world_assets = []
for world in sorted(LOOKS):
    spec = LOOKS[world]
    wa = unreal.NagaraWorldAssets()
    wa.set_editor_property("ground", build_ground(world, spec))
    wa.set_editor_property("trees", load_list(spec["trees"], "trees", world))
    wa.set_editor_property("plants", load_list(spec["plants"], "plants", world))
    wa.set_editor_property("rocks", load_list(spec["rocks"], "rocks", world))
    wa.set_editor_property("formation_cliffs", load_list(spec["cliffs"], "formation cliffs", world))
    wa.set_editor_property("formation_boulders", load_list(spec["boulders"], "formation boulders", world))
    if spec.get("arches"):
        wa.set_editor_property("ruin_arches", load_list(spec["arches"], "ruin arches", world))
        wa.set_editor_property("ruin_columns", load_list(spec["columns"], "ruin columns", world))
    world_assets.append(wa)
    log(f"world {world}: {len(spec['trees'])} trees, {len(spec['plants'])} plants, {len(spec['rocks'])} rocks, "
        f"{len(spec.get('arches', []))} own arches")

if not levels.load_level(MAP):
    raise RuntimeError("could not load " + MAP)
gens = 0
for a in actors_sub.get_all_level_actors():
    if a.get_class().get_name() == "NagaraMapGenerator":
        a.set_editor_property("world_assets", world_assets)
        gens += 1
if gens != 1:
    raise RuntimeError(f"expected one NagaraMapGenerator in {MAP}, found {gens}")
levels.save_current_level()
log("saved " + MAP + " with 5 world looks")
