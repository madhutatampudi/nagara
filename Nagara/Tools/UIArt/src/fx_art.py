"""NAGARA - Astra effect textures (our own, drawn here). Grey masks in RGB+A; the material colours and erodes them.
T_FX_Streak  long torn strokes along U (slashes, beams, shock walls)      T_FX_Crack  a ground fissure seen from above (radial)
T_FX_Seal    the etched casting circle, same hand as the UI sigils        T_FX_Puff   one billow of ink smoke
T_FX_Splash a torn crown of water (or dust) standing on the ground
T_FX_Ripple  rings on a wet ground, from above
R = shape, G = a second, finer layer used for the pale core, B = erosion noise (what burns away first)"""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy.ndimage import gaussian_filter, map_coordinates
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "FX"); os.makedirs(OUT, exist_ok=True)
R = np.random.default_rng(21)


def noise(h, w, sy, sx, seed):
    n = gaussian_filter(np.random.default_rng(seed).normal(size=(h, w)), (sy, sx), mode="wrap"); lo, hi = np.percentile(n, (1, 99))
    return np.clip((n - lo) / (hi - lo), 0, 1)


def fbm(h, w, s, seed): return np.clip(sum(noise(h, w, s / 2 ** k, s / 2 ** k, seed + k) * 0.5 ** k for k in range(4)) / 1.6, 0, 1)


def save(name, r, g, b):
    a = np.stack([r, g, b, r], -1); Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8), "RGBA").save(os.path.join(OUT, name + ".png")); print(name, a.shape)


step = lambda x, a, b: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))

# --- strokes: brush-like streaks, dense at the hot edge (v = 0) and torn apart toward v = 1
H, W = 256, 1024
v = np.linspace(0, 1, H)[:, None]
warp = (noise(H, W, 30, 90, 3) - .5) * 26
yy, xx = np.mgrid[0:H, 0:W]
st = 0.6 * noise(H, W, 2.2, 120, 5) + 0.4 * noise(H, W, 5, 60, 6)
st = map_coordinates(st, [(yy + warp) % H, xx], order=1, mode="wrap")
body = step(st, 0.30 + 0.42 * v, 0.46 + 0.42 * v) * step(1 - v, 0, 0.12) * step(v, 0, 0.05)
core = step(st, 0.5, 0.8) * np.exp(-((v - 0.09) / 0.10) ** 2)
save("T_FX_Streak", body, core, np.clip(0.55 * noise(H, W, 8, 40, 9) + 0.45 * (1 - v), 0, 1))

# --- fissure: branching cracks from the middle, wide at the root
S = 1024; C = S / 2
im = Image.new("L", (S, S), 0); fine = Image.new("L", (S, S), 0); d, e = ImageDraw.Draw(im), ImageDraw.Draw(fine)


def crack(x, y, a, length, w, depth):
    home = a
    n = int(length / 14)
    for i in range(n):
        a = home + (a - home) * 0.72 + R.normal(0, 0.34); k = 1 - i / n; ww = max(1.0, w * k ** 0.8 * R.uniform(0.7, 1.25))
        x2, y2 = x + 14 * np.cos(a), y + 14 * np.sin(a)
        p = np.array([-np.sin(a), np.cos(a)]) * ww / 2; q = p * k
        d.polygon([(x + p[0], y + p[1]), (x2 + q[0], y2 + q[1]), (x2 - q[0], y2 - q[1]), (x - p[0], y - p[1])], fill=255)
        d.ellipse([x2 - ww * k / 2, y2 - ww * k / 2, x2 + ww * k / 2, y2 + ww * k / 2], fill=255)
        if ww > 5: e.line([(x, y), (x2, y2)], fill=255, width=max(1, int(ww * 0.28)))
        if depth and R.random() < 0.17: crack(x2, y2, a + R.choice([-1, 1]) * R.uniform(0.5, 1.1), length * k * R.uniform(0.3, 0.6), ww * 0.6, depth - 1)
        x, y = x2, y2


for k in range(9): crack(C, C, k * 2 * np.pi / 9 + R.normal(0, 0.18), R.uniform(330, 470), R.uniform(15, 26), 2)
rad = np.hypot(*(np.mgrid[0:S, 0:S] - C)) / C
soft = lambda i, s: np.asarray(i.filter(ImageFilter.GaussianBlur(s))).astype(float) / 255
glow = np.clip(soft(im, 1.4) + 0.55 * soft(im, 16), 0, 1) * step(1 - rad, 0, 0.12)
save("T_FX_Crack", glow, np.clip(soft(fine, 1.2), 0, 1), np.clip(1 - rad * 0.8 + 0.35 * (fbm(S, S, 30, 40) - .5), 0, 1))

# --- casting circle: rings, ticks, a twelve-point thorn star, glyph strokes (invented marks, no script, no religious signs)
B = 2; s = S * B; im = Image.new("L", (s, s), 0); fine = Image.new("L", (s, s), 0); d, e = ImageDraw.Draw(im), ImageDraw.Draw(fine); c = s / 2
pt = lambda r, deg: (c + r * B * np.sin(np.radians(deg)), c - r * B * np.cos(np.radians(deg)))
ring = lambda q, r, w: q.ellipse([c - r * B, c - r * B, c + r * B, c + r * B], outline=255, width=int(w * B))
for r, w in ((498, 5), (484, 2), (400, 3), (292, 7), (278, 2), (120, 4)): ring(d, r, w)
ring(e, 292, 3)
for k in range(72): d.line([pt(484, k * 5), pt(474 if k % 6 else 456, k * 5)], fill=255, width=3 * B)
for k in range(12):
    a = k * 30; d.polygon([pt(278, a - 11), pt(394, a), pt(278, a + 11), pt(300, a)], outline=255, width=3 * B); e.line([pt(300, a), pt(392, a)], fill=255, width=3 * B)
    d.polygon([pt(122, a + 15 - 6), pt(272, a + 15), pt(122, a + 15 + 6)], outline=255, width=2 * B)
for k in range(24):                                      # a band of invented glyphs
    a = k * 15 + 7.5; q = R.integers(0, 4, 3); r0, r1 = 412, 450
    d.line([pt(r0, a - 2.2), pt(r1, a - 2.2 + 1.4 * q[0] - 2)], fill=255, width=4 * B); d.line([pt(r1 if q[1] % 2 else r0, a - 2), pt((r0 + r1) / 2 + 8 * (q[2] - 1), a + 2.4)], fill=255, width=4 * B)
    if q[2] > 1: d.ellipse([pt(430, a + 3)[0] - 4 * B, pt(430, a + 3)[1] - 4 * B, pt(430, a + 3)[0] + 4 * B, pt(430, a + 3)[1] + 4 * B], fill=255)
im, fine = im.resize((S, S), Image.LANCZOS), fine.resize((S, S), Image.LANCZOS)
worn = np.clip(fbm(S, S, 14, 60) * 2.6 - 0.35, 0.25, 1)
ang = (np.arctan2(*(np.mgrid[0:S, 0:S] - C)) / (2 * np.pi)) % 1
save("T_FX_Seal", np.clip(soft(im, 0.6) * worn + 0.35 * soft(im, 9), 0, 1), soft(fine, 1) * worn, np.clip(0.75 * np.abs(ang * 2 - 1) + 0.25 * fbm(S, S, 20, 70), 0, 1))

# --- one billow: hard, rounded lobes like a brushed ink cloud
S = 512; yy, xx = np.mgrid[0:S, 0:S] / S - 0.5
field = np.full((S, S), 9.0); shade = np.zeros((S, S))
for k in range(34):
    a, q = R.uniform(0, 2 * np.pi), R.uniform(0, 0.26) ; r = R.uniform(0.07, 0.17) * (1.2 - q * 1.6); cx, cy = q * np.cos(a), q * np.sin(a)
    dd = np.hypot(xx - cx, yy - cy) - r; near = dd < field; lit = np.clip(0.5 - ((yy - cy) * 0.8 + (xx - cx) * 0.4) / r * 0.5, 0, 1)
    shade = np.where(near & (dd < 0), lit, shade); field = np.minimum(field, dd)
field += (fbm(S, S, 22, 90) - 0.5) * 0.13
mask = step(-field, -0.01, 0.10) ** 0.8
save("T_FX_Puff", mask, np.clip(gaussian_filter(shade, 3), 0, 1) * mask, np.clip(fbm(S, S, 34, 95) * 0.7 + 0.3 * step(-field, 0, 0.14), 0, 1))
# --- petal of the Bastion's bud: bright rim, midrib and veins over a thin skin (U across, V: tip at the top of the picture)
H = W = 512; yy, xx = np.mgrid[0:H, 0:W] / H; s_ = np.abs(xx * 2 - 1); t_ = 1 - yy
rim = np.exp(-((1 - s_) / 0.035) ** 2) + np.exp(-((1 - t_) / 0.035) ** 2) + 0.8 * np.exp(-(t_ / 0.03) ** 2)
vein = 0.7 * np.exp(-(s_ / 0.016) ** 2) * (1 - 0.7 * t_) + 0.30 * np.exp(-(((t_ * 5 - s_ * 2.2) % 1 - 0.5) / 0.04) ** 2) * (1 - s_) * step(s_, 0.02, 0.1) * step(0.75 - t_, 0, 0.3)
skin = 0.05 + 0.10 * fbm(H, W, 60, 120) + 0.34 * s_ ** 5 + 0.30 * (1 - t_) ** 6     # clear in the middle: the fight must be seen through it
burnt = np.clip(0.55 * fbm(H, W, 40, 130) + 0.45 * t_, 0, 1)
save("T_FX_Petal", np.clip(skin, 0, 1), np.clip(rim * 0.12, 0, 1), burnt)

# --- splash crown: spikes of water thrown up from a foaming foot, beads above them (V 0 = ground; U tiles)
H, W = 512, 1024; v = np.linspace(0, 1, H)[:, None]; yy, xx = np.mgrid[0:H, 0:W]
lean = xx + (noise(1, W, .1, 60, 225) - .5) * 260 * v ** 1.5                                                               # the jets bend as they climb
comb = 0.55 * noise(1, W, .1, 34, 226)[0] + 0.45 * noise(1, W, .1, 9, 227)[0]; jet = map_coordinates(comb, [lean % W], order=1, mode="wrap")
tip = 0.10 + 0.95 * step(jet, 0.30, 0.95) ** 1.3 + 0.16 * (map_coordinates(noise(H, W, 26, 4, 228), [yy, lean % W], order=1, mode="wrap") - .5) + 0.10 * (fbm(H, W, 8, 221) - .5)
spray = step(tip - v, 0, 0.05); beads = step(noise(H, W, 2.4, 2.4, 222), 0.88, 0.97) * step(0.95 - v, 0, 0.3); lace = 1 - np.abs(fbm(H, W, 10, 223) * 2 - 1)
save("T_FX_Splash", np.clip(spray * (0.34 + 0.5 * step(lace, 0.45, 0.8) + 0.3 * step(0.2 - v, 0, 0.2)) + 0.8 * beads, 0, 1),
     np.clip(spray * step(lace, 0.6, 0.9) + spray * np.exp(-((tip - v) / 0.05) ** 2) * 0.8 + beads, 0, 1), np.clip(0.75 * v + 0.35 * fbm(H, W, 16, 224), 0, 1))

# --- ripples from above: thin broken rings, closer together toward the rim
S = 1024; C = S / 2; gy, gx = np.mgrid[0:S, 0:S] - C; rad = np.hypot(gy, gx) / C; bend = rad + 0.035 * (fbm(S, S, 60, 230) - .5)
rings = sum(a * np.exp(-((bend - r) / w) ** 2) for r, w, a in ((0.16, .012, .8), (0.33, .012, .7), (0.50, .013, .9), (0.66, .011, .7), (0.80, .010, .8), (0.91, .008, .6))) * (0.25 + 0.75 * step(fbm(S, S, 45, 231), 0.3, 0.6))
wet = 0.22 * step(0.93 - bend, 0, 0.3) * (0.6 + 0.4 * fbm(S, S, 30, 232))
save("T_FX_Ripple", np.clip(wet + 0.75 * rings, 0, 1) * step(1 - rad, 0, 0.04), np.clip(rings * 0.6, 0, 1), np.clip(rad * 0.7 + 0.3 * fbm(S, S, 40, 233), 0, 1))

# --- lightning ribbon: white-hot thread, torn sheath (U along the bolt)
H, W = 64, 512; v = np.abs(np.linspace(-1, 1, H))[:, None]; j = noise(1, W, .1, 5, 140)
save("T_FX_Bolt", np.clip(np.exp(-(v / (0.34 + 0.3 * j)) ** 2) * step(1 - v, 0, 0.3), 0, 1) * np.ones((H, W)), np.clip(np.exp(-(v / 0.17) ** 2), 0, 1) * np.ones((H, W)), np.clip(noise(H, W, 6, 10, 150), 0, 1))
o = Image.new("RGB", (1536, 1280))
for i, (n, sz) in enumerate((("Splash", (1024, 512)), ("Ripple", (512, 512)))):
    o.paste(Image.open(os.path.join(OUT, f"T_FX_{n}.png")).convert("RGB").resize(sz), ((0, 768), (1024, 768))[i])
for i, (n, sz) in enumerate((("Streak", (1024, 256)), ("Crack", (512, 512)), ("Seal", (512, 512)), ("Puff", (512, 512)), ("Petal", (256, 256)), ("Bolt", (256, 256)))):
    o.paste(Image.open(os.path.join(OUT, f"T_FX_{n}.png")).convert("RGB").resize(sz), ((0, 0), (0, 256), (512, 256), (1024, 256), (1024, 0), (1280, 0))[i])
o.save(os.path.join(OUT, "..", "..", "..", "Saved", "Review", "fx.png"))
