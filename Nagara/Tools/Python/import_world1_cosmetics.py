"""UE editor import for the nine optional World 1 appearances. No actor, Blueprint or level changes.
Run Tools/Blender/build_world1_cosmetics.py first. Outputs under /Game/World1/Cosmetics only.
"""
import hashlib
import json
from pathlib import Path
import unreal

DIR = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "Review/World1Cosmetics"
DST = "/Game/World1/Cosmetics"
DATA = json.loads((DIR / "manifest.json").read_text())
PARTS = [f"SM_W1_{kind}_{style}" for kind in ("Blade", "Guard", "Hilt") for style in ("Lotus", "Moon", "Sun")]
SLOTS = ["M_W1_Primary", "M_W1_Trim", "M_W1_Gem"]
A = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
L = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
TAG = "NagaraWorld1Cosmetics"
VERSION = "1"

def require(value, msg):
    if not value:
        raise RuntimeError("NAGARA_COSMETICS " + msg)

def get(name):
    path = DST + "/" + name
    return A.load_asset(path) if A.does_asset_exist(path) else None

def persist(obj):
    A.set_metadata_tag(obj, TAG, VERSION)
    require(A.save_loaded_asset(obj, False), "Cannot save " + obj.get_path_name())

def master():
    name = "M_W1_Cosmetic"
    mat = get(name)
    if mat:
        return mat
    mat = T.create_asset(name, DST, unreal.Material, unreal.MaterialFactoryNew())
    require(mat, name)
    def param(cls, label, value, y):
        node = L.create_material_expression(mat, cls, -700, y)
        node.set_editor_property("parameter_name", label)
        node.set_editor_property("default_value", value)
        return node
    p = unreal.MaterialExpressionScalarParameter
    tint = param(unreal.MaterialExpressionVectorParameter, "Tint", unreal.LinearColor(.048,.098,.14,1.), -280)
    glow = param(p, "Glow", .0, -80)
    emission = L.create_material_expression(mat, unreal.MaterialExpressionMultiply, -360, -50)
    require(L.connect_material_expressions(tint, "", emission, "A"), "Tint connection")
    require(L.connect_material_expressions(glow, "", emission, "B"), "Glow connection")
    for node, prop in [(tint, MP.MP_BASE_COLOR), (emission, MP.MP_EMISSIVE_COLOR),
                       (param(p, "Metallic", .64, 130), MP.MP_METALLIC),
                       (param(p, "Roughness", .33, 290), MP.MP_ROUGHNESS)]:
        require(L.connect_material_property(node, "", prop), str(prop))
    L.recompile_material(mat)
    persist(mat)
    return mat

def instance(parent, slot):
    key = slot.removeprefix("M_W1_")
    name = "MI_W1_" + key
    mi = get(name) or T.create_asset(name, DST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    require(mi, name)
    rgb, metallic, roughness, glow = DATA["palette"][key]
    L.set_material_instance_parent(mi, parent)
    L.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(*rgb, 1.))
    for param, value in (("Metallic", metallic), ("Roughness", roughness), ("Glow", glow)):
        L.set_material_instance_scalar_parameter_value(mi, param, float(value))
    L.update_material_instance(mi)
    persist(mi)
    return mi

def task(name):
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = options.import_animations = False
    options.import_materials = options.import_textures = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    cfg = options.static_mesh_import_data
    cfg.combine_meshes = True
    cfg.auto_generate_collision = cfg.build_nanite = cfg.generate_lightmap_u_vs = False
    cfg.import_uniform_scale = 1.
    job = unreal.AssetImportTask()
    job.filename = (DIR / (name + ".fbx")).as_posix()
    job.destination_path = DST
    job.destination_name = name
    job.automated = job.replace_existing = True
    job.save = False
    job.options = options
    return job

def run():
    require(set(DATA["parts"]) == set(PARTS) and DATA["slots"] == SLOTS, "Unexpected manifest")
    for name in PARTS:
        path = DIR / (name + ".fbx")
        require(hashlib.sha256(path.read_bytes()).hexdigest() == DATA["parts"][name]["sha256"], "Unexpected FBX " + name)
    for name in PARTS + ["M_W1_Cosmetic", "MI_W1_Primary", "MI_W1_Trim", "MI_W1_Gem"]:
        obj = get(name)
        if obj:
            require(A.get_metadata_tag(obj, TAG) == VERSION, "Preserving existing unrelated asset " + name)
    if not A.does_directory_exist(DST):
        A.make_directory(DST)
    parent = master()
    defaults = [instance(parent, slot) for slot in SLOTS]
    jobs = [task(n) for n in PARTS]
    T.import_asset_tasks(jobs)
    report = {}
    for n, job in zip(PARTS, jobs):
        paths = [str(p) for p in job.get_editor_property("imported_object_paths")]
        mesh = get(n)
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() in paths, f"Missing {n}, imported {paths}")
        box = mesh.get_bounding_box()
        bounds = [[float(v.x),float(v.y),float(v.z)] for v in (box.min,box.max)]
        delta = max(abs(x-y) for a,b in zip(bounds,DATA["parts"][n]["bounds"]) for x,y in zip(a,b))
        require(delta < .08, f"{n} unexpected transform {bounds}")
        slots = [str(sl.get_editor_property("material_slot_name")) for sl in mesh.get_editor_property("static_materials")]
        unreal.log(f"NAGARA_COSMETICS {n} slots {slots} bounds {bounds}")
        require(len(slots) == 3, n + " expected 3 slots")
        for i,slot in enumerate(slots):
            require(slot not in SLOTS or slot == SLOTS[i], f"{n} unexpected slot order {slots}")
            mesh.set_material(i, defaults[i])
        persist(mesh)
        report[n] = dict(path=mesh.get_path_name(),slots=slots,bounds=bounds)
    (DIR / "unreal-import.json").write_text(json.dumps(report, indent=2))
    unreal.log("NAGARA_COSMETICS OK nine assets imported with shared materials")

run()
