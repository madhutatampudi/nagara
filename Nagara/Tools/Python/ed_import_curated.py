"""Import prepared ElectricDreamsSample curated meshes, foliage, rocks, river water ripples,
ground textures, and mist cards into /Game/ElectricDreams/ without Substrate or external plugins.

Run after Tools/Blender/prep_ed_assets.py:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/ed_import_curated.py" -unattended -nullrhi
"""
import json
import os
import unreal

PREP_DIR = r"D:\AI\Game\Downloads\ElectricDreams\_prepared"
ED_ROOT = "/Game/ElectricDreams"
ED_TEX = f"{ED_ROOT}/Textures"
ED_MAT = f"{ED_ROOT}/Materials"
ED_MDL = f"{ED_ROOT}/Meshes"

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
TC = unreal.TextureCompressionSettings
MP = unreal.MaterialProperty
FORCE = os.environ.get("NAGARA_ED_IMPORT_FORCE") == "1"


def log(msg):
    unreal.log("NAGARA_ED: " + str(msg))


def lin(r, g, b, a=1.0):
    return unreal.LinearColor(float(r), float(g), float(b), float(a))


def import_tex(src_file, dest_dir, name, compression, srgb, max_size):
    pkg = f"{dest_dir}/{name}"
    if not FORCE and assets.does_asset_exist(pkg):
        tex = assets.load_asset(pkg)
    else:
        if not os.path.exists(src_file):
            raise RuntimeError("Missing prepared texture: " + src_file)
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", src_file)
        t.set_editor_property("destination_path", dest_dir)
        t.set_editor_property("destination_name", name)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        tools.import_asset_tasks([t])
        tex = assets.load_asset(pkg)
    if not tex:
        raise RuntimeError("Failed importing texture: " + pkg)
    tex.set_editor_property("compression_settings", compression)
    tex.set_editor_property("srgb", srgb)
    if max_size > 0:
        tex.set_editor_property("max_texture_size", max_size)
    if name.endswith("_BO"):
        try:
            tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SHARPEN3)
        except Exception:
            pass
    assets.save_loaded_asset(tex, False)
    return tex


def import_fbx_mesh(fbx_file, dest_dir, name, nanite=True, complex_coll=False):
    pkg = f"{dest_dir}/{name}"
    opt = unreal.FbxImportUI()
    opt.set_editor_property("import_mesh", True)
    opt.set_editor_property("import_materials", False)
    opt.set_editor_property("import_textures", False)
    opt.set_editor_property("import_animations", False)
    sm_opt = opt.get_editor_property("static_mesh_import_data")
    sm_opt.set_editor_property("combine_meshes", True)
    sm_opt.set_editor_property("auto_generate_collision", not complex_coll)
    sm_opt.set_editor_property("build_nanite", nanite)
    sm_opt.set_editor_property("generate_lightmap_u_vs", False)

    t = unreal.AssetImportTask()
    t.set_editor_property("filename", fbx_file)
    t.set_editor_property("destination_path", dest_dir)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("replace_existing_settings", True)
    t.set_editor_property("save", False)
    t.set_editor_property("options", opt)
    tools.import_asset_tasks([t])
    sm = assets.load_asset(pkg)
    if not sm:
        raise RuntimeError("Failed importing mesh: " + pkg)
    if complex_coll:
        bs = sm.get_editor_property("body_setup")
        if bs:
            bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    return sm


def build_mist_card_material(mist_tex):
    mat_path = f"{ED_MAT}/M_ED_MistCard"
    if assets.does_asset_exist(mat_path):
        mm = assets.load_asset(mat_path)
        mel.delete_all_material_expressions(mm)
    else:
        mm = tools.create_asset("M_ED_MistCard", ED_MAT, unreal.Material, unreal.MaterialFactoryNew())
    mm.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mm.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mm.set_editor_property("two_sided", True)
    mm.set_editor_property("used_with_instanced_static_meshes", True)

    tex_n = mel.create_material_expression(mm, unreal.MaterialExpressionTextureSampleParameter2D, -700, -100)
    tex_n.set_editor_property("parameter_name", "MistTex")
    tex_n.set_editor_property("texture", mist_tex)
    tex_n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    col_p = mel.create_material_expression(mm, unreal.MaterialExpressionVectorParameter, -700, -340)
    col_p.set_editor_property("parameter_name", "MistTint")
    col_p.set_editor_property("default_value", lin(0.84, 0.94, 0.98))

    em_mul = mel.create_material_expression(mm, unreal.MaterialExpressionMultiply, -340, -240)
    mel.connect_material_expressions(tex_n, "RGB", em_mul, "A")
    mel.connect_material_expressions(col_p, "", em_mul, "B")

    op_p = mel.create_material_expression(mm, unreal.MaterialExpressionScalarParameter, -700, 140)
    op_p.set_editor_property("parameter_name", "MistOpacity")
    op_p.set_editor_property("default_value", 0.16)

    fade = mel.create_material_expression(mm, unreal.MaterialExpressionDepthFade, -500, 260)
    fade_d = mel.create_material_expression(mm, unreal.MaterialExpressionScalarParameter, -700, 280)
    fade_d.set_editor_property("parameter_name", "FadeDistance")
    fade_d.set_editor_property("default_value", 750.0)
    mel.connect_material_expressions(fade_d, "", fade, "FadeDistance")

    op_m1 = mel.create_material_expression(mm, unreal.MaterialExpressionMultiply, -340, 120)
    mel.connect_material_expressions(tex_n, "R", op_m1, "A")
    mel.connect_material_expressions(op_p, "", op_m1, "B")

    op_m2 = mel.create_material_expression(mm, unreal.MaterialExpressionMultiply, -180, 180)
    mel.connect_material_expressions(op_m1, "", op_m2, "A")
    mel.connect_material_expressions(fade, "", op_m2, "B")

    mel.connect_material_property(em_mul, "", MP.MP_EMISSIVE_COLOR)
    mel.connect_material_property(op_m2, "", MP.MP_OPACITY)
    mel.layout_material_expressions(mm)
    mel.recompile_material(mm)
    assets.save_loaded_asset(mm, False)
    log("Built M_ED_MistCard (soft sunlit valley haze cards)")
    return mm


def main():
    man_file = os.path.join(PREP_DIR, "ed_manifest.json")
    manifest = json.loads(open(man_file, encoding="utf-8").read())

    # 1. Load Nagara's proven material masters (no Substrate needed!)
    rock_master = assets.load_asset("/Game/World/Fab/Materials/M_FabRock")
    fol_master = assets.load_asset("/Game/World/Fab/Materials/M_FabFoliage")
    moss_tex = assets.load_asset("/Game/World/Fab/Textures/Surface/mossy_forest_floor/T_mossy_forest_floor_B")
    if not rock_master or not fol_master:
        raise RuntimeError("Missing M_FabRock / M_FabFoliage; run fab_import_world.py first")

    fol_changed = False
    if abs(fol_master.get_editor_property("opacity_mask_clip_value") - 0.34) > 0.01:
        fol_master.set_editor_property("opacity_mask_clip_value", 0.34)
        fol_changed = True
    try:
        if not fol_master.get_editor_property("used_with_nanite"):
            fol_master.set_editor_property("used_with_nanite", True)
            fol_changed = True
    except Exception:
        pass
    if fol_changed:
        mel.recompile_material(fol_master)
        assets.save_loaded_asset(fol_master, False)

    # 2. Import ED FX textures + update MI_Water_* + create crisp MI_ED_Water with T_ED_RippleNormals
    fx = manifest.get("fx", {})
    if "RippleNormals" in fx:
        ripple_tex = import_tex(fx["RippleNormals"], f"{ED_TEX}/FX", "T_ED_RippleNormals", TC.TC_NORMALMAP, False, 1024)
        wm_path = "/Game/World/Materials/M_NagaraWater"
        if assets.does_asset_exist(wm_path):
            wm = assets.load_asset(wm_path)
            mi_ed_w_path = f"{ED_MAT}/MI_ED_Water"
            mi_ed_w = assets.load_asset(mi_ed_w_path) if assets.does_asset_exist(mi_ed_w_path) else tools.create_asset(
                "MI_ED_Water", ED_MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()
            )
            mel.clear_all_material_instance_parameters(mi_ed_w)
            mel.set_material_instance_parent(mi_ed_w, wm)
            mel.set_material_instance_texture_parameter_value(mi_ed_w, "RippleNormalTex", ripple_tex)
            mel.set_material_instance_vector_parameter_value(mi_ed_w, "WaterColor", lin(0.015, 0.08, 0.09))
            mel.set_material_instance_scalar_parameter_value(mi_ed_w, "WaterOpacity", 0.62)
            mel.set_material_instance_scalar_parameter_value(mi_ed_w, "Roughness", 0.02)
            mel.set_material_instance_scalar_parameter_value(mi_ed_w, "FoamAmount", 0.06)
            mel.set_material_instance_scalar_parameter_value(mi_ed_w, "WaveSpeed", 0.035)
            mel.set_material_instance_scalar_parameter_value(mi_ed_w, "WaveTile", 0.0018)
            mel.update_material_instance(mi_ed_w)
            assets.save_loaded_asset(mi_ed_w, False)
        for mi_name in ("MI_Water_Clear", "MI_Water_Highland", "MI_Water_Wetlands", "MI_Water_Riverlands", "MI_Water_Deepwood"):
            mi_p = f"/Game/World/Materials/{mi_name}"
            if assets.does_asset_exist(mi_p):
                mi_w = assets.load_asset(mi_p)
                mel.set_material_instance_texture_parameter_value(mi_w, "RippleNormalTex", ripple_tex)
                mel.update_material_instance(mi_w)
                assets.save_loaded_asset(mi_w, False)
        log("Updated water MIs & built MI_ED_Water with ElectricDreams T_ED_RippleNormals")

    if "MistCard" in fx:
        mist_tex = import_tex(fx["MistCard"], f"{ED_TEX}/FX", "T_ED_MistCard", TC.TC_DEFAULT, True, 512)
        build_mist_card_material(mist_tex)

    # 3. Import Ground surfaces & enhance MI_Ground_* (A=JungleGround lush moss soil everywhere on walkable flat terrain!)
    grounds = manifest.get("grounds", {})
    g_tex = {}
    for gname, paths in grounds.items():
        g_tex[gname] = {
            "DH": import_tex(paths["DH"], f"{ED_TEX}/Ground/{gname}", f"T_ED_{gname}_DH", TC.TC_DEFAULT, True, 1024),
            "NRA": import_tex(paths["NRA"], f"{ED_TEX}/Ground/{gname}", f"T_ED_{gname}_NRA", TC.TC_BC7, False, 1024),
        }
    if "JungleGround" in g_tex and "MossyRockyGround" in g_tex:
        grass_src = g_tex.get("MossyGrass", g_tex["MossyRockyGround"])
        granite_dh = assets.load_asset("/Game/World/Fab/Textures/Ground/granite_cliff/T_granite_cliff_DH")
        granite_nra = assets.load_asset("/Game/World/Fab/Textures/Ground/granite_cliff/T_granite_cliff_NRA")
        wild_dh = assets.load_asset("/Game/World/Fab/Textures/Ground/wild_grass/T_wild_grass_DH")
        wild_nra = assets.load_asset("/Game/World/Fab/Textures/Ground/wild_grass/T_wild_grass_NRA")
        for biome in ("Highland", "Wetlands", "Riverlands", "Deepwood"):
            mi_p = f"/Game/World/Materials/MI_Ground_{biome}"
            if assets.does_asset_exist(mi_p):
                mi = assets.load_asset(mi_p)
                # Keep Red low and Green dominant in linear space so mossy/grass terrain renders rich emerald like reference
                a_dh = wild_dh if wild_dh else grass_src["DH"]
                a_nra = wild_nra if wild_nra else grass_src["NRA"]
                mel.set_material_instance_texture_parameter_value(mi, "A_DH", a_dh)
                mel.set_material_instance_texture_parameter_value(mi, "A_NRA", a_nra)
                mel.set_material_instance_scalar_parameter_value(mi, "A_Tile", 180.0)
                mel.set_material_instance_scalar_parameter_value(mi, "A_TileFar", 720.0)
                if biome in ("Highland", "Riverlands"):
                    mel.set_material_instance_vector_parameter_value(mi, "A_Tint", lin(0.26, 0.90, 0.16))
                else:
                    mel.set_material_instance_vector_parameter_value(mi, "A_Tint", lin(0.24, 0.80, 0.18))
                mel.set_material_instance_texture_parameter_value(mi, "B_DH", grass_src["DH"])
                mel.set_material_instance_texture_parameter_value(mi, "B_NRA", grass_src["NRA"])
                mel.set_material_instance_scalar_parameter_value(mi, "B_Tile", 210.0)
                mel.set_material_instance_scalar_parameter_value(mi, "B_TileFar", 820.0)
                mel.set_material_instance_vector_parameter_value(mi, "B_Tint", lin(0.28, 0.82, 0.16))
                mel.set_material_instance_vector_parameter_value(mi, "E_Tint", lin(0.46, 0.42, 0.28))
                mel.set_material_instance_vector_parameter_value(mi, "W_Tint", lin(0.32, 0.40, 0.28))
                if granite_dh and granite_nra:
                    mel.set_material_instance_texture_parameter_value(mi, "R_DH", granite_dh)
                    mel.set_material_instance_texture_parameter_value(mi, "R_NRA", granite_nra)
                    mel.set_material_instance_scalar_parameter_value(mi, "R_Tile", 290.0)
                    mel.set_material_instance_vector_parameter_value(mi, "R_Tint", lin(0.32, 0.42, 0.28))
                mel.update_material_instance(mi)
                assets.save_loaded_asset(mi, False)
        log("Updated MI_Ground_{Highland,Wetlands,Riverlands,Deepwood} A=wild_grass rich emerald, B=MossyGrass, R=granite_cliff")

    # 3b. Dedicated skeletal-mesh-enabled character/NPC armor master so Torvan, Maren & Forest Raiders never fall back to WorldGridMaterial
    granite_b = assets.load_asset("/Game/World/Fab/Textures/Surface/granite_cliff/T_granite_cliff_B")
    granite_n = assets.load_asset("/Game/World/Fab/Textures/Surface/granite_cliff/T_granite_cliff_N")
    granite_o = assets.load_asset("/Game/World/Fab/Textures/Surface/granite_cliff/T_granite_cliff_ORM")
    if granite_b and granite_n and granite_o:
        cm_path = "/Game/Combat/Materials/M_NagaraCharacterArmor"
        armor_master = assets.load_asset(cm_path) if assets.does_asset_exist(cm_path) else tools.create_asset(
            "M_NagaraCharacterArmor", "/Game/Combat/Materials", unreal.Material, unreal.MaterialFactoryNew()
        )
        mel.delete_all_material_expressions(armor_master)
        armor_master.set_editor_property("used_with_skeletal_mesh", True)
        armor_master.set_editor_property("used_with_nanite", False)

        uv_tc = mel.create_material_expression(armor_master, unreal.MaterialExpressionTextureCoordinate, -920, 0)
        uv_tc.set_editor_property("u_tiling", 3.5)
        uv_tc.set_editor_property("v_tiling", 3.5)

        ab = mel.create_material_expression(armor_master, unreal.MaterialExpressionTextureSampleParameter2D, -700, -280)
        ab.set_editor_property("parameter_name", "BaseColorTex")
        ab.set_editor_property("texture", granite_b)
        ab.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        mel.connect_material_expressions(uv_tc, "", ab, "UVs")

        an = mel.create_material_expression(armor_master, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
        an.set_editor_property("parameter_name", "NormalTex")
        an.set_editor_property("texture", granite_n)
        an.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(uv_tc, "", an, "UVs")

        ao = mel.create_material_expression(armor_master, unreal.MaterialExpressionTextureSampleParameter2D, -700, 280)
        ao.set_editor_property("parameter_name", "ORMTex")
        ao.set_editor_property("texture", granite_o)
        ao.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        mel.connect_material_expressions(uv_tc, "", ao, "UVs")

        tint_p = mel.create_material_expression(armor_master, unreal.MaterialExpressionVectorParameter, -700, -520)
        tint_p.set_editor_property("parameter_name", "ArmorTint")
        tint_p.set_editor_property("default_value", lin(0.10, 0.09, 0.09))

        met_p = mel.create_material_expression(armor_master, unreal.MaterialExpressionScalarParameter, -400, 120)
        met_p.set_editor_property("parameter_name", "Metallic")
        met_p.set_editor_property("default_value", 0.45)

        rgh_p = mel.create_material_expression(armor_master, unreal.MaterialExpressionScalarParameter, -400, 260)
        rgh_p.set_editor_property("parameter_name", "RoughnessScale")
        rgh_p.set_editor_property("default_value", 0.58)

        bc_mul = mel.create_material_expression(armor_master, unreal.MaterialExpressionMultiply, -380, -360)
        mel.connect_material_expressions(ab, "RGB", bc_mul, "A")
        mel.connect_material_expressions(tint_p, "", bc_mul, "B")

        rg_mul = mel.create_material_expression(armor_master, unreal.MaterialExpressionMultiply, -200, 240)
        mel.connect_material_expressions(ao, "G", rg_mul, "A")
        mel.connect_material_expressions(rgh_p, "", rg_mul, "B")

        mel.connect_material_property(bc_mul, "", MP.MP_BASE_COLOR)
        mel.connect_material_property(met_p, "", MP.MP_METALLIC)
        mel.connect_material_property(rg_mul, "", MP.MP_ROUGHNESS)
        mel.connect_material_property(an, "RGB", MP.MP_NORMAL)
        mel.connect_material_property(ao, "R", MP.MP_AMBIENT_OCCLUSION)
        mel.layout_material_expressions(armor_master)
        mel.recompile_material(armor_master)
        assets.save_loaded_asset(armor_master, False)

        npc_specs = [
            ("MI_Nagara_Raider", lin(0.08, 0.075, 0.075), 0.50, 0.52),
            ("MI_NPC_Torvan",    lin(0.28, 0.145, 0.070), 0.62, 0.48),
            ("MI_NPC_Maren",     lin(0.08, 0.195, 0.145), 0.35, 0.60),
        ]
        for nm, tint, met, rgh in npc_specs:
            mp = f"/Game/Combat/Materials/{nm}"
            mi = assets.load_asset(mp) if assets.does_asset_exist(mp) else tools.create_asset(
                nm, "/Game/Combat/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()
            )
            mel.clear_all_material_instance_parameters(mi)
            mel.set_material_instance_parent(mi, armor_master)
            mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", granite_b)
            mel.set_material_instance_texture_parameter_value(mi, "NormalTex", granite_n)
            mel.set_material_instance_texture_parameter_value(mi, "ORMTex", granite_o)
            mel.set_material_instance_vector_parameter_value(mi, "ArmorTint", tint)
            mel.set_material_instance_scalar_parameter_value(mi, "Metallic", met)
            mel.set_material_instance_scalar_parameter_value(mi, "RoughnessScale", rgh)
            mel.update_material_instance(mi)
            assets.save_loaded_asset(mi, False)
        log("Built M_NagaraCharacterArmor (used_with_skeletal_mesh=True) + MI_Nagara_Raider, MI_NPC_Torvan, MI_NPC_Maren")

    # 4. Build MI_ED_* instances & import all 25 curated StaticMeshes
    mi_objs = {}
    for m in manifest["meshes"]:
        cat = m["category"]
        alias = m["alias"]
        for sl in m["slots"]:
            mspec = sl["mat"]
            mi_name = mspec["mi"]
            if mi_name in mi_objs:
                continue
            mi_path = f"{ED_MAT}/{mi_name}"
            mi = assets.load_asset(mi_path) if assets.does_asset_exist(mi_path) else tools.create_asset(
                mi_name, ED_MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()
            )
            mel.clear_all_material_instance_parameters(mi)
            texs = mspec["textures"]
            if mspec["kind"] == "foliage":
                mel.set_material_instance_parent(mi, fol_master)
                bo_t = import_tex(texs["BO"], f"{ED_TEX}/Foliage", f"T_{mi_name}_BO", TC.TC_DEFAULT, True, 1024)
                n_t  = import_tex(texs["N"],  f"{ED_TEX}/Foliage", f"T_{mi_name}_N",  TC.TC_NORMALMAP, False, 1024)
                or_t = import_tex(texs["ORT"], f"{ED_TEX}/Foliage", f"T_{mi_name}_ORT", TC.TC_MASKS, False, 512)
                mel.set_material_instance_texture_parameter_value(mi, "BaseOpacityTex", bo_t)
                mel.set_material_instance_texture_parameter_value(mi, "NormalTex", n_t)
                mel.set_material_instance_texture_parameter_value(mi, "ORTTex", or_t)
                if "Decoration" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(0.54, 0.68, 0.36))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(0.68, 0.82, 0.44))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 0.0)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.22)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 0.96)
                elif "Hornbeam" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(0.42, 0.78, 0.22))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(0.64, 0.96, 0.32))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 0.4)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.34)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 1.15)
                elif "Elderberry" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(0.46, 0.82, 0.28))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(0.66, 0.96, 0.38))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 3.5)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.36)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 1.12)
                elif "KikuyuGrass" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(0.28, 0.68, 0.16))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(0.44, 0.84, 0.24))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 5.0)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.24)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 0.92)
                elif "YellowArchangel" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(1.18, 1.04, 0.42))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(1.30, 1.14, 0.50))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 4.0)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.32)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 1.24)
                elif "RedLachenalia" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(1.06, 0.84, 0.72))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(1.18, 0.92, 0.80))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 3.8)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.30)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 1.12)
                elif "ArecaPalm" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(0.32, 0.66, 0.18))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(0.48, 0.82, 0.26))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 5.0)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.26)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 0.96)
                else:
                    mel.set_material_instance_vector_parameter_value(mi, "TintA", lin(0.32, 0.68, 0.18))
                    mel.set_material_instance_vector_parameter_value(mi, "TintB", lin(0.48, 0.84, 0.26))
                    mel.set_material_instance_scalar_parameter_value(mi, "WindAmplitude", 4.0)
                    mel.set_material_instance_scalar_parameter_value(mi, "SubsurfaceBoost", 0.26)
                    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", 0.96)
            else:
                mel.set_material_instance_parent(mi, rock_master)
                max_sz = 1024 if cat in ("Cliffs", "Banks", "Logs", "Trees") else 512
                b_t = import_tex(texs["B"],   f"{ED_TEX}/Surface", f"T_{mi_name}_B",   TC.TC_DEFAULT, True, max_sz)
                n_t = import_tex(texs["N"],   f"{ED_TEX}/Surface", f"T_{mi_name}_N",   TC.TC_NORMALMAP, False, max_sz)
                o_t = import_tex(texs["ORM"], f"{ED_TEX}/Surface", f"T_{mi_name}_ORM", TC.TC_MASKS, False, 512)
                mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", b_t)
                mel.set_material_instance_texture_parameter_value(mi, "NormalTex", n_t)
                mel.set_material_instance_texture_parameter_value(mi, "ORMTex", o_t)
                if moss_tex:
                    mel.set_material_instance_texture_parameter_value(mi, "MossOverlayTex", moss_tex)
                if "Hornbeam" in mi_name or "Buttress" in mi_name or "Fallen" in mi_name or "Roots" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "RockTint", lin(0.44, 0.38, 0.32) if "Hornbeam" in mi_name else lin(0.68, 0.66, 0.60))
                    mel.set_material_instance_scalar_parameter_value(mi, "MossAmount", 0.50 if "Hornbeam" in mi_name else 0.58)
                    mel.set_material_instance_scalar_parameter_value(mi, "MossThreshold", 0.44)
                    mel.set_material_instance_scalar_parameter_value(mi, "MinRoughness", 0.90)
                    mel.set_material_instance_scalar_parameter_value(mi, "Specular", 0.14)
                elif "Sandstone" in mi_name or "Canyon" in mi_name or "RockShelf" in mi_name or "RockFormation" in mi_name or "Eroded" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "RockTint", lin(0.52, 0.55, 0.54))
                    mel.set_material_instance_scalar_parameter_value(mi, "MossAmount", 0.52)
                    mel.set_material_instance_scalar_parameter_value(mi, "MossThreshold", 0.42)
                    mel.set_material_instance_scalar_parameter_value(mi, "MinRoughness", 0.84)
                    mel.set_material_instance_scalar_parameter_value(mi, "Specular", 0.18)
                elif "Embankment" in mi_name:
                    mel.set_material_instance_vector_parameter_value(mi, "RockTint", lin(0.68, 0.74, 0.62))
                    mel.set_material_instance_scalar_parameter_value(mi, "MossAmount", 0.68)
                    mel.set_material_instance_scalar_parameter_value(mi, "MossThreshold", 0.36)
                    mel.set_material_instance_scalar_parameter_value(mi, "MinRoughness", 0.85)
                    mel.set_material_instance_scalar_parameter_value(mi, "Specular", 0.18)
                else:
                    mel.set_material_instance_vector_parameter_value(mi, "RockTint", lin(0.62, 0.65, 0.62))
                    mel.set_material_instance_scalar_parameter_value(mi, "MossAmount", 0.52)
                    mel.set_material_instance_scalar_parameter_value(mi, "MossThreshold", 0.42)
                    mel.set_material_instance_scalar_parameter_value(mi, "MinRoughness", 0.82)
                    mel.set_material_instance_scalar_parameter_value(mi, "Specular", 0.18)
            mel.update_material_instance(mi)
            assets.save_loaded_asset(mi, False)
            mi_objs[mi_name] = mi

        use_nanite = cat in ("Cliffs", "Banks", "Logs", "Roots", "Vines", "Trees")
        use_complex = cat in ("Banks", "Logs") or "RockShelf" in alias
        sm = import_fbx_mesh(m["fbx"], f"{ED_MDL}/{cat}", alias, nanite=use_nanite, complex_coll=use_complex)
        for sl in m["slots"]:
            idx = sl["index"]
            mi = mi_objs.get(sl["mat"]["mi"])
            if mi and idx < len(sm.static_materials):
                sm.set_material(idx, mi)
        sm.modify()
        assets.save_loaded_asset(sm, False)
        log(f"IMPORTED_ED_MESH {alias} slots={len(m['slots'])} nanite={use_nanite}")

    # Matte down shrine trunk & wood accents so direct lantern/sunlight never paints plastic hotspots
    hornbeam_bark_mi = None
    for k, v in mi_objs.items():
        if "Hornbeam" in k:
            try:
                p = v.get_editor_property("parent")
                if p and p.get_name() == "M_FabRock":
                    hornbeam_bark_mi = v
                    break
            except Exception:
                pass
    sacred_sm = assets.load_asset("/Game/World/Buildings/SM_SacredTree/SM_SacredTree") if assets.does_asset_exist("/Game/World/Buildings/SM_SacredTree/SM_SacredTree") else None
    if sacred_sm and hornbeam_bark_mi:
        for idx, sl in enumerate(sacred_sm.static_materials):
            if str(sl.material_slot_name) == "Bark":
                sacred_sm.set_material(idx, hornbeam_bark_mi)
                sacred_sm.modify()
                assets.save_loaded_asset(sacred_sm, False)
                log(f"Updated SM_SacredTree Bark slot -> {hornbeam_bark_mi.get_name()}")
    for mat_p, scalars in (
        ("/Game/World/Buildings/Materials/MI_Build_Wood", (("Roughness", 0.94),)),
        ("/Game/World/Materials/MI_Forest_Bark", (("Brightness", 0.66), ("Desaturation", 0.25))),
    ):
        if assets.does_asset_exist(mat_p):
            b_mi = assets.load_asset(mat_p)
            for pname, pval in scalars:
                try:
                    mel.set_material_instance_scalar_parameter_value(b_mi, pname, pval)
                except Exception:
                    pass
            mel.update_material_instance(b_mi)
            assets.save_loaded_asset(b_mi, False)

    log(f"ED_IMPORT_DONE meshes={len(manifest['meshes'])} mats={len(mi_objs)}")


if __name__ == "__main__":
    main()
