"""NAGARA - PLACEHOLDER boss body "Grave-Claw Scuttler" (look: Docs/Design/ref/boss_grave_claw_scuttler.jpeg), rigged on the
UE5 Mannequin bone names and hierarchy so the raider clips can be retargeted. 225 cm upright, A-pose (arms 40 deg out).
Procedural: swept tubes with weights set by construction (smooth blend over the middle of each bone's segment), no auto weights.
  blender -b --factory-startup -P Tools/Blender/build_scuttler.py -- <out dir> [--no-render]
Writes <out>/SK_Boss_GraveClawScuttler.fbx (armature + Body + Mask + SpikedBall, FBX_SCALE_ALL like rig_ets.py),
<out>/preview/*.png and prints SWARM_CHECK lines. Meters, Z up, faces -Y."""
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
H_TARGET = 2.25
SIDES = 14
rnd = random.Random(7)


def lean(z):
    """forward hunch: y of the spine line at height z"""
    return -0.30 * max(0.0, (z - 1.1) / 0.9) ** 1.6


bpy.ops.wm.read_factory_settings(use_empty=True)

# ============================================================== skeleton (UE5 Mannequin names and hierarchy)
BONES = {}   # name -> (parent, head, tail)


def bone(name, parent, head, tail):
    BONES[name] = (parent, V(head), V(tail))


bone("root", None, (0, 0, 0), (0, 0, 0.12))
bone("pelvis", "root", (0, 0.02, 1.12), (0, 0.0, 1.22))
SP = [(0, lean(z), z) for z in (1.22, 1.36, 1.50, 1.64, 1.76, 1.87)]
for i in range(5):
    bone("spine_0%d" % (i + 1), "pelvis" if i == 0 else "spine_0%d" % i, SP[i], SP[i + 1])
N2, N3 = (0, lean(1.935) - 0.01, 1.935), (0, lean(1.99) - 0.025, 1.99)
YH = lean(2.03) - 0.04   # skull centre y
bone("neck_01", "spine_05", SP[5], N2)
bone("neck_02", "neck_01", N2, N3)
bone("head", "neck_02", N3, (0, YH, 2.155))
bone("mask_attach", "head", (0, YH - 0.11, 2.03), (0, YH - 0.15, 2.03))       # socket: the mask lifts off here
bone("ropeend_l", "pelvis", (0.16, -0.08, 1.10), (0.17, -0.09, 0.80))   # socket: the waist rope snaps here
bone("ropeend_r", "pelvis", (-0.16, -0.08, 1.10), (-0.17, -0.09, 0.80))
FINGERS = {"index": (-0.03, (0.11, 0.07, 0.05)), "middle": (-0.01, (0.12, 0.08, 0.055)),
           "ring": (0.01, (0.11, 0.07, 0.05)), "pinky": (0.03, (0.085, 0.05, 0.04))}
CURL = (8, 20, 32)
POS = {}   # named landmark points per side, used by the geometry


for sx, s in ((1, "l"), (-1, "r")):
    clav = V((sx * 0.03, lean(1.74) + 0.01, 1.74))
    up = V((sx * 0.25, lean(1.72) + 0.0, 1.72))
    d = V((sx * math.sin(math.radians(40)), 0, -math.cos(math.radians(40))))
    el = up + d * 0.45 + V((0, -0.02, 0))
    wr = el + d * 0.47 + V((0, -0.05, 0))
    dh = (wr - el).normalized()
    kn = wr + dh * 0.13
    bone("clavicle_" + s, "spine_05", clav, up)
    bone("upperarm_" + s, "clavicle_" + s, up, el)
    bone("lowerarm_" + s, "upperarm_" + s, el, wr)
    bone("hand_" + s, "lowerarm_" + s, wr, kn)
    inward = V((-sx, 0, 0))
    curl_dir = (inward - dh * inward.dot(dh)).normalized()
    POS[s] = dict(clav=clav, up=up, el=el, wr=wr, kn=kn, dh=dh, curl=curl_dir, sx=sx)
    for fname, (yoff, lens) in list(FINGERS.items()) + [("thumb", (-0.045, (0.07, 0.06, 0.05)))]:
        thumb = fname == "thumb"
        p = kn - dh * (0.09 if thumb else 0.0) + V((0, yoff, 0)) + (inward * 0.015 if thumb else V((0, 0, 0)))
        base_dir = (dh * 0.6 + V((0, -1, 0)) * 0.7 + inward * 0.2).normalized() if thumb else dh
        par = "hand_" + s
        for k in range(3):
            ang = math.radians(CURL[k] * (0.7 if thumb else 1.0))
            dk = (base_dir * math.cos(ang) + curl_dir * math.sin(ang)).normalized()
            dk = (dk + V((0, yoff * 1.2, 0))).normalized()
            q = p + dk * lens[k]
            bone("%s_%02d_%s" % (fname, k + 1, s), par, p, q)
            par = "%s_%02d_%s" % (fname, k + 1, s)
            p = q
    # claw sockets
    bone("hand_%s_claw" % s, "hand_" + s, kn, kn + dh * 0.1)
    # legs
    hip = V((sx * 0.11, 0.02, 1.10))
    knee = V((sx * 0.12, -0.04, 0.60))
    ank = V((sx * 0.11, 0.03, 0.11))
    ball = V((sx * 0.11, -0.11, 0.04))
    toe = V((sx * 0.11, -0.25, 0.018))
    bone("thigh_" + s, "pelvis", hip, knee)
    bone("calf_" + s, "thigh_" + s, knee, ank)
    bone("foot_" + s, "calf_" + s, ank, ball)
    bone("ball_" + s, "foot_" + s, ball, toe)
    POS[s].update(hip=hip, knee=knee, ank=ank, ballp=ball, toe=toe)

MANNY_CORE = ["root", "pelvis"] + ["spine_0%d" % i for i in range(1, 6)] + ["neck_01", "neck_02", "head"] + [
    "%s_%s" % (n, s) for s in "lr" for n in ("clavicle", "upperarm", "lowerarm", "hand", "thigh", "calf", "foot", "ball")] + [
    "%s_0%d_%s" % (f, k, s) for s in "lr" for f in ("thumb", "index", "middle", "ring", "pinky") for k in (1, 2, 3)]

arm = bpy.data.objects.new("Armature", bpy.data.armatures.new("Armature"))   # exactly "Armature": no extra root bone in Unreal
bpy.context.scene.collection.objects.link(arm)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="EDIT")
for n, (par, h, t) in BONES.items():
    b = arm.data.edit_bones.new(n)
    b.head, b.tail = h, t
    if (t - h).length < 0.02:
        b.tail = h + V((0, 0, 0.02))
for n, (par, h, t) in BONES.items():
    if par:
        arm.data.edit_bones[n].parent = arm.data.edit_bones[par]
bpy.ops.object.mode_set(mode="OBJECT")


# ============================================================== chains: a polyline of joints, one bone per segment
class Chain:
    def __init__(self, joints, bones, prof, ref=L.Y, blend=0.45):
        self.J, self.B, self.prof, self.ref, self.z = [V(j) for j in joints], bones, prof, ref, blend
        self.n = len(bones)
        self.dirs = [(self.J[i + 1] - self.J[i]).normalized() for i in range(self.n)]

    def radii(self, x):
        pr = self.prof
        if x <= pr[0][0]:
            return pr[0][1], pr[0][2]
        for a, b in zip(pr, pr[1:]):
            if x <= b[0]:
                f = (x - a[0]) / (b[0] - a[0])
                return L.smooth(a[1], b[1], f), L.smooth(a[2], b[2], f)
        return pr[-1][1], pr[-1][2]

    def at(self, x):
        """x = segment index + fraction -> point, tangent, bone weights, ru, rv"""
        x = max(0.0, min(self.n - 1e-6, x))
        i = int(x)
        f = x - i
        P = self.J[i].lerp(self.J[i + 1], f)
        z = self.z
        if f < z and i > 0:
            w = 0.5 + 0.5 * f / z
            sw = {i: w, i - 1: 1 - w}
        elif f > 1 - z and i < self.n - 1:
            w = 0.5 + 0.5 * (1 - f) / z
            sw = {i: w, i + 1: 1 - w}
        else:
            sw = {i: 1.0}
        t = sum((self.dirs[k] * w for k, w in sw.items()), V((0, 0, 0))).normalized()
        bw = {}
        for k, w in sw.items():
            bw[self.B[k]] = bw.get(self.B[k], 0) + w
        ru, rv = self.radii(x)
        return P, t, bw, ru, rv

    def xs(self, per, x0=0.0, x1=None):
        x1 = self.n if x1 is None else x1
        k = max(2, int(round((x1 - x0) * per)))
        return [x0 + (x1 - x0) * i / k for i in range(k + 1)]

    def tube(self, m, per=8, sides=SIDES, mat="skin", mod=None, x0=0.0, x1=None, caps=(True, True)):
        pts, ru, rv, ws = [], [], [], []
        for x in self.xs(per, x0, x1):
            P, t, bw, a, b = self.at(min(x, self.n - 1e-6))
            if mod:
                a, b = mod(x, P, a, b)
            pts.append(P), ru.append(a), rv.append(b), ws.append(bw)
        m.tube(pts, ru, rv, ws, sides, mat, self.ref, caps)

    def helix(self, x0, x1, turns, per_turn, off=1.0, add=0.0, phase=0.0):
        """points winding round the limb (surface + add), with weights, outward direction and tangent"""
        k = max(4, int(turns * per_turn))
        out = []
        for i in range(k + 1):
            f = i / k
            P, t, bw, a, b = self.at(x0 + (x1 - x0) * f)
            u, v = L.frame(t, self.ref)
            ang = phase + turns * 2 * math.pi * f
            rad = u * math.cos(ang) * (a * off + add) + v * math.sin(ang) * (b * off + add)
            out.append((P + rad, bw, rad.normalized(), t))
        return out


body = L.Mesh("SK_Boss_GraveClawScuttler_Body")


def rope(ch, x0, x1, turns, r=0.011, off=1.0):
    pts = ch.helix(x0, x1, turns, 10, off, r * 0.6)
    body.tube([p[0] for p in pts], r, r, [p[1] for p in pts], 5, "rope")


def link(m, c, t, other, length, width, tr, w, mat="iron"):
    pts = []
    for k in range(6):
        a = 2 * math.pi * k / 6
        pts.append(c + t * (math.cos(a) * length / 2) + other * (math.sin(a) * width / 2))
    m.tube(pts, tr, tr, w, 4, mat, ref=t.cross(other).normalized(), closed=True)


def chain_spiral(ch, x0, x1, turns, nlinks, mat="iron"):
    pts = ch.helix(x0, x1, turns, 24, 1.0, 0.02)
    for i in range(nlinks):
        j = int((len(pts) - 2) * i / max(1, nlinks - 1))
        p, bw, outv, t = pts[j]
        t2 = (pts[j + 1][0] - p).normalized()
        other = outv if i % 2 == 0 else t2.cross(outv).normalized()
        link(body, p, t2, other, 0.042, 0.026, 0.0055, bw, mat if i % 5 else "rust")


# ============================================================== torso, neck, head
tj = [(0, 0.03, 0.97), (0, 0.02, 1.12)] + SP + [(0, lean(1.88), 1.88)]
torso = Chain(tj, ["pelvis", "pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05"],
              [(0, 0.09, 0.10), (1, 0.092, 0.15), (2, 0.08, 0.145), (3, 0.085, 0.145), (4, 0.115, 0.175),
               (5, 0.125, 0.195), (6, 0.115, 0.20), (6.7, 0.085, 0.125), (7, 0.06, 0.07)], ref=L.Y)


def ribs(x, P, a, b):
    z = P.z
    if 1.30 < z < 1.70:
        k = max(0.0, math.cos(2 * math.pi * (z - 1.30) / 0.05)) ** 2 * 0.035
        c = 1 + k * (1.0 if 1.38 < z < 1.66 else 0.5) * 1.3
        return a * c, b * c
    return a, b


torso.tube(body, 9, 28, "skin", ribs)
neck = Chain([SP[5], N2, N3, (0, YH + 0.015, 2.0)], ["neck_01", "neck_02", "head"],
             [(0, 0.052, 0.055), (2, 0.05, 0.05), (3, 0.06, 0.06)])
neck.tube(body, 6, 12, "skin")
# skull: an ellipsoid, centre z 2.03, top 2.155
SK_C = V((0, YH, 2.03))
SK_R = (0.115, 0.092, 0.13)   # depth, width, half height
hw = {"head": 1.0}
pts = [SK_C + V((0, 0, SK_R[2] * (-1 + 2 * i / 18))) for i in range(19)]
rr = [max(0.004, math.sqrt(max(0, 1 - ((p.z - SK_C.z) / SK_R[2]) ** 2))) for p in pts]
body.tube(pts, [r * SK_R[0] for r in rr], [r * SK_R[1] for r in rr], hw, 16, "skin", L.Y)
# mask strap round the skull
strap = [SK_C + V(math.sin(a) * (SK_R[1] + 0.006), math.cos(a) * (SK_R[0] + 0.006), 0.035)
         for a in (2 * math.pi * k / 20 for k in range(20))]
body.tube(strap, 0.012, 0.004, hw, 4, "leather", L.Z, closed=True)
# twigs: thin dark broken crown; the tallest tip is 2.25 m
twigs = [((-0.02, 0.02), (0.30, 0.10), 0.095), ((0.04, 0.0), (-0.26, -0.08), 0.085), ((0.0, -0.04), (0.10, -0.34), 0.07),
         ((0.0, 0.05), (-0.05, 0.30), 0.08), ((-0.04, 0.0), (-0.34, 0.12), 0.05), ((0.05, 0.03), (0.34, -0.12), 0.055),
         ((0.0, 0.0), (0.0, 0.0), 0.095)]
for k, (b, sw, hgt) in enumerate(twigs):
    base = V((b[0], SK_C.y + b[1], SK_C.z + 0.115))
    tip_h = 0.1356 if k == 6 else hgt   # 2.145 + 0.8 * 0.1356 = 2.2535 m
    pp = []
    for i in range(7):
        f = i / 6
        pp.append(base + V((sw[0] * f * f * 0.5 + 0.015 * math.sin(f * 7 + k), sw[1] * f * f * 0.5, tip_h * f * (1.0 - 0.2 * f))))
    body.tube(pp, [0.007 * (1 - i / 7) + 0.0012 for i in range(7)], None, hw, 4, "wood", L.Y)

# ============================================================== arms and legs
for s in "lr":
    P = POS[s]
    sx = P["sx"]
    arm_c = Chain([P["clav"], P["up"], P["el"], P["wr"], P["kn"]], ["clavicle_" + s, "upperarm_" + s, "lowerarm_" + s, "hand_" + s],
                  [(0, 0.055, 0.06), (1, 0.06, 0.06), (1.9, 0.046, 0.048), (2.0, 0.054, 0.052), (2.15, 0.047, 0.046), (2.85, 0.031, 0.031),
                   (3.0, 0.036, 0.022), (3.9, 0.044, 0.016), (4.0, 0.04, 0.012)], ref=L.Y)
    arm_c.tube(body, 9, SIDES)
    POS[s]["arm"] = arm_c
    leg = Chain([P["hip"] + V((0, 0.01, 0.12)), P["hip"], P["knee"], P["ank"], P["ank"] + V((0, 0.005, -0.045))],
                ["pelvis", "thigh_" + s, "calf_" + s, "foot_" + s],
                [(0, 0.09, 0.09), (1, 0.085, 0.083), (1.9, 0.052, 0.052), (2.0, 0.064, 0.06), (2.1, 0.052, 0.05), (2.4, 0.05, 0.05),
                 (2.85, 0.03, 0.028), (3, 0.03, 0.028), (4, 0.025, 0.025)], ref=L.Y)
    leg.tube(body, 9, SIDES)
    POS[s]["leg"] = leg
    # foot: long toes, cracked dusty sole (bare)
    ft = Chain([P["ank"] + V((0, 0.045, -0.06)), P["ank"] + V((0, 0.0, -0.03)), P["ballp"], P["toe"]],
               ["foot_" + s, "foot_" + s, "ball_" + s], [(0, 0.045, 0.034), (1, 0.05, 0.036), (2, 0.036, 0.052), (3, 0.016, 0.034)], ref=L.Z)
    ft.tube(body, 6, 12, "skin_dark")
    # fingers (relaxed, long)
    for fname in ("thumb", "index", "middle", "ring", "pinky"):
        bn = ["%s_0%d_%s" % (fname, k, s) for k in (1, 2, 3)]
        j = [BONES[bn[0]][1], BONES[bn[1]][1], BONES[bn[2]][1], BONES[bn[2]][2]]
        fc = Chain([j[0] - (j[1] - j[0]).normalized() * 0.03] + j, ["hand_" + s] + bn,
                   [(0, 0.013, 0.012), (1, 0.012, 0.011), (3, 0.008, 0.008), (4, 0.004, 0.004)], ref=L.Y)
        fc.tube(body, 3, 6, "skin_dark")
    # claw plate and three claws of different shape: root-hook, pruning blade, narrow pick
    dh, kn, cd = P["dh"], P["kn"], P["curl"]
    hw_ = {"hand_" + s: 1.0}
    outv = V((sx, 0, 0))
    body.box(kn - dh * 0.07 + outv * 0.022, dh * 0.05, V((0, 1, 0)) * 0.04, outv * 0.007, hw_, "iron")
    for k in range(4):   # rivets
        body.box(kn - dh * (0.04 + 0.025 * (k // 2)) + outv * 0.03 + V((0, 0.025 * (1 if k % 2 else -1), 0)), dh * 0.006, V((0, 1, 0)) * 0.006,
                 outv * 0.006, hw_, "rust")
    for k, (yo, ln, cv, wd) in enumerate(((-0.03, 0.42, 0.75, 0.03), (0.0, 0.38, 0.45, 0.038), (0.03, 0.34, 0.95, 0.022))):
        root = kn - dh * 0.05 + outv * 0.02 + V((0, yo, 0))
        pp, ru_, rv_ = [], [], []
        for i in range(13):
            t = i / 12
            pp.append(root + dh * (ln * 0.85 * t) + cd * (ln * cv * 0.5 * t * t) + V((0, yo * 0.6 * t, 0)))
            ru_.append(wd * (1 - t) ** 0.8 + 0.0015)
            rv_.append(0.009 * (1 - t) + 0.0012)
        body.tube(pp, ru_, rv_, hw_, 4, "rust", ref=cd)
    # leather strap across the back of the hand, grown into the skin
    pts = arm_c.helix(3.25, 3.55, 1.0, 12, 1.0, 0.002)
    body.tube([p[0] for p in pts], 0.009, 0.004, [p[1] for p in pts], 4, "leather", L.Y)

    # rope (the binding it chose) and chain (the binding others put on it), each side the same
    rope(arm_c, 2.80, 3.00, 6, 0.010)
    rope(arm_c, 2.30, 2.50, 3, 0.010)
    chain_spiral(arm_c, 2.05, 2.55, 2.0, 20)
    rope(leg, 1.20, 1.55, 3, 0.011)
    chain_spiral(leg, 1.55, 1.85, 1.6, 16)
    rope(leg, 2.10, 2.30, 4, 0.011)
    rope(leg, 2.74, 3.0, 6, 0.010)
    chain_spiral(leg, 2.35, 2.7, 1.8, 16)

# loose chain loop between the legs, down to the ankles
pl, pr = POS["l"]["ank"], POS["r"]["ank"]
nlinks = 15
for i in range(nlinks):
    f = i / (nlinks - 1)
    x = pl.x * (1 - f) + pr.x * f
    sag = math.sin(f * math.pi)
    c = V((x, -0.07 - 0.05 * sag, 0.24 + (pl.z - 0.11 + 0.17) * 0 - 0.17 * sag))
    t = V((pr.x - pl.x, 0, 0)).normalized()
    wl = min(1, max(0, 1 - f * 2)) * 0.7 + 0.0
    w = {"calf_l": 1 - f, "calf_r": f}
    link(body, c, t, V((0, -1, 0)) if i % 2 else V((0, 0, 1)), 0.034, 0.022, 0.0042, w, "iron" if i % 4 else "rust")

# collarbones and the spine ridge (the owner's picture shows both clearly through the skin)
for sx, s_ in ((1, "l"), (-1, "r")):
    cp = [V((sx * (0.02 + 0.19 * i / 5), lean(1.8) - 0.085 - 0.01 * i, 1.805 - 0.03 * (i / 5) ** 2)) for i in range(6)]
    body.tube(cp, 0.013, 0.011, [{"spine_05": 1.0}] * 3 + [{"spine_05": 0.5, "clavicle_" + s_: 0.5}] * 3, 6, "skin", L.Y)
sp_pts, sp_r, sp_w = [], [], []
for i in range(22):
    P, t, bw, a, b = torso.at(2.3 + 4.0 * i / 21)
    u, v = L.frame(t, L.Y)
    sp_pts.append(P + u * (a * 0.98)), sp_r.append(0.017 if i % 2 else 0.009), sp_w.append(bw)
body.tube(sp_pts, sp_r, [0.02] * 22, sp_w, 6, "skin")
for sx in (1, -1):   # hip bones
    P, t, bw, a, b = torso.at(1.15)
    body.tube([P + V((sx * 0.11, -0.07, 0.01)), P + V((sx * 0.155, -0.02, 0.0)), P + V((sx * 0.16, 0.06, 0.0))], 0.02, 0.022, {"pelvis": 1.0}, 6, "skin")

# ============================================================== waist: rope, ragged rag, knot with two tails
rope(torso, 1.75, 2.25, 3, 0.014, 1.01)
for sx, bn in ((1, "ropeend_l"), (-1, "ropeend_r")):
    c = V((sx * 0.17, -0.07, 1.10))
    pp = [c + V(sx * 0.01 * math.sin(i * 0.9), -0.01 * i * 0.5, -0.05 * i) for i in range(7)]
    body.tube(pp, [0.014 - 0.0012 * i for i in range(7)], None, {bn: 1.0}, 5, "rope")
rag_top, rag_hem = 1.10, 0.78
R = 7
SK = 24
grid = []
for j in range(R + 1):
    row = []
    for i in range(SK):
        a = 2 * math.pi * i / SK
        tear = 0.07 * abs(math.sin(a * 3.1 + 0.6)) + 0.05 * abs(math.sin(a * 7.3)) + (0.06 if abs(math.sin(a)) > 0.9 else 0)
        z = rag_top - (rag_top - rag_hem + tear) * j / R
        k = 1 + 0.22 * (j / R) ** 1.5
        x, y = math.sin(a) * 0.168 * k, math.cos(a) * 0.118 * k + 0.02
        t = max(0.0, min(1.0, (1.10 - z) / 0.28)) * 0.85
        p = max(0.0, min(1.0, 0.5 + x / 0.2))
        wt = {"thigh_l": t * p, "thigh_r": t * (1 - p), "pelvis": 1 - t}
        row.append((body.vert((x, y, z), wt), body.vert((x * 0.965, (y - 0.02) * 0.965 + 0.02, z + 0.003), wt)))
    grid.append(row)
for j in range(R):
    for i in range(SK):
        for lay in (0, 1):
            q = tuple(grid[a][b][lay] for a, b in ((j, i), (j, (i + 1) % SK), (j + 1, (i + 1) % SK), (j + 1, i)))
            body.face(q if lay == 0 else q[::-1], "cloth", True)

# ============================================================== fungus: caps on the upper back, nape, shoulders; small tufts on the joints


def mushroom(base, n, h, rc, w, bend=0.0):
    n = n.normalized()
    side = n.cross(L.Z if abs(n.z) < 0.9 else L.X).normalized()
    pts = [base + n * (h * i / 3) + side * (bend * (i / 3) ** 2) for i in range(4)]
    body.tube(pts, [0.008 - 0.0014 * i for i in range(4)], None, w, 5, "fungus_stem", caps=(False, False))
    top = pts[-1]
    cp = []
    rad = []
    for k in range(4):
        a = (math.pi / 2) * k / 3
        cp.append(top + n * (rc * 0.58 * math.sin(a)) - n * (rc * 0.2))
        rad.append(max(0.002, rc * math.cos(a)))
    body.tube(cp, rad, None, w, 8, "fungus_cap", caps=(True, False))


nb = 0
for i in range(75):   # dense mass on the upper back (nape to mid back)
    x = rnd.uniform(3.4, 6.7) if i > 8 else rnd.uniform(4.6, 6.8)
    P, t, bw, a, b = torso.at(x)
    u, v = L.frame(t, L.Y)
    phi = rnd.uniform(-1.35, 1.35) * (0.8 if x < 5 else 1.0)
    pos = P + u * (a * math.cos(phi)) + v * (b * math.sin(phi))
    nrm = (u * math.cos(phi) / a + v * math.sin(phi) / b).normalized()
    nrm = (nrm * 1.0 + V((0, 0.2, 0.6)) * rnd.uniform(0.0, 0.7)).normalized()
    mushroom(pos, nrm, rnd.uniform(0.02, 0.07), rnd.uniform(0.026, 0.05), bw, rnd.uniform(-0.02, 0.02))
    nb += 1
for s in "lr":   # shoulders: spill over both sides and onto the nape
    ac = POS[s]["arm"]
    for i in range(8):
        P, t, bw, a, b = ac.at(rnd.uniform(0.35, 1.5))
        u, v = L.frame(t, L.Y)
        nrm = (L.Z * 1.0 + u * rnd.uniform(0.3, 0.8) * 1.0 + V((POS[s]["sx"] * 0.3, 0, 0))).normalized()
        mushroom(P + nrm * (a * 0.8), nrm, rnd.uniform(0.02, 0.05), rnd.uniform(0.016, 0.034), bw)
    # tiny tufts on knees and hips
    lg = POS[s]["leg"]
    for x in (2.0, 2.0, 1.05, 2.85):
        P, t, bw, a, b = lg.at(x)
        nrm = (V((POS[s]["sx"] * 0.5, -0.8, 0.3))).normalized()
        mushroom(P + nrm * a, nrm, 0.02, 0.014, bw)
        mushroom(P + nrm * a + V((0.015, 0.0, 0.03)), (nrm + L.Z * 0.5).normalized(), 0.014, 0.01, bw)

# ============================================================== mask: a separate object on the mask_attach bone
mk = L.Mesh("SK_Boss_Mask")
MW, MH = 0.092, 0.13   # half width and half height (m)
NX, NZ = 36, 44
ellip = (SK_R[0] * 1.07, SK_R[1] * 1.07, SK_R[2] * 1.02)
crack_pts = [(-0.05, 0.98), (-0.22, 0.55), (-0.30, 0.15), (-0.5, -0.30), (-0.62, -0.75)]   # character's right = -X
hair_pts = [(0.52, 0.10), (0.6, -0.15), (0.55, -0.45)]
eyes = [(-0.43, 0.22), (0.43, 0.22)]


def seg_d(p, a, b):
    ax, ay, bx, by = a[0], a[1], b[0], b[1]
    dx, dy = bx - ax, by - ay
    f = max(0, min(1, ((p[0] - ax) * dx + (p[1] - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(p[0] - ax - f * dx, p[1] - ay - f * dy)


def mask_pt(a, b):
    x = a * MW
    z = SK_C.z + b * MH
    inner = 1 - (x / ellip[1]) ** 2 - ((z - SK_C.z) / ellip[2]) ** 2
    return V((x, SK_C.y - ellip[0] * math.sqrt(max(0.0, inner)) - 0.006, z))


vid = {}
mw = {"mask_attach": 1.0}
for i in range(NX + 1):
    for j in range(NZ + 1):
        vid[i, j] = mk.vert(mask_pt(-1 + 2 * i / NX, -1 + 2 * j / NZ), mw)
for i in range(NX):
    for j in range(NZ):
        a, b = -1 + 2 * (i + 0.5) / NX, -1 + 2 * (j + 0.5) / NZ
        if a * a + b * b > 0.95:
            continue
        # almond eye holes, tilted
        hole = False
        for ex, ez in eyes:
            tilt = 0.35 * (1 if ex > 0 else -1)
            dx, dz = a - ex, b - ez
            ux, uz = dx * math.cos(tilt) + dz * math.sin(tilt), -dx * math.sin(tilt) + dz * math.cos(tilt)
            if (ux / 0.27) ** 2 + (uz / 0.11) ** 2 < 1:
                hole = True
        if hole:
            continue
        mat = "mask"
        if min(seg_d((a, b), crack_pts[k], crack_pts[k + 1]) for k in range(len(crack_pts) - 1)) < 0.034:
            mat = "mask_crack"
        if min(seg_d((a, b), hair_pts[k], hair_pts[k + 1]) for k in range(len(hair_pts) - 1)) < 0.02:
            mat = "mask_crack"
        mk.face((vid[i, j], vid[i, j + 1], vid[i + 1, j + 1], vid[i + 1, j]), mat, True)   # normals face -Y
for sx in (1, -1):   # strap stubs
    mk.box(mask_pt(sx * 0.97, 0.1) + V((sx * 0.012, 0.012, 0)), V((sx * 0.012, 0.0, 0)), V((0, 0.02, 0)), V((0, 0, 0.014)), mw, "leather")

# ============================================================== the spiked ball on the right hand, on a short haft and chain
ball = L.Mesh("SK_Boss_SpikedBall")
bw_ = {"hand_r": 1.0}
kn_r = POS["r"]["kn"]
grip = kn_r + V((0.01, -0.03, 0.0))
bc = V((-0.74, -0.52, 0.27))
hd = (bc - grip)
hdir = hd.normalized()
haft_end = grip + hdir * 0.34
ball.tube([grip - hdir * 0.1, haft_end], 0.017, 0.017, bw_, 8, "wood")
# chain from the haft end to the eye ring
cdir = (bc + V((0, 0, 0.18)) - haft_end)
nch = 7
for i in range(nch):
    p = haft_end + cdir * ((i + 0.5) / nch)
    t = cdir.normalized()
    other = t.cross(L.X).normalized() if i % 2 else t.cross(L.Y).normalized()
    link(ball, p, t, other, 0.05, 0.03, 0.006, bw_, "iron")
# the ball: a sphere (36 cm) with ten cones
R_B = 0.18
bp = [bc + V((0, 0, R_B * math.cos(math.pi * i / 12))) for i in range(13)]
brr = [max(0.003, R_B * math.sin(math.pi * i / 12)) for i in range(13)]
ball.tube(bp, brr, None, bw_, 14, "iron", L.Y)
for k in range(10):   # fibonacci sphere
    zf = 1 - 2 * (k + 0.5) / 10
    ph = k * 2.399963
    d = V((math.sqrt(1 - zf * zf) * math.cos(ph), math.sqrt(1 - zf * zf) * math.sin(ph), zf))
    tip = 0.07 if k != 3 else 0.055
    ball.tube([bc + d * (R_B - 0.01), bc + d * (R_B + tip)], [0.022, 0.003], None, bw_, 6, "rust" if k % 2 else "iron", caps=(False, True))
ball.tube([bc + L.Z * R_B, bc + L.Z * (R_B + 0.05)], 0.01, 0.01, bw_, 6, "iron")

# ============================================================== build, check, export
body.name = "SK_Boss_GraveClawScuttler_Body"
objs = [body.build(arm=arm), mk.build(arm=arm), ball.build(arm=arm)]
solid = objs[1]
L.solidify(solid, 0.008)
alltris = sum(m.tris() for m in (body, mk, ball))
tris, lo, hi = L.scene_stats(objs)
print("SWARM_CHECK triangles (before solidify of the mask): body %d mask %d ball %d, scene total %d" % (body.tris(), mk.tris(), ball.tris(), tris))
print("SWARM_CHECK height %.3f m (bounds z %.3f .. %.3f, x %.3f .. %.3f, y %.3f .. %.3f)" % (hi.z - lo.z, lo.z, hi.z, lo.x, hi.x, lo.y, hi.y))
bad = 0
for m in (body, mk, ball):
    for w in m.w:
        if not w or sum(w.values()) <= 0:
            bad += 1
maxinf = max(len([x for x in w.values() if x > 1e-4]) for m in (body, mk, ball) for w in m.w)
print("SWARM_CHECK unweighted vertices %d, max influences before the 4-limit %d (the build keeps the top 4)" % (bad, maxinf))
vg_max = 0
for o in objs:
    for v in o.data.vertices:
        vg_max = max(vg_max, len([g for g in v.groups if g.weight > 1e-5]))
print("SWARM_CHECK max influences per vertex in the built mesh: %d" % vg_max)
print("SWARM_CHECK scale: armature %s, meshes %s" % (tuple(arm.scale), [tuple(o.scale) for o in objs]))
missing = [n for n in MANNY_CORE if n not in arm.data.bones]
print("SWARM_CHECK mannequin bones missing: %s; bones total %d; extras: %s" % (missing, len(arm.data.bones), [n for n in arm.data.bones.keys() if n not in MANNY_CORE]))
print("SWARM_CHECK hierarchy: pelvis parent=%s, spine_01 parent=%s, clavicle_l parent=%s, thigh_l parent=%s" % (
    arm.data.bones["pelvis"].parent.name, arm.data.bones["spine_01"].parent.name, arm.data.bones["clavicle_l"].parent.name, arm.data.bones["thigh_l"].parent.name))

bpy.ops.object.select_all(action="DESELECT")
for o in [arm] + objs:
    o.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.fbx(filepath=OUT + "/SK_Boss_GraveClawScuttler.fbx", use_selection=True, object_types={"ARMATURE", "MESH"},
                         use_armature_deform_only=False, add_leaf_bones=False, bake_anim=False, apply_scale_options="FBX_SCALE_ALL",
                         axis_forward="-Z", axis_up="Y", use_mesh_modifiers=True, mesh_smooth_type="FACE")
print("SWARM_CHECK exported FBX")

# ============================================================== previews
if RENDER:
    cam = L.render_setup((512, 512))
    ctr = (0, 0, 1.15)
    f = {}
    for name, d in (("front", (0, -1, 0)), ("back", (0, 1, 0)), ("side", (1, 0, 0))):
        f[name] = OUT + "/preview/_%s.png" % name
        L.shoot(cam, f[name], ctr, 2.6, d)
    L.sheet([f["front"], f["back"]], OUT + "/preview/boss_front_back.png")
    # bent-limb pose
    import mathutils

    def turn(name, axis, deg):
        pb = arm.pose.bones[name]
        h = pb.head.copy()
        M = mathutils.Matrix.Translation(h) @ mathutils.Matrix.Rotation(math.radians(deg), 4, axis) @ mathutils.Matrix.Translation(-h)
        pb.matrix = M @ pb.matrix
        bpy.context.view_layer.update()
    for nm, ax, dg in (("spine_02", "X", -12), ("upperarm_l", "X", -70), ("lowerarm_l", "X", -80), ("upperarm_r", "X", 25), ("lowerarm_r", "X", -35),
                       ("thigh_l", "X", -55), ("calf_l", "X", 75), ("thigh_r", "X", 12), ("calf_r", "X", 20), ("head", "Z", 25)):
        turn(nm, ax, dg)
    L.shoot(cam, OUT + "/preview/_bent_front.png", ctr, 2.6, (0, -1, 0))
    L.shoot(cam, OUT + "/preview/_bent_side.png", ctr, 2.6, (1, 0, 0))
    L.sheet([f["side"], OUT + "/preview/_bent_front.png"], OUT + "/preview/boss_side_bent.png")
    for p in arm.pose.bones:
        p.matrix_basis.identity()
    bpy.context.view_layer.update()
    # close-ups: head and hand
    L.shoot(cam, OUT + "/preview/_head.png", (0, -0.2, 2.0), 0.7, (0, -1, 0))
    L.shoot(cam, OUT + "/preview/_back_up.png", (0, 0.0, 1.7), 0.9, (0, 1, 0))
    L.sheet([OUT + "/preview/_head.png", OUT + "/preview/_back_up.png"], OUT + "/preview/boss_closeups.png")
    L.shoot(cam, OUT + "/preview/_hand.png", (POS["l"]["wr"].x, -0.1, 0.9), 0.8, (0, -1, 0))
    L.shoot(cam, OUT + "/preview/_front_dark.png", (0, 0, 0.5), 1.2, (0.4, -1, 0.1))
    L.sheet([OUT + "/preview/_hand.png", OUT + "/preview/_front_dark.png"], OUT + "/preview/boss_hand_legs.png")
print("SWARM_CHECK DONE")
