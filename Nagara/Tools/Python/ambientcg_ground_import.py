"""NAGARA texture pass round 6 - pack and import the ambientCG (CC0) 2K ground sets into the ground master's DH / NRA format.
Same packing as part2_ground_import.py (DH = colour RGB + height A; NRA = normal X, normal Y, roughness, AO), but ambientCG ships the
roughness and ambient occlusion as separate grey files, so three inputs go into NRA instead of the Poly Haven ARM file.

Source (read only, nothing in it is run): D:/AI/Game/Downloads/ambientCG/<Id>/<Id>_2K-JPG_{Color,Displacement,NormalDX,Roughness,AmbientOcclusion}.jpg
Packed (written next to, not inside, the downloads): D:/AI/Game/Downloads/ambientCG_packed/<name>/<name>_{DH,NRA}.png
Result: /Game/World/Fab/Textures/Ground/<name>/T_<name>_{DH,NRA}   (the folder the ground master and ground_w1_tune.py load from)
2K is the source size and the cap (NAGARA_GROUND_MAX, default 2048). NormalDX is the Unreal convention (green down).

  ac_forest_floor  Ground038  forest floor with leaves and sticks   (World 1 layer B)
  ac_moss          Ground037  moss                                    (stone master moss)
  ac_packed_earth  Ground081  packed earth with stones
  ac_gravel        Gravel015  grey gravel                             (World 1 layer E: trails, camps, the city's street)
Not imported: ScatteredLeaves009 (a leaf breakup in layer B would need another sample pair in the master), Rock064.

Run headless:  Tools/run_game.ps1 -Script ambientcg_ground_import.py     (NAGARA_GROUND_REIMPORT=1 redoes packing and import)
"""
import os
import subprocess
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

SRC = "D:/AI/Game/Downloads/ambientCG"
PACKED = "D:/AI/Game/Downloads/ambientCG_packed"
DEST = "/Game/World/Fab/Textures/Ground"
MAX_SIZE = int(os.environ.get("NAGARA_GROUND_MAX", "2048"))
REIMPORT = os.environ.get("NAGARA_GROUND_REIMPORT") == "1"
SETS = {"ac_forest_floor": "Ground038", "ac_moss": "Ground037", "ac_packed_earth": "Ground081", "ac_gravel": "Gravel015"}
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


def pack(name, ac_id):
    folder = f"{PACKED}/{name}"
    os.makedirs(folder, exist_ok=True)
    src = f"{SRC}/{ac_id}/{ac_id}_2K-JPG_"
    dh, nra = f"{folder}/{name}_DH.png", f"{folder}/{name}_NRA.png"
    for k in ("Color", "Displacement", "NormalDX", "Roughness", "AmbientOcclusion"):
        if not os.path.exists(f"{src}{k}.jpg"):
            raise RuntimeError(f"missing source texture {src}{k}.jpg")
    if REIMPORT or not os.path.exists(dh):
        ffmpeg([f"{src}Color.jpg", f"{src}Displacement.jpg"],
               "[0:v]setsar=1,format=gbrp[c];[1:v]setsar=1,format=gray[h];[c][h]alphamerge,format=rgba", dh)
    if REIMPORT or not os.path.exists(nra):
        # planes of gbrap are G, B, R, A: normal Y, roughness, normal X, ambient occlusion
        ffmpeg([f"{src}NormalDX.jpg", f"{src}Roughness.jpg", f"{src}AmbientOcclusion.jpg"],
               "[0:v]setsar=1,format=gbrp,extractplanes=r+g[nr][ng];[1:v]setsar=1,format=gray[ro];[2:v]setsar=1,format=gray[ao];"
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


def settle(tex, compression, srgb):
    tex.set_editor_property("compression_settings", compression)
    tex.set_editor_property("srgb", srgb)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    tex.set_editor_property("never_stream", False)
    tex.set_editor_property("max_texture_size", MAX_SIZE)
    assets.save_loaded_asset(tex, False)


BAKED = {"ac_damp_floor": "ambientcg_damp_floor_bake.py"}   # round 7: composed by that plain-Python script, already in DH / NRA format
for name, ac_id in list(SETS.items()) + [(b, None) for b in BAKED]:
    if ac_id is None:
        dh_file, nra_file = f"{PACKED}/{name}/{name}_DH.png", f"{PACKED}/{name}/{name}_NRA.png"
        if not os.path.exists(dh_file):
            raise RuntimeError(f"run Tools/Python/{BAKED[name]} first")
    else:
        dh_file, nra_file = pack(name, ac_id)
    folder = f"{DEST}/{name}"
    dh = import_file(dh_file, folder, f"T_{name}_DH")
    settle(dh, TC.TC_DEFAULT, True)
    nra = import_file(nra_file, folder, f"T_{name}_NRA")
    settle(nra, TC.TC_BC7, False)
    log(f"ambientCG {ac_id} -> {name}: DH {dh.blueprint_get_size_x()}, NRA {nra.blueprint_get_size_x()}, cap {MAX_SIZE}")
log("DONE")
