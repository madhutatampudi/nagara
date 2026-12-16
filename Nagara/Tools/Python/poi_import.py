"""NAGARA world 1 places: import the Blender POI models with Nanite, their UCX_ collision and role materials.

Reads   D:/AI/Game/Downloads/Blender/POI/<Name>.fbx (written by Tools/Blender/build_poi_*.py)
Writes  /Game/World/POI/<Name>/<Name>                 the static mesh (Nanite on, UCX_ hulls kept)
        /Game/World/POI/Textures/<set>/T_<set>_D|N|ARM 4K tiling textures (Poly Haven CC0, already on disk)
        /Game/World/POI/Materials/M_POIStone, M_POIMetal, M_POIIvy and one MI_POI_<Role> per slot role

Hill city (plan 2026-12-01-world1-hill-city-plan.md task 5): SM_City_* go to /Game/World/City/<Name>/<Name> with the city
role instances MI_City_<Role> (2K CC0 sets from Downloads/PolyHaven/HillCity_2k copied into /Game/World/City/Textures; Rust
is the new role: rusted iron, world-projected, moss from POI_Mask like the stone); Gold and Ivy reuse MI_POI_*.

Run headless, editor closed (PowerShell):
  Tools/run_game.ps1 -Script poi_import.py
Env: POI_ONLY=SM_POI_GrandTemple,SM_POI_Proof limits the meshes; POI_SKIP_MATS=1 keeps the materials as they are;
POI_SKIP_MESHES=1 rebuilds only the materials (tuning).

Log lines: POI_IMPORT <mesh> nanite=1 collision=<n> slots=<...> size=<x>x<y>x<z>cm ...; POI_IMPORT FAIL <reason>;
POI_Mask (vertex colour R moss, G dirt, B per-piece value) leaves Blender sRGB-encoded (FBX default); the headless editor
cannot read vertex colours back, so MaskGamma and the moss thresholds are tuned by eye in the preview shots.

Why Poly Haven and not the Fab sets: the Fab stone maps are UV sheets baked for one scanned rock (black gaps, smeared
islands), so they cannot tile on a wall. The Poly Haven sets are seamless tiles; the owner approved them at 4K (2026-11-15).
Landmark textures are 4K (owner, 2026-11-28): only these POI textures are set to 4096; no project setting changes.
"""
import os
import subprocess
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
TC = unreal.TextureCompressionSettings
SAMP = unreal.MaterialSamplerType

FBX_DIR = "D:/AI/Game/Downloads/Blender/POI"
PH = "D:/AI/Game/Downloads/PolyHaven"
ROOT = "/Game/World/POI"
TEX = ROOT + "/Textures"
MAT = ROOT + "/Materials"
CITY = "/Game/World/City"
CITY_PH = PH + "/HillCity_2k"

WAT = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
WAN = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal")

# texture sets (Poly Haven 4K): stone blocks, carved trim, moss
SETS = ("lichen_rock", "seaside_rock", "mossy_rock", "japanese_cedar_bark")

FAILS = []


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def fail(msg):
    FAILS.append(msg)
    log("POI_IMPORT FAIL " + msg)


# ------------------------------------------------------------------ textures
SHRINE_SETS = ("Bone", "Porcelain")     # 2K tiling sets from Tools/Blender/bake_shrine_textures.py (Downloads/Blender/POI/Textures)


def import_texture(set_name, kind, city=False):
    shrine = set_name in SHRINE_SETS
    if shrine:
        src = f"{FBX_DIR}/Textures/T_Shrine_{set_name}_{ {'D': 'BC', 'N': 'N', 'ARM': 'ORM'}[kind] }.png"
        city = True        # 2K, own folder below
    elif set_name == "bark_brown_02":     # shrine roots: Poly Haven 2K at the top of Downloads/PolyHaven
        src = f"{PH}/{set_name}/{set_name}_{ {'D': 'diff', 'N': 'nor_dx', 'ARM': 'arm'}[kind] }_2k.jpg"
        city = True
    elif city:      # hill city: 2K jpg sets (owner 2026-12-01: 2K, inside the +150 MB video budget)
        src = {"D": f"{CITY_PH}/{set_name}/{set_name}_diff_2k.jpg", "N": f"{CITY_PH}/{set_name}/{set_name}_nor_dx_2k.jpg",
               "ARM": f"{CITY_PH}/{set_name}/{set_name}_arm_2k.jpg"}[kind]
    else:
        src = {"D": f"{PH}/{set_name}/{set_name}_diff_4k.jpg",
               "N": f"{PH}/{set_name}/{set_name}_nor_dx_4k.png",
               "ARM": f"{PH}/{set_name}/{set_name}_arm_4k.png"}[kind]
    name = f"T_{set_name}_{kind}"
    folder = f"{ROOT}/Textures/{set_name}" if (shrine or set_name == "bark_brown_02") else (f"{CITY}/Textures/{set_name}" if city else f"{TEX}/{set_name}")
    path = f"{folder}/{name}"
    if not assets.does_asset_exist(path):
        if not os.path.exists(src):
            raise RuntimeError("missing source texture " + src)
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
        raise RuntimeError("texture import failed: " + path)
    if kind == "N":
        tex.set_editor_property("compression_settings", TC.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    elif kind == "ARM":
        tex.set_editor_property("compression_settings", TC.TC_MASKS)
        tex.set_editor_property("srgb", False)
    else:
        tex.set_editor_property("compression_settings", TC.TC_DEFAULT)
        tex.set_editor_property("srgb", True)
    tex.set_editor_property("max_texture_size", 2048 if city else 4096)
    assets.save_loaded_asset(tex, False)
    return tex


AC = "D:/AI/Game/Downloads/ambientCG"
AC_PACKED = "D:/AI/Game/Downloads/ambientCG_packed/ac_moss_poi"


def ac_moss_textures():
    """Round 6 (2026-12-07): ambientCG Ground037 (moss with bare soil gaps, CC0) as the stone master's moss: Color and NormalDX as they are,
    ARM packed here (R = ambient occlusion, G = roughness, B = AO again, the master reads R and G). 2K, into the city texture folder."""
    os.makedirs(AC_PACKED, exist_ok=True)
    src = f"{AC}/Ground037/Ground037_2K-JPG_"
    arm = f"{AC_PACKED}/ac_moss_ARM.png"
    if not os.path.exists(arm):
        cmd = ["ffmpeg", "-v", "error", "-y", "-i", src + "Roughness.jpg", "-i", src + "AmbientOcclusion.jpg", "-i", src + "AmbientOcclusion.jpg",
               "-filter_complex", "[0:v]setsar=1,format=gray[ro];[1:v]setsar=1,format=gray[ao];[2:v]setsar=1,format=gray[ao2];[ro][ao][ao2]mergeplanes=0x001020:gbrp,format=rgb24", "-frames:v", "1", arm]
        done = subprocess.run(cmd, capture_output=True, text=True)
        if done.returncode != 0 or not os.path.exists(arm):
            raise RuntimeError("ffmpeg failed for ac_moss ARM: " + done.stderr[-300:])
    out = {}
    for kind, file in (("D", src + "Color.jpg"), ("N", src + "NormalDX.jpg"), ("ARM", arm)):
        folder = f"{CITY}/Textures/ac_moss"
        name = f"T_ac_moss_{kind}"
        path = f"{folder}/{name}"
        if not assets.does_asset_exist(path):
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", file)
            task.set_editor_property("destination_path", folder)
            task.set_editor_property("destination_name", name)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", False)
            tools.import_asset_tasks([task])
        tex = assets.load_asset(path)
        if not tex:
            raise RuntimeError("texture import failed: " + path)
        tex.set_editor_property("compression_settings", {"D": TC.TC_DEFAULT, "N": TC.TC_NORMALMAP, "ARM": TC.TC_MASKS}[kind])
        tex.set_editor_property("srgb", kind == "D")
        tex.set_editor_property("max_texture_size", 2048)
        assets.save_loaded_asset(tex, False)
        out[kind] = tex
    return out


# ------------------------------------------------------------------ material graph helpers
class Graph:
    def __init__(self, name):
        path = f"{MAT}/{name}"
        if assets.does_asset_exist(path):
            # recreate cleanly (stale expression data crashes 5.8 on edit, see GAME_NOTES 2026-11-26); park instances first
            grid = assets.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
            for mp in [f"{MAT}/{n}" for n in ROLE_MI.values()] + [f"{CITY}/Materials/{n}" for n in CITY_MI.values()]:
                if assets.does_asset_exist(mp):
                    mi = assets.load_asset(mp)
                    if mi.get_editor_property("parent") and mi.get_editor_property("parent").get_name() == name:
                        mel.set_material_instance_parent(mi, grid)
                        assets.save_loaded_asset(mi, False)
            if not assets.delete_asset(path):
                raise RuntimeError("could not delete old " + path)
        self.m = tools.create_asset(name, MAT, unreal.Material, unreal.MaterialFactoryNew())
        self.y = 0

    def e(self, cls):
        self.y += 120
        return mel.create_material_expression(self.m, cls, -1600, self.y)

    def link(self, a, a_out, b, b_in):
        for name in (b_in if isinstance(b_in, tuple) else (b_in,)):
            if mel.connect_material_expressions(a, a_out, b, name):
                return
        raise RuntimeError(f"{self.m.get_name()}: could not connect {a.get_name()}[{a_out}] -> {b.get_name()}{b_in}")

    def scalar(self, name, value):
        p = self.e(unreal.MaterialExpressionScalarParameter)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", value)
        return p

    def vec3(self, name, rgb):
        p = self.e(unreal.MaterialExpressionVectorParameter)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        return self.mask(p, "", "rgb")

    def texobj(self, name, tex, sampler):
        p = self.e(unreal.MaterialExpressionTextureObjectParameter)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("texture", tex)
        p.set_editor_property("sampler_type", sampler)
        return p

    def mask(self, a, a_out, chans):
        m = self.e(unreal.MaterialExpressionComponentMask)
        for c in "rgba":
            m.set_editor_property(c, c in chans)
        self.link(a, a_out, m, "")
        return m

    def op(self, cls, a, b, a_out="", b_out="", const_b=None):
        n = self.e(cls)
        self.link(a, a_out, n, "A")
        if b is not None:
            self.link(b, b_out, n, "B")
        else:
            n.set_editor_property("const_b", const_b)
        return n

    def mul(self, a, b, **k):
        return self.op(unreal.MaterialExpressionMultiply, a, b, **k)

    def add(self, a, b, **k):
        return self.op(unreal.MaterialExpressionAdd, a, b, **k)

    def sub(self, a, b, **k):
        return self.op(unreal.MaterialExpressionSubtract, a, b, **k)

    def lerp(self, a, b, alpha, a_out="", b_out="", alpha_out="", const_a=None, const_b=None):
        n = self.e(unreal.MaterialExpressionLinearInterpolate)
        if a is None:
            n.set_editor_property("const_a", const_a)
        else:
            self.link(a, a_out, n, "A")
        if b is None:
            n.set_editor_property("const_b", const_b)
        else:
            self.link(b, b_out, n, "B")
        self.link(alpha, alpha_out, n, "Alpha")
        return n

    def sat(self, a, a_out=""):
        n = self.e(unreal.MaterialExpressionSaturate)
        self.link(a, a_out, n, "")
        return n

    def tile3(self, name, size):
        t = self.scalar(name, size)
        a2 = self.e(unreal.MaterialExpressionAppendVector)
        self.link(t, "", a2, "A")
        self.link(t, "", a2, "B")
        a3 = self.e(unreal.MaterialExpressionAppendVector)
        self.link(a2, "", a3, "A")
        self.link(t, "", a3, "B")
        return a3

    def world_aligned(self, func, tex_expr, tile, wpos=None):
        call = self.e(unreal.MaterialExpressionMaterialFunctionCall)
        call.set_material_function(func)
        self.link(tex_expr, "", call, "TextureObject")
        self.link(tile, "", call, "TextureSize")
        if wpos is not None:
            try:
                self.link(wpos, "", call, ("WorldPosition", "World Position"))
            except RuntimeError as err:
                log(f"note: world-aligned position input not found ({err}); blocks share one projection")
        return call

    def vertex_mask(self, gamma):
        vc = self.e(unreal.MaterialExpressionVertexColor)
        out = {}
        for ch in "RGB":
            p = self.e(unreal.MaterialExpressionPower)
            self.link(vc, ch, p, "Base")
            self.link(gamma, "", p, ("Exp", "Exponent"))
            out[ch] = p
        out["vc"] = vc            # A (contact shadow) is linear: read it raw from out["vc"], output "A"
        return out

    def finish(self, nanite=True, two_sided=False, foliage=False):
        m = self.m
        m.set_editor_property("tangent_space_normal", False)     # WorldAlignedNormal gives world-space normals
        m.set_editor_property("two_sided", two_sided)
        if foliage:
            m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        for flag in ("used_with_nanite", "used_with_static_lighting", "used_with_instanced_static_meshes"):
            try:
                m.set_editor_property(flag, flag != "used_with_static_lighting")   # the generator places the city as instances
            except Exception:
                pass
        mel.layout_material_expressions(m)
        mel.recompile_material(m)
        assets.save_loaded_asset(m, False)
        log("material built: " + m.get_path_name())
        return m


def stone_master(tex):
    """World-projected stone; each block (POI_Mask B = one value per piece) shifts the projection and its tone so a wall
    reads as many stones; moss from POI_Mask R broken up by the moss texture; dirt from G (fades 1.5 m above the base)."""
    g = Graph("M_POIStone")
    vm = g.vertex_mask(g.scalar("MaskGamma", 1.0))
    wp = g.e(unreal.MaterialExpressionWorldPosition)
    piece_wp = g.add(wp, g.mul(vm["B"], g.vec3("PieceOffset", (1931.0, 2717.0, 1193.0))))
    tile = g.tile3("TileSize", 260.0)
    s = tex["lichen_rock"]
    base = g.world_aligned(WAT, g.texobj("BaseTex", s["D"], SAMP.SAMPLERTYPE_COLOR), tile, piece_wp)
    arm = g.world_aligned(WAT, g.texobj("ARMTex", s["ARM"], SAMP.SAMPLERTYPE_MASKS), tile, piece_wp)
    nrm = g.world_aligned(WAN, g.texobj("NormalTex", s["N"], SAMP.SAMPLERTYPE_NORMAL), tile, piece_wp)
    desat = g.e(unreal.MaterialExpressionDesaturation)
    g.link(base, "XYZ Texture", desat, "")
    g.link(g.scalar("Desaturation", 0.5), "", desat, "Fraction")
    col = g.mul(g.mul(desat, g.vec3("Tint", (0.7, 0.72, 0.74))), g.scalar("Brightness", 0.8))
    tone = g.add(g.mul(g.sub(vm["B"], None, const_b=0.5), g.scalar("PieceVar", 0.5)), None, const_b=1.0)
    col = g.mul(col, tone)
    # worn tops: faces that look up (treads, wall tops, ledges) are lighter and smoother than the faces beside them, so a
    # stair reads as steps and a wall's courses as edges (2026-11-29: the stair read as one dark rubble slope)
    vn = g.e(unreal.MaterialExpressionVertexNormalWS)
    up = g.sat(g.mul(g.sub(g.mask(vn, "", "b"), None, const_b=0.75), None, const_b=4.0))
    col = g.mul(col, g.add(g.mul(up, g.scalar("TopLighten", 0.35)), None, const_b=1.0))
    dirt = g.sat(g.mul(vm["G"], g.scalar("DirtAmount", 0.7)))
    col = g.mul(col, g.lerp(None, g.vec3("DirtTint", (0.55, 0.47, 0.38)), dirt, const_a=1.0))
    # hill city texture pass (2026-12-07): all of these default to 0 (the POI instances are unchanged); MI_City_* turn them on.
    # macro breakup: the ground's T_GroundMacro noise in world space at two scales, so a 2K tile stops repeating along a wall
    macro = unreal.load_asset("/Game/World/Textures/Ground/T_GroundMacro")
    wxy = g.mask(wp, "", "rg")

    def macro_sample(name, scale):
        ts = g.e(unreal.MaterialExpressionTextureSample)
        ts.set_editor_property("texture", macro)
        ts.set_editor_property("sampler_type", SAMP.SAMPLERTYPE_LINEAR_COLOR)
        g.link(g.mul(wxy, g.scalar(name, scale)), "", ts, ("Coordinates", "UVs"))
        return ts
    m1, m2 = macro_sample("MacroScale1", 0.00022), macro_sample("MacroScale2", 0.0012)
    mvar = g.sub(g.add(m1, m2, a_out="R", b_out="G"), None, const_b=1.0)      # about -0.5..0.5
    col = g.mul(col, g.add(g.mul(mvar, g.scalar("MacroTint", 0.0)), None, const_b=1.0))
    # crevice darkening: the texture's AO into the colour as well as the AO output, so joints and cracks go dark
    col = g.mul(col, g.lerp(None, g.mask(arm, "XYZ Texture", "r"), g.scalar("CreviceDark", 0.0), const_a=1.0))
    # edge wear: the normal turns fast at block edges (screen-space change of the vertex normal): lighter and smoother, subtle
    ddx, ddy = g.e(unreal.MaterialExpressionDDX), g.e(unreal.MaterialExpressionDDY)
    g.link(vn, "", ddx, "")
    g.link(vn, "", ddy, "")
    edge_sq = g.add(g.op(unreal.MaterialExpressionDotProduct, ddx, ddx), g.op(unreal.MaterialExpressionDotProduct, ddy, ddy))
    sq = g.e(unreal.MaterialExpressionSquareRoot)
    g.link(edge_sq, "", sq, "")
    edge = g.sat(g.mul(sq, g.scalar("EdgeGain", 6.0)))
    col = g.mul(col, g.add(g.mul(edge, g.scalar("EdgeWear", 0.0)), None, const_b=1.0))
    # grounded base: POI_Mask G (dirt, 0 at 1.5 m above the foot of a wall, gate or step) also darkens the stone damp
    base = g.sat(g.mul(vm["G"], g.scalar("BaseDamp", 0.0)))
    col = g.mul(col, g.lerp(None, g.scalar("DampDark", 0.55), base, const_a=1.0))
    # sparse lichen on tops and ledges: a pale grey-green patch where the medium macro noise is high
    lichen = g.sat(g.mul(g.sub(g.mul(m2, g.scalar("LichenAmount", 0.0), a_out="B"), g.scalar("LichenCut", 0.55)), up))
    col = g.lerp(col, g.vec3("LichenTint", (0.34, 0.38, 0.29)), g.sat(g.mul(lichen, g.scalar("LichenSharp", 6.0))))
    # moss
    m = tex["ac_moss"]
    mtile = g.tile3("MossTile", 150.0)
    mbase = g.world_aligned(WAT, g.texobj("MossBaseTex", m["D"], SAMP.SAMPLERTYPE_COLOR), mtile, wp)
    marm = g.world_aligned(WAT, g.texobj("MossARMTex", m["ARM"], SAMP.SAMPLERTYPE_MASKS), mtile, wp)
    mnrm = g.world_aligned(WAN, g.texobj("MossNormalTex", m["N"], SAMP.SAMPLERTYPE_NORMAL), mtile, wp)
    mcol = g.mul(g.mul(g.mask(mbase, "XYZ Texture", "rgb"), g.vec3("MossTint", (0.42, 0.62, 0.3))), g.scalar("MossBrightness", 1.0))
    # round 6: the moss texture decides where moss grows (Ground037 is moss with bare soil gaps: green minus red is high on the moss),
    # so the edge is the texture's own, not a smooth ramp
    breakup = g.mul(g.sub(g.sub(g.mask(mbase, "XYZ Texture", "g"), g.mask(mbase, "XYZ Texture", "r")), None, const_b=0.06), g.scalar("MossBreakup", 4.0))
    s1 = g.add(g.mul(vm["R"], g.scalar("MossAmount", 1.0)), breakup)
    # patches: the medium macro noise (about 1 m features) lets the damp-base and upward-face moss grow only in some places
    patch = g.sat(g.mul(g.sub(g.mul(m2, g.scalar("One", 1.0), a_out="B"), g.scalar("MossPatchCut", 0.3)), g.scalar("MossPatchSharp", 3.0)))
    patchy = g.lerp(None, None, patch, const_a=0.35, const_b=1.0)
    s1 = g.add(s1, g.mul(g.mul(vm["G"], g.scalar("BaseMoss", 0.0)), patchy))  # moss creeps up from the foot of a wall (damp base)
    # phase 5: moss on upward faces (treads, wall tops, ledges) and in the joints (low texture AO); default 0
    s1 = g.add(s1, g.mul(g.mul(up, g.scalar("MossTop", 0.0)), patch))
    s1 = g.add(s1, g.mul(g.sub(g.scalar("One2", 1.0), g.mask(arm, "XYZ Texture", "r")), g.scalar("MossJoint", 0.0)))
    # a flat tread top (texture AO near 1) needs more moss evidence than a joint (AO low): stone shows through on the tops
    top_penalty = g.mul(g.mul(up, g.mask(arm, "XYZ Texture", "r")), g.scalar("MossTopPenalty", 0.0))
    alpha = g.sat(g.mul(g.sub(g.sub(s1, g.scalar("MossThreshold", 0.45)), top_penalty), g.scalar("MossSharpness", 4.0)))
    # contact shadow from POI_Mask A (0 at the foot of a step or wall course): the shadow line under each step
    lift = g.sat(g.mul(vm["vc"], g.scalar("CavitySpread", 2.5), a_out="A"))     # dark over the lowest 40% of the face
    cavity = g.lerp(g.scalar("CavityDark", 0.35), None, lift, const_b=1.0)
    mel.connect_material_property(g.mul(g.lerp(col, mcol, alpha), cavity), "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = g.lerp(g.mask(arm, "XYZ Texture", "g"), g.mask(marm, "XYZ Texture", "g"), alpha)
    rough = g.add(rough, g.mul(mvar, g.scalar("MacroRough", 0.0)))
    rough = g.sub(rough, g.mul(edge, g.scalar("EdgeRough", 0.0)))
    mel.connect_material_property(g.add(rough, g.scalar("RoughnessAdd", 0.05)), "", unreal.MaterialProperty.MP_ROUGHNESS)
    # the texture's crevices are deep for 25 cm steps: AOStrength and NormalStrength calm them (tops calmer still)
    stone_ao = g.lerp(None, g.mask(arm, "XYZ Texture", "r"), g.scalar("AOStrength", 0.5), const_a=1.0)
    ao = g.lerp(stone_ao, g.mask(marm, "XYZ Texture", "r"), alpha)
    mel.connect_material_property(ao, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    tex_n = g.lerp(nrm, mnrm, alpha, a_out="XYZ Texture", b_out="XYZ Texture")
    flat_tops = g.e(unreal.MaterialExpressionOneMinus)
    g.link(g.mul(up, g.scalar("TopFlatten", 0.5)), "", flat_tops, "")
    strength = g.mul(g.scalar("NormalStrength", 0.55), flat_tops)
    n = g.e(unreal.MaterialExpressionNormalize)
    g.link(g.lerp(vn, tex_n, strength), "", n, ("VectorInput", ""))
    mel.connect_material_property(n, "", unreal.MaterialProperty.MP_NORMAL)
    return g.finish()


def metal_master(tex):
    """Worn metal (gold trim, bronze door): a stone texture picks out the grime in the hollows; clean metal is smoother."""
    g = Graph("M_POIMetal")
    wp = g.e(unreal.MaterialExpressionWorldPosition)
    tile = g.tile3("WearTile", 70.0)
    s = tex["seaside_rock"]
    wear = g.world_aligned(WAT, g.texobj("WearTex", s["D"], SAMP.SAMPLERTYPE_COLOR), tile, wp)
    nrm = g.world_aligned(WAN, g.texobj("WearNormalTex", s["N"], SAMP.SAMPLERTYPE_NORMAL), tile, wp)
    clean = g.sat(g.mul(g.mask(wear, "XYZ Texture", "g"), g.scalar("WearGain", 3.0)))
    col = g.lerp(g.vec3("GrimeColor", (0.22, 0.16, 0.07)), g.vec3("BaseColor", (1.0, 0.74, 0.33)), clean)
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = g.lerp(g.scalar("RoughMax", 0.6), g.scalar("RoughMin", 0.28), clean)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(g.scalar("Metallic", 1.0), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(nrm, "XYZ Texture", unreal.MaterialProperty.MP_NORMAL)
    return g.finish()


def ivy_master(tex):
    """Leafy ivy: two-sided foliage shading so light shows through; each leaf its own tone (POI_Mask B), soft variation."""
    g = Graph("M_POIIvy")
    vm = g.vertex_mask(g.scalar("MaskGamma", 1.0))
    wp = g.e(unreal.MaterialExpressionWorldPosition)
    var = g.world_aligned(WAT, g.texobj("VarTex", tex["mossy_rock"]["D"], SAMP.SAMPLERTYPE_COLOR), g.tile3("VarTile", 90.0), wp)
    tone = g.lerp(None, None, vm["B"], const_a=0.6, const_b=1.6)
    v = g.lerp(None, None, g.mask(var, "XYZ Texture", "g"), const_a=0.7, const_b=1.3)
    col = g.mul(g.mul(g.vec3("LeafColor", (0.05, 0.1, 0.025)), tone), v)
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(g.mul(col, g.scalar("Translucency", 0.8)), "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    mel.connect_material_property(g.scalar("Roughness", 0.55), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(g.scalar("Specular", 0.35), "", unreal.MaterialProperty.MP_SPECULAR)
    return g.finish(two_sided=True, foliage=True)


# role -> material instance name; (master, params)
ROLE_MI = {"Stone": "MI_POI_Stone", "StoneTrim": "MI_POI_StoneTrim", "Gold": "MI_POI_Gold", "Door": "MI_POI_Door",
           "Ivy": "MI_POI_Ivy", "Iron": "MI_POI_Iron", "Wood": "MI_POI_Wood", "Cloth": "MI_POI_Cloth",
           # skeleton shrine (2026-12-10): bone, glazed porcelain masks, gnarled bark roots, pale glacial-cyan fungus glow (never emerald)
           "Bone": "MI_Shrine_Bone", "Porcelain": "MI_Shrine_Porcelain", "Bark": "MI_Shrine_Bark", "FungiGlow": "MI_Shrine_FungiGlow"}


def glow_master():
    """Emissive fungus: GlowColor x Intensity into Emissive (bloom picks it up), a dim glossy cap as the base."""
    g = Graph("M_POIGlow")
    col = g.vec3("GlowColor", (0.42, 0.9, 0.91))
    mel.connect_material_property(g.mul(col, g.scalar("Intensity", 4.0)), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(g.mul(col, g.scalar("BaseDim", 0.25)), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(g.scalar("Roughness", 0.4), "", unreal.MaterialProperty.MP_ROUGHNESS)
    return g.finish()


# hill city roles (2026-12-01): MI_City_<Role> under /Game/World/City/Materials; Gold and Ivy are the POI ones
CITY_MI = {"Stone": "MI_City_Stone", "StoneTrim": "MI_City_StoneTrim", "Rock": "MI_City_Rock", "Wood": "MI_City_Wood",
           "Cloth": "MI_City_Cloth", "Rust": "MI_City_Rust"}
CITY_SETS = ("mossy_stone_wall", "plastered_wall_02", "dark_rock_02", "planks_brown_10", "rust_coarse_01")


def instance(name, master, scalars=None, vectors=None, textures=None, folder=MAT):
    path = f"{folder}/{name}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else \
        tools.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    mel.clear_all_material_instance_parameters(mi)
    for k, v in (scalars or {}).items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in (vectors or {}).items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(v[0], v[1], v[2], 1.0))
    for k, v in (textures or {}).items():
        mel.set_material_instance_texture_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    log(f"instance {name} -> {master.get_name()}")
    return mi


def build_materials():
    tex = {s: {k: import_texture(s, k) for k in ("D", "N", "ARM")} for s in SETS}
    tex["ac_moss"] = ac_moss_textures()
    log(f"POI textures ready: {len(tex) * 3} (4K)")
    stone, metal, ivy = stone_master(tex), metal_master(tex), ivy_master(tex)
    # tunables live here, tuned by eye in the Unreal preview shots (2026-11-29 round 1: moss a lime carpet, stone brown).
    # MaskGamma 2.2: the mask arrives sRGB-encoded (Blender's FBX default), which made every moss value too high.
    # The moss tint brings the texture to the Blender preview moss (about 0.05, 0.10, 0.03 linear).
    moss = {"MaskGamma": 2.2, "MossThreshold": 0.5, "MossBrightness": 0.6}
    moss_tint = {"MossTint": (0.30, 0.44, 0.18)}      # round 6: ac_moss (Ground037) is a saturated green, so the tint is lighter than the old grey moss
    # round 3: finer tile (the 2.6 m tile showed rock strata across 25 cm steps), greyer
    moss_p5 = {"MossTop": 0.5, "MossJoint": 0.9, "MossTopPenalty": 0.2}      # phase 5: the temple and stair read mossier (owner targets); steps stay readable
    instance("MI_POI_Stone", stone, scalars={"TileSize": 160.0, "Desaturation": 0.92, "Brightness": 0.75, "PieceVar": 0.5, **moss, **moss_p5},
             vectors={"Tint": (0.62, 0.66, 0.72), **moss_tint})
    trim = tex["seaside_rock"]
    instance("MI_POI_StoneTrim", stone, scalars={"TileSize": 160.0, "Desaturation": 0.3, "Brightness": 0.9, "PieceVar": 0.3, **moss, **moss_p5},
             vectors={"Tint": (0.8, 0.8, 0.8), **moss_tint},
             textures={"BaseTex": trim["D"], "ARMTex": trim["ARM"], "NormalTex": trim["N"]})
    # round 4: WearGain 3 left nearly all of it in grime (the wear texture is dark), so brass read olive-black
    instance("MI_POI_Gold", metal, scalars={"Metallic": 1.0, "RoughMin": 0.3, "RoughMax": 0.55, "WearGain": 9.0})
    # Raiders' Keep (2026-11-30): blackened iron for hinge straps, the portcullis and torch brackets
    instance("MI_POI_Iron", metal, scalars={"Metallic": 0.5, "RoughMin": 0.5, "RoughMax": 0.85, "WearGain": 3.0},
             vectors={"BaseColor": (0.045, 0.042, 0.04), "GrimeColor": (0.014, 0.011, 0.009)})     # 2026-12-16: read cream beside fires
    instance("MI_POI_Door", metal, scalars={"Metallic": 0.85, "RoughMin": 0.38, "RoughMax": 0.7, "WearGain": 6.0},
             vectors={"BaseColor": (0.24, 0.16, 0.08), "GrimeColor": (0.04, 0.035, 0.03)})
    # round 4: leaves read pale lime in full sun (two-sided light through them): darker, less light through, less shine
    instance("MI_POI_Ivy", ivy, scalars={"MaskGamma": 2.2, "Translucency": 0.35, "Specular": 0.25},
             vectors={"LeafColor": (0.032, 0.072, 0.018)})
    # raider props (2026-11-30): rough cedar timber (the stone master with bark, little moss: the raiders brought it), and the
    # raiders' red cloth (the leaf master: two-sided, so a banner glows when the sun is behind it). Red = enemies (art direction).
    bark = tex["japanese_cedar_bark"]
    instance("MI_POI_Wood", stone, scalars={"TileSize": 120.0, "Desaturation": 0.2, "Brightness": 0.7, "PieceVar": 0.3,
                                            "MaskGamma": 2.2, "MossAmount": 0.25, "MossThreshold": 0.6, "NormalStrength": 0.8,
                                            "CavityDark": 0.5},
             vectors={"Tint": (0.75, 0.62, 0.48), "MossTint": (0.22, 0.42, 0.16)},
             textures={"BaseTex": bark["D"], "ARMTex": bark["ARM"], "NormalTex": bark["N"]})
    # round 2: at 0.30/0.03/0.02 with 0.5 light through, the sunlit banner read pale orange: darker, less light through
    instance("MI_POI_Cloth", ivy, scalars={"MaskGamma": 2.2, "Translucency": 0.15, "Roughness": 0.85, "Specular": 0.2},
             vectors={"LeafColor": (0.085, 0.006, 0.006)})   # round 3: 0.16 still read bright orange in sun: deep crimson
    city_materials(stone, ivy, {**moss, **moss_p5}, moss_tint)
    shrine_materials(stone, moss, moss_tint)
    try:     # instruction count of the stone master (texture pass plan: before / after)
        st = mel.get_statistics(stone)
        log(f"POI_STATS M_POIStone ps={st.num_pixel_shader_instructions} vs={st.num_vertex_shader_instructions} "
            f"samplers={st.num_samplers}")
    except Exception as err:
        log(f"POI_STATS unavailable ({err})")


def city_materials(stone, ivy, moss, moss_tint):
    """Hill city looks (owner 2026-12-01: Indian ruin, weathered grey to near-black stone, sun-faded plaster; 2K CC0 sets).
    Rust: rusted iron through the stone master (world-projected, per-piece tone, moss from POI_Mask R), rust-brown."""
    t = {s: {k: import_texture(s, k, city=True) for k in ("D", "N", "ARM")} for s in CITY_SETS}
    log(f"city textures ready: {len(t) * 3} (2K)")
    f = f"{CITY}/Materials"

    def tx(s):
        return {"BaseTex": t[s]["D"], "ARMTex": t[s]["ARM"], "NormalTex": t[s]["N"]}
    # texture pass 2026-12-07 (plan phase 1): macro breakup, crevice, edge wear, damp moss base, lichen; richer green moss
    # (owner targets: moss reads green, blocks stay readable). Wood and rust only get the macro and crevice terms.
    pass_all = {"MacroTint": 0.7, "MacroRough": 0.3, "CreviceDark": 0.9}   # round 10: stronger world-aligned grime variation
    pass_stone = {**pass_all, "MossTop": 0.45, "MossJoint": 0.9, "MossTopPenalty": 0.2, "EdgeWear": 0.25, "EdgeRough": 0.15, "BaseDamp": 1.0, "DampDark": 0.5, "BaseMoss": 0.7, "LichenAmount": 1.0}
    moss = {**moss, "MossBrightness": 0.6, "MossThreshold": 0.44}   # round 10b: coverage back
    moss_tint = {"MossTint": (0.26, 0.36, 0.12)}   # round 10b: olive-green (round 10 at 0.20,0.32,0.12 x0.7 lost the moss; 9b lime was 0.44,0.6,0.34)
    instance("MI_City_Stone", stone, folder=f, textures=tx("mossy_stone_wall"),
             scalars={**pass_stone, "TileSize": 220.0, "Desaturation": 0.85, "Brightness": 0.55, "PieceVar": 0.6, **moss},
             vectors={"Tint": (0.6, 0.62, 0.64), **moss_tint})
    instance("MI_City_StoneTrim", stone, folder=f, textures=tx("plastered_wall_02"),
             scalars={**pass_stone, "TileSize": 260.0, "Desaturation": 0.55, "Brightness": 0.8, "PieceVar": 0.35, **moss},
             vectors={"Tint": (0.86, 0.8, 0.7), **moss_tint})
    instance("MI_City_Rock", stone, folder=f, textures=tx("dark_rock_02"),   # round 10: obsidian sheen (RoughnessAdd -0.3)
             scalars={**pass_stone, "TileSize": 300.0, "Desaturation": 0.7, "Brightness": 0.6, "PieceVar": 0.4, **moss, "RoughnessAdd": -0.08},
             vectors={"Tint": (0.6, 0.6, 0.6), **moss_tint})
    instance("MI_City_Wood", stone, folder=f, textures=tx("planks_brown_10"),
             scalars={**pass_all, "TileSize": 140.0, "Desaturation": 0.45, "Brightness": 0.55, "PieceVar": 0.3, "MaskGamma": 2.2,
                      "MossAmount": 0.6, "MossThreshold": 0.55, "NormalStrength": 0.8},
             vectors={"Tint": (0.7, 0.6, 0.5), **moss_tint})
    instance("MI_City_Rust", stone, folder=f, textures=tx("rust_coarse_01"),
             scalars={**pass_all, "TileSize": 120.0, "Desaturation": 0.0, "Brightness": 0.85, "PieceVar": 0.35, "RoughnessAdd": 0.1,
                      "TopLighten": 0.1, **moss, "MossTop": 0.0, "MossJoint": 0.0},
             vectors={"Tint": (1.0, 0.82, 0.7), **moss_tint})
    # 2026-12-08 temple-only MIs (SM_POI_GrandTemple slots Stone / StoneTrim): MI_POI_Stone is shared with the other POIs and its
    # lichen_rock set shows white lichen speckle on the hall floor and tiny near-black bricks on the walls. Same texture sets as the
    # city (no new VRAM), bigger tile, lighter, more moss in joints and at the foot.
    temple_pass = {**pass_stone, "LichenAmount": 0.0, "MacroTint": 1.0, "MacroRough": 0.35, "BaseMoss": 0.9, "MossJoint": 1.1, "DampDark": 0.45}
    instance("MI_Temple_Stone", stone, folder=f, textures=tx("mossy_stone_wall"),
             scalars={**temple_pass, "TileSize": 420.0, "Desaturation": 0.7, "Brightness": 0.85, "PieceVar": 0.9, "MacroScale1": 0.00016, **moss},
             vectors={"Tint": (0.72, 0.72, 0.68), **moss_tint})
    instance("MI_Temple_StoneTrim", stone, folder=f, textures=tx("dark_rock_02"),
             scalars={**temple_pass, "TileSize": 360.0, "Desaturation": 0.6, "Brightness": 0.8, "PieceVar": 0.6, "RoughnessAdd": 0.05, **moss},
             vectors={"Tint": (0.75, 0.72, 0.68), **moss_tint})
    # faded cloth (C91: the raiders' crimson means enemies; the city's awnings are old, sun-bleached ochre)
    instance("MI_City_Cloth", ivy, folder=f, scalars={"MaskGamma": 2.2, "Translucency": 0.2, "Roughness": 0.9, "Specular": 0.15},
             vectors={"LeafColor": (0.16, 0.11, 0.06)})


def shrine_materials(stone, moss, moss_tint):
    """Skeleton shrine MIs (stone master, own textures): Bone and Porcelain are tiling 2K sets with no moss; Bark is the Poly Haven
    bark_brown_02 with moss only on top; FungiGlow is flat emissive; MI_Shrine_Stone = the temple's stone set tinted slate."""
    f = MAT
    t = {s: {k: import_texture(s, k) for k in ("D", "N", "ARM")} for s in SHRINE_SETS}
    ct = {s: {k: import_texture(s, k, city=True) for k in ("D", "N", "ARM")} for s in ("mossy_stone_wall",)}
    bark = {k: import_texture("bark_brown_02", k) for k in ("D", "N", "ARM")}
    nomoss = {"MaskGamma": 2.2, "MossAmount": 0.0, "MossTop": 0.0, "MossJoint": 0.0, "BaseMoss": 0.0, "LichenAmount": 0.0}

    def tx(d):
        return {"BaseTex": d["D"], "ARMTex": d["ARM"], "NormalTex": d["N"]}
    instance("MI_Shrine_Bone", stone, folder=f, textures=tx(t["Bone"]),
             scalars={**nomoss, "TileSize": 110.0, "Desaturation": 0.0, "Brightness": 1.0, "PieceVar": 0.15, "NormalStrength": 0.9, "CavityDark": 0.4},
             vectors={"Tint": (1.0, 1.0, 1.0)})
    instance("MI_Shrine_Porcelain", stone, folder=f, textures=tx(t["Porcelain"]),
             scalars={**nomoss, "TileSize": 90.0, "Desaturation": 0.0, "Brightness": 1.0, "PieceVar": 0.0, "NormalStrength": 0.6, "CavityDark": 0.2},
             vectors={"Tint": (1.0, 1.0, 1.0)})
    instance("MI_Shrine_Bark", stone, folder=f, textures=tx(bark),
             scalars={**nomoss, "TileSize": 120.0, "Desaturation": 0.35, "Brightness": 0.55, "PieceVar": 0.25, "NormalStrength": 0.9, "MossTop": 0.6,
                      "MossThreshold": 0.5, "MossBrightness": 0.6},
             vectors={"Tint": (0.7, 0.64, 0.56), **moss_tint})
    instance("MI_Shrine_FungiGlow", glow_master(), folder=f, scalars={"Intensity": 4.0, "BaseDim": 0.25},
             vectors={"GlowColor": (0.42, 0.9, 0.91)})
    # the shrine's stone: the temple's stone set (mossy_stone_wall, 2K) tinted slate, a little mossy at the foot only
    instance("MI_Shrine_Stone", stone, folder=f, textures=tx(ct["mossy_stone_wall"]),
             scalars={"MaskGamma": 2.2, "TileSize": 380.0, "Desaturation": 1.0, "Brightness": 0.5, "PieceVar": 0.7, "MacroTint": 0.8, "MacroRough": 0.3,
                      "CreviceDark": 0.9, "MossTop": 0.2, "MossJoint": 0.5, "MossTopPenalty": 0.2, "BaseDamp": 1.0, "DampDark": 0.45, "BaseMoss": 0.25,
                      "LichenAmount": 0.0, "MossThreshold": 0.5, "MossBrightness": 0.6},
             vectors={"Tint": (0.40, 0.46, 0.56), "DirtTint": (0.45, 0.47, 0.50), **moss_tint})   # lively look 5b: slate, not brown


def role_materials(city=False):
    out = {}
    for role, name in ROLE_MI.items():
        mi = assets.load_asset(f"{MAT}/{name}")
        if mi:
            out[role] = mi
    for role, name in (CITY_MI.items() if city else ()):
        mi = assets.load_asset(f"{CITY}/Materials/{name}")
        if mi:
            out[role] = mi
    return out


# ------------------------------------------------------------------ meshes
def import_mesh(fbx, name):
    dest = f"{CITY if name.startswith('SM_City_') else ROOT}/{name}"
    opt = unreal.FbxImportUI()
    opt.set_editor_property("import_mesh", True)
    opt.set_editor_property("import_materials", False)
    opt.set_editor_property("import_textures", False)
    opt.set_editor_property("import_animations", False)
    smd = opt.get_editor_property("static_mesh_import_data")
    smd.set_editor_property("combine_meshes", True)
    smd.set_editor_property("auto_generate_collision", True)       # Interchange reads this as "import collision"; UCX_ hulls win
    smd.set_editor_property("build_nanite", True)
    smd.set_editor_property("generate_lightmap_u_vs", False)
    smd.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    smd.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    smd.set_editor_property("import_uniform_scale", 1.0)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx)
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", opt)
    tools.import_asset_tasks([task])
    return assets.load_asset(f"{dest}/{name}")


def convex_count(sm):
    """UCX_ hulls kept on the mesh (the editor subsystem is not loaded in the headless commandlet)."""
    try:
        agg = sm.get_editor_property("body_setup").get_editor_property("agg_geom")
        return len(agg.get_editor_property("convex_elems"))
    except Exception as err:
        log(f"note: body setup unreadable ({err}), trying the mesh library")
    return unreal.EditorStaticMeshLibrary.get_convex_collision_count(sm)


def temple_override(name, role):
    """SM_POI_GrandTemple uses its own stone MIs (see city_materials); None for everything else."""
    if name == "SM_POI_SkeletonShrine" and role in ("Stone", "StoneTrim"):
        return assets.load_asset(f"{MAT}/MI_Shrine_Stone")
    if name != "SM_POI_GrandTemple" or role not in ("Stone", "StoneTrim"):
        return None
    return assets.load_asset(f"{CITY}/Materials/MI_Temple_{role}")


def place_mesh(name, mats):
    fbx = f"{FBX_DIR}/{name}.fbx"
    if not os.path.exists(fbx):
        fail(f"{name} fbx missing: {fbx}")
        return
    sm = import_mesh(fbx, name)
    if not sm:
        fail(f"{name} import produced no mesh")
        return
    slots = sm.get_editor_property("static_materials")
    names = []
    for idx, slot in enumerate(slots):
        role = str(slot.get_editor_property("material_slot_name")).split(".")[0]
        names.append(role)
        if role not in mats:
            fail(f"{name} slot '{role}' has no role material")
            continue
        sm.set_material(idx, temple_override(name, role) or mats[role])
    if len(slots) > (7 if name == "SM_POI_SkeletonShrine" else 6):
        fail(f"{name} has {len(slots)} slots (max 6; shrine 7)")
    nanite = sm.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", True)
    sm.set_editor_property("nanite_settings", nanite)
    hulls = convex_count(sm)
    if hulls == 0:
        fail(f"{name} has no UCX_ collision")
    assets.save_loaded_asset(sm, False)
    box = sm.get_bounding_box()
    sz = box.max - box.min
    try:
        tris = sm.get_num_triangles(0)
    except Exception:
        tris = -1
    log(f"POI_IMPORT {name} nanite=1 collision={hulls} slots={','.join(names)} size={sz.x:.0f}x{sz.y:.0f}x{sz.z:.0f}cm "
        f"min=({box.min.x:.0f},{box.min.y:.0f},{box.min.z:.0f}) max=({box.max.x:.0f},{box.max.y:.0f},{box.max.z:.0f}) "
        f"tris={tris}")



if not WAT or not WAN:
    raise RuntimeError("engine WorldAligned material functions not found")
if os.environ.get("POI_SKIP_MATS") != "1":
    build_materials()
mats = role_materials()
city_mats = role_materials(city=True)
mats["Rock"] = city_mats["Rock"]     # the Moss Cave's outcrop (place_materials.py gives it its own rock)
only = [s for s in os.environ.get("POI_ONLY", "").split(",") if s]
names = only or sorted(f[:-4] for f in os.listdir(FBX_DIR) if f.lower().endswith(".fbx"))
if os.environ.get("POI_SKIP_MESHES") == "1":     # material tuning only
    names = []
    tsm = assets.load_asset("/Game/World/POI/SM_POI_GrandTemple/SM_POI_GrandTemple")
    if tsm:    # keep the temple on its own MIs without reimporting it (POI_TEMPLE_STOCK=1 puts it back on MI_POI_*)
        for idx, slot in enumerate(tsm.get_editor_property("static_materials")):
            role = str(slot.get_editor_property("material_slot_name")).split(".")[0]
            m2 = None if os.environ.get("POI_TEMPLE_STOCK") == "1" else temple_override("SM_POI_GrandTemple", role)
            m2 = m2 or mats.get(role)
            if m2:
                tsm.set_material(idx, m2)
        assets.save_loaded_asset(tsm, False)
        log("temple slots set")
for n in names:
    place_mesh(n, city_mats if n.startswith("SM_City_") else mats)
log("POI_IMPORT DONE fails=%d" % len(FAILS))
