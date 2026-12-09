"""NAGARA - procedural PBR materials for the Highland Rock Kit, the waterfall cliffs and the obsidian shrine (2026-11-30).

Builds three Cycles materials, each driven by one node group whose Group Inputs (grouped in panels) are the tweakable
look. Every group outputs Base Color, Roughness, Metallic and Normal, which is exactly what bake_and_pack_ue5.py bakes
into T_<Asset>_BC / _N / _ORM.

  MAT_Highland_Granite_Moss      3A boulders, 3C tall cliff walls     (NG_Highland_Granite_Moss)
  MAT_Waterfall_Wet_Basalt       3B waterfall cliffs                  (NG_Waterfall_Wet_Basalt)
  MAT_Obsidian_RoyalGold_Shrine  shrine pedestals, modular archways   (NG_Obsidian_RoyalGold_Shrine)

Rules from the art direction: rock is charcoal / slate / basalt with olive moss on upward faces only; the shrine is black
obsidian with royal gold. Emerald never appears here (it is reserved for the player's Astra energy).

Notes:
  * Textures use Object coordinates (no UV seams). Apply the object's scale first (Ctrl+A > Scale) so 1 unit = 1 m and the
    feature sizes below hold; a different scale just zooms the pattern.
  * Pointiness and the Ambient Occlusion node only work in Cycles. Preview in Cycles, not EEVEE. Pointiness needs dense
    geometry: bake from a high-poly or subdivided mesh for sharp edge wear (see bake_and_pack_ue5.py, "_high" objects).
  * The shrine's gold comes from a Color Attribute named "GoldMask" (paint white where the gold filigree is). For a UV
    trim mask, replace the "GoldMask" Attribute node in the material with an Image Texture and plug it into "Gold Mask".

Run: Blender > Scripting > Open this file > Run Script. With meshes selected, each gets a material by its name
(shrine/arch/pillar/pedestal/obsidian -> obsidian; waterfall/basalt -> basalt; anything else -> granite).
Headless: blender.exe --background my.blend --python build_nagara_materials.py
Re-running rebuilds the node groups in place; objects keep their materials.
Works with Blender 4.x and 5.x.
"""
import bpy

ASSIGN_TO_SELECTED = True
OBSIDIAN_KEYS = ("shrine", "arch", "pillar", "pedestal", "obsidian", "altar", "column")
BASALT_KEYS = ("waterfall", "basalt")


# ------------------------------------------------------------------------------------------------ helpers

def srgb(hex_str, a=1.0):
    """'#RRGGBB' (sRGB, as written in the art spec) -> linear RGBA for node colour sockets."""
    h = hex_str.lstrip("#")

    def lin(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

    return (lin(int(h[0:2], 16)), lin(int(h[2:4], 16)), lin(int(h[4:6], 16)), a)


def _pick(sockets, key):
    """A socket by index, or by name/identifier preferring the enabled one (Mix and Map Range repeat names per type)."""
    if isinstance(key, int):
        return sockets[key]
    named = [s for s in sockets if s.name == key or s.identifier == key]
    for s in named:
        if getattr(s, "enabled", True):
            return s
    if named:
        return named[0]
    raise KeyError(f"no socket '{key}' in {[s.name for s in sockets]}")


class Graph:
    """Builds nodes into frames inside one node tree and wires them up. Values or sockets are accepted wherever an input
    is fed, so the graph code reads like the maths it does."""

    def __init__(self, tree):
        self.t = tree

    def frame(self, label, x, y, color=None):
        f = self.t.nodes.new("NodeFrame")
        f.label = label
        f.label_size = 22
        f.location = (x, y)
        if color:
            f.use_custom_color = True
            f.color = color
        return f

    def node(self, typ, x, y, frame=None, label=None, **props):
        n = self.t.nodes.new(typ)
        for k, v in props.items():
            setattr(n, k, v)
        if frame is not None:
            n.parent = frame
        n.location = (x, y)
        if label:
            n.label = label
        return n

    def feed(self, sock, v):
        if isinstance(v, bpy.types.NodeSocket):
            self.t.links.new(v, sock)
        elif v is not None:
            sock.default_value = v

    @staticmethod
    def o(n, key=0):
        return _pick(n.outputs, key)

    @staticmethod
    def i(n, key=0):
        return _pick(n.inputs, key)

    # --- small building blocks (each returns an output socket)
    def math(self, op, a, b=None, c=None, x=0, y=0, frame=None, clamp=False):
        n = self.node("ShaderNodeMath", x, y, frame, operation=op, use_clamp=clamp)
        self.feed(n.inputs[0], a)
        if b is not None:
            self.feed(n.inputs[1], b)
        if c is not None:
            self.feed(n.inputs[2], c)
        return n.outputs[0]

    def vmath(self, op, a, b=None, x=0, y=0, frame=None, scale=None):
        n = self.node("ShaderNodeVectorMath", x, y, frame, operation=op)
        self.feed(n.inputs[0], a)
        if b is not None:
            self.feed(n.inputs[1], b)
        if scale is not None:
            self.feed(self.i(n, "Scale"), scale)
        return self.o(n, "Vector")

    def combine(self, xv, yv, zv, x=0, y=0, frame=None):
        n = self.node("ShaderNodeCombineXYZ", x, y, frame)
        self.feed(n.inputs[0], xv)
        self.feed(n.inputs[1], yv)
        self.feed(n.inputs[2], zv)
        return n.outputs[0]

    def sep_z(self, v, x=0, y=0, frame=None):
        n = self.node("ShaderNodeSeparateXYZ", x, y, frame)
        self.feed(n.inputs[0], v)
        return self.o(n, "Z")

    def noise(self, vec, scale, detail=4.0, rough=0.55, x=0, y=0, frame=None, label=None, distortion=0.0):
        n = self.node("ShaderNodeTexNoise", x, y, frame, label)
        self.feed(self.i(n, "Vector"), vec)
        self.feed(self.i(n, "Scale"), scale)
        self.feed(self.i(n, "Detail"), detail)
        self.feed(self.i(n, "Roughness"), rough)
        self.feed(self.i(n, "Distortion"), distortion)
        return n

    def voronoi(self, vec, scale, feature="DISTANCE_TO_EDGE", x=0, y=0, frame=None, label=None, randomness=1.0):
        n = self.node("ShaderNodeTexVoronoi", x, y, frame, label, feature=feature)
        self.feed(self.i(n, "Vector"), vec)
        self.feed(self.i(n, "Scale"), scale)
        self.feed(self.i(n, "Randomness"), randomness)
        return self.o(n, "Distance")

    def maprange(self, v, f0, f1, t0=0.0, t1=1.0, x=0, y=0, frame=None, label=None, smooth=False):
        n = self.node("ShaderNodeMapRange", x, y, frame, label, data_type="FLOAT", clamp=True)
        if smooth:
            n.interpolation_type = "SMOOTHSTEP"
        self.feed(self.i(n, "Value"), v)
        self.feed(self.i(n, "From Min"), f0)
        self.feed(self.i(n, "From Max"), f1)
        self.feed(self.i(n, "To Min"), t0)
        self.feed(self.i(n, "To Max"), t1)
        return self.o(n, "Result")

    def mix_color(self, fac, a, b, blend="MIX", x=0, y=0, frame=None, label=None):
        n = self.node("ShaderNodeMix", x, y, frame, label, data_type="RGBA", blend_type=blend, clamp_factor=True)
        self.feed(self.i(n, "Factor"), fac)
        self.feed(self.i(n, "A"), a)
        self.feed(self.i(n, "B"), b)
        return self.o(n, "Result")

    def mix_float(self, fac, a, b, x=0, y=0, frame=None, label=None):
        n = self.node("ShaderNodeMix", x, y, frame, label, data_type="FLOAT", clamp_factor=True)
        self.feed(self.i(n, "Factor"), fac)
        self.feed(self.i(n, "A"), a)
        self.feed(self.i(n, "B"), b)
        return self.o(n, "Result")

    def bump(self, height, strength, distance, x=0, y=0, frame=None):
        n = self.node("ShaderNodeBump", x, y, frame)
        self.feed(self.i(n, "Strength"), strength)
        self.feed(self.i(n, "Distance"), distance)
        self.feed(self.i(n, "Height"), height)
        return self.o(n, "Normal")


SOCKET_TYPES = {"COLOR": "NodeSocketColor", "FLOAT": "NodeSocketFloat", "VECTOR": "NodeSocketVector"}


def new_group(name, inputs, outputs):
    """(Re)build a shader node group. inputs: (panel, name, type, default, min, max); outputs: (name, type).
    Returns the Graph, the Group Input node and the Group Output node."""
    ng = bpy.data.node_groups.get(name)
    if ng is None:
        ng = bpy.data.node_groups.new(name, "ShaderNodeTree")
    ng.nodes.clear()
    ng.interface.clear()
    panels = {}
    for panel, sname, typ, default, lo, hi in inputs:
        s = ng.interface.new_socket(name=sname, in_out="INPUT", socket_type=SOCKET_TYPES[typ])
        s.default_value = default
        if typ == "FLOAT":
            s.min_value, s.max_value = lo, hi
        try:  # panels keep the long input list readable (Blender 4.0+); skipped quietly if this build differs
            if panel not in panels:
                panels[panel] = ng.interface.new_panel(panel)
            ng.interface.move_to_parent(s, panels[panel], len(panels[panel].interface_items))
        except Exception:
            pass
    for sname, typ in outputs:
        ng.interface.new_socket(name=sname, in_out="OUTPUT", socket_type=SOCKET_TYPES[typ])
    g = Graph(ng)
    gi = g.node("NodeGroupInput", -2200, 0)
    go = g.node("NodeGroupOutput", 1900, 0)
    return g, gi, go


OUTPUTS = [("Base Color", "COLOR"), ("Roughness", "FLOAT"), ("Metallic", "FLOAT"), ("Normal", "VECTOR"),
           ("Height", "FLOAT"), ("Mask", "FLOAT")]

FRAME_COORD = (0.20, 0.20, 0.28)
FRAME_SHAPE = (0.22, 0.26, 0.22)
FRAME_SURF = (0.28, 0.24, 0.18)
FRAME_MASK = (0.18, 0.26, 0.20)
FRAME_OUT = (0.26, 0.20, 0.26)


def coords(g, gi, scale_name="Texture Scale"):
    """Object-space position (metres) times the group's texture scale, plus a low-frequency warp for organic breakup."""
    f = g.frame("Coordinates (Object space, no UV seams)", -1900, 600, FRAME_COORD)
    tc = g.node("ShaderNodeTexCoord", -1850, 500, f)
    P = g.vmath("SCALE", g.o(tc, "Object"), x=-1650, y=500, frame=f, scale=g.o(gi, scale_name))
    wn = g.noise(P, 0.8, 3.0, 0.5, x=-1650, y=300, frame=f, label="Warp noise")
    warp = g.vmath("SUBTRACT", g.o(wn, "Color"), (0.5, 0.5, 0.5), x=-1450, y=300, frame=f)
    return tc, P, warp


# ------------------------------------------------------------------------------------------------ 1. granite + moss

def build_granite_group():
    I = [
        ("Colors", "Rock Color", "COLOR", srgb("#2E3133"), 0, 1),
        ("Colors", "Rock Color Light", "COLOR", srgb("#4A4D4F"), 0, 1),
        ("Colors", "Crevice Color", "COLOR", srgb("#121314"), 0, 1),
        ("Colors", "Moss Color", "COLOR", srgb("#3B4A2B"), 0, 1),
        ("Colors", "Moss Color Dark", "COLOR", srgb("#2A3520"), 0, 1),
        ("Pattern", "Texture Scale", "FLOAT", 1.0, 0.01, 100.0),
        ("Pattern", "Strata Scale", "FLOAT", 0.6, 0.01, 20.0),
        ("Pattern", "Strata Stretch Z", "FLOAT", 3.0, 0.1, 10.0),
        ("Pattern", "Fracture Scale", "FLOAT", 2.5, 0.01, 50.0),
        ("Pattern", "Grit Scale", "FLOAT", 40.0, 1.0, 500.0),
        ("Pattern", "Crack Width", "FLOAT", 0.06, 0.0, 0.5),
        ("Relief", "Bump Strength", "FLOAT", 0.6, 0.0, 1.0),
        ("Relief", "Bump Distance", "FLOAT", 0.05, 0.0, 1.0),
        ("Relief", "Edge Wear", "FLOAT", 0.35, 0.0, 1.0),
        ("Relief", "AO Distance", "FLOAT", 0.4, 0.0, 5.0),
        ("Moss", "Moss Amount", "FLOAT", 0.6, 0.0, 1.0),
        ("Moss", "Moss Min Up (cos slope)", "FLOAT", 0.707, 0.0, 1.0),
        ("Moss", "Moss Softness", "FLOAT", 0.10, 0.001, 0.5),
        ("Moss", "Moss Breakup Scale", "FLOAT", 3.0, 0.1, 50.0),
        ("Roughness", "Rock Roughness Min", "FLOAT", 0.65, 0.0, 1.0),
        ("Roughness", "Rock Roughness Max", "FLOAT", 0.85, 0.0, 1.0),
        ("Roughness", "Moss Roughness", "FLOAT", 0.92, 0.0, 1.0),
    ]
    g, gi, go = new_group("NG_Highland_Granite_Moss", I, OUTPUTS)
    G = lambda n: g.o(gi, n)
    tc, P, warp = coords(g, gi)

    # --- rock shape: macro strata slabs, mid fractures, micro grit
    f = g.frame("Rock layers: macro strata / mid fractures / micro grit", -1300, 900, FRAME_SHAPE)
    Ps = g.vmath("MULTIPLY", P, g.combine(1.0, 1.0, G("Strata Stretch Z"), -1250, 650, f), x=-1050, y=800, frame=f)
    PsW = g.vmath("ADD", Ps, g.vmath("SCALE", warp, x=-1050, y=650, frame=f, scale=0.35), x=-850, y=800, frame=f)
    macro = g.o(g.noise(Ps, G("Strata Scale"), 5.0, 0.55, x=-850, y=600, frame=f, label="Macro slabs"), "Fac")
    strata = g.voronoi(PsW, G("Strata Scale"), x=-650, y=800, frame=f, label="Strata breaks (distance to edge)")
    PW = g.vmath("ADD", P, g.vmath("SCALE", warp, x=-1050, y=450, frame=f, scale=0.3), x=-850, y=400, frame=f)
    frac = g.voronoi(PW, G("Fracture Scale"), x=-650, y=450, frame=f, label="Jagged fractures (distance to edge)")
    grit = g.o(g.noise(P, G("Grit Scale"), 10.0, 0.65, x=-650, y=200, frame=f, label="Mineral grit"), "Fac")

    wave = g.node("ShaderNodeTexWave", -650, -50, f, "Strata bands (wave along Z)", wave_type="BANDS", bands_direction="Z")
    g.feed(g.i(wave, "Vector"), PW)
    g.feed(g.i(wave, "Scale"), g.math("MULTIPLY", G("Strata Scale"), 1.5, x=-850, y=-100, frame=f))
    g.feed(g.i(wave, "Distortion"), 6.0)
    g.feed(g.i(wave, "Detail"), 3.0)
    bands = g.o(wave, "Fac")

    f = g.frame("Cracks & crevices: only in patches, so no cell network (drive bump and dark albedo)", -400, 900, FRAME_SHAPE)
    crackA = g.maprange(strata, 0.0, G("Crack Width"), 1.0, 0.0, x=-350, y=800, frame=f, label="Strata crack", smooth=True)
    crackB = g.maprange(frac, 0.0, g.math("MULTIPLY", G("Crack Width"), 0.6, x=-350, y=500, frame=f), 1.0, 0.0, x=-350, y=650,
                        frame=f, label="Fracture crack", smooth=True)
    visA = g.maprange(g.o(g.noise(P, 0.9, 3.0, 0.5, x=-350, y=350, frame=f, label="Where strata crack"), "Fac"), 0.42, 0.56,
                      x=-150, y=350, frame=f, smooth=True)
    visB = g.maprange(g.o(g.noise(PW, 1.6, 3.0, 0.5, x=-350, y=150, frame=f, label="Where it fractures"), "Fac"), 0.5, 0.62,
                      x=-150, y=150, frame=f, smooth=True)
    crevice = g.math("MAXIMUM", g.math("MULTIPLY", crackA, visA, x=50, y=800, frame=f),
                     g.math("MULTIPLY", crackB, visB, x=50, y=600, frame=f), x=250, y=700, frame=f)
    solid = g.math("SUBTRACT", 1.0, crevice, x=450, y=700, frame=f)
    h = g.math("MULTIPLY_ADD", macro, 0.45, g.math("MULTIPLY_ADD", bands, 0.15, g.math("MULTIPLY", grit, 0.12, x=50, y=450, frame=f),
                                                  x=250, y=400, frame=f), x=250, y=500, frame=f)
    height_rock = g.math("MULTIPLY_ADD", solid, 0.45, h, x=450, y=550, frame=f)

    # --- edge wear and occlusion
    f = g.frame("Edge wear (Pointiness) & crevice occlusion (AO 0.4)", -400, 200, FRAME_SURF)
    geo = g.node("ShaderNodeNewGeometry", -350, 100, f)
    edge = g.maprange(g.o(geo, "Pointiness"), 0.5, 0.58, x=-150, y=100, frame=f, label="Exposed edges")
    ao = g.node("ShaderNodeAmbientOcclusion", -150, -150, f, only_local=True, samples=16)
    g.feed(g.i(ao, "Distance"), G("AO Distance"))
    occl = g.math("SUBTRACT", 1.0, g.o(ao, "AO"), x=50, y=-150, frame=f)

    # --- rock albedo
    f = g.frame("Rock albedo", 650, 900, FRAME_SURF)
    var = g.math("MULTIPLY_ADD", g.maprange(macro, 0.35, 0.75, x=700, y=800, frame=f), 0.6,
                 g.math("MULTIPLY_ADD", bands, 0.25, g.math("MULTIPLY", grit, 0.15, x=700, y=600, frame=f), x=700, y=700, frame=f),
                 x=900, y=750, frame=f)
    c1 = g.mix_color(var, G("Rock Color"), G("Rock Color Light"), x=1100, y=800, frame=f, label="Granite variation")
    c2 = g.mix_color(g.math("MULTIPLY", edge, G("Edge Wear"), x=900, y=550, frame=f), c1, G("Rock Color Light"), "SCREEN",
                     x=1300, y=750, frame=f, label="Lighten exposed edges")
    dark = g.math("MAXIMUM", crevice, g.math("MULTIPLY", occl, 0.85, x=900, y=400, frame=f), x=1100, y=450, frame=f)
    rock = g.mix_color(dark, c2, G("Crevice Color"), x=1500, y=700, frame=f, label="Darken crevices")

    # --- moss on upward faces
    f = g.frame("Moss mask: world-up normal (slope < 45 deg) x breakup noise", 650, 200, FRAME_MASK)
    up_z = g.sep_z(g.o(geo, "Normal"), x=700, y=100, frame=f)
    lo = g.math("SUBTRACT", G("Moss Min Up (cos slope)"), G("Moss Softness"), x=700, y=-50, frame=f)
    hi = g.math("ADD", G("Moss Min Up (cos slope)"), G("Moss Softness"), x=700, y=-200, frame=f)
    up = g.maprange(up_z, lo, hi, x=900, y=50, frame=f, label="Faces up", smooth=True)
    bn = g.o(g.noise(P, G("Moss Breakup Scale"), 6.0, 0.6, x=900, y=-200, frame=f, label="Moss breakup"), "Fac")
    thr = g.math("SUBTRACT", 1.0, G("Moss Amount"), x=1100, y=-300, frame=f)
    brk = g.maprange(bn, g.math("SUBTRACT", thr, 0.08, x=1100, y=-150, frame=f), g.math("ADD", thr, 0.08, x=1100, y=-450, frame=f),
                     x=1300, y=-200, frame=f, label="Breakup", smooth=True)
    moss = g.math("MULTIPLY", up, brk, x=1500, y=0, frame=f, clamp=True)
    moss_col = g.mix_color(grit, G("Moss Color Dark"), G("Moss Color"), x=1500, y=-250, frame=f, label="Moss tone")

    # --- outputs
    f = g.frame("Output (BC / Roughness / Metallic / Normal)", 1650, 900, FRAME_OUT)
    color = g.mix_color(moss, rock, moss_col, x=1700, y=700, frame=f, label="Rock + moss")
    rr = g.maprange(grit, 0.0, 1.0, G("Rock Roughness Min"), G("Rock Roughness Max"), x=1700, y=450, frame=f)
    rr = g.mix_float(g.math("MULTIPLY", crevice, 0.6, x=1700, y=250, frame=f), rr, G("Rock Roughness Max"), x=1700, y=150, frame=f)
    rough = g.mix_float(moss, rr, G("Moss Roughness"), x=1700, y=-50, frame=f, label="Moss is matte")
    height = g.mix_float(g.math("MULTIPLY", moss, 0.7, x=1700, y=-250, frame=f), height_rock,
                         g.math("MULTIPLY_ADD", bn, 0.15, 0.6, x=1700, y=-400, frame=f), x=1700, y=-550, frame=f, label="Moss softens relief")
    nrm = g.bump(height, G("Bump Strength"), G("Bump Distance"), x=1700, y=-750, frame=f)
    metal = g.o(g.node("ShaderNodeValue", 1700, -950, f, label="Metallic 0"), 0)
    metal.default_value = 0.0
    for name, sock in (("Base Color", color), ("Roughness", rough), ("Metallic", metal), ("Normal", nrm),
                       ("Height", height), ("Mask", moss)):
        g.feed(g.i(go, name), sock)
    return g.t


# ------------------------------------------------------------------------------------------------ 2. wet basalt

def build_basalt_group():
    I = [
        ("Colors", "Basalt Color", "COLOR", srgb("#1A1C1E"), 0, 1),
        ("Colors", "Basalt Color Light", "COLOR", srgb("#2E3133"), 0, 1),
        ("Colors", "Crevice Color", "COLOR", srgb("#0C0D0E"), 0, 1),
        ("Colors", "Wet Moss Color", "COLOR", srgb("#26331C"), 0, 1),
        ("Pattern", "Texture Scale", "FLOAT", 1.0, 0.01, 100.0),
        ("Pattern", "Column Scale", "FLOAT", 1.6, 0.01, 50.0),
        ("Pattern", "Column Stretch Z", "FLOAT", 0.12, 0.01, 2.0),
        ("Pattern", "Ledge Scale", "FLOAT", 0.6, 0.01, 50.0),
        ("Pattern", "Gully Scale", "FLOAT", 2.0, 0.01, 50.0),
        ("Pattern", "Grit Scale", "FLOAT", 50.0, 1.0, 500.0),
        ("Pattern", "Crack Width", "FLOAT", 0.05, 0.0, 0.5),
        ("Relief", "Bump Strength", "FLOAT", 0.7, 0.0, 1.0),
        ("Relief", "Bump Distance", "FLOAT", 0.05, 0.0, 1.0),
        ("Wetness", "Wet Bottom (0-1 height)", "FLOAT", 0.0, 0.0, 1.0),
        ("Wetness", "Wet Top (0-1 height)", "FLOAT", 0.45, 0.0, 1.0),
        ("Wetness", "Wet Streak Coverage", "FLOAT", 0.25, 0.0, 1.0),
        ("Wetness", "Wet Darken", "FLOAT", 0.40, 0.0, 1.0),
        ("Moss", "Moss Amount", "FLOAT", 0.5, 0.0, 1.0),
        ("Moss", "Moss Min Up (cos slope)", "FLOAT", 0.6, 0.0, 1.0),
        ("Roughness", "Dry Roughness Min", "FLOAT", 0.65, 0.0, 1.0),
        ("Roughness", "Dry Roughness Max", "FLOAT", 0.80, 0.0, 1.0),
        ("Roughness", "Wet Roughness Min", "FLOAT", 0.08, 0.0, 1.0),
        ("Roughness", "Wet Roughness Max", "FLOAT", 0.22, 0.0, 1.0),
        ("Roughness", "Moss Roughness", "FLOAT", 0.55, 0.0, 1.0),
    ]
    g, gi, go = new_group("NG_Waterfall_Wet_Basalt", I, OUTPUTS)
    G = lambda n: g.o(gi, n)
    tc, P, warp = coords(g, gi)

    f = g.frame("Basalt: vertical columns / ledge breaks / rain gullies / grit", -1300, 900, FRAME_SHAPE)
    Pc = g.vmath("MULTIPLY", P, g.combine(1.0, 1.0, G("Column Stretch Z"), -1250, 650, f), x=-1050, y=800, frame=f)
    Pc = g.vmath("ADD", Pc, g.vmath("SCALE", warp, x=-1050, y=650, frame=f, scale=0.2), x=-850, y=800, frame=f)
    cols = g.voronoi(Pc, G("Column Scale"), x=-650, y=800, frame=f, label="Columnar joints")
    Pl = g.vmath("MULTIPLY", P, (1.0, 1.0, 3.0), x=-1050, y=450, frame=f)
    Pl = g.vmath("ADD", Pl, g.vmath("SCALE", warp, x=-1050, y=300, frame=f, scale=0.4), x=-850, y=450, frame=f)
    ledges = g.voronoi(Pl, G("Ledge Scale"), x=-650, y=450, frame=f, label="Horizontal ledge breaks")
    Pg = g.vmath("MULTIPLY", P, (1.0, 1.0, 0.08), x=-1050, y=150, frame=f)
    gully = g.o(g.noise(Pg, G("Gully Scale"), 4.0, 0.5, x=-850, y=150, frame=f, label="Rain-erosion gullies (Z-stretched)"), "Fac")
    grit = g.o(g.noise(P, G("Grit Scale"), 10.0, 0.6, x=-650, y=100, frame=f, label="Grit"), "Fac")

    f = g.frame("Cracks & relief", -400, 900, FRAME_SHAPE)
    crackA = g.maprange(cols, 0.0, G("Crack Width"), 1.0, 0.0, x=-350, y=800, frame=f, label="Column joint", smooth=True)
    crackB = g.maprange(ledges, 0.0, g.math("MULTIPLY", G("Crack Width"), 1.5, x=-350, y=550, frame=f), 1.0, 0.0, x=-150, y=550,
                        frame=f, label="Ledge break", smooth=True)
    # joints run long and unbroken; ledge breaks only in patches, so the face never reads as a brick grid
    visB = g.maprange(g.o(g.noise(P, 0.7, 3.0, 0.5, x=-350, y=350, frame=f, label="Where ledges break"), "Fac"), 0.5, 0.62,
                      x=-150, y=350, frame=f, smooth=True)
    crevice = g.math("MAXIMUM", crackA, g.math("MULTIPLY", crackB, visB, x=50, y=500, frame=f), x=50, y=700, frame=f)
    solid = g.math("SUBTRACT", 1.0, crevice, x=250, y=700, frame=f)
    gul = g.maprange(gully, 0.35, 0.7, x=-150, y=300, frame=f, label="Gully depth")
    height = g.math("MULTIPLY_ADD", solid, 0.5, g.math("MULTIPLY_ADD", gul, 0.25, g.math("MULTIPLY", grit, 0.1, x=50, y=200, frame=f),
                    x=250, y=300, frame=f), x=450, y=450, frame=f)

    f = g.frame("Wetness: splash-zone height gradient + vertical streaks", -400, 100, FRAME_MASK)
    gz = g.sep_z(g.o(tc, "Generated"), x=-350, y=0, frame=f)  # 0 at the object's bottom, 1 at its top
    hw = g.maprange(gz, G("Wet Top (0-1 height)"), G("Wet Bottom (0-1 height)"), x=-150, y=0, frame=f, label="Lower = wetter", smooth=True)
    sn = g.o(g.noise(g.vmath("MULTIPLY", P, (1.0, 1.0, 0.04), x=-350, y=-250, frame=f), 4.0, 3.0, 0.5, x=-150, y=-250, frame=f,
                     label="Vertical streaks"), "Fac")
    thr = g.math("SUBTRACT", 1.0, G("Wet Streak Coverage"), x=-150, y=-450, frame=f)
    streak = g.maprange(sn, g.math("SUBTRACT", thr, 0.05, x=50, y=-350, frame=f), g.math("ADD", thr, 0.05, x=50, y=-500, frame=f),
                        x=250, y=-300, frame=f, label="Streak mask", smooth=True)
    screen = g.math("SUBTRACT", g.math("ADD", hw, streak, x=250, y=0, frame=f), g.math("MULTIPLY", hw, streak, x=250, y=-150, frame=f),
                    x=450, y=-50, frame=f)
    wet = g.math("MULTIPLY_ADD", crevice, 0.15, screen, x=650, y=-50, frame=f, clamp=True)

    f = g.frame("Basalt albedo, wet darkening, dark wet moss", 650, 900, FRAME_SURF)
    dry = g.mix_color(g.maprange(grit, 0.3, 0.75, x=700, y=800, frame=f), G("Basalt Color"), G("Basalt Color Light"), x=900, y=800,
                      frame=f, label="Basalt variation")
    dry = g.mix_color(crevice, dry, G("Crevice Color"), x=1100, y=800, frame=f, label="Darken cracks")
    k = g.math("SUBTRACT", 1.0, g.math("MULTIPLY", wet, G("Wet Darken"), x=900, y=550, frame=f), x=1100, y=550, frame=f)
    wetcol = g.vmath("SCALE", dry, x=1300, y=700, frame=f, scale=k)
    geo = g.node("ShaderNodeNewGeometry", 700, 300, f)
    up = g.maprange(g.sep_z(g.o(geo, "Normal"), x=900, y=300, frame=f),
                    g.math("SUBTRACT", G("Moss Min Up (cos slope)"), 0.15, x=900, y=150, frame=f),
                    g.math("ADD", G("Moss Min Up (cos slope)"), 0.15, x=900, y=0, frame=f), x=1100, y=250, frame=f, smooth=True)
    bn = g.o(g.noise(P, 3.0, 6.0, 0.6, x=1100, y=50, frame=f, label="Moss breakup"), "Fac")
    mthr = g.math("SUBTRACT", 1.0, G("Moss Amount"), x=1100, y=-150, frame=f)
    brk = g.maprange(bn, g.math("SUBTRACT", mthr, 0.1, x=1300, y=-100, frame=f), g.math("ADD", mthr, 0.1, x=1300, y=-250, frame=f),
                     x=1300, y=50, frame=f, smooth=True)
    moss = g.math("MULTIPLY", g.math("MAXIMUM", up, g.math("MULTIPLY", crevice, 0.6, x=1300, y=300, frame=f), x=1500, y=300, frame=f),
                  brk, x=1500, y=100, frame=f, clamp=True)
    moss_col = g.mix_color(grit, g.vmath("SCALE", G("Wet Moss Color"), x=1300, y=-400, frame=f, scale=0.6), G("Wet Moss Color"),
                           x=1500, y=-150, frame=f, label="Moss tone")

    f = g.frame("Output (BC / Roughness / Metallic / Normal)", 1650, 900, FRAME_OUT)
    color = g.mix_color(moss, wetcol, moss_col, x=1700, y=700, frame=f, label="Basalt + moss")
    dr = g.maprange(grit, 0.0, 1.0, G("Dry Roughness Min"), G("Dry Roughness Max"), x=1700, y=500, frame=f)
    wr = g.maprange(grit, 0.0, 1.0, G("Wet Roughness Min"), G("Wet Roughness Max"), x=1700, y=300, frame=f)
    rough = g.mix_float(wet, dr, wr, x=1700, y=100, frame=f, label="Wet streaks are glossy")
    rough = g.mix_float(moss, rough, G("Moss Roughness"), x=1700, y=-100, frame=f)
    nrm = g.bump(height, G("Bump Strength"), G("Bump Distance"), x=1700, y=-300, frame=f)
    metal = g.o(g.node("ShaderNodeValue", 1700, -500, f, label="Metallic 0"), 0)
    metal.default_value = 0.0
    for name, sock in (("Base Color", color), ("Roughness", rough), ("Metallic", metal), ("Normal", nrm),
                       ("Height", height), ("Mask", wet)):
        g.feed(g.i(go, name), sock)
    return g.t


# ------------------------------------------------------------------------------------------------ 3. obsidian + royal gold

def build_obsidian_group():
    I = [
        ("Colors", "Obsidian Color", "COLOR", srgb("#141518"), 0, 1),
        ("Colors", "Obsidian Color Light", "COLOR", srgb("#222428"), 0, 1),
        ("Colors", "Dust Color", "COLOR", srgb("#3A3936"), 0, 1),
        ("Colors", "Gold Color", "COLOR", srgb("#C89B3C"), 0, 1),
        ("Colors", "Tarnish Color", "COLOR", srgb("#4A3518"), 0, 1),
        ("Gold", "Gold Mask", "FLOAT", 0.0, 0.0, 1.0),
        ("Gold", "Gold Metallic", "FLOAT", 0.98, 0.0, 1.0),
        ("Gold", "Gold Roughness Min", "FLOAT", 0.25, 0.0, 1.0),
        ("Gold", "Gold Roughness Max", "FLOAT", 0.40, 0.0, 1.0),
        ("Gold", "Tarnish Amount", "FLOAT", 0.6, 0.0, 1.0),
        ("Gold", "Filigree Amount", "FLOAT", 0.85, 0.0, 1.0),
        ("Gold", "Filigree Scale", "FLOAT", 4.0, 0.5, 100.0),
        ("Pattern", "Texture Scale", "FLOAT", 1.0, 0.01, 100.0),
        ("Pattern", "Chip Scale", "FLOAT", 6.0, 0.1, 100.0),
        ("Pattern", "Chip Coverage", "FLOAT", 0.45, 0.0, 1.0),
        ("Pattern", "Grit Scale", "FLOAT", 60.0, 1.0, 500.0),
        ("Relief", "Bump Strength", "FLOAT", 0.35, 0.0, 1.0),
        ("Relief", "Bump Distance", "FLOAT", 0.02, 0.0, 1.0),
        ("Relief", "Dust Amount", "FLOAT", 0.6, 0.0, 1.0),
        ("Relief", "AO Distance", "FLOAT", 0.15, 0.0, 5.0),
        ("Roughness", "Obsidian Roughness Min", "FLOAT", 0.22, 0.0, 1.0),
        ("Roughness", "Obsidian Roughness Max", "FLOAT", 0.45, 0.0, 1.0),
        ("Roughness", "Dust Roughness", "FLOAT", 0.75, 0.0, 1.0),
    ]
    g, gi, go = new_group("NG_Obsidian_RoyalGold_Shrine", I, OUTPUTS)
    G = lambda n: g.o(gi, n)
    tc, P, warp = coords(g, gi)

    f = g.frame("Conchoidal chips (curved facets with sharp rims)", -1300, 900, FRAME_SHAPE)
    Pw = g.vmath("ADD", P, g.vmath("SCALE", warp, x=-1250, y=650, frame=f, scale=0.1), x=-1050, y=800, frame=f)
    f1 = g.voronoi(Pw, G("Chip Scale"), feature="SMOOTH_F1", x=-850, y=850, frame=f, label="Chip dish (smooth F1)")
    rim = g.voronoi(Pw, G("Chip Scale"), x=-850, y=550, frame=f, label="Chip rims (distance to edge)")
    rimm = g.maprange(rim, 0.0, 0.05, 1.0, 0.0, x=-650, y=550, frame=f, label="Rim lines", smooth=True)
    cn = g.o(g.noise(P, 1.5, 3.0, 0.5, x=-850, y=250, frame=f, label="Where it is chipped"), "Fac")
    cthr = g.math("SUBTRACT", 1.0, G("Chip Coverage"), x=-650, y=150, frame=f)
    chipped = g.maprange(cn, g.math("SUBTRACT", cthr, 0.04, x=-450, y=100, frame=f), g.math("ADD", cthr, 0.04, x=-450, y=-50, frame=f),
                         x=-450, y=250, frame=f, smooth=True)
    grit = g.o(g.noise(P, G("Grit Scale"), 8.0, 0.6, x=-650, y=-100, frame=f, label="Fine grain"), "Fac")
    dish = g.math("MULTIPLY", g.math("POWER", f1, 0.5, x=-650, y=850, frame=f), chipped, x=-450, y=800, frame=f)

    f = g.frame("Dust in carvings (AO + concave Pointiness) / gold mask", -400, 900, FRAME_MASK)
    geo = g.node("ShaderNodeNewGeometry", -350, 800, f)
    ao = g.node("ShaderNodeAmbientOcclusion", -350, 550, f, only_local=True, samples=16)
    g.feed(g.i(ao, "Distance"), G("AO Distance"))
    occl = g.math("SUBTRACT", 1.0, g.o(ao, "AO"), x=-150, y=550, frame=f)
    concave = g.maprange(g.o(geo, "Pointiness"), 0.5, 0.44, x=-150, y=800, frame=f, label="Concave")
    dust = g.math("MULTIPLY", g.math("MULTIPLY_ADD", occl, 1.2, g.math("MULTIPLY", concave, 0.5, x=50, y=800, frame=f), x=50, y=600,
                                     frame=f), G("Dust Amount"), x=250, y=650, frame=f, clamp=True)
    band = g.math("MINIMUM", g.math("MAXIMUM", G("Gold Mask"), 0.0, x=-150, y=300, frame=f), 1.0, x=50, y=300, frame=f)
    # inside the painted band the gold is a swirling filigree inlaid in carved obsidian, not flat paint
    fil = g.node("ShaderNodeTexWave", -350, -100, f, "Filigree swirls", wave_type="RINGS")
    g.feed(g.i(fil, "Vector"), P)
    g.feed(g.i(fil, "Scale"), G("Filigree Scale"))
    g.feed(g.i(fil, "Distortion"), 6.0)
    g.feed(g.i(fil, "Detail"), 1.5)
    # thin raised lines (the top third of each ring), so dark carved obsidian shows between the gold swirls
    swirl = g.maprange(g.o(fil, "Fac"), 0.64, 0.74, x=-150, y=-100, frame=f, label="Filigree lines", smooth=True)
    gm = g.math("MULTIPLY", band, g.mix_float(G("Filigree Amount"), 1.0, swirl, x=50, y=-100, frame=f), x=250, y=300, frame=f)
    tarnish = g.math("MULTIPLY", g.math("MULTIPLY_ADD", occl, 1.5, g.math("MULTIPLY", grit, 0.15, x=50, y=100, frame=f), x=250, y=150,
                                        frame=f), G("Tarnish Amount"), x=450, y=150, frame=f, clamp=True)

    f = g.frame("Obsidian and gold surfaces", 650, 900, FRAME_SURF)
    obs = g.mix_color(g.maprange(g.o(g.noise(P, 1.2, 4.0, 0.5, x=700, y=800, frame=f), "Fac"), 0.35, 0.7, x=900, y=800, frame=f),
                      G("Obsidian Color"), G("Obsidian Color Light"), x=1100, y=800, frame=f, label="Obsidian tone")
    obs = g.mix_color(g.math("MULTIPLY", g.math("MULTIPLY", rimm, chipped, x=900, y=600, frame=f), 0.35, x=1100, y=600, frame=f), obs,
                      G("Obsidian Color Light"), "SCREEN", x=1300, y=750, frame=f, label="Lit chip rims")
    obs = g.mix_color(dust, obs, G("Dust Color"), x=1500, y=750, frame=f, label="Dust in carvings")
    gold = g.mix_color(tarnish, G("Gold Color"), G("Tarnish Color"), x=1300, y=400, frame=f, label="Tarnished bronze in recesses")

    f = g.frame("Output (BC / Roughness / Metallic / Normal)", 1650, 900, FRAME_OUT)
    color = g.mix_color(gm, obs, gold, x=1700, y=700, frame=f, label="Obsidian + gold inlay")
    orr = g.maprange(grit, 0.0, 1.0, G("Obsidian Roughness Min"), G("Obsidian Roughness Max"), x=1700, y=500, frame=f)
    orr = g.mix_float(dust, orr, G("Dust Roughness"), x=1700, y=300, frame=f, label="Matte dust")
    grr = g.maprange(grit, 0.0, 1.0, G("Gold Roughness Min"), G("Gold Roughness Max"), x=1700, y=100, frame=f)
    grr = g.mix_float(g.math("MULTIPLY", tarnish, 0.5, x=1500, y=-50, frame=f), grr, 0.6, x=1700, y=-100, frame=f)
    rough = g.mix_float(gm, orr, grr, x=1700, y=-300, frame=f)
    metal = g.math("MULTIPLY", g.math("MULTIPLY", gm, G("Gold Metallic"), x=1500, y=-500, frame=f),
                   g.math("MULTIPLY_ADD", tarnish, -0.35, 1.0, x=1500, y=-650, frame=f), x=1700, y=-550, frame=f, clamp=True)
    h = g.math("SUBTRACT", 0.5, g.math("MULTIPLY", dish, 0.35, x=1500, y=-850, frame=f), x=1700, y=-800, frame=f)
    h = g.math("SUBTRACT", h, g.math("MULTIPLY", g.math("MULTIPLY", rimm, chipped, x=1500, y=-1000, frame=f), 0.08, x=1500, y=-1150,
                                     frame=f), x=1700, y=-950, frame=f)
    h = g.math("MULTIPLY_ADD", grit, 0.03, g.math("MULTIPLY_ADD", gm, 0.06, h, x=1700, y=-1100, frame=f), x=1700, y=-1250, frame=f)
    nrm = g.bump(h, G("Bump Strength"), G("Bump Distance"), x=1700, y=-1450, frame=f)
    for name, sock in (("Base Color", color), ("Roughness", rough), ("Metallic", metal), ("Normal", nrm),
                       ("Height", h), ("Mask", gm)):
        g.feed(g.i(go, name), sock)
    return g.t


# ------------------------------------------------------------------------------------------------ materials

def make_material(name, group, viewport, gold_attribute=False):
    """A material whose Principled BSDF is fed entirely by the group (rebuilt in place so assignments survive)."""
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    try:
        mat.use_nodes = True  # always on (and deprecated) in Blender 5
    except Exception:
        pass
    g = Graph(mat.node_tree)
    g.t.nodes.clear()
    out = g.node("ShaderNodeOutputMaterial", 500, 0)
    bsdf = g.node("ShaderNodeBsdfPrincipled", 150, 0)
    grp = g.node("ShaderNodeGroup", -250, 0, label=group.name)
    grp.node_tree = group
    grp.width = 260
    for s in ("Base Color", "Roughness", "Metallic", "Normal"):
        g.feed(g.i(bsdf, s), g.o(grp, s))
    g.feed(g.i(out, "Surface"), g.o(bsdf, "BSDF"))
    if gold_attribute:
        attr = g.node("ShaderNodeAttribute", -550, -150, label="GoldMask (paint white = gold)", attribute_name="GoldMask")
        g.feed(g.i(grp, "Gold Mask"), g.o(attr, "Fac"))
    mat.diffuse_color = viewport  # solid-view colour only; the look is in the nodes
    return mat


def build_all():
    gran = make_material("MAT_Highland_Granite_Moss", build_granite_group(), srgb("#2E3133"))
    bas = make_material("MAT_Waterfall_Wet_Basalt", build_basalt_group(), srgb("#1A1C1E"))
    obs = make_material("MAT_Obsidian_RoyalGold_Shrine", build_obsidian_group(), srgb("#16181B"), gold_attribute=True)
    return {"granite": gran, "basalt": bas, "obsidian": obs}


def material_for(obj_name, mats):
    n = obj_name.lower()
    if any(k in n for k in OBSIDIAN_KEYS):
        return mats["obsidian"]
    if any(k in n for k in BASALT_KEYS):
        return mats["basalt"]
    return mats["granite"]


def assign(objects, mats):
    for obj in objects:
        if obj.type != "MESH":
            continue
        mat = material_for(obj.name, mats)
        obj.data.materials.clear()
        obj.data.materials.append(mat)
        print(f"NAGARA_MAT {obj.name} -> {mat.name}")


def main():
    mats = build_all()
    print("NAGARA_MAT built:", ", ".join(m.name for m in mats.values()))
    if ASSIGN_TO_SELECTED and bpy.context.selected_objects:
        assign(bpy.context.selected_objects, mats)


if __name__ == "__main__":
    main()
