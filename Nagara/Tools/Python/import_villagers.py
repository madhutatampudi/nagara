"""World 1 villagers (made by Tools/Blender/build_villagers.py) into /Game/World/Places/Villagers, on the mannequin skeleton. That folder is already cooked.
INTERNAL ONLY until the owner has decided on Tencent's Hunyuan 2.1 licence, section 5(c)."""
import unreal
SRC = "D:/AI/Game/Downloads/Villagers"; GEN = "D:/AI/GridShare/world1_codex_20261216/final/out/textured"; DEST = "/Game/World/Places/Villagers"
A = unreal.EditorAssetLibrary; tools = unreal.AssetToolsHelpers.get_asset_tools(); M = unreal.MaterialEditingLibrary; P = unreal.MaterialProperty
log = lambda s: unreal.log("NAGARA_VILLAGER " + s)
# Their own copy of the mannequin skeleton: the shared one places joints in Manny's directions, which moves their shoulders, and the enemies depend on it.
manny = A.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin")
skel = A.load_asset(DEST + "/SK_Villager") if A.does_asset_exist(DEST + "/SK_Villager") else A.duplicate_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin", DEST + "/SK_Villager")
skel.add_compatible_skeleton(manny); log("retargeting " + str(unreal.NagaraEditorLibrary.shared_skeleton_retargeting(skel, True))[:90]); A.save_loaded_asset(skel, False)
def bring(path, name, options=None):
    t = unreal.AssetImportTask(); t.filename = path; t.destination_path = DEST; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False
    if options: t.options = options
    tools.import_asset_tasks([t]); return A.load_asset(f"{DEST}/{name}")
def tex(path, name, kind, size):
    t = bring(path, name); t.set_editor_property("srgb", kind == "C"); t.set_editor_property("max_texture_size", size); t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if kind == "N" else unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
    t.set_editor_property("compression_settings", {"C": unreal.TextureCompressionSettings.TC_DEFAULT, "N": unreal.TextureCompressionSettings.TC_NORMALMAP, "R": unreal.TextureCompressionSettings.TC_MASKS}[kind]); A.save_loaded_asset(t, False); return t
def base(d, n, r):
    """One material for all. Skin came out as wet plastic: the painted roughness is held between 0.55 and 0.95, and nothing is metal."""
    path = DEST + "/M_Villager"
    if A.does_asset_exist(path): return A.load_asset(path)
    m = tools.create_asset("M_Villager", DEST, unreal.Material, unreal.MaterialFactoryNew()); E = lambda c, x, y: M.create_material_expression(m, c, x, y)
    for i, (k, t, st, prop) in enumerate((("Color", d, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, P.MP_BASE_COLOR), ("Normal", n, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, P.MP_NORMAL), ("Roughness", r, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, P.MP_ROUGHNESS))):
        s = E(unreal.MaterialExpressionTextureSampleParameter2D, -700, i * 300); s.set_editor_property("parameter_name", k); s.set_editor_property("texture", t); s.set_editor_property("sampler_type", st)
        if k == "Roughness":
            l = E(unreal.MaterialExpressionLinearInterpolate, -350, 600); l.set_editor_property("const_a", .55); l.set_editor_property("const_b", .95); M.connect_material_expressions(s, "R", l, "Alpha"); M.connect_material_property(l, "", prop)
        else: M.connect_material_property(s, "RGB", prop)
    c = E(unreal.MaterialExpressionConstant, -350, 800); c.set_editor_property("r", .3); M.connect_material_property(c, "", P.MP_SPECULAR)
    M.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH); M.recompile_material(m); A.save_loaded_asset(m, False); return m
for w in ("Torvan", "Maren", "Ysa", "Kavi", "Haddu", "Nesh", "Oru", "Surveyor"):
    c = tex(f"{GEN}/{w}/{w}.jpg", f"T_{w}_C", "C", 2048); n = tex(f"{SRC}/{w}/T_{w}_N.png", f"T_{w}_N", "N", 2048); r = tex(f"{GEN}/{w}/{w}_roughness.jpg", f"T_{w}_R", "R", 1024); m = base(c, n, r)
    mi = A.load_asset(f"{DEST}/MI_{w}") if A.does_asset_exist(f"{DEST}/MI_{w}") else tools.create_asset(f"MI_{w}", DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); M.set_material_instance_parent(mi, m)
    for k, t in (("Color", c), ("Normal", n), ("Roughness", r)): M.set_material_instance_texture_parameter_value(mi, k, t)
    A.save_loaded_asset(mi, False)
    o = unreal.FbxImportUI(); [o.set_editor_property(k, v) for k, v in dict(import_mesh=True, import_textures=False, import_materials=False, import_animations=False, import_as_skeletal=True, create_physics_asset=False, automated_import_should_detect_type=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH, skeleton=skel).items()]
    d = o.skeletal_mesh_import_data; d.set_editor_property("update_skeleton_reference_pose", False); d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS); d.set_editor_property("use_t0_as_ref_pose", False)
    sm = bring(f"{SRC}/{w}/SKM_{w}.fbx", f"SKM_{w}", o); mats = list(sm.get_editor_property("materials"))
    for s in mats: s.set_editor_property("material_interface", mi)
    sm.set_editor_property("materials", mats); sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem); lods = sub.regenerate_lod(sm, 3, True, False); A.save_loaded_asset(sm, False)
    b = sm.get_bounds(); log(f"{w}: {type(sm).__name__} on {sm.get_editor_property('skeleton').get_name()}, height {b.box_extent.z * 2:.0f} cm, floor {b.origin.z - b.box_extent.z:.1f}, material {sm.get_editor_property('materials')[0].material_interface.get_name()}, lods {lods} {[sub.get_num_verts(sm, i) for i in range(3)]}")
