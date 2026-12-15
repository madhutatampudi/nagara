"""NAGARA - PLACEHOLDER static attachments for the Salt Company raiders (docs: 04-enemies.md 1.2 and 1.3):
  SM_Wpn_CartDoorShield   110 x 60 cm cart-door shield. Origin = grip centre on the back face; front faces +X, height Z, width Y.
  SM_Looter_Sack          empty loot sack on a sling. Origin = top of the sling (the shoulder attach point); hangs down (-Z), behind (+Y).
  SM_Looter_Hood          cloth hood with a face opening. Origin = neck base centre; faces -Y.
  SM_Wpn_LooterHookBlade  35 cm hooked knife. Origin = grip centre, blade along +X, hook curls to +Y, flat in XY.
  blender -b --factory-startup -P Tools/Blender/build_swarm_props.py -- <out dir> [--no-render]
Meters, Z up. FBX like build_raider_blade.py (X forward stays X, Z up). Prints SWARM_CHECK lines."""
import math
import os
import random
import sys

import bpy
from mathutils import Vector as Vec


def V(*a):
    return Vec(a[0]) if len(a) == 1 else Vec(a)



sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import swarm_lib as L  # noqa: E402

argv = sys.argv[sys.argv.index("--") + 1:]
OUT = argv[0]
RENDER = "--no-render" not in argv
os.makedirs(OUT + "/preview", exist_ok=True)
rnd = random.Random(11)
bpy.ops.wm.read_factory_settings(use_empty=True)


def prism(m, c, w, t, zs, outline_z, mat, wob=0.0, matf=None):
    """a plank-like slab: rings at heights zs, each an 8-point chamfered rectangle (half width w, half thickness t) with the
    front (+X) face slightly wavy; wob = wave size. matf(i, k) picks the face material."""
    rings = []
    for i, z in enumerate(zs):
        ch = 0.003
        ww = w * (1 + 0.01 * math.sin(z * 9 + c.y * 31))
        pts = [(-ww + ch, -t), (ww - ch, -t), (ww, -t + ch), (ww, t - ch), (ww - ch, t), (-ww + ch, t), (-ww, t - ch), (-ww, -t + ch)]
        wave = wob * math.sin(z * 17 + c.y * 50) + wob * 0.5 * math.sin(z * 41)
        rings.append([V((c.x + x_ + (wave if x_ > 0 else 0), c.y + y_, z)) for y_, x_ in pts])
    m.loft(rings, None, mat)
    return rings


def catmull(pts, n):
    out = []
    for i in range(len(pts) - 1):
        p0, p1, p2, p3 = pts[max(i - 1, 0)], pts[i], pts[i + 1], pts[min(i + 2, len(pts) - 1)]
        for k in range(n):
            t = k / n
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(pts[-1])
    return out


def helix_line(m, p0, p1, turns, r, tr, mat, per=10, sides=5):
    d = (p1 - p0)
    t = d.normalized()
    u, v = L.frame(t, V((0, 0, 1)) if abs(t.z) < 0.9 else V((1, 0, 0)))
    k = int(turns * per)
    pts = [p0 + d * (i / k) + u * (r * math.cos(2 * math.pi * turns * i / k)) + v * (r * math.sin(2 * math.pi * turns * i / k)) for i in range(k + 1)]
    m.tube(pts, tr, tr, None, sides, mat)


def finish(m, name, ob_fn=None):
    ob = m.build()
    ob.name = name
    return ob


# ============================================================== 1. cart-door shield
sh = L.Mesh("SM_Wpn_CartDoorShield")
W, Hh, N_PL = 0.60, 1.10, 6
pw = W / N_PL
zs_all = [(-Hh / 2) + Hh * i / 26 for i in range(27)]
for p in range(N_PL):
    y = -W / 2 + pw * (p + 0.5)
    top = Hh / 2 + rnd.uniform(-0.035, 0.0)
    bot = -Hh / 2 + rnd.uniform(0.0, 0.03)
    zs = [bot + (top - bot) * i / 19 for i in range(20)]
    rings = []
    for i, z in enumerate(zs):
        pass
    c = V((0.0125, y, 0))
    prism(sh, c, pw / 2 - 0.0025, 0.0125, zs, None, "plank", 0.0012)
# scorched top-right corner (the char is applied by recolouring faces after the build)
# iron bands across the front, riveted
for z in (-0.40, 0.0, 0.40):
    sh.box(V((0.0295, 0, z)), V((0.004, 0, 0)), V((0, W / 2 - 0.004, 0)), V((0, 0, 0.032)), None, "iron")
    for k in range(11):
        y = -W / 2 + 0.03 + (W - 0.06) * k / 10
        sh.tube([V((0.032, y, z)), V((0.036, y, z)), V((0.0385, y, z))], [0.011, 0.0095, 0.004], None, None, 6, "rust" if k % 3 == 0 else "iron")
# the old hinges: strap plates ending in a barrel, on the left edge (front)
for z in (-0.28, 0.28):
    pts = [V((0.0335, -W / 2 + 0.01 + 0.34 * i / 6, z)) for i in range(7)]
    sh.tube(pts, [0.024 - 0.010 * (i / 6) for i in range(7)], [0.0045] * 7, None, 6, "rust", ref=L.Z)
    sh.tube([V((0.034, -W / 2 + 0.012, z - 0.03)), V((0.034, -W / 2 + 0.012, z + 0.03))], 0.013, 0.013, None, 8, "iron")
# back: arm strap and a grip rope between two iron plates; origin (0,0,0) is the grip centre
for y in (-0.075, 0.075):
    sh.box(V((-0.003, y, 0)), V((0.003, 0, 0)), V((0, 0.018, 0)), V((0, 0, 0.03)), None, "iron")
grip = [V((-0.045, -0.075 + 0.15 * i / 8, 0)) for i in range(9)]
sh.tube([V((-0.006, -0.075, 0))] + grip + [V((-0.006, 0.075, 0))], [0.006] + [0.0185] * 9 + [0.006], None, None, 10, "rope")
helix_line(sh, V((-0.045, -0.06, 0)), V((-0.045, 0.06, 0)), 6, 0.0185, 0.004, "leather", 10, 5)
arc = [V((-0.006 - 0.075 * math.sin(math.pi * i / 10), -0.08 + 0.16 * i / 10, 0.22)) for i in range(11)]
sh.tube(arc, 0.014, 0.004, None, 8, "leather", ref=L.Z)
for y in (-0.08, 0.08):
    sh.box(V((-0.003, y, 0.22)), V((0.003, 0, 0)), V((0, 0.02, 0)), V((0, 0, 0.02)), None, "iron")
# chalk-tally ticks are a decal in Unreal; a few chipped notches on the rim would be next
print_name = "SM_Wpn_CartDoorShield"

# ============================================================== 2. looter sack on a sling
sk = L.Mesh("SM_Looter_Sack")
ctr = V((0, 0.2, -0.32))   # the tied neck
rings = []
NR, NS = 34, 30
for i in range(NR):
    h = i / (NR - 1)        # 0 = bottom, 1 = top frill
    z = -0.30 - 0.45 + 0.45 * h + 0.0
    if h < 0.12:
        r = 0.15 * math.sqrt(max(0.0, 1 - ((0.12 - h) / 0.12) ** 2)) + 0.01
    elif h < 0.72:
        r = 0.15 + 0.03 * math.sin((h - 0.12) / 0.6 * math.pi) - 0.10 * ((h - 0.12) / 0.6) ** 2.2
    elif h < 0.80:
        r = 0.046 - 0.01 * (h - 0.72) / 0.08          # cinched neck under the rope
    else:
        r = 0.036 + 0.075 * ((h - 0.80) / 0.20) ** 1.3   # frill flares out above the tie
    ring = []
    for k in range(NS):
        a = 2 * math.pi * k / NS
        wr = 1 + 0.10 * math.sin(3 * a + 5 * h) + 0.06 * math.sin(7 * a + 11 * h + 1) + (0.05 * math.sin(11 * a + 3 * h) if h > 0.8 else 0)
        sq = 0.62 + 0.25 * h   # an empty sack is flat: shallower front to back
        x, y = math.sin(a) * r * wr, math.cos(a) * r * wr * sq
        ring.append(V((x + 0.01 * math.sin(6 * h), 0.2 + y + 0.05 * (1 - h) ** 2 + 0.02 * math.sin(4 * h), z)))
    rings.append(ring)
sk.loft(rings, None, "sack", caps=(True, False))
# frayed open rim: the last ring is left open; close the inside with a second thin skin
inner = [[V(p.x * 0.93, 0.2 + (p.y - 0.2) * 0.93, p.z + 0.004) for p in r] for r in rings[-6:]]
sk.loft(inner[::-1], None, "sack", caps=(False, False))
# the tie rope on the neck, with a loose end
neck_z = -0.30 - 0.45 + 0.45 * 0.76
helix_line(sk, V((0.0, 0.2 + 0.01, neck_z - 0.02)), V((0.0, 0.2 + 0.01, neck_z + 0.03)), 4, 0.044, 0.0065, "rope", 10, 6)
sk.tube([V((0.04, 0.2 - 0.03, neck_z)), V((0.09, 0.2 - 0.05, neck_z - 0.06)), V((0.12, 0.2 - 0.04, neck_z - 0.13)), V((0.11, 0.2 - 0.02, neck_z - 0.20))],
        [0.0065, 0.006, 0.0055, 0.004], None, None, 6, "rope")
# patches, sewn on with stitches
for (cx, cz, sz) in ((0.06, -0.58, 0.07), (-0.07, -0.66, 0.06), (0.05, -0.70, 0.05)):
    sk.box(V((cx, 0.17, cz)), V((sz, 0, 0)), V((0, 0.006, 0)), V((0, 0, sz)), None, "sackpatch")
    for k in range(8):
        a = 2 * math.pi * k / 8
        sk.box(V((cx + sz * 1.05 * math.cos(a) * 0.9, 0.176, cz + sz * 1.05 * math.sin(a) * 0.9)), V((0.006, 0, 0)), V((0, 0.0015, 0)), V((0, 0, 0.0015)), None, "rope")
# the sling: front chest -> over the shoulder (origin) -> down the back to the neck of the sack
path = catmull([V((0, -0.14, -0.34)), V((0, -0.07, -0.10)), V((0, 0.0, 0.0)), V((0, 0.07, -0.10)), V((0, 0.13, -0.24)), V((0, 0.2, neck_z + 0.01))], 8)
sk.tube(path, 0.02, 0.0045, None, 8, "leather", ref=V((1, 0, 0)))
sk.box(V((0, 0.0, 0.0)), V((0.022, 0, 0)), V((0, 0.012, 0)), V((0, 0, 0.004)), None, "iron")   # buckle at the shoulder

# ============================================================== 3. looter hood (cloth, open face)
hd = L.Mesh("SM_Looter_Hood")
ZH = 0.37
prof = [(0.00, 0.17, 0.21), (0.05, 0.145, 0.16), (0.12, 0.125, 0.115), (0.20, 0.13, 0.115), (0.28, 0.115, 0.098), (0.33, 0.085, 0.07), (0.37, 0.012, 0.012)]


def prof_at(h):
    for a, b in zip(prof, prof[1:]):
        if h <= b[0]:
            f = (h - a[0]) / (b[0] - a[0])
            return L.smooth(a[1], b[1], f), L.smooth(a[2], b[2], f)
    return prof[-1][1:]


def opening(h):
    if h < 0.15:
        return 0.80
    if h < 0.31:
        return 0.80 * math.sqrt(max(0.0, 1 - ((h - 0.15) / 0.16) ** 2))
    return 0.0


NRH, NSH = 22, 30
rings, seam = [], []
for i in range(NRH):
    h = ZH * i / (NRH - 1)
    rd, rw = prof_at(h)
    th = opening(h)
    ring = []
    for k in range(NSH):
        a = -(math.pi - th) + 2 * (math.pi - th) * k / (NSH - 1)   # a = 0 is the back (+Y); +-pi is the face
        wob = 1 + 0.035 * math.sin(5 * a + 3 * h * 9) * (1 - h / ZH)
        peak = 0.045 * (h / ZH) ** 2   # a soft peak that sags backwards
        ring.append(V((math.sin(a) * rw * wob, 0.0 + math.cos(a) * rd * wob + peak - 0.0, h)))
    rings.append(ring)
    seam.append(th < 1e-3)
hd.loft(rings, None, "hood", caps=(False, False), closed=False, fixed=True)
for i in range(NRH - 1):
    if seam[i] and seam[i + 1]:
        pass   # (the seam at the forehead is hidden by the fold; thickness added below)
# front edge of the opening is rolled: a cord along the border
border = []
for i in range(NRH):
    h = ZH * i / (NRH - 1)
    if opening(h) > 0.05:
        pass
left = [rings[i][-1] for i in range(NRH) if opening(ZH * i / (NRH - 1)) > 0.0] + []
right = [rings[i][0] for i in range(NRH) if opening(ZH * i / (NRH - 1)) > 0.0]
hd.tube(left, 0.0075, 0.0075, None, 5, "hood")
hd.tube(right, 0.0075, 0.0075, None, 5, "hood")
# drawstring ties at the neck
hd.tube([V((0.07, -0.13, 0.04)), V((0.08, -0.17, -0.02)), V((0.075, -0.19, -0.1))], [0.005, 0.005, 0.004], None, None, 5, "rope")
hd.tube([V((-0.07, -0.13, 0.04)), V((-0.08, -0.17, -0.02)), V((-0.075, -0.19, -0.12))], [0.005, 0.005, 0.004], None, None, 5, "rope")

# ============================================================== 4. short hook blade
hb = L.Mesh("SM_Wpn_LooterHookBlade")
# grip x -0.07..0.07, wrapped; guard stub at 0.07; blade from 0.075, 0.24 long, hooking to +Y
hb.tube([V((-0.075, 0, 0)), V((-0.07, 0, 0)), V((0.0, 0, 0)), V((0.07, 0, 0)), V((0.075, 0, 0))], [0.012, 0.018, 0.019, 0.018, 0.012], None, None, 12, "wood")
helix_line(hb, V((-0.06, 0, 0)), V((0.06, 0, 0)), 10, 0.0195, 0.0035, "leather", 10, 5)
hb.tube([V((-0.095, 0, 0)), V((-0.075, 0, 0))], [0.014, 0.02], None, None, 8, "iron")      # pommel cap
link(hb, V((-0.115, 0, 0)), V((1, 0, 0)), V((0, 0, 1)), 0.03, 0.026, 0.004, None, "iron") if False else None
ring_pts = [V((-0.109 + 0.012 * math.cos(a), 0, 0.012 * math.sin(a))) for a in (2 * math.pi * k / 10 for k in range(10))]
hb.tube(ring_pts, 0.004, 0.004, None, 5, "iron", ref=V((0, 1, 0)), closed=True)
hb.box(V((0.082, 0, 0)), V((0.008, 0, 0)), V((0, 0.03, 0)), V((0, 0, 0.012)), None, "iron")   # crude guard
pp, wd, th = [], [], []
pos, ang = V((0.088, -0.004, 0)), 0.0
NB = 44
for i in range(NB + 1):
    t = i / NB
    pp.append(pos.copy())
    wd.append(0.030 * (1 - t ** 1.6) * (1.0 + 0.25 * math.sin(t * 5)) + 0.0015)
    th.append(0.0045 * (1 - 0.7 * t) + 0.0008)
    ang = 2.0 * (t ** 1.4) * 1.2
    pos = pos + V((math.cos(ang), math.sin(ang), 0)) * (0.225 / NB)
hb.tube(pp, th, wd, None, 8, "iron", ref=L.Z)
hb.tube(pp[:3], [0.0035] * 3, [0.0035] * 3, None, 4, "rust")   # (rust at the base of the blade)
for k in range(3):   # nicks along the edge: small rust chips
    p = pp[10 + 9 * k]
    hb.box(p + V((0, 0.0, 0.0)), V((0.003, 0, 0)), V((0, 0.003, 0)), V((0, 0, 0.0048)), None, "rust")

# ============================================================== build, scorch the shield corner, check, export, preview
objs = {}
for m in (sh, sk, hd, hb):
    objs[m.name] = m.build()
# shield: the top corner on the +Y side is burnt: recolour plank faces above z 0.38 and beyond y 0.12
shield = objs["SM_Wpn_CartDoorShield"]
me = shield.data
char = len(me.materials)
me.materials.append(L.material("char"))
dark = len(me.materials)
me.materials.append(L.material("plank_dark"))
for p in me.polygons:
    c = p.center
    if c.z > 0.40 and c.y > 0.12 and c.x < 0.04:
        p.material_index = char
    elif (hash((round(c.y, 2), 1)) % 3 == 0) and c.x < 0.03 and abs(c.y) < 0.35 and c.z < 0.2:
        p.material_index = dark
# hood thickness
L.solidify(objs["SM_Looter_Hood"], 0.006)
bpy.context.view_layer.update()
EXPORT = {"SM_Wpn_CartDoorShield": 2, "SM_Looter_Sack": 2, "SM_Looter_Hood": 2, "SM_Wpn_LooterHookBlade": 2}
for name, ob in objs.items():
    tris, lo, hi = L.scene_stats([ob])
    print("SWARM_CHECK %s: %d tris, bounds x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f (m), size %.3f x %.3f x %.3f, scale %s, origin at world 0" % (
        name, tris, lo.x, hi.x, lo.y, hi.y, lo.z, hi.z, hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, tuple(ob.scale)))
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath="%s/%s.fbx" % (OUT, name), use_selection=True, global_scale=1.0, apply_unit_scale=True,
                             axis_forward="-Y", axis_up="Z", object_types={"MESH"}, mesh_smooth_type="FACE", add_leaf_bones=False)
if RENDER:
    cam = L.render_setup((512, 512))

    def only(name):
        for n, o in objs.items():
            o.hide_render = n != name
    jobs = (("SM_Wpn_CartDoorShield", (0.0, 0, 0), 1.35, [(1, 0, 0), (-1, 0, 0), (0.6, -0.5, 0.2)]),
            ("SM_Looter_Sack", (0, 0.1, -0.36), 1.0, [(1, 0, 0), (0, 1, 0), (0.6, 0.6, 0.2)]),
            ("SM_Looter_Hood", (0, 0, 0.18), 0.6, [(0, -1, 0), (1, 0, 0), (0.7, 0.7, 0.2)]),
            ("SM_Wpn_LooterHookBlade", (0.08, 0.05, 0), 0.5, [(0, 0, 1), (0.3, -1, 0.3), (0, 1, 0.4)]))
    for name, c, sc, views in jobs:
        only(name)
        fs = []
        for i, d in enumerate(views):
            f = "%s/preview/_%s_%d.png" % (OUT, name, i)
            L.shoot(cam, f, c, sc, d)
            fs.append(f)
        L.sheet(fs[:2], "%s/preview/%s_a.png" % (OUT, name))
        L.sheet(fs[1:], "%s/preview/%s_b.png" % (OUT, name))
print("SWARM_CHECK DONE")
