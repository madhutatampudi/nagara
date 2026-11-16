"""NAGARA map pieces part 2, task 1 - pack and import the Poly Haven (CC0) ground sets for the ground material v2.
Design: Docs/Design/2026-11-15-ground-master-material.md, section 2.

Source: D:/AI/Game/Downloads/PolyHaven/<id>/<id>_{diff,nor_dx,arm,disp}_4k.*
Packed (ffmpeg, already installed): Downloads/PolyHaven/_packed/<id>/<id>_{DH,NRA}.png
Result: /Game/World/Textures/Ground/<id>/T_<id>_{DH,NRA}, two textures per set instead of four:
  DH   colour in RGB (sRGB), height in alpha
  NRA  normal X, normal Y (DirectX), roughness, ambient occlusion; linear, BC7; normal Z is rebuilt in the shader
and /Game/World/Textures/Ground/T_GroundMacro: 256 x 256 tiling noise, four independent channels, for large-scale
variation (R and G slow, B medium, A fine).

The 4K source is kept in the asset; the laptop draws at most 2K through each texture's own MaxTextureSize
(NAGARA_GROUND_MAX, default 2048). A better PC raises the cap by re-running this script with another value.
Safe to re-run: packed files and assets that exist are kept (NAGARA_GROUND_REIMPORT=1 redoes both).

Run headless:
  run_game.ps1 -Script part2_ground_import.py
"""
import os
import random
import struct
import subprocess
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

SRC = "D:/AI/Game/Downloads/PolyHaven"
PACKED = SRC + "/_packed"
DEST = "/Game/World/Textures/Ground"
MAX_SIZE = int(os.environ.get("NAGARA_GROUND_MAX", "2048"))
REIMPORT = os.environ.get("NAGARA_GROUND_REIMPORT") == "1"

SETS = [
    # Highland
    "dry_ground_01", "sparse_grass", "rock_face_03", "rocky_trail", "brown_mud_02",
    # Wetlands
    "mud_forest", "muddy_tracks", "mossy_rock",
    # Riverlands
    "leafy_grass", "grass_path_2", "river_small_rocks", "coast_sand_01",
    # Deepwood
    "forest_floor", "brown_mud_leaves_01", "rock_wall_08", "forrest_ground_01", "roots",
]
TC = unreal.TextureCompressionSettings


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def ffmpeg(inputs, graph, out):
    cmd = ["ffmpeg", "-v", "error", "-y"]
    for i in inputs:
        cmd += ["-i", i]
    cmd += ["-filter_complex", graph, "-frames:v", "1", out]
    done = subprocess.run(cmd, capture_output=True, text=True)
    if done.returncode != 0 or not os.path.exists(out):
        raise RuntimeError(f"ffmpeg failed for {out}: {done.stderr[-400:]}")


def pack(set_name):
    """Writes <id>_DH.png and <id>_NRA.png; returns their paths."""
    folder = f"{PACKED}/{set_name}"
    os.makedirs(folder, exist_ok=True)
    src = f"{SRC}/{set_name}/{set_name}"
    dh, nra = f"{folder}/{set_name}_DH.png", f"{folder}/{set_name}_NRA.png"
    for f in (f"{src}_diff_4k.jpg", f"{src}_disp_4k.png", f"{src}_nor_dx_4k.png", f"{src}_arm_4k.png"):
        if not os.path.exists(f):
            raise RuntimeError("missing source texture " + f)
    if REIMPORT or not os.path.exists(dh):
        ffmpeg([f"{src}_diff_4k.jpg", f"{src}_disp_4k.png"],
               "[0:v]setsar=1,format=gbrp[c];[1:v]setsar=1,format=gray[h];[c][h]alphamerge,format=rgba", dh)
    if REIMPORT or not os.path.exists(nra):
        # planes of gbrap are G, B, R, A: normal Y, roughness, normal X, ambient occlusion
        ffmpeg([f"{src}_nor_dx_4k.png", f"{src}_arm_4k.png"],
               "[0:v]setsar=1,format=gbrp,extractplanes=r+g[nr][ng];[1:v]setsar=1,format=gbrp,extractplanes=r+g[ao][ro];"
               "[ng][ro][nr][ao]mergeplanes=0x00102030:gbrap,format=rgba", nra)
    return dh, nra


def import_file(src, folder, name):
    path = f"{folder}/{name}"
    if REIMPORT or not assets.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", src)
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not tex:
        raise RuntimeError("import failed for " + path)
    return tex


def settle(tex, compression, srgb, cap):
    tex.set_editor_property("compression_settings", compression)
    tex.set_editor_property("srgb", srgb)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    tex.set_editor_property("never_stream", False)
    if cap:
        tex.set_editor_property("max_texture_size", cap)
    assets.save_loaded_asset(tex, False)


# ------------------------------------------------------------------ the macro variation texture

def tiling_noise(size, period, octaves, seed):
    """Value noise that repeats over the texture: `period` lattice cells across, each octave doubling it."""
    rng = random.Random(seed)
    out = [0.0] * (size * size)
    amp = 1.0
    for _ in range(octaves):
        lattice = [rng.random() for _ in range(period * period)]
        cell = size / period
        for y in range(size):
            fy = y / cell
            y0 = int(fy) % period
            y1 = (y0 + 1) % period
            ty = fy - int(fy)
            ty = ty * ty * (3 - 2 * ty)
            for x in range(size):
                fx = x / cell
                x0 = int(fx) % period
                x1 = (x0 + 1) % period
                tx = fx - int(fx)
                tx = tx * tx * (3 - 2 * tx)
                a = lattice[y0 * period + x0] * (1 - tx) + lattice[y0 * period + x1] * tx
                b = lattice[y1 * period + x0] * (1 - tx) + lattice[y1 * period + x1] * tx
                out[y * size + x] += (a * (1 - ty) + b * ty) * amp
        amp *= 0.5
        period *= 2
    lo, hi = min(out), max(out)
    return [int(round(255 * (v - lo) / (hi - lo))) for v in out]  # stretched to the full range


def write_macro(path, size=256):
    r = tiling_noise(size, 4, 3, 11)    # blobs that place Ground B
    g = tiling_noise(size, 4, 3, 23)    # hue variation
    b = tiling_noise(size, 8, 3, 37)    # brightness
    a = tiling_noise(size, 32, 2, 51)   # fine jitter
    with open(path, "wb") as f:
        # uncompressed true colour, 32 bits, top-left origin
        f.write(struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, size, size, 32, 0x28))
        px = bytearray()
        for i in range(size * size):
            px += bytes((b[i], g[i], r[i], a[i]))  # TGA stores BGRA
        f.write(px)


# ------------------------------------------------------------------ run

count = 0
bad = []
for set_name in SETS:
    dh_file, nra_file = pack(set_name)
    folder = f"{DEST}/{set_name}"
    dh = import_file(dh_file, folder, f"T_{set_name}_DH")
    settle(dh, TC.TC_DEFAULT, True, MAX_SIZE)
    nra = import_file(nra_file, folder, f"T_{set_name}_NRA")
    settle(nra, TC.TC_BC7, False, MAX_SIZE)
    for tex in (dh, nra):
        count += 1
        if tex.get_editor_property("max_texture_size") != MAX_SIZE:
            bad.append(tex.get_name())
    log(f"ground set {set_name}: DH {dh.blueprint_get_size_x()}, NRA {nra.blueprint_get_size_x()} source, cap {MAX_SIZE}")

os.makedirs(PACKED, exist_ok=True)
macro_file = PACKED + "/T_GroundMacro.tga"
if REIMPORT or not os.path.exists(macro_file):
    write_macro(macro_file)
macro = import_file(macro_file, DEST, "T_GroundMacro")
settle(macro, TC.TC_BC7, False, 0)
log(f"macro texture: {macro.blueprint_get_size_x()} x {macro.blueprint_get_size_y()}")

# The size actually drawn is not known in a headless run (it reports the source size), so only the stored cap is
# checked here; the drawn size is read in the running game (listtextures).
log(f"ground textures ready: {count} of {len(SETS) * 2} plus the macro, cap {MAX_SIZE} stored on {count - len(bad)}"
    + (f"; CAP NOT STORED: {bad}" if bad else ""))
log("DONE")
