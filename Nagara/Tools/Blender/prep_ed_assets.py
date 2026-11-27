"""Prepare curated ElectricDreamsSample meshes and textures in Blender for Nagara UE5.8.

Reads D:/AI/Game/Downloads/ElectricDreams/_raw/manifest.json, downsamples & repacks
textures into UE-friendly PNGs (1024px / 512px caps, DX normals preserved, alpha
masks packed cleanly into BO for M_FabFoliage and AO/Roughness into ORM/ORT),
grounds/decimates high-poly meshes cleanly (keeping hanging vines top-pivoted),
and outputs D:/AI/Game/Downloads/ElectricDreams/_prepared/ed_manifest.json.

Run:
  D:/AI/Blender/blender.exe --background --python D:/AI/Game/Nagara/Tools/Blender/prep_ed_assets.py
"""
import json
import os
import pathlib
import struct
import zlib

import bpy
import numpy as np
from mathutils import Vector

RAW_ROOT = pathlib.Path(r"D:\AI\Game\Downloads\ElectricDreams\_raw")
PREP_ROOT = pathlib.Path(r"D:\AI\Game\Downloads\ElectricDreams\_prepared")
FORCE = os.environ.get("NAGARA_ED_FORCE") == "1"

TRI_CAPS = {
    "Cliffs": 14000,
    "Banks":  10000,
    "Logs":    9000,
    "Roots":  10000,
    "Vines":   6000,
    # Preserve leaf-card & 3D leaf integrity on trees & plants (never collapse leaf quads)
    "Trees":  34000,
    "Plants": 12000,
}

# Preserve hanging pivots for cliff/canopy vines so placing them under ledges drapes downward.
TOP_PIVOT_ALIASES = {"SM_ED_HangingVine_10", "SM_ED_HangingVine_11", "SM_ED_CliffVine_05", "SM_ED_CliffVine_08"}


def read_tga(path):
    """Fast uncompressed/RLE TGA reader returning float32 [H, W, C] top-down RGB/RGBA in 0..1."""
    data = open(path, "rb").read()
    id_len, cmap_type, dtype = data[0], data[1], data[2]
    w, h, bpp, desc = struct.unpack_from("<HHBB", data, 12)
    ch = bpp // 8
    raw = data[18 + id_len:]
    if dtype == 2:
        arr = np.frombuffer(raw[:w * h * ch], dtype=np.uint8).reshape(h, w, ch)
    elif dtype == 10:
        out = bytearray()
        mv = memoryview(raw)
        pos = 0
        total_px = w * h
        got = 0
        while got < total_px:
            hdr = mv[pos]
            pos += 1
            cnt = (hdr & 0x7F) + 1
            if hdr & 0x80:
                px = mv[pos:pos + ch].tobytes()
                pos += ch
                out.extend(px * cnt)
            else:
                nbytes = cnt * ch
                out.extend(mv[pos:pos + nbytes])
                pos += nbytes
            got += cnt
        arr = np.frombuffer(bytes(out), dtype=np.uint8).reshape(h, w, ch)
    else:
        raise RuntimeError(f"Unsupported TGA type {dtype} in {path}")
    top_down = bool(desc & 0x20)
    if not top_down:
        arr = arr[::-1]
    order = [2, 1, 0, 3][:ch] if ch >= 3 else list(range(ch))
    return arr[..., order].astype(np.float32) / 255.0


def write_png(path, arr_u8, has_alpha=True):
    """Write top-down uint8 [H, W, 3|4] to PNG."""
    path.parent.mkdir(parents=True, exist_ok=True)
    h, w, ch = arr_u8.shape
    color_type = 6 if (ch == 4 and has_alpha) else 2
    img = arr_u8[..., :4] if color_type == 6 else arr_u8[..., :3]
    stride = w * (4 if color_type == 6 else 3)
    raw = b"".join(b"\x00" + img[y].tobytes() for y in range(h))

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, color_type, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 4)) + chunk(b"IEND", b"")
    path.write_bytes(png)


def downsample_box(arr, target, kind="color"):
    h, w = arr.shape[:2]
    if max(h, w) <= target:
        out = arr.copy()
    else:
        fh = max(1, h // target)
        fw = max(1, w // target)
        nh, nw = h // fh, w // fw
        out = arr[:nh * fh, :nw * fw].reshape(nh, fh, nw, fw, arr.shape[2]).mean(axis=(1, 3))
    if kind == "normal":
        vec = out[..., :3] * 2.0 - 1.0
        nrm = np.linalg.norm(vec, axis=-1, keepdims=True)
        out[..., :3] = np.clip((vec / np.maximum(nrm, 1e-6)) * 0.5 + 0.5, 0.0, 1.0)
    return out


def to_u8(arr):
    return np.clip(np.rint(arr * 255.0), 0, 255).astype(np.uint8)


def poisson_height(n_dx, ao):
    """Periodic Poisson integration from DX normal + AO for ground heightmap."""
    h, w = n_dx.shape[:2]
    nx = n_dx[..., 0] * 2.0 - 1.0
    ny_down = -(n_dx[..., 1] * 2.0 - 1.0)  # DX -Y -> height-gradient +Y down
    nz = np.maximum(n_dx[..., 2] * 2.0 - 1.0, 0.2)
    gx, gy = -nx / nz, -ny_down / nz
    kx = np.fft.rfftfreq(w) * (2.0 * np.pi)
    ky = np.fft.fftfreq(h) * (2.0 * np.pi)
    kx2d, ky2d = np.meshgrid(kx, ky)
    denom = np.where((kx2d * kx2d + ky2d * ky2d) > 0, kx2d * kx2d + ky2d * ky2d, 1.0)
    z_f = -(1j * kx2d * np.fft.rfft2(gx) + 1j * ky2d * np.fft.rfft2(gy)) / denom
    z_f[0, 0] = 0.0
    z = np.fft.irfft2(z_f, s=(h, w))
    lo, hi = np.percentile(z, [1.5, 98.5])
    comb = 0.65 * np.clip((z - lo) / max(hi - lo, 1e-5), 0.0, 1.0) + 0.35 * ao
    lo2, hi2 = np.percentile(comb, [1.0, 99.0])
    return np.clip((comb - lo2) / max(hi2 - lo2, 1e-5) * 0.92 + 0.04, 0.0, 1.0).astype(np.float32)


def ensure_rgb(arr):
    if arr.shape[2] >= 3:
        return arr[..., :3]
    return np.repeat(arr[..., :1], 3, axis=-1)


def prepare_rock_or_bark_slot(texs, out_dir, name_key, max_dim=1024):
    """Pack B, N (DX), ORM PNGs for any cliff, bank, root, log, vine or bark slot."""
    out_b = out_dir / f"T_{name_key}_B.png"
    out_n = out_dir / f"T_{name_key}_N.png"
    out_o = out_dir / f"T_{name_key}_ORM.png"
    if not FORCE and out_b.exists() and out_n.exists() and out_o.exists():
        return {"B": str(out_b), "N": str(out_n), "ORM": str(out_o)}

    bc_info = texs.get("Albedo")
    nm_info = texs.get("Normal")
    dr_info = texs.get("DR") or texs.get("ARD")
    mask_info = texs.get("Mask")

    if not bc_info or not bc_info.get("file"):
        return None
    bc = downsample_box(ensure_rgb(read_tga(bc_info["file"])), max_dim, "color")
    write_png(out_b, to_u8(bc), has_alpha=False)

    if nm_info and nm_info.get("file"):
        nm = downsample_box(ensure_rgb(read_tga(nm_info["file"])), max_dim, "normal")
    else:
        nm = np.zeros_like(bc)
        nm[..., 0], nm[..., 1], nm[..., 2] = 0.5, 0.5, 1.0
    write_png(out_n, to_u8(nm), has_alpha=False)

    orm = np.zeros_like(bc)
    if dr_info and dr_info.get("file"):
        dr = downsample_box(read_tga(dr_info["file"]), max_dim, "color")
        tname = dr_info["name"]
        if "AoRDp" in tname or "AoRT" in tname:
            orm[..., 0] = dr[..., 0]  # AO
            orm[..., 1] = dr[..., 1]  # Roughness
        else:
            # DpR / DpRF: R=Displacement, G=Roughness
            orm[..., 0] = np.clip(0.72 + 0.28 * dr[..., 0], 0.0, 1.0)
            orm[..., 1] = dr[..., 1]
    elif mask_info and mask_info.get("file"):
        mk = downsample_box(read_tga(mask_info["file"]), max_dim, "color")
        orm[..., 0] = mk[..., 0]
        orm[..., 1] = mk[..., 1]
    else:
        orm[..., 0] = 1.0
        orm[..., 1] = 0.85
    write_png(out_o, to_u8(orm), has_alpha=False)
    print(f"PACKED_SURF {name_key} -> {max_dim}px", flush=True)
    return {"B": str(out_b), "N": str(out_n), "ORM": str(out_o)}


def prepare_foliage_slot(texs, out_dir, name_key, is_opaque_3d, max_dim=1024):
    """Pack BO (BaseColor + Alpha Mask), N (DX), ORT PNGs matching M_FabFoliage."""
    out_bo = out_dir / f"T_{name_key}_BO.png"
    out_n  = out_dir / f"T_{name_key}_N.png"
    out_or = out_dir / f"T_{name_key}_ORT.png"
    if not FORCE and out_bo.exists() and out_n.exists() and out_or.exists():
        return {"BO": str(out_bo), "N": str(out_n), "ORT": str(out_or)}

    bc_info = texs.get("Albedo")
    nm_info = texs.get("Normal")
    mk_info = texs.get("Mask")
    art_info = texs.get("ART")

    bc = downsample_box(ensure_rgb(read_tga(bc_info["file"])), max_dim, "color")
    bo = np.ones((bc.shape[0], bc.shape[1], 4), dtype=np.float32)
    bo[..., :3] = bc

    ort = np.zeros_like(bc)
    if not is_opaque_3d and mk_info and mk_info.get("file"):
        mk = downsample_box(read_tga(mk_info["file"]), max_dim, "color")
        bo[..., 3] = mk[..., 0]  # R channel holds opacity mask for leaf cards
        ort[..., 0] = 0.85
        ort[..., 1] = mk[..., 1]
        ort[..., 2] = mk[..., 2]
    else:
        bo[..., 3] = 1.0  # Full 3D leaf geometry (ArecaPalm / Taro / SilverLadyFern)
        if art_info and art_info.get("file"):
            art = downsample_box(read_tga(art_info["file"]), max_dim, "color")
            ort[..., 0] = np.clip(0.55 + 0.45 * art[..., 0], 0.0, 1.0)
            ort[..., 1] = art[..., 1]
            ort[..., 2] = art[..., 2]
        else:
            ort[..., 0], ort[..., 1], ort[..., 2] = 0.85, 0.55, 0.35

    nm = downsample_box(ensure_rgb(read_tga(nm_info["file"])), max_dim, "normal")
    write_png(out_bo, to_u8(bo), has_alpha=True)
    write_png(out_n, to_u8(nm), has_alpha=False)
    write_png(out_or, to_u8(ort), has_alpha=False)
    print(f"PACKED_FOL {name_key} -> {max_dim}px opaque3d={is_opaque_3d}", flush=True)
    return {"BO": str(out_bo), "N": str(out_n), "ORT": str(out_or)}


def prepare_ground_surfaces(extra_textures):
    """Pack JungleGround and MossyRockyGround into M_NagaraGroundV2 DH + NRA + Surface B/N/ORM."""
    groups = {}
    for e in extra_textures:
        if e["category"] == "Surfaces" and e["info"] and e["info"]["file"]:
            groups.setdefault(e["group"], {})[e["info"]["name"]] = e["info"]["file"]

    out = {}
    for gname, fmap in groups.items():
        gdir = PREP_ROOT / "Textures" / "Ground" / gname
        sdir = PREP_ROOT / "Textures" / "Surface" / gname
        dh_p = gdir / f"T_ED_{gname}_DH.png"
        nra_p = gdir / f"T_ED_{gname}_NRA.png"
        b_p, n_p, o_p = sdir / f"T_ED_{gname}_B.png", sdir / f"T_ED_{gname}_N.png", sdir / f"T_ED_{gname}_ORM.png"
        if not FORCE and dh_p.exists() and nra_p.exists() and o_p.exists():
            out[gname] = {"DH": str(dh_p), "NRA": str(nra_p), "B": str(b_p), "N": str(n_p), "ORM": str(o_p)}
            continue
        bc_f = next(v for k, v in fmap.items() if k.endswith("_BC"))
        nm_f = next(v for k, v in fmap.items() if k.endswith("_N"))
        ao_f = next(v for k, v in fmap.items() if "AoRDp" in k)

        bc = downsample_box(ensure_rgb(read_tga(bc_f)), 1024, "color")
        nm = downsample_box(ensure_rgb(read_tga(nm_f)), 1024, "normal")
        ao = downsample_box(read_tga(ao_f), 1024, "color")
        ht = poisson_height(nm, ao[..., 0])

        dh = np.empty((bc.shape[0], bc.shape[1], 4), dtype=np.float32)
        dh[..., :3] = bc
        dh[..., 3] = ht
        nra = np.empty_like(dh)
        nra[..., 0] = nm[..., 0]
        nra[..., 1] = nm[..., 1]
        nra[..., 2] = ao[..., 1]  # Roughness
        nra[..., 3] = ao[..., 0]  # AO
        orm = np.zeros_like(bc)
        orm[..., 0] = ao[..., 0]
        orm[..., 1] = ao[..., 1]

        write_png(dh_p, to_u8(dh), has_alpha=True)
        write_png(nra_p, to_u8(nra), has_alpha=True)
        write_png(b_p, to_u8(bc), has_alpha=False)
        write_png(n_p, to_u8(nm), has_alpha=False)
        write_png(o_p, to_u8(orm), has_alpha=False)
        out[gname] = {"DH": str(dh_p), "NRA": str(nra_p), "B": str(b_p), "N": str(n_p), "ORM": str(o_p)}
        print(f"PACKED_GND {gname} -> 1024px DH/NRA", flush=True)
    return out


def prepare_fx_textures(extra_textures):
    """Prepare T_ED_RippleNormals (1024px) and T_ED_MistCard (512px RGBA)."""
    fx_dir = PREP_ROOT / "Textures" / "FX"
    out = {}
    for e in extra_textures:
        if e["category"] != "FX" or not e["info"] or not e["info"]["file"]:
            continue
        nm = e["info"]["name"]
        src = e["info"]["file"]
        if nm == "T_RippleNormals":
            dst = fx_dir / "T_ED_RippleNormals.png"
            if FORCE or not dst.exists():
                arr = downsample_box(ensure_rgb(read_tga(src)), 1024, "normal")
                write_png(dst, to_u8(arr), has_alpha=False)
                print("PACKED_FX T_ED_RippleNormals 1024px", flush=True)
            out["RippleNormals"] = str(dst)
        elif nm == "T_fogcard_b":
            dst = fx_dir / "T_ED_MistCard.png"
            if FORCE or not dst.exists():
                arr = downsample_box(read_tga(src), 512, "color")
                if arr.shape[2] == 3:
                    rgba = np.ones((arr.shape[0], arr.shape[1], 4), dtype=np.float32)
                    rgba[..., :3] = arr
                    rgba[..., 3] = np.clip(arr.mean(axis=-1), 0.0, 1.0)
                    arr = rgba
                write_png(dst, to_u8(arr), has_alpha=True)
                print("PACKED_FX T_ED_MistCard 512px", flush=True)
            out["MistCard"] = str(dst)
    return out


def process_mesh_fbx(src_fbx, dst_fbx, category, alias):
    """Center/ground pivot (top-pivot for hanging vines) and cap heavy polygon counts cleanly."""
    if not FORCE and dst_fbx.exists():
        return
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(src_fbx))
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not meshes:
        raise RuntimeError(f"No mesh in {src_fbx}")

    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    wmat = obj.matrix_world.copy()
    obj.parent = None
    obj.matrix_world = wmat
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    tris_before = sum(max(1, len(p.vertices) - 2) for p in obj.data.polygons)
    cap = TRI_CAPS.get(category, 10000)
    if category not in ("Trees", "Plants") and tris_before > cap:
        mod = obj.modifiers.new("Decimate", "DECIMATE")
        mod.decimate_type = "COLLAPSE"
        mod.ratio = max(0.05, cap / float(tris_before))
        mod.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=mod.name)
    elif category in ("Trees", "Plants") and tris_before > cap:
        mod = obj.modifiers.new("Decimate", "DECIMATE")
        mod.decimate_type = "COLLAPSE"
        mod.ratio = max(0.25, cap / float(tris_before))
        mod.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=mod.name)

    verts = obj.data.vertices
    if len(verts) > 0:
        xs = [v.co.x for v in verts]
        ys = [v.co.y for v in verts]
        zs = [v.co.z for v in verts]
        cx = 0.5 * (min(xs) + max(xs))
        cy = 0.5 * (min(ys) + max(ys))
        # Preserve top-pivot for hanging vines; base Z=0 for cliffs, trees, embankments, logs, and plants.
        z_ref = max(zs) if alias in TOP_PIVOT_ALIASES else min(zs)
        for v in verts:
            v.co.x -= cx
            v.co.y -= cy
            v.co.z -= z_ref
        obj.data.update()

    dst_fbx.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(dst_fbx),
        use_selection=True,
        object_types={"MESH"},
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        apply_scale_options="FBX_SCALE_UNITS",
        add_leaf_bones=False,
        bake_anim=False,
    )
    tris_after = sum(max(0, len(p.vertices) - 2) for p in obj.data.polygons)
    print(f"PACKED_MESH {alias:26s} tris={tris_before}->{tris_after} topPivot={alias in TOP_PIVOT_ALIASES}", flush=True)


def main():
    manifest = json.loads((RAW_ROOT / "manifest.json").read_text(encoding="utf-8"))
    PREP_ROOT.mkdir(parents=True, exist_ok=True)

    out_manifest = {
        "meshes": [],
        "grounds": prepare_ground_surfaces(manifest["extra_textures"]),
        "fx": prepare_fx_textures(manifest["extra_textures"]),
    }

    mat_cache = {}
    for m in manifest["meshes"]:
        cat = m["category"]
        alias = m["alias"]
        dst_fbx = PREP_ROOT / "Meshes" / cat / f"{alias}.fbx"
        process_mesh_fbx(m["fbx"], dst_fbx, cat, alias)

        slot_specs = []
        for s in m["slots"]:
            mi_key = s["mi"]
            if mi_key not in mat_cache:
                is_foliage_leaf = (
                    "TwoSided" in mi_key or "Decoration" in mi_key or "ArecaPalm" in mi_key
                    or "Taro" in mi_key or "SilverLadyFern" in mi_key or "Elderberry" in mi_key
                    or "YellowArchangel" in mi_key or "RedLachenalia" in mi_key
                    or "KikuyuGrass" in mi_key or "MI_Fern" in mi_key
                )
                is_opaque_3d = (
                    "ArecaPalm" in mi_key or "Taro" in mi_key or "SilverLadyFern" in mi_key
                    or "Elderberry" in mi_key or "YellowArchangel" in mi_key
                    or "RedLachenalia" in mi_key or "KikuyuGrass" in mi_key or "MI_Fern" in mi_key
                )
                t_dir = PREP_ROOT / "Textures" / ("Foliage" if is_foliage_leaf else "Surface") / mi_key
                if is_foliage_leaf:
                    tex_out = prepare_foliage_slot(s["textures"], t_dir, mi_key, is_opaque_3d, max_dim=1024)
                    mat_cache[mi_key] = {"kind": "foliage", "mi": f"MI_ED_{mi_key}", "textures": tex_out}
                else:
                    tex_out = prepare_rock_or_bark_slot(s["textures"], t_dir, mi_key, max_dim=1024 if cat in ("Cliffs", "Banks", "Logs", "Trees") else 512)
                    mat_cache[mi_key] = {"kind": "surface", "mi": f"MI_ED_{mi_key}", "textures": tex_out, "cat": cat}
            slot_specs.append({"index": s["index"], "slot": s["slot"], "mat": mat_cache[mi_key]})

        out_manifest["meshes"].append({
            "category": cat,
            "alias": alias,
            "fbx": str(dst_fbx),
            "slots": slot_specs,
        })

    ed_man = PREP_ROOT / "ed_manifest.json"
    ed_man.write_text(json.dumps(out_manifest, indent=2), encoding="utf-8")
    print(f"ED_PREP_DONE meshes={len(out_manifest['meshes'])} manifest={ed_man}", flush=True)


if __name__ == "__main__":
    main()
