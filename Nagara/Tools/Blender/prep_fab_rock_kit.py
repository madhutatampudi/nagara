"""NAGARA rock-formation kit: stage the 2026-11-27 Fab downloads (cliffs, roots, rock pack, ground rock group).

Reads D:/AI/Game/Downloads/Fab/3D/ and writes D:/AI/Game/Downloads/Fab/_prepared/Kit/:
  Models/<Name>.fbx           centred in XY, lowest point at Z=0, one material slot, metres -> UE centimetres
  Textures/<set>/T_<set>_B.png    base colour
  Textures/<set>/T_<set>_N.png    DirectX normal (green flipped from OpenGL where the source is OpenGL)
  Textures/<set>/T_<set>_ORM.png  R=AO, G=roughness, B=metallic

Texture sizes: 2K for the two big cliffs (seen close and large), 1K for everything else, to hold video memory
(OpenChecks C61). Probe first with probe_fab_rock_kit.py; its results are in GAME_NOTES (2026-11-27 rock kit).
Licence: Forest ground rock group is CC-BY (Treehouseassets): credit it in the game's credits.

Run headless:
  D:/AI/Blender/blender.exe --background --factory-startup --python D:/AI/Game/Nagara/Tools/Blender/prep_fab_rock_kit.py
"""
import os
import pathlib
import struct
import tempfile
import zipfile
import zlib

import bpy
import numpy as np

FAB3D = pathlib.Path(r"D:\AI\Game\Downloads\Fab\3D")
OUT = pathlib.Path(r"D:\AI\Game\Downloads\Fab\_prepared\Kit")
FORCE = os.environ.get("NAGARA_PREP_FORCE") == "1"

# Megascans "High" FBX packs: (zip, mesh name, texture set, texture size, OpenGL normal)
MEGASCANS = [
    ("sharp_cliff_rcygn_high.zip", "SM_Kit_Cliff_Sharp", "cliff_sharp", 2048),
    ("massive_nordic_coastal_cliff_veqnci0db_high.zip", "SM_Kit_Cliff_Nordic", "cliff_nordic", 2048),
    ("ancient_temple_jungle_roots_tjztef0fa_high.zip", "SM_Kit_Roots_Temple", "roots_temple", 1024),
    ("mossy_forest_roots_wgxjfhr_high.zip", "SM_Kit_Roots_Mossy", "roots_mossy", 1024),
]
ROCK_PACK_ZIP = "rock_pack_vol_01_g5n1k9t4l7.zip"
ROCK_PACK_TEX_ZIP = "rock_pack_vol_01_textures.zip"
# the pack's FBX comes in at 10-57 cm (a unit mix-up); x8 makes 0.8-4.6 m stones and boulders
ROCK_PACK_SCALE = 8.0
GROUND_GROUP_GLB = "forest_ground_rock_group_treehouseassets_CCBY.glb"


def log(msg):
    print("NAGARA_KIT_PREP:", msg, flush=True)


def write_png(path, arr_uint8):
    path.parent.mkdir(parents=True, exist_ok=True)
    arr = np.ascontiguousarray(arr_uint8[..., :3], dtype=np.uint8)
    h, w, _ = arr.shape
    left = np.zeros_like(arr)
    left[:, 1:, :] = arr[:, :-1, :]
    sub = ((arr.astype(np.int16) - left.astype(np.int16)) & 0xFF).astype(np.uint8)
    rows = np.empty((h, 1 + w * 3), dtype=np.uint8)
    rows[:, 0] = 1
    rows[:, 1:] = sub.reshape(h, -1)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(rows.tobytes(), 4)))
        f.write(chunk(b"IEND", b""))


def image_array(img):
    w, h = img.size[0], img.size[1]
    buf = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(buf)
    return np.ascontiguousarray(buf.reshape((h, w, 4))[::-1])


def load_file(path):
    img = bpy.data.images.load(str(path), check_existing=False)
    img.colorspace_settings.name = "Non-Color"  # raw values; the importer marks base colour as sRGB
    arr = image_array(img)
    bpy.data.images.remove(img)
    return arr


def down(arr, size, normal=False):
    h = arr.shape[0]
    if h <= size:
        return arr
    f = h // size
    out = arr[: size * f, : size * f].reshape(size, f, size, f, 4).mean(axis=(1, 3))
    if normal:
        v = out[..., :3] * 2.0 - 1.0
        v /= np.sqrt(np.maximum((v * v).sum(-1, keepdims=True), 1e-8))
        out[..., :3] = v * 0.5 + 0.5
    return out


def u8(a):
    return np.clip(np.rint(a * 255.0), 0, 255).astype(np.uint8)


def write_set(name, base, normal, rough, ao=None, metal=None, size=1024, opengl=True):
    d = OUT / "Textures" / name
    base = down(base, size)
    normal = down(normal, size, normal=True)
    if opengl:
        normal = normal.copy()
        normal[..., 1] = 1.0 - normal[..., 1]
    orm = np.ones_like(base)
    orm[..., 0] = down(ao, size)[..., 0] if ao is not None else 1.0
    orm[..., 1] = down(rough, size)[..., 0]
    orm[..., 2] = down(metal, size)[..., 0] if metal is not None else 0.0
    write_png(d / f"T_{name}_B.png", u8(base))
    write_png(d / f"T_{name}_N.png", u8(normal))
    write_png(d / f"T_{name}_ORM.png", u8(orm))
    log(f"textures {name}: {size}px B/N/ORM (normal {'flipped from OpenGL' if opengl else 'kept DirectX'})")


def export_mesh(obj, name, scale=1.0, slot="Kit"):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    wm = obj.matrix_world.copy()
    obj.parent = None
    obj.matrix_world = wm
    obj.scale = obj.scale * scale
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    vs = obj.data.vertices
    co = np.empty(len(vs) * 3, dtype=np.float32)
    vs.foreach_get("co", co)
    co = co.reshape(-1, 3)
    lo, hi = co.min(0), co.max(0)
    co[:, 0] -= 0.5 * (lo[0] + hi[0])
    co[:, 1] -= 0.5 * (lo[1] + hi[1])
    co[:, 2] -= lo[2]
    vs.foreach_set("co", co.ravel())
    obj.data.update()
    obj.data.materials.clear()
    obj.data.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot))
    obj.name = obj.data.name = name
    path = OUT / "Models" / f"{name}.fbx"
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, apply_scale_options="FBX_SCALE_UNITS",
                             mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False)
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    dims = hi - lo
    log(f"mesh {name}: {tris} tris, {dims[0]:.2f} x {dims[1]:.2f} x {dims[2]:.2f} m")


def done(name):
    return not FORCE and (OUT / "Models" / f"{name}.fbx").exists()


def megascans():
    for zname, mesh, tset, size in MEGASCANS:
        if done(mesh):
            log(f"cached {mesh}")
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        with tempfile.TemporaryDirectory() as td, zipfile.ZipFile(FAB3D / zname) as z:
            files = {}
            for n in z.namelist():
                z.extract(n, td)
                for key in ("BaseColor", "Normal", "Roughness", "AO"):
                    if n.endswith(f"_4K_{key}.jpg"):
                        files[key] = pathlib.Path(td) / n
                if n.lower().endswith(".fbx"):
                    files["fbx"] = pathlib.Path(td) / n
            bpy.ops.import_scene.fbx(filepath=str(files["fbx"]))
            obj = next(o for o in bpy.data.objects if o.type == "MESH")
            export_mesh(obj, mesh)
            write_set(tset, load_file(files["BaseColor"]), load_file(files["Normal"]), load_file(files["Roughness"]),
                      ao=load_file(files["AO"]), size=size, opengl=True)


def rock_pack():
    if all(done(f"SM_Kit_Rock_{i:02d}") for i in range(1, 13)):
        log("cached rock pack")
        return
    with tempfile.TemporaryDirectory() as td:
        with zipfile.ZipFile(FAB3D / ROCK_PACK_TEX_ZIP) as z:
            z.extractall(td)
        tex = pathlib.Path(td) / "Texture"
        for s in range(1, 5):
            p = lambda k: tex / f"T_RP_Vol_01_{s:02d}_{k}.jpg"
            write_set(f"rockpack_{s:02d}", load_file(p("BaseColor")), load_file(p("Normal")), load_file(p("Roughness")),
                      metal=load_file(p("Metallic")), size=1024, opengl=False)
        with zipfile.ZipFile(FAB3D / ROCK_PACK_ZIP) as z:
            for i in range(1, 13):
                n = f"SM_RP_Vol_01_{i:02d}.fbx"
                z.extract(n, td)
                bpy.ops.wm.read_factory_settings(use_empty=True)
                bpy.ops.import_scene.fbx(filepath=str(pathlib.Path(td) / n))
                obj = next(o for o in bpy.data.objects if o.type == "MESH")
                # the material name says which of the four texture sets the rock uses (T_RP_Vol_01_0N[.00x])
                mat = obj.data.materials[0].name if obj.data.materials else "T_RP_Vol_01_01"
                tset = int(mat.split(".")[0][-2:])
                export_mesh(obj, f"SM_Kit_Rock_{i:02d}", scale=ROCK_PACK_SCALE, slot=f"rockpack_{tset:02d}")


def ground_group():
    if done("SM_Kit_GroundRocks"):
        log("cached ground rock group")
        return
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(FAB3D / GROUND_GROUP_GLB))
    obj = next(o for o in bpy.data.objects if o.type == "MESH")
    mat = obj.data.materials[0]
    bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")

    def source_image(socket_name):
        sock = bsdf.inputs[socket_name]
        stack = [l.from_node for l in sock.links]
        while stack:
            node = stack.pop()
            if node.type == "TEX_IMAGE":
                return node.image
            for inp in node.inputs:
                stack.extend(l.from_node for l in inp.links)
        return None

    base_img, n_img, mr_img = source_image("Base Color"), source_image("Normal"), source_image("Roughness")
    for im in (n_img, mr_img):
        if im:
            im.colorspace_settings.name = "Non-Color"
    base = image_array(base_img)
    normal = image_array(n_img)
    mr = image_array(mr_img)  # glTF: G = roughness, B = metallic
    rough = np.repeat(mr[..., 1:2], 4, axis=-1)
    metal = np.repeat(mr[..., 2:3], 4, axis=-1)
    log(f"ground group images: base={base_img.name if base_img else None} normal={n_img.name if n_img else None} mr={mr_img.name if mr_img else None}")
    write_set("ground_rocks", base, normal, rough, metal=metal, size=1024, opengl=True)
    export_mesh(obj, "SM_Kit_GroundRocks")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    megascans()
    rock_pack()
    ground_group()
    log("KIT PREP DONE")


main()
