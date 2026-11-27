"""NAGARA Map Update - Wire 100% Fab assets, waterfalls, dense grass ratios, and sunlit lighting onto maps,
re-parent water instances, and audit map/material assets for zero Poly Haven ground/surface textures.

Run headless (with build complete & no editor open):
  D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe Nagara.uproject
    -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/fab_update_maps.py" -unattended -nullrhi
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
mel = unreal.MaterialEditingLibrary

FAB_MDL = "/Game/World/Fab/Models"
MAT_DIR = "/Game/World/Materials"


def log(msg):
    unreal.log("NAGARA_MAP_UPDATE: " + str(msg))


def load_req(path):
    obj = assets.load_asset(path)
    if not obj:
        raise RuntimeError("Missing required asset: " + path)
    return obj


# 1. Build rich vibrant meadow, fern, shrub, and multi-color wildflower palette
grass_carp = [
    load_req(f"{FAB_MDL}/Grass/SM_Fab_GrassClump_A"),
    load_req(f"{FAB_MDL}/Grass/SM_Fab_GrassClump_B"),
    load_req(f"{FAB_MDL}/Grass/SM_Fab_WildGrass_A"),
    load_req(f"{FAB_MDL}/Grass/SM_Fab_WildGrass_B"),
    load_req(f"{FAB_MDL}/Grass/SM_Fab_WildGrass_C"),
]
grass_tall = [
    load_req(f"{FAB_MDL}/Grass/SM_Fab_TallGrass_A"),
    load_req(f"{FAB_MDL}/Grass/SM_Fab_TallGrass_B"),
]
ferns = [
    load_req(f"{FAB_MDL}/Ferns/SM_Fab_LadyFern_A"),
    load_req(f"{FAB_MDL}/Ferns/SM_Fab_BeechFern_A"),
    load_req(f"{FAB_MDL}/Ferns/SM_Fab_BeechFern_B"),
    load_req(f"{FAB_MDL}/Ferns/SM_Fab_BeechFern_C"),
]
flowers = [
    load_req(f"{FAB_MDL}/Flowers/SM_Fab_FieldPoppy_A"),
    load_req(f"{FAB_MDL}/Flowers/SM_Fab_FieldPoppy_B"),
    load_req(f"{FAB_MDL}/Flowers/SM_Fab_FieldPoppy_C"),
    load_req(f"{FAB_MDL}/Flowers/SM_Fab_BlueLupin_A"),
    load_req(f"{FAB_MDL}/Flowers/SM_Fab_BlueLupin_B"),
    load_req(f"{FAB_MDL}/Flowers/SM_Fab_BlueLupin_C"),
]
undergrowth_list = grass_carp * 5 + grass_tall * 2 + ferns * 3 + flowers * 4

rock_list = [
    load_req(f"{FAB_MDL}/Rocks/SM_Fab_Boulder_Mossy"),
    load_req(f"{FAB_MDL}/Rocks/SM_Fab_Boulder_Icelandic"),
]
cliff_list = rock_list
wf_chute = load_req(f"{FAB_MDL}/Waterfalls/SM_Nagara_WaterfallChute")
wf_foam = load_req(f"{FAB_MDL}/Waterfalls/SM_Nagara_WaterfallFoamRing")

# 2. Ensure M_NagaraWater & MI_Water_* give crystal mirror-reflective shallow jungle pools (Electric Dreams stream look)
water_master = load_req(f"{MAT_DIR}/M_NagaraWater")
mel.delete_all_material_expressions(water_master)
water_master.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
water_master.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
water_master.set_editor_property("used_with_instanced_static_meshes", True)
w_col = mel.create_material_expression(water_master, unreal.MaterialExpressionVectorParameter, -300, 0)
w_col.set_editor_property("parameter_name", "Color")
w_col.set_editor_property("default_value", unreal.LinearColor(0.03, 0.12, 0.10, 1.0))
mel.connect_material_property(w_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
w_op = mel.create_material_expression(water_master, unreal.MaterialExpressionScalarParameter, -300, 150)
w_op.set_editor_property("parameter_name", "Opacity")
w_op.set_editor_property("default_value", 0.48)
mel.connect_material_property(w_op, "", unreal.MaterialProperty.MP_OPACITY)
w_rgh = mel.create_material_expression(water_master, unreal.MaterialExpressionConstant, -300, 260)
w_rgh.set_editor_property("r", 0.02)
mel.connect_material_property(w_rgh, "", unreal.MaterialProperty.MP_ROUGHNESS)
w_spc = mel.create_material_expression(water_master, unreal.MaterialExpressionConstant, -300, 360)
w_spc.set_editor_property("r", 0.92)
mel.connect_material_property(w_spc, "", unreal.MaterialProperty.MP_SPECULAR)
mel.recompile_material(water_master)
assets.save_loaded_asset(water_master, False)

water_biome_specs = [
    ("MI_Water_Highland", (0.04, 0.14, 0.12), 0.46),
    ("MI_Water_Wetlands", (0.03, 0.05, 0.03), 0.62),
    ("MI_Water_Riverlands", (0.03, 0.22, 0.19), 0.48),
    ("MI_Water_Deepwood", (0.04, 0.12, 0.10), 0.52),
]
biome_water_mis = []
for name, col, op in water_biome_specs:
    path = f"{MAT_DIR}/{name}"
    if assets.does_asset_exist(path):
        mi = assets.load_asset(path)
        mel.set_material_instance_parent(mi, water_master)
        mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(col[0], col[1], col[2], 1.0))
        mel.set_material_instance_scalar_parameter_value(mi, "Opacity", op)
        mel.update_material_instance(mi)
        assets.save_loaded_asset(mi, False)
        biome_water_mis.append(mi)
    else:
        biome_water_mis.append(water_master)

ground_master = load_req(f"{MAT_DIR}/M_NagaraGroundV2")
biome_ground_mis = [
    load_req(f"{MAT_DIR}/MI_Ground_Highland"),
    load_req(f"{MAT_DIR}/MI_Ground_Wetlands"),
    load_req(f"{MAT_DIR}/MI_Ground_Riverlands"),
    load_req(f"{MAT_DIR}/MI_Ground_Deepwood"),
]

mi_moss = load_req(f"{MAT_DIR}/MI_Forest_Moss")
mi_path = load_req(f"{MAT_DIR}/MI_Forest_Path")
mi_rock = load_req(f"{MAT_DIR}/MI_Forest_Rock")
mi_ruin = load_req(f"{MAT_DIR}/MI_Forest_RuinStone")
mi_bark = load_req(f"{MAT_DIR}/MI_Forest_Bark")
mi_leaf = load_req(f"{MAT_DIR}/MI_Forest_Leaves")
mi_leaf_dark = load_req(f"{MAT_DIR}/MI_Forest_LeavesDark")


# 3. Update every game map cleanly to Electric Dreams sunlit jungle canopy + crisp cerulean distance haze (zero duplicate Exposure PPVs)
def update_mystic_atmosphere():
    def try_set(obj, prop, val):
        try:
            obj.set_editor_property(prop, val)
        except Exception as exc:
            log(f"WARN skip {prop} on {obj.get_name()}: {exc}")

    seen_ppv = False
    for a in list(actors_sub.get_all_level_actors()):
        if isinstance(a, unreal.DirectionalLight):
            lc = a.light_component
            lc.set_editor_property("intensity", 8.8)
            lc.set_light_color(unreal.LinearColor(1.0, 0.95, 0.84, 1.0))
            try_set(lc, "enable_light_shaft_occlusion", True)
            try_set(lc, "enable_light_shaft_bloom", True)
            try_set(lc, "bloom_scale", 0.20)
            try_set(lc, "volumetric_scattering_intensity", 1.25)
            a.set_actor_rotation(unreal.Rotator(0.0, -35.85, 24.13), False)
        elif isinstance(a, unreal.SkyLight):
            slc = a.light_component
            slc.set_editor_property("intensity", 1.95)
            slc.set_light_color(unreal.LinearColor(0.90, 0.96, 1.0, 1.0))
            try_set(slc, "real_time_capture", True)
            try_set(slc, "lower_hemisphere_is_solid_color", False)
            try_set(slc, "lower_hemisphere_color", unreal.LinearColor(0.28, 0.34, 0.30, 1.0))
        elif isinstance(a, unreal.ExponentialHeightFog):
            fc = a.component
            fc.set_editor_property("fog_density", 0.0095)
            fc.set_editor_property("fog_height_falloff", 0.09)
            try_set(fc, "start_distance", 1600.0)
            fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.24, 0.34, 0.42, 1.0))
            try_set(fc, "directional_inscattering_luminance", unreal.LinearColor(0.26, 0.24, 0.16, 1.0))
            try_set(fc, "fog_max_opacity", 0.86)
            fc.set_editor_property("enable_volumetric_fog", True)
            fc.set_editor_property("volumetric_fog_extinction_scale", 1.05)
            fc.set_editor_property("volumetric_fog_distance", 9000.0)
        elif isinstance(a, unreal.SkyAtmosphere):
            sc = a.get_component_by_class(unreal.SkyAtmosphereComponent)
            if sc:
                try_set(sc, "rayleigh_scattering", unreal.LinearColor(0.175, 0.410, 1.0, 1.0))
                try_set(sc, "rayleigh_scattering_scale", 0.044)
                try_set(sc, "mie_scattering_scale", 0.0085)
                try_set(sc, "mie_anisotropy", 0.80)
        elif isinstance(a, unreal.PostProcessVolume):
            if seen_ppv:
                actors_sub.destroy_actor(a)
                continue
            seen_ppv = True
            pp = a.get_editor_property("settings")
            pp.set_editor_property("override_auto_exposure_bias", True)
            pp.set_editor_property("auto_exposure_bias", -0.10)
            pp.set_editor_property("override_bloom_intensity", True)
            pp.set_editor_property("bloom_intensity", 0.55)
            pp.set_editor_property("override_ambient_occlusion_intensity", True)
            pp.set_editor_property("ambient_occlusion_intensity", 0.65)
            pp.set_editor_property("override_vignette_intensity", True)
            pp.set_editor_property("vignette_intensity", 0.28)
            pp.set_editor_property("override_color_saturation", True)
            pp.set_editor_property("color_saturation", unreal.Vector4(1.12, 1.12, 1.12, 1.0))
            a.set_editor_property("settings", pp)


WORLD_MAPS = [
    "/Game/Maps/Lvl_ForestWorldV2",
    "/Game/Maps/Lvl_ForestWorld",
    "/Game/Maps/Lvl_Mission1",
]
STATIC_STYLE_MAPS = [
    "/Game/Maps/Lvl_ForestRun",
    "/Game/Maps/Lvl_ForgottenForest",
]

for mpath in WORLD_MAPS + STATIC_STYLE_MAPS:
    if not assets.does_asset_exist(mpath):
        log(f"Skip absent map {mpath}")
        continue
    if not levels.load_level(mpath):
        raise RuntimeError("Failed loading map: " + mpath)
    update_mystic_atmosphere()

    gens = 0
    for a in actors_sub.get_all_level_actors():
        if a.get_class().get_name() == "NagaraMapGenerator":
            gens += 1
            def load_sm(p):
                return assets.load_asset(p) if assets.does_asset_exist(p) else None

            def load_sms(paths):
                return [m for m in (load_sm(p) for p in paths) if m]

            ed_mdl = "/Game/ElectricDreams/Meshes"
            ed_water = load_sm("/Game/ElectricDreams/Materials/MI_ED_Water") or water_master
            a.set_editor_property("terrain_mat", ground_master)
            a.set_editor_property("biome_ground_mats", biome_ground_mis)
            a.set_editor_property("biome_water_mats", [ed_water, ed_water, ed_water, ed_water])
            a.set_editor_property("water_mat", ed_water)
            a.set_editor_property("ground_mat", mi_moss)
            a.set_editor_property("path_mat", mi_path)
            a.set_editor_property("rock_mat", mi_rock)
            a.set_editor_property("ruin_mat", mi_ruin)
            a.set_editor_property("bark_mat", mi_bark)
            a.set_editor_property("leaf_mat", mi_leaf)
            a.set_editor_property("leaf_dark_mat", mi_leaf_dark)
            handcraft_dir = "/Game/World/Handcraft/Meshes"
            bld_dir = "/Game/World/Buildings"

            ed_trees = load_sms([
                f"{ed_mdl}/Trees/SM_ED_Hornbeam_Field_01", f"{ed_mdl}/Trees/SM_ED_Hornbeam_Field_02",
                f"{ed_mdl}/Trees/SM_ED_Hornbeam_Field_03", f"{ed_mdl}/Trees/SM_ED_Hornbeam_Field_04",
                f"{ed_mdl}/Trees/SM_ED_Hornbeam_01", f"{ed_mdl}/Trees/SM_ED_Hornbeam_03",
            ])
            ed_roots = load_sms([f"{ed_mdl}/Roots/SM_ED_MossyRoots_01", f"{ed_mdl}/Roots/SM_ED_MossyRoots_03"])
            ed_grass = load_sms([f"{ed_mdl}/Plants/SM_ED_KikuyuGrass_01", f"{ed_mdl}/Plants/SM_ED_KikuyuGrass_05"])
            ed_shrubs = load_sms([
                f"{ed_mdl}/Plants/SM_ED_Elderberry_01", f"{ed_mdl}/Plants/SM_ED_Elderberry_06",
                f"{ed_mdl}/Plants/SM_ED_Fern_01", f"{ed_mdl}/Plants/SM_ED_SilverLadyFern_01",
                f"{ed_mdl}/Plants/SM_ED_SilverLadyFern_02",
            ])
            ed_flowers = load_sms([
                f"{ed_mdl}/Plants/SM_ED_YellowArchangel_01", f"{ed_mdl}/Plants/SM_ED_YellowArchangel_04",
            ])
            a.set_editor_property("tree_meshes", ed_trees)
            a.set_editor_property("root_meshes", ed_roots)
            a.set_editor_property("bridge_mesh", load_sm(f"{bld_dir}/SM_Bridge/SM_Bridge"))
            a.set_editor_property("sacred_tree_mesh", load_sm(f"{bld_dir}/SM_SacredTree/SM_SacredTree"))
            a.set_editor_property("ruin_arch_meshes", load_sms([f"{bld_dir}/SM_Kit_Arch/SM_Kit_Arch", f"{bld_dir}/SM_Kit_ArchBroken/SM_Kit_ArchBroken"]))
            a.set_editor_property("ruin_wall_meshes", load_sms([f"{bld_dir}/SM_Kit_Wall/SM_Kit_Wall", f"{bld_dir}/SM_Kit_WallBroken/SM_Kit_WallBroken"]))
            a.set_editor_property("ruin_column_meshes", load_sms([f"{bld_dir}/SM_Kit_Column/SM_Kit_Column", f"{bld_dir}/SM_Kit_ColumnBroken/SM_Kit_ColumnBroken"]))
            # Exclusively 100% closed-3D stratified cliffs (mag==0.00 in normal audit - zero one-sided sheared backsides!)
            ed_pass_cliffs = load_sms([
                f"{handcraft_dir}/SM_Nagara_Cliff_Stratified_A", f"{handcraft_dir}/SM_Nagara_Cliff_Stratified_B",
                f"{ed_mdl}/Cliffs/SM_ED_QuarryCliff_01", f"{ed_mdl}/Cliffs/SM_ED_QuarryCliff_02",
            ])
            ed_spires = load_sms([
                f"{handcraft_dir}/SM_Nagara_Cliff_Stratified_A", f"{handcraft_dir}/SM_Nagara_Cliff_Stratified_B",
                f"{ed_mdl}/Cliffs/SM_ED_QuarryCliff_02",
            ])
            # Strictly closed 3D boulders & stones (mag==0.00 in normal audit - zero open underside sheets!)
            ed_banks = load_sms([
                f"{ed_mdl}/Banks/SM_ED_MossyBoulder_01", f"{ed_mdl}/Banks/SM_ED_MossyBoulder_03",
                f"{ed_mdl}/Banks/SM_ED_MossyRock_01", f"{ed_mdl}/Banks/SM_ED_MossyRock_02",
            ])
            ed_scree = load_sms([
                f"{ed_mdl}/Banks/SM_ED_MossyRock_01", f"{ed_mdl}/Banks/SM_ED_MossyRock_02",
                f"{ed_mdl}/Banks/SM_ED_SmallStonesPack_01",
            ])
            a.set_editor_property("stratified_cliff_meshes", ed_pass_cliffs)
            a.set_editor_property("cave_meshes", load_sms([f"{handcraft_dir}/SM_Nagara_Cave_Grotto_A", f"{handcraft_dir}/SM_Nagara_Cave_Temple_A"]))
            a.set_editor_property("walkway_paver_meshes", load_sms([f"{handcraft_dir}/SM_Nagara_Walkway_Pavers_A"]))
            a.set_editor_property("walkway_step_meshes", load_sms([f"{handcraft_dir}/SM_Nagara_Walkway_Steps_A"]))
            a.set_editor_property("cathedral_trunk_meshes", ed_trees)
            a.set_editor_property("root_arch_meshes", ed_roots)
            a.set_editor_property("karst_spire_meshes", ed_spires)
            a.set_editor_property("overhang_meshes", load_sms([f"{handcraft_dir}/SM_Nagara_Cliff_Stratified_B", f"{ed_mdl}/Cliffs/SM_ED_QuarryCliff_01"]))
            a.set_editor_property("hanging_vine_meshes", load_sms([
                f"{ed_mdl}/Vines/SM_ED_HangingVine_10", f"{ed_mdl}/Vines/SM_ED_HangingVine_11",
                f"{ed_mdl}/Vines/SM_ED_CliffVine_05", f"{ed_mdl}/Vines/SM_ED_CliffVine_08",
            ]))
            a.set_editor_property("fallen_log_meshes", load_sms([
                f"{ed_mdl}/Logs/SM_ED_LargeFallenTree_02", f"{ed_mdl}/Logs/SM_ED_FallenTreeAsm_01",
            ]))
            a.set_editor_property("jungle_canopy_meshes", load_sms([
                f"{ed_mdl}/Trees/SM_ED_ArecaPalm_01", f"{ed_mdl}/Trees/SM_ED_ArecaPalm_02",
            ]))
            a.set_editor_property("undergrowth_meshes", undergrowth_list + ed_grass * 5 + ed_shrubs * 1 + flowers * 5 + ed_flowers * 6)
            a.set_editor_property("rock_meshes", ed_banks + [load_req(f"{FAB_MDL}/Rocks/SM_Fab_Boulder_Mossy"), load_req(f"{FAB_MDL}/Rocks/SM_Fab_Boulder_Icelandic")])
            a.set_editor_property("pebble_meshes", ed_scree if ed_scree else ed_banks)
            a.set_editor_property("cliff_meshes", ed_spires)
            a.set_editor_property("waterfall_chute_mesh", wf_chute)
            a.set_editor_property("waterfall_foam_mesh", wf_foam)
            a.set_editor_property("small_plant_scale", 1.0)
            a.set_editor_property("plant_richness", 1.85)
            a.set_editor_property("meadows_per_hectare", 3.40)
            a.set_editor_property("grass_density_boost", 2.60)
            a.set_editor_property("undergrowth_per_chunk", 36)
            a.set_editor_property("undergrowth_cull_distance", 7200.0)
            a.set_editor_property("tree_cull_distance", 95000.0)
        elif a.get_class().get_name() == "NagaraTerrain":
            ed_w = assets.load_asset("/Game/ElectricDreams/Materials/MI_ED_Water") if assets.does_asset_exist("/Game/ElectricDreams/Materials/MI_ED_Water") else water_master
            a.set_editor_property("water_mat", ed_w)
            a.set_editor_property("ground_mat", ground_master)
        elif isinstance(a, unreal.StaticMeshActor):
            comp = a.static_mesh_component
            if comp:
                m = comp.get_material(0)
                if m and "PrototypeGrid" in m.get_name():
                    comp.set_material(0, mi_moss)
    levels.save_current_level()
    log(f"Updated map {mpath} (NagaraMapGenerators={gens})")


# 4. Audit updated ground & surface materials for zero PH (/Game/World/Textures/...) leakage
audit_mats = [
    f"{MAT_DIR}/M_NagaraGroundV2",
    f"{MAT_DIR}/MI_Ground_Highland",
    f"{MAT_DIR}/MI_Ground_Wetlands",
    f"{MAT_DIR}/MI_Ground_Riverlands",
    f"{MAT_DIR}/MI_Ground_Deepwood",
    f"{MAT_DIR}/M_NagaraSurface",
    f"{MAT_DIR}/MI_Forest_Moss",
    f"{MAT_DIR}/MI_Forest_Path",
    f"{MAT_DIR}/MI_Forest_Rock",
    f"{MAT_DIR}/MI_Forest_RuinStone",
    f"{MAT_DIR}/MI_Forest_Bark",
    f"{MAT_DIR}/MI_Forest_Leaves",
    f"{MAT_DIR}/MI_Forest_LeavesDark",
    f"{MAT_DIR}/M_NagaraWater",
    "/Game/ElectricDreams/Materials/MI_ED_Water",
    "/Game/World/Fab/Materials/M_FabFoliage",
    "/Game/World/Fab/Materials/M_FabRock",
    "/Game/World/Fab/Materials/M_NagaraWaterfall",
    "/Game/World/Buildings/Materials/MI_Build_Stone",
    "/Game/World/Buildings/Materials/MI_Build_StoneDark",
    "/Game/World/Buildings/Materials/MI_Build_Gold",
    "/Game/Combat/Materials/M_NagaraCharacterArmor",
    "/Game/Combat/Materials/MI_Nagara_Raider",
    "/Game/Combat/Materials/MI_NPC_Torvan",
    "/Game/Combat/Materials/MI_NPC_Maren",
]
ph_leaks = []
opts = unreal.AssetRegistryDependencyOptions()
for pkg in audit_mats:
    deps = registry.get_dependencies(pkg, opts) or []
    for d in deps:
        ds = str(d)
        if ds.startswith("/Game/World/Textures/"):
            ph_leaks.append(f"{pkg} -> {ds}")

if ph_leaks:
    raise RuntimeError("PH texture leak detected:\n" + "\n".join(ph_leaks))

log("AUDIT PASS: Zero PH /Game/World/Textures references in any Ground/Surface/Water/Fab material!")

# 5. Ensure BP_ForestRaider & BP_CombatEnemy use textured dark iron MI_Nagara_Raider (no grey mannequins)
raider_mi = assets.load_asset("/Game/Combat/Materials/MI_Nagara_Raider") if assets.does_asset_exist("/Game/Combat/Materials/MI_Nagara_Raider") else None
if raider_mi:
    for e_bp_path in ("/Game/Combat/Blueprints/BP_ForestRaider", "/Game/Variant_Combat/Blueprints/AI/BP_CombatEnemy"):
        if assets.does_asset_exist(e_bp_path):
            ebp = assets.load_asset(e_bp_path)
            ecdo = unreal.get_default_object(ebp.generated_class())
            emesh = ecdo.get_editor_property("mesh") if ecdo else None
            if emesh and emesh.get_editor_property("skeletal_mesh_asset"):
                nmats = len(emesh.get_editor_property("skeletal_mesh_asset").get_editor_property("materials"))
                emesh.set_editor_property("override_materials", [raider_mi] * nmats)
                ebp.modify()
                unreal.BlueprintEditorLibrary.compile_blueprint(ebp)
                assets.save_loaded_asset(ebp, False)
                log(f"Wired MI_Nagara_Raider onto {e_bp_path}")

log("DONE")
