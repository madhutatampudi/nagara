"""NAGARA - one-click Cycles baker for UE 5.8: BaseColor, DirectX normal, packed ORM, and the FBX (2026-11-30).

For every selected mesh (or every mesh with --all), bakes its procedural material (build_nagara_materials.py or any
Principled-based material) into three textures, and exports the mesh:

  <Exports>/Textures/<Asset>/T_<Asset>_BC.png    base colour            sRGB
  <Exports>/Textures/<Asset>/T_<Asset>_N.png     tangent normal, -Y     Non-Color (DirectX, as Unreal wants: no flip)
  <Exports>/Textures/<Asset>/T_<Asset>_ORM.png   R=AO G=Rough B=Metal   Non-Color (untick sRGB, Masks compression in UE)
  <Exports>/Meshes/<Asset>.fbx                   scale 1.0, Face smoothing, Apply Transform
<Asset> is the object name without an SM_ prefix. <Exports> is "Exports" beside the .blend (or --out DIR).

How each map is made:
  * BaseColor and Metallic: the Principled BSDF's Base Color / Metallic input is routed through an Emission shader and
    baked as EMIT. That gives the exact albedo; Cycles' Diffuse-Color bake turns metallic gold almost black.
  * Normal: NORMAL bake, tangent space, swizzle +X / -Y / +Z (DirectX).
  * AO: Cycles AO bake (distance from World > Ambient Occlusion). Roughness: the ROUGHNESS bake.
  * AO, roughness and metallic bake into temporary float images, are packed with NumPy into the ORM and deleted.
High-poly source: if an object named "<name>_high" exists, it is baked onto <name> (selected-to-active, cage extrusion
CAGE_EXTRUSION). Pointiness edge wear and AO then come from the dense mesh.

Resolution: a custom property "nagara_bake_res" on the object wins; otherwise names with Cliff / Wall / Arch / Shrine /
Waterfall bake at 4096, everything else at 2048. --res N forces one size for all.

Run: select the meshes, Blender > Scripting > Open this file > Run Script.
Headless: blender.exe --background my.blend --python bake_and_pack_ue5.py -- [--all] [--res 2048] [--cpu] [--out DIR] [--no-fbx]
Works with Blender 4.x and 5.x. The .blend is not modified on disk; temporary nodes and images are removed afterwards.
"""
import math
import os
import sys

import bpy
import numpy as np

HIGH_RES_KEYS = ("cliff", "wall", "arch", "shrine", "waterfall")
RES_HIGH = 4096
RES_DEFAULT = 2048
SAMPLES = 64           # the AO pass
TECH_SAMPLES = 16      # every other pass (anti-aliasing only)
UV_ISLAND_MARGIN = 0.02
HIGHPOLY_SUFFIX = "_high"
CAGE_EXTRUSION = 0.05  # metres the bake rays start outside the low-poly surface (high-poly bakes only)
AO_DISTANCE = 0.4      # metres, world AO distance used by the AO bake


def log(msg):
    print("NAGARA_BAKE:", msg, flush=True)


# ------------------------------------------------------------------------------------------------ setup

def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opts = {"all": "--all" in argv, "cpu": "--cpu" in argv, "fbx": "--no-fbx" not in argv, "res": None, "out": None}
    for flag in ("--res", "--out"):
        if flag in argv and argv.index(flag) + 1 < len(argv):
            opts[flag[2:]] = argv[argv.index(flag) + 1]
    if opts["res"]:
        opts["res"] = int(opts["res"])
    return opts


def setup_cycles(scene, use_gpu):
    """Cycles, 64 samples, no denoise. GPU (OptiX, CUDA, HIP, oneAPI, Metal) when one is found, else CPU."""
    saved = (scene.render.engine, scene.cycles.samples if hasattr(scene, "cycles") else None)
    try:
        scene.render.engine = "CYCLES"
    except TypeError as e:
        raise RuntimeError(f"Cycles is not available: {e}")
    scene.cycles.samples = SAMPLES
    scene.cycles.use_denoising = False
    scene.cycles.device = "CPU"
    if use_gpu:
        try:
            prefs = bpy.context.preferences.addons["cycles"].preferences
            for kind in ("OPTIX", "CUDA", "HIP", "ONEAPI", "METAL"):
                try:
                    prefs.compute_device_type = kind
                except TypeError:
                    continue
                prefs.get_devices()
                gpus = [d for d in prefs.devices if d.type == kind]
                if gpus:
                    for d in prefs.devices:
                        d.use = d.type == kind
                    scene.cycles.device = "GPU"
                    break
        except Exception as e:  # no GPU support in this build: CPU is fine, only slower
            log(f"GPU not used ({e})")
    if scene.world is None:
        scene.world = bpy.data.worlds.new("NAGARA_BakeWorld")
    scene.world.light_settings.distance = AO_DISTANCE
    bake = scene.render.bake
    try:
        bake.margin_type = "EXTEND"
    except Exception:
        pass
    log(f"Cycles on {scene.cycles.device}, {SAMPLES} samples, denoise off")
    return saved


def select_only(objs, active):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active


def ensure_uv(obj):
    """A UV map for the bake: Smart UV Project (island margin 0.02) when the mesh has none."""
    if obj.data.uv_layers:
        return False
    select_only([obj], obj)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=UV_ISLAND_MARGIN)
    bpy.ops.object.mode_set(mode="OBJECT")
    log(f"{obj.name}: no UVs, Smart UV Project made one")
    return True


def bake_resolution(obj, forced):
    if forced:
        return forced
    if "nagara_bake_res" in obj:
        return int(obj["nagara_bake_res"])
    return RES_HIGH if any(k in obj.name.lower() for k in HIGH_RES_KEYS) else RES_DEFAULT


def asset_name(obj):
    n = obj.name
    return n[3:] if n.upper().startswith("SM_") else n


# ------------------------------------------------------------------------------------------------ material plumbing

def materials_of(obj):
    return [s.material for s in obj.material_slots if s.material and s.material.node_tree]


def principled(mat):
    return next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)


def output_node(mat):
    outs = [n for n in mat.node_tree.nodes if n.type == "OUTPUT_MATERIAL"]
    return next((n for n in outs if n.is_active_output), outs[0] if outs else None)


class EmissionOverride:
    """Routes one Principled input (Base Color or Metallic) into an Emission shader on the material output, and puts
    the material back afterwards. Materials without a Principled BSDF bake the fallback value."""

    def __init__(self, mats, input_name, fallback):
        self.mats, self.input_name, self.fallback = mats, input_name, fallback
        self.saved = []

    def __enter__(self):
        for mat in self.mats:
            nt = mat.node_tree
            out = output_node(mat)
            if out is None:
                continue
            surf = out.inputs["Surface"]
            old = surf.links[0].from_socket if surf.links else None
            temp = []
            emit = nt.nodes.new("ShaderNodeEmission")
            temp.append(emit)
            emit.inputs["Strength"].default_value = 1.0
            bsdf = principled(mat)
            src_in = bsdf.inputs.get(self.input_name) if bsdf else None
            if src_in is not None and src_in.links:
                nt.links.new(src_in.links[0].from_socket, emit.inputs["Color"])
            else:
                v = src_in.default_value if src_in is not None else self.fallback
                if isinstance(v, float):
                    v = (v, v, v, 1.0)
                emit.inputs["Color"].default_value = tuple(v)[:3] + (1.0,)
            nt.links.new(emit.outputs["Emission"], surf)
            self.saved.append((mat, out, old, temp))
        return self

    def __exit__(self, *exc):
        for mat, out, old, temp in self.saved:
            nt = mat.node_tree
            for n in temp:
                nt.nodes.remove(n)
            if old is not None:
                nt.links.new(old, out.inputs["Surface"])
        return False


def new_image(name, res, color_space, float_buffer):
    old = bpy.data.images.get(name)
    if old:
        bpy.data.images.remove(old)
    img = bpy.data.images.new(name, res, res, alpha=False, float_buffer=float_buffer)
    img.colorspace_settings.name = color_space
    return img


class BakeTargets:
    """One unconnected Image Texture node per target material, made active so Cycles bakes into it."""

    def __init__(self, mats):
        self.nodes = []
        for mat in mats:
            n = mat.node_tree.nodes.new("ShaderNodeTexImage")
            n.label = "NAGARA bake target"
            n.location = (-1200, -800)
            self.nodes.append((mat, n))

    def point_at(self, img):
        for mat, n in self.nodes:
            n.image = img
            for other in mat.node_tree.nodes:
                other.select = False
            n.select = True
            mat.node_tree.nodes.active = n

    def remove(self):
        for mat, n in self.nodes:
            mat.node_tree.nodes.remove(n)


def run_bake(kind, margin, high, **extra):
    # only AO is a noisy estimate; colour, normal, roughness and metal need samples just for anti-aliasing
    bpy.context.scene.cycles.samples = SAMPLES if kind == "AO" else min(SAMPLES, TECH_SAMPLES)
    bpy.ops.object.bake(type=kind, margin=margin, use_clear=True, target="IMAGE_TEXTURES", save_mode="INTERNAL",
                        use_selected_to_active=high is not None, cage_extrusion=CAGE_EXTRUSION if high else 0.0, **extra)


def channel(img):
    buf = np.empty(img.size[0] * img.size[1] * 4, dtype=np.float32)
    img.pixels.foreach_get(buf)
    return buf[0::4]


def save_png(img, path):
    img.filepath_raw = path
    img.file_format = "PNG"
    img.save()


# ------------------------------------------------------------------------------------------------ one asset

def bake_asset(obj, opts, out_root):
    scene = bpy.context.scene
    high = bpy.data.objects.get(obj.name + HIGHPOLY_SUFFIX)
    if high is not None and high.type != "MESH":
        high = None
    source = high or obj
    tmats, smats = materials_of(obj), materials_of(source)
    if not tmats or not smats:
        log(f"{obj.name}: skipped, it (or its _high source) has no node material")
        return None
    res = bake_resolution(obj, opts["res"])
    margin = max(2, res // 128)
    name = asset_name(obj)
    tex_dir = os.path.join(out_root, "Textures", name)
    os.makedirs(tex_dir, exist_ok=True)
    ensure_uv(obj)
    obj.data.uv_layers.active = obj.data.uv_layers[0]

    log(f"{obj.name}: {res}px from {'high-poly ' + high.name if high else 'its own surface'}")
    bc = new_image(f"T_{name}_BC", res, "sRGB", False)
    nm = new_image(f"T_{name}_N", res, "Non-Color", False)
    ao = new_image(f"tmp_{name}_AO", res, "Non-Color", True)
    rg = new_image(f"tmp_{name}_R", res, "Non-Color", True)
    mt = new_image(f"tmp_{name}_M", res, "Non-Color", True)
    targets = BakeTargets(tmats)
    select_only([source, obj] if high else [obj], obj)
    try:
        targets.point_at(bc)
        with EmissionOverride(smats, "Base Color", (0.5, 0.5, 0.5, 1.0)):
            run_bake("EMIT", margin, high)
        targets.point_at(nm)
        run_bake("NORMAL", margin, high, normal_space="TANGENT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z")
        targets.point_at(ao)
        run_bake("AO", margin, high)
        targets.point_at(rg)
        run_bake("ROUGHNESS", margin, high)
        targets.point_at(mt)
        with EmissionOverride(smats, "Metallic", 0.0):
            run_bake("EMIT", margin, high)
    finally:
        targets.remove()

    # ORM: AO -> R, roughness -> G, metallic -> B
    orm = new_image(f"T_{name}_ORM", res, "Non-Color", False)
    px = np.ones(res * res * 4, dtype=np.float32)
    px[0::4], px[1::4], px[2::4] = channel(ao), channel(rg), channel(mt)
    orm.pixels.foreach_set(np.clip(px, 0.0, 1.0))
    orm.update()
    stats = {k: float(v.mean()) for k, v in (("ao", px[0::4]), ("rough", px[1::4]), ("metal", px[2::4]))}

    paths = {}
    for img, suffix in ((bc, "BC"), (nm, "N"), (orm, "ORM")):
        paths[suffix] = os.path.join(tex_dir, f"T_{name}_{suffix}.png")
        save_png(img, paths[suffix])
    for img in (ao, rg, mt, bc, nm, orm):
        bpy.data.images.remove(img)
    log(f"{obj.name}: wrote BC/N/ORM to {tex_dir} (mean AO {stats['ao']:.2f}, rough {stats['rough']:.2f}, metal {stats['metal']:.2f})")

    if opts["fbx"]:
        mesh_dir = os.path.join(out_root, "Meshes")
        os.makedirs(mesh_dir, exist_ok=True)
        paths["FBX"] = os.path.join(mesh_dir, f"{obj.name if obj.name.upper().startswith('SM_') else 'SM_' + name}.fbx")
        select_only([obj], obj)
        # metres in Blender -> centimetres in Unreal at scale 1.0 (the project's tested export settings)
        bpy.ops.export_scene.fbx(filepath=paths["FBX"], use_selection=True, object_types={"MESH"}, global_scale=1.0,
                                 apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS", bake_space_transform=True,
                                 mesh_smooth_type="FACE", use_mesh_modifiers=True, use_tspace=True, add_leaf_bones=False,
                                 bake_anim=False, path_mode="AUTO")
        log(f"{obj.name}: FBX {paths['FBX']}")
    return paths, stats


def bake_objects(objects, opts, out_root):
    scene = bpy.context.scene
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    sel, act = list(bpy.context.selected_objects), bpy.context.view_layer.objects.active
    engine, samples = setup_cycles(scene, not opts["cpu"])
    results = {}
    try:
        for obj in objects:
            if obj.type != "MESH" or obj.name.endswith(HIGHPOLY_SUFFIX):
                continue
            # bake each asset alone: other meshes in the scene (a kit built at the origin) would shadow its AO and Pointiness
            keep = {obj.name, obj.name + HIGHPOLY_SUFFIX}
            hidden = [o for o in scene.objects if o.type == "MESH" and o.name not in keep and not o.hide_render]
            for o in hidden:
                o.hide_render = True
            try:
                r = bake_asset(obj, opts, out_root)
            finally:
                for o in hidden:
                    o.hide_render = False
            if r:
                results[obj.name] = r
    finally:
        scene.render.engine = engine
        if samples is not None:
            scene.cycles.samples = samples
        select_only([o for o in sel if o.name in bpy.data.objects], act if act and act.name in bpy.data.objects else None)
    log(f"done: {len(results)} asset(s) in {out_root}")
    return results


def export_root(opts):
    if opts["out"]:
        return os.path.abspath(opts["out"])
    if bpy.data.is_saved:
        return bpy.path.abspath("//Exports")
    return os.path.join(os.path.expanduser("~"), "NAGARA_Exports")


def main():
    opts = parse_args()
    objs = [o for o in bpy.context.scene.objects if o.type == "MESH"] if opts["all"] else list(bpy.context.selected_objects)
    if not objs:
        log("nothing selected: select the meshes to bake (or run headless with -- --all)")
        return
    bake_objects(objs, opts, export_root(opts))


if __name__ == "__main__":
    main()
