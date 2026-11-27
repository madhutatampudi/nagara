"""NAGARA Map Update - Stage & optimize downloaded Quixel/Fab PBR packs and 3D scans in Blender.

Extracts all 10 Fab 2K Surface packs and 10 Fab 3D packs from D:/AI/Game/Downloads/Fab/,
reconstructs height maps via periodic Poisson normal integration (where no H map exists),
flips OpenGL +Y normals to UE DirectX -Y cleanly, preserves thin grass alpha coverage when
downsampling foliage sheets to 1024x1024, decimates high-poly megascans to game budgets,
centers XY / grounds min.Z=0, exports FBXs + 2 procedural Waterfall UV meshes to
D:/AI/Game/Downloads/Fab/_prepared/.

Run headless:
  D:/AI/Blender/blender.exe --background --python D:/AI/Game/Nagara/Tools/Blender/prep_fab_world_assets.py
"""
import math
import os
import pathlib
import shutil
import struct
import tempfile
import zipfile
import zlib

import bpy
import numpy as np
from mathutils import Vector

FAB_ROOT = pathlib.Path(r"D:\AI\Game\Downloads\Fab")
OUT_ROOT = FAB_ROOT / "_prepared"
TEX_GROUND = OUT_ROOT / "Textures" / "Ground"
TEX_SURFACE = OUT_ROOT / "Textures" / "Surface"
TEX_FOLIAGE = OUT_ROOT / "Textures" / "Foliage"
MDL_ROOT = OUT_ROOT / "Models"

FORCE = os.environ.get("NAGARA_PREP_FORCE") == "1"

SURFACES = [
    ("wild_grass", "wild_grass_pjwgw0_2k_ue_mid.zip"),
    ("uncut_grass", "uncut_grass_oilpt20_2k_ue_mid.zip"),
    ("forest_floor", "forest_floor_sfjmafua_2k_ue_mid.zip"),
    ("mossy_forest_floor", "mossy_forest_floor_vfylbge_2k_ue_mid.zip"),
    ("pine_forest_floor", "pine_forest_floor_wjxsbax_2k_ue_mid.zip"),
    ("moist_fallen_leaves", "moist_fallen_leaves_rmqlw0p0_2k_ue_mid.zip"),
    ("forest_path", "forest_path_vl4lccvn_2k_ue_mid.zip"),
    ("trampled_forest_path", "trampled_forest_path_ub4jdihkw_2k_ue_mid.zip"),
    ("gravel_on_soil", "gravel_on_soil_okosdmp0_2k_ue_mid.zip"),
    ("rocky_forest_floor", "rocky_forest_floor_vl0gbbwo_2k_ue_mid.zip"),
]

ROCK_PACKS = [
    {
        "name": "granite_cliff",
        "zip": "granite_cliff_rivav_ue_raw.zip",
        "category": "Cliffs",
        "target_size": 2048,
        "picks": [("S_rivav_tier_0", "SM_Fab_Cliff_Granite", 24000)],
    },
    {
        "name": "icelandic_boulder",
        "zip": "icelandic_boulder_tblxe_ue_high.zip",
        "category": "Rocks",
        "target_size": 2048,
        "picks": [("S_tblxE_tier_1", "SM_Fab_Boulder_Icelandic", 8000)],
    },
    {
        "name": "mossy_boulder",
        "zip": "mossy_forest_boulder_wfstcdnaw_ue_raw.zip",
        "category": "Rocks",
        "target_size": 2048,
        "picks": [("S_wfstcdnaw_tier_0", "SM_Fab_Boulder_Mossy", 8000)],
    },
]

FOLIAGE_PACKS = [
    {
        "name": "grass_clumps",
        "zip": "grass_clumps_rbdoo_ue_raw.zip",
        "category": "Grass",
        "target_size": 1024,
        "picks": [
            ("SM_rbdoo_VarB", "SM_Fab_GrassClump_A", 2200),
            ("SM_rbdoo_VarC", "SM_Fab_GrassClump_B", 2400),
        ],
    },
    {
        "name": "wild_grass",
        "zip": "wild_grass_vlkhcbxia_ue_raw.zip",
        "category": "Grass",
        "target_size": 1024,
        "picks": [
            ("SM_vlkhcbxia_VarE", "SM_Fab_WildGrass_A", 1800),
            ("SM_vlkhcbxia_VarD", "SM_Fab_WildGrass_B", 2200),
            ("SM_vlkhcbxia_VarA", "SM_Fab_WildGrass_C", 2500),
        ],
    },
    {
        "name": "tall_grass",
        "zip": "tall_grass_rbeki_ue_raw.zip",
        "category": "Grass",
        "target_size": 1024,
        "picks": [
            ("SM_rbEkI_VarA", "SM_Fab_TallGrass_A", 2000),
            ("SM_rbEkI_VarB", "SM_Fab_TallGrass_B", 2600),
        ],
    },
    {
        "name": "lady_fern",
        "zip": "lady_fern_wdvlditia_ue_raw.zip",
        "category": "Ferns",
        "target_size": 1024,
        "picks": [
            ("SM_wdvlditia_VarC", "SM_Fab_LadyFern_A", 2000),
            ("SM_wdvlditia_VarD", "SM_Fab_LadyFern_B", 2500),
            ("SM_wdvlditia_VarB", "SM_Fab_LadyFern_C", 2500),
        ],
    },
    {
        "name": "beech_fern",
        "zip": "beech_fern_vmkpdbeia_ue_raw.zip",
        "category": "Ferns",
        "target_size": 1024,
        "picks": [
            ("SM_vmkpdbeia_VarC", "SM_Fab_BeechFern_A", 1800),
            ("SM_vmkpdbeia_VarH", "SM_Fab_BeechFern_B", 2000),
            ("SM_vmkpdbeia_VarD", "SM_Fab_BeechFern_C", 2400),
        ],
    },
    {
        "name": "blue_lupin",
        "zip": "blue_lupin_tjtjfinia_ue_raw.zip",
        "category": "Flowers",
        "target_size": 1024,
        "picks": [
            ("SM_tjtjfinia_VarD", "SM_Fab_BlueLupin_A", 1800),
            ("SM_tjtjfinia_VarF", "SM_Fab_BlueLupin_B", 2000),
            ("SM_tjtjfinia_VarE", "SM_Fab_BlueLupin_C", 2200),
        ],
    },
    {
        "name": "field_poppy",
        "zip": "field_poppy_vmcobd0ja_ue_raw.zip",
        "category": "Flowers",
        "target_size": 1024,
        "picks": [
            ("SM_vmcobd0ja_VarA", "SM_Fab_FieldPoppy_A", 1800),
            ("SM_vmcobd0ja_VarH", "SM_Fab_FieldPoppy_B", 2000),
            ("SM_vmcobd0ja_VarG", "SM_Fab_FieldPoppy_C", 2200),
        ],
    },
]


def log(msg):
    print("NAGARA_FAB_PREP:", msg, flush=True)


def write_png(path, arr_uint8, has_alpha=True):
    """Write top-to-bottom RGB or RGBA uint8 array to PNG using zlib + PNG Sub filter."""
    path.parent.mkdir(parents=True, exist_ok=True)
    h, w, ch = arr_uint8.shape
    color_type = 6 if (has_alpha and ch == 4) else 2
    if color_type == 2 and ch == 4:
        arr_uint8 = arr_uint8[..., :3]
    arr_uint8 = np.ascontiguousarray(arr_uint8, dtype=np.uint8)
    # PNG Sub filter (filter byte 1): significantly cuts PNG size at near-zero CPU cost
    left = np.zeros_like(arr_uint8)
    left[:, 1:, :] = arr_uint8[:, :-1, :]
    sub = (arr_uint8.astype(np.int16) - left.astype(np.int16)) & 0xFF
    filtered = sub.astype(np.uint8)
    raw_rows = np.empty((h, 1 + w * (4 if color_type == 6 else 3)), dtype=np.uint8)
    raw_rows[:, 0] = 1
    raw_rows[:, 1:] = filtered.reshape(h, -1)
    compressed = zlib.compress(raw_rows.tobytes(), level=4)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, color_type, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", compressed))
        f.write(chunk(b"IEND", b""))


def load_image_top_down(filepath):
    """Load an image via Blender and return (H, W, 4) float32 top-to-bottom [0..1]."""
    img = bpy.data.images.load(str(filepath), check_existing=False)
    w, h = img.size[0], img.size[1]
    buf = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(buf)
    bpy.data.images.remove(img)
    # Blender pixel storage is bottom-to-top; flip rows to PNG top-to-bottom.
    return np.ascontiguousarray(buf.reshape((h, w, 4))[::-1])


def downsample_box(arr, target_size, mode="color"):
    """Integer box downsample arr (H, W, 4) to target_size x target_size."""
    h, w, _ = arr.shape
    if h == target_size and w == target_size:
        return arr
    factor = h // target_size
    assert h == w and h % target_size == 0 and factor >= 1, f"Unsupported size {w}x{h} -> {target_size}"
    blocks = arr.reshape(target_size, factor, target_size, factor, 4)
    if mode == "foliage_alpha":
        # Preserve foreground leaf/blade RGB color across alpha edges and boost silhouette coverage for mips
        alpha = blocks[..., 3:4]
        weight = np.maximum(alpha, 1e-4)
        rgb = (blocks[..., :3] * weight).sum(axis=(1, 3)) / weight.sum(axis=(1, 3))
        a_mean = alpha.mean(axis=(1, 3))
        a_max = alpha.max(axis=(1, 3))
        a_out = np.where(a_max > 0.25, np.clip(a_mean * 1.40, 0.0, 1.0), a_mean)
        return np.concatenate([rgb, a_out], axis=-1)
    if mode == "normal":
        out = blocks.mean(axis=(1, 3))
        vec = out[..., :3] * 2.0 - 1.0
        nlen = np.sqrt(np.maximum((vec * vec).sum(axis=-1, keepdims=True), 1e-8))
        out[..., :3] = np.clip((vec / nlen) * 0.5 + 0.5, 0.0, 1.0)
        return out
    return blocks.mean(axis=(1, 3))


def downsample_normal_and_ort(n_arr, ort_arr, alpha_arr, target_size):
    """Alpha-weighted downsample of 3D plant normal & ORT so empty background doesn't corrupt blade roughness/normals."""
    h = n_arr.shape[0]
    if h == target_size:
        return n_arr, ort_arr
    factor = h // target_size
    w_blk = np.maximum(alpha_arr.reshape(target_size, factor, target_size, factor, 1), 1e-3)
    n_blk = n_arr.reshape(target_size, factor, target_size, factor, 4)
    o_blk = ort_arr.reshape(target_size, factor, target_size, factor, 4)
    w_sum = w_blk.sum(axis=(1, 3))
    n_out = (n_blk * w_blk).sum(axis=(1, 3)) / w_sum
    vec = n_out[..., :3] * 2.0 - 1.0
    nlen = np.sqrt(np.maximum((vec * vec).sum(axis=-1, keepdims=True), 1e-8))
    n_out[..., :3] = np.clip((vec / nlen) * 0.5 + 0.5, 0.0, 1.0)
    n_out[..., 3] = 1.0
    o_out = (o_blk * w_blk).sum(axis=(1, 3)) / w_sum
    return n_out, o_out


def reconstruct_height_from_normal_and_ao(n_gl, ao):
    """Periodic 2D FFT Poisson surface integration from OpenGL normal + AO for crisp ground height blending."""
    h, w = ao.shape
    nx = n_gl[..., 0] * 2.0 - 1.0
    ny_up = n_gl[..., 1] * 2.0 - 1.0
    nz = np.maximum(n_gl[..., 2] * 2.0 - 1.0, 0.25)
    # Normal is (-dH/dx, -dH/dy_up, nz) -> slope gx = -nx/nz, gy_down = +ny_up/nz
    gx = -nx / nz
    gy_down = ny_up / nz
    kx = np.fft.rfftfreq(w)[None, :] * (2.0 * math.pi)
    ky = np.fft.fftfreq(h)[:, None] * (2.0 * math.pi)
    denom = kx * kx + ky * ky
    denom[0, 0] = 1.0
    div_f = 1j * kx * np.fft.rfft2(gx) + 1j * ky * np.fft.rfft2(gy_down)
    z_f = -div_f / denom
    z_f[0, 0] = 0.0
    h_poisson = np.fft.irfft2(z_f, s=(h, w))
    lo, hi = np.percentile(h_poisson, [1.5, 98.5])
    h_norm = np.clip((h_poisson - lo) / max(hi - lo, 1e-5), 0.0, 1.0)
    combined = 0.65 * h_norm + 0.35 * ao
    lo2, hi2 = np.percentile(combined, [1.0, 99.0])
    return np.clip((combined - lo2) / max(hi2 - lo2, 1e-5) * 0.92 + 0.04, 0.0, 1.0).astype(np.float32)


def gl_to_dx_normal(n_gl):
    """Convert OpenGL +Y normal [0..1] to UE DirectX -Y normal [0..1]."""
    out = n_gl.copy()
    out[..., 1] = 1.0 - out[..., 1]
    return out


def to_u8(arr):
    return np.clip(np.rint(arr * 255.0), 0, 255).astype(np.uint8)


def find_zip_member(z, suffix):
    suffix_l = suffix.lower()
    for name in z.namelist():
        if name.lower().endswith(suffix_l):
            return name
    return None


def prepare_surface_sets():
    with tempfile.TemporaryDirectory() as td:
        td_path = pathlib.Path(td)
        for set_name, zip_name in SURFACES:
            dh_out = TEX_GROUND / set_name / f"T_{set_name}_DH.png"
            nra_out = TEX_GROUND / set_name / f"T_{set_name}_NRA.png"
            surf_dir = TEX_SURFACE / set_name
            if not FORCE and dh_out.exists() and nra_out.exists() and (surf_dir / f"T_{set_name}_ORM.png").exists():
                log(f"surface cached: {set_name}")
                continue
            zpath = FAB_ROOT / "Surfaces" / zip_name
            with zipfile.ZipFile(zpath) as z:
                b_file = z.extract(find_zip_member(z, "_B.png"), td_path)
                n_file = z.extract(find_zip_member(z, "_N.png"), td_path)
                o_file = z.extract(find_zip_member(z, "_ORM.png"), td_path)
            b_arr = downsample_box(load_image_top_down(b_file), 2048, "color")
            n_gl = downsample_box(load_image_top_down(n_file), 2048, "normal")
            orm_arr = downsample_box(load_image_top_down(o_file), 2048, "color")
            height = reconstruct_height_from_normal_and_ao(n_gl, orm_arr[..., 0])
            n_dx = gl_to_dx_normal(n_gl)

            dh = np.empty_like(b_arr)
            dh[..., :3] = b_arr[..., :3]
            dh[..., 3] = height
            nra = np.empty_like(b_arr)
            nra[..., 0] = n_dx[..., 0]
            nra[..., 1] = n_dx[..., 1]
            nra[..., 2] = orm_arr[..., 1]  # Roughness
            nra[..., 3] = orm_arr[..., 0]  # AO

            write_png(dh_out, to_u8(dh), has_alpha=True)
            write_png(nra_out, to_u8(nra), has_alpha=True)
            write_png(surf_dir / f"T_{set_name}_B.png", to_u8(b_arr), has_alpha=False)
            write_png(surf_dir / f"T_{set_name}_N.png", to_u8(n_dx), has_alpha=False)
            write_png(surf_dir / f"T_{set_name}_ORM.png", to_u8(orm_arr), has_alpha=False)
            log(f"surface packed: {set_name} -> 2048x2048 DH/NRA + B/N/ORM")


def prepare_rock_textures(pack, td_path):
    name = pack["name"]
    tsize = pack["target_size"]
    dh_out = TEX_GROUND / name / f"T_{name}_DH.png"
    nra_out = TEX_GROUND / name / f"T_{name}_NRA.png"
    surf_dir = TEX_SURFACE / name
    if not FORCE and dh_out.exists() and nra_out.exists() and (surf_dir / f"T_{name}_ORM.png").exists():
        log(f"rock textures cached: {name}")
        return
    zpath = FAB_ROOT / "3D" / pack["zip"]
    with zipfile.ZipFile(zpath) as z:
        b_file = z.extract(find_zip_member(z, "_B.png"), td_path)
        n_file = z.extract(find_zip_member(z, "_N.png"), td_path)
        o_file = z.extract(find_zip_member(z, "_ORM.png"), td_path)
        h_member = find_zip_member(z, "_H.png")
        h_file = z.extract(h_member, td_path) if h_member else None

    b_arr = downsample_box(load_image_top_down(b_file), tsize, "color")
    n_gl = downsample_box(load_image_top_down(n_file), tsize, "normal")
    orm_arr = downsample_box(load_image_top_down(o_file), tsize, "color")
    if h_file:
        height = downsample_box(load_image_top_down(h_file), tsize, "color")[..., 0]
    else:
        height = reconstruct_height_from_normal_and_ao(n_gl, orm_arr[..., 0])
    n_dx = gl_to_dx_normal(n_gl)

    dh = np.empty_like(b_arr)
    dh[..., :3] = b_arr[..., :3]
    dh[..., 3] = height
    nra = np.empty_like(b_arr)
    nra[..., 0] = n_dx[..., 0]
    nra[..., 1] = n_dx[..., 1]
    nra[..., 2] = orm_arr[..., 1]
    nra[..., 3] = orm_arr[..., 0]

    write_png(dh_out, to_u8(dh), has_alpha=True)
    write_png(nra_out, to_u8(nra), has_alpha=True)
    write_png(surf_dir / f"T_{name}_B.png", to_u8(b_arr), has_alpha=False)
    write_png(surf_dir / f"T_{name}_N.png", to_u8(n_dx), has_alpha=False)
    write_png(surf_dir / f"T_{name}_ORM.png", to_u8(orm_arr), has_alpha=False)
    log(f"rock textures packed: {name} -> {tsize}x{tsize} DH/NRA + B/N/ORM")


def prepare_foliage_textures(pack, td_path):
    name = pack["name"]
    tsize = pack["target_size"]
    fdir = TEX_FOLIAGE / name
    bo_out = fdir / f"T_{name}_BO.png"
    n_out = fdir / f"T_{name}_N.png"
    ort_out = fdir / f"T_{name}_ORT.png"
    if not FORCE and bo_out.exists() and n_out.exists() and ort_out.exists():
        log(f"foliage textures cached: {name}")
        return
    zpath = FAB_ROOT / "3D" / pack["zip"]
    with zipfile.ZipFile(zpath) as z:
        bo_member = find_zip_member(z, "_B-O.png") or find_zip_member(z, "_B.png")
        n_member = find_zip_member(z, "_N.png")
        ort_member = find_zip_member(z, "_ORT.png")
        bo_file = z.extract(bo_member, td_path)
        n_file = z.extract(n_member, td_path)
        ort_file = z.extract(ort_member, td_path)

    bo_raw = load_image_top_down(bo_file)
    n_raw = load_image_top_down(n_file)
    ort_raw = load_image_top_down(ort_file)

    bo_arr = downsample_box(bo_raw, tsize, "foliage_alpha")
    n_gl, ort_arr = downsample_normal_and_ort(n_raw, ort_raw, bo_raw[..., 3], tsize)
    n_dx = gl_to_dx_normal(n_gl)

    write_png(bo_out, to_u8(bo_arr), has_alpha=True)
    write_png(n_out, to_u8(n_dx), has_alpha=False)
    write_png(ort_out, to_u8(ort_arr), has_alpha=False)
    log(f"foliage textures packed: {name} -> {tsize}x{tsize} BO/N/ORT")


def clean_and_export_mesh(src_obj, export_name, target_tris, mat_name, out_path):
    bpy.ops.object.select_all(action="DESELECT")
    src_obj.select_set(True)
    bpy.context.view_layer.objects.active = src_obj
    bpy.ops.object.duplicate()
    obj = bpy.context.view_layer.objects.active

    # Remove parent transform cleanly while preserving world matrix
    world_mat = obj.matrix_world.copy()
    obj.parent = None
    obj.matrix_world = world_mat
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    # Compute true mesh bounds, center XY at 0, place minZ at 0 so assets never float or sink unexpectedly
    verts = obj.data.vertices
    if len(verts) > 0:
        xs = [v.co.x for v in verts]
        ys = [v.co.y for v in verts]
        zs = [v.co.z for v in verts]
        cx = 0.5 * (min(xs) + max(xs))
        cy = 0.5 * (min(ys) + max(ys))
        mz = min(zs)
        for v in verts:
            v.co.x -= cx
            v.co.y -= cy
            v.co.z -= mz
        obj.data.update()

    # Decimate if higher than target triangle budget
    raw_tris = sum(max(1, len(p.vertices) - 2) for p in obj.data.polygons)
    if target_tris > 0 and raw_tris > int(target_tris * 1.15):
        mod = obj.modifiers.new(name="Decimate", type="DECIMATE")
        mod.decimate_type = "COLLAPSE"
        mod.ratio = max(0.004, min(1.0, float(target_tris) / float(raw_tris)))
        mod.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=mod.name)

    final_tris = sum(max(1, len(p.vertices) - 2) for p in obj.data.polygons)
    dims = [round(v, 3) for v in obj.dimensions]

    # Single clean slot name matching UE import wiring
    obj.data.materials.clear()
    mat = bpy.data.materials.get(mat_name) or bpy.data.materials.new(mat_name)
    obj.data.materials.append(mat)
    obj.name = export_name
    obj.data.name = export_name

    out_path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(out_path),
        use_selection=True,
        apply_scale_options="FBX_SCALE_UNITS",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        bake_anim=False,
    )
    bpy.data.objects.remove(obj, do_unlink=True)
    log(f"mesh exported: {export_name} ({raw_tris} -> {final_tris} tris, dims_m={dims})")


def find_mesh_object(substr):
    s_low = substr.lower()
    for obj in bpy.data.objects:
        if obj.type == "MESH" and obj.name.lower() == s_low:
            return obj
    # Fall back to partial match for LOD/node renamed cliffs/boulders (e.g., rivav_LOD0_TIER0_000)
    token = s_low.replace("s_", "").replace("_tier_0", "").replace("_tier_1", "")
    for obj in bpy.data.objects:
        if obj.type == "MESH" and token in obj.name.lower():
            return obj
    return None


def prepare_meshes_for_pack(pack):
    cat = pack["category"]
    all_exist = all((MDL_ROOT / cat / f"{exp}.fbx").exists() for _, exp, _ in pack["picks"])
    if not FORCE and all_exist:
        log(f"meshes cached: {pack['name']}")
        return

    with tempfile.TemporaryDirectory() as td:
        td_path = pathlib.Path(td)
        zpath = FAB_ROOT / "3D" / pack["zip"]
        with zipfile.ZipFile(zpath) as z:
            gltfs = [n for n in z.namelist() if n.lower().endswith(".gltf")]
            chosen = [n for n in gltfs if "nonue" in n.lower()] or gltfs
            for n in z.namelist():
                if n.lower().endswith((".gltf", ".bin")):
                    z.extract(n, td_path)
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.gltf(filepath=str(td_path / chosen[0]))
        for src_name, exp_name, target_tris in pack["picks"]:
            out_path = MDL_ROOT / cat / f"{exp_name}.fbx"
            if not FORCE and out_path.exists():
                continue
            obj = find_mesh_object(src_name)
            if obj is None:
                raise RuntimeError(f"Could not find mesh {src_name} in {pack['zip']}; found {[o.name for o in bpy.data.objects if o.type=='MESH']}")
            clean_and_export_mesh(obj, exp_name, target_tris, f"MAT_Fab_{pack['name']}", out_path)


def build_waterfall_meshes():
    wdir = MDL_ROOT / "Waterfalls"
    chute_path = wdir / "SM_Nagara_WaterfallChute.fbx"
    ring_path = wdir / "SM_Nagara_WaterfallFoamRing.fbx"
    if not FORCE and chute_path.exists() and ring_path.exists():
        log("waterfall procedural meshes cached")
        return

    bpy.ops.wm.read_factory_settings(use_empty=True)
    # 1. Curved curved cascade chute: unit 1m wide (-0.5..0.5 X), Z 0..1m (pivot bottom-center), overhangs slightly along +Y
    mesh = bpy.data.meshes.new("SM_Nagara_WaterfallChute")
    nu, nv = 12, 20
    verts, uvs, faces = [], [], []
    for j in range(nv + 1):
        v = j / float(nv)  # v=0 top lip, v=1 bottom plunge
        z = 1.0 - v
        # Parabolic arc: starts back at lip (y=0), accelerates forward toward plunge (y=0.45)
        y_base = 0.45 * (1.0 - (1.0 - v) ** 1.6)
        for i in range(nu + 1):
            u = i / float(nu)
            x = (u - 0.5)
            # Gentle rounded vertical water ribs across width
            rib = 0.035 * math.sin(u * math.pi * 4.0) * math.sin(v * math.pi)
            verts.append((x, y_base + rib, z))
            uvs.append((u, v))
    for j in range(nv):
        for i in range(nu):
            a = j * (nu + 1) + i
            b = a + 1
            c = a + (nu + 1) + 1
            d = a + (nu + 1)
            faces.append((a, b, c, d))
    mesh.from_pydata(verts, [], faces)
    uv_layer = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        for li in poly.loop_indices:
            vi = mesh.loops[li].vertex_index
            uv_layer.data[li].uv = uvs[vi]
    obj = bpy.data.objects.new("SM_Nagara_WaterfallChute", mesh)
    bpy.context.collection.objects.link(obj)
    clean_and_export_mesh(obj, "SM_Nagara_WaterfallChute", 0, "MAT_Nagara_Waterfall", chute_path)

    # 2. Foam splash ring disc at base of cascade: radius 1.0m, radial UVs (U=angle, V=radius 0..1)
    mesh2 = bpy.data.meshes.new("SM_Nagara_WaterfallFoamRing")
    nr, ns = 24, 6
    v2, uv2, f2 = [], [], []
    for ir in range(ns + 1):
        rad_t = ir / float(ns)
        rad = 0.15 + 0.85 * rad_t
        z = 0.04 * math.sin(rad_t * math.pi)
        for ia in range(nr + 1):
            ang_t = ia / float(nr)
            ang = ang_t * 2.0 * math.pi
            v2.append((math.cos(ang) * rad, math.sin(ang) * rad, z))
            uv2.append((ang_t * 3.0, rad_t))
    for ir in range(ns):
        for ia in range(nr):
            a = ir * (nr + 1) + ia
            b = a + 1
            c = a + (nr + 1) + 1
            d = a + (nr + 1)
            f2.append((a, b, c, d))
    mesh2.from_pydata(v2, [], f2)
    uv_layer2 = mesh2.uv_layers.new(name="UVMap")
    for poly in mesh2.polygons:
        for li in poly.loop_indices:
            vi = mesh2.loops[li].vertex_index
            uv_layer2.data[li].uv = uv2[vi]
    obj2 = bpy.data.objects.new("SM_Nagara_WaterfallFoamRing", mesh2)
    bpy.context.collection.objects.link(obj2)
    clean_and_export_mesh(obj2, "SM_Nagara_WaterfallFoamRing", 0, "MAT_Nagara_Waterfall", ring_path)


def main():
    OUT_ROOT.mkdir(parents=True, exist_ok=True)
    prepare_surface_sets()
    with tempfile.TemporaryDirectory() as td:
        td_path = pathlib.Path(td)
        for pack in ROCK_PACKS:
            prepare_rock_textures(pack, td_path)
        for pack in FOLIAGE_PACKS:
            prepare_foliage_textures(pack, td_path)
    for pack in ROCK_PACKS + FOLIAGE_PACKS:
        prepare_meshes_for_pack(pack)
    build_waterfall_meshes()
    log("ALL FAB WORLD ASSETS PREPARED SUCCESSFULLY")


main()
