"""NAGARA - import the World 1 Highland kit (Tools/Blender/build_highland_kit.py) into Unreal (2026-11-30).

Reads D:/AI/Game/Downloads/Blender/HighlandKit/Exports (Meshes/SM_HL_*.fbx, Textures/HL_*/T_HL_*_BC|N|ORM.png) and writes
/Game/World/HighlandKit:
  Materials/M_HighlandKit    one master: BC x Tint, tangent normal, ORM (R AO, G roughness x RoughnessScale, B metallic), Nanite
  Materials/MI_HL_<piece>    one instance per piece with its three textures
  Textures/T_HL_<piece>_*    BC sRGB; N normal map; ORM masks (no sRGB). Size caps hold the 4 GB GPU's video memory budget
  Meshes/SM_HL_<piece>       Nanite; complex-as-simple collision for the walkable pieces (arch, shrine, cliffs)

The textures already carry the moss, wetness and gold (baked in Blender), so the master adds no moss overlay.
Run headless:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/highland_kit_import.py" -unattended -nullrhi
"""
import os

import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
TC = unreal.TextureCompressionSettings
SAMPLER = unreal.MaterialSamplerType
MP = unreal.MaterialProperty

SRC = "D:/AI/Game/Downloads/Blender/HighlandKit/Exports"
ROOT = "/Game/World/HighlandKit"

# piece -> (colour/normal cap px, complex collision). Big walkable pieces get 2K, small boulders 1K; ORM is always 1K.
PIECES = {
    "HL_Boulder_Large": (2048, False),
    "HL_Boulder_Wedge": (1024, False),
    "HL_Boulder_Small": (1024, False),
    "HL_Cliff_Tall": (2048, True),
    "HL_Waterfall_Cliff": (2048, True),
    "HL_Obsidian_Arch": (2048, True),
    "HL_Pillar": (1024, False),
    "HL_Pillar_Broken": (1024, False),
    "HL_Shrine_Pedestal": (2048, True),
}
ORM_CAP = 1024


def log(msg):
    unreal.log("NAGARA_HLKIT: " + str(msg))


def import_tex(path, dest, name, compression, srgb, cap):
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", path)
    t.set_editor_property("destination_path", dest)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    tools.import_asset_tasks([t])
    tex = assets.load_asset(f"{dest}/{name}")
    if not tex:
        raise RuntimeError("texture import failed: " + path)
    tex.set_editor_property("compression_settings", compression)
    tex.set_editor_property("srgb", srgb)
    tex.set_editor_property("max_texture_size", cap)
    assets.save_loaded_asset(tex, False)
    return tex


def import_mesh(path, dest, name, complex_coll):
    opt = unreal.FbxImportUI()
    opt.set_editor_property("import_mesh", True)
    opt.set_editor_property("import_materials", False)
    opt.set_editor_property("import_textures", False)
    opt.set_editor_property("import_animations", False)
    sm_opt = opt.get_editor_property("static_mesh_import_data")
    sm_opt.set_editor_property("combine_meshes", True)
    sm_opt.set_editor_property("auto_generate_collision", not complex_coll)
    sm_opt.set_editor_property("build_nanite", True)
    sm_opt.set_editor_property("generate_lightmap_u_vs", False)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", path)
    t.set_editor_property("destination_path", dest)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("replace_existing_settings", True)
    t.set_editor_property("save", False)
    t.set_editor_property("options", opt)
    tools.import_asset_tasks([t])
    sm = assets.load_asset(f"{dest}/{name}")
    if not sm:
        raise RuntimeError("mesh import failed: " + path)
    if complex_coll:
        bs = sm.get_editor_property("body_setup")
        if bs:
            bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    return sm


def expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def conn(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"connect failed {a.get_name()}[{a_out}] -> {b.get_name()}[{b_in}]")


def build_master(sample):
    path = f"{ROOT}/Materials/M_HighlandKit"
    if assets.does_asset_exist(path):
        m = assets.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset("M_HighlandKit", f"{ROOT}/Materials", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_nanite", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)

    def tex_p(name, tex, sampler, x, y):
        e = expr(m, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("texture", tex)
        e.set_editor_property("sampler_type", sampler)
        return e

    def scalar_p(name, v, x, y):
        e = expr(m, unreal.MaterialExpressionScalarParameter, x, y)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("default_value", v)
        return e

    bc = tex_p("BaseColorTex", sample["BC"], SAMPLER.SAMPLERTYPE_COLOR, -800, -300)
    nm = tex_p("NormalTex", sample["N"], SAMPLER.SAMPLERTYPE_NORMAL, -800, 0)
    orm = tex_p("ORMTex", sample["ORM"], SAMPLER.SAMPLERTYPE_MASKS, -800, 300)
    tint = expr(m, unreal.MaterialExpressionVectorParameter, -800, -500)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    col = expr(m, unreal.MaterialExpressionMultiply, -450, -350)
    conn(bc, "RGB", col, "A")
    conn(tint, "", col, "B")
    rough = expr(m, unreal.MaterialExpressionMultiply, -450, 250)
    conn(orm, "G", rough, "A")
    conn(scalar_p("RoughnessScale", 1.0, -650, 450), "", rough, "B")
    mel.connect_material_property(col, "", MP.MP_BASE_COLOR)
    mel.connect_material_property(nm, "RGB", MP.MP_NORMAL)
    mel.connect_material_property(orm, "R", MP.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.connect_material_property(orm, "B", MP.MP_METALLIC)
    mel.recompile_material(m)
    assets.save_loaded_asset(m, False)
    return m


def main():
    done = []
    master = None
    for piece, (cap, complex_coll) in PIECES.items():
        tdir = os.path.join(SRC, "Textures", piece)
        fbx = os.path.join(SRC, "Meshes", f"SM_{piece}.fbx")
        if not os.path.exists(fbx):
            log(f"MISSING {fbx}: skipped")
            continue
        tex = {
            "BC": import_tex(os.path.join(tdir, f"T_{piece}_BC.png"), f"{ROOT}/Textures", f"T_{piece}_BC", TC.TC_DEFAULT, True, cap),
            "N": import_tex(os.path.join(tdir, f"T_{piece}_N.png"), f"{ROOT}/Textures", f"T_{piece}_N", TC.TC_NORMALMAP, False, cap),
            "ORM": import_tex(os.path.join(tdir, f"T_{piece}_ORM.png"), f"{ROOT}/Textures", f"T_{piece}_ORM", TC.TC_MASKS, False, ORM_CAP),
        }
        if master is None:
            master = build_master(tex)
        mi_path = f"{ROOT}/Materials/MI_{piece}"
        mi = assets.load_asset(mi_path) if assets.does_asset_exist(mi_path) else tools.create_asset(
            f"MI_{piece}", f"{ROOT}/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, master)
        mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", tex["BC"])
        mel.set_material_instance_texture_parameter_value(mi, "NormalTex", tex["N"])
        mel.set_material_instance_texture_parameter_value(mi, "ORMTex", tex["ORM"])
        mel.update_material_instance(mi)
        assets.save_loaded_asset(mi, False)
        sm = import_mesh(fbx, f"{ROOT}/Meshes", f"SM_{piece}", complex_coll)
        for i in range(len(sm.static_materials)):
            sm.set_material(i, mi)
        assets.save_loaded_asset(sm, False)
        b = sm.get_bounds()
        ext = b.box_extent
        log(f"IMPORTED SM_{piece}: {ext.x * 2 / 100:.2f} x {ext.y * 2 / 100:.2f} x {ext.z * 2 / 100:.2f} m, tex cap {cap}, "
            f"complex collision {complex_coll}")
        done.append(piece)
    log(f"done: {len(done)}/{len(PIECES)} pieces")


main()
