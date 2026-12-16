"""NAGARA - the Astras' painted layers, cut from the owner's chosen boards (Docs/Design/ref/astras-codex/15 and 16, made with Codex).
Each panel shows one effect on a plain dark ground: the ground is taken away, the thin parts keep their own light and the
glassy bodies stay partly see-through. Output: Tools/UIArt/FX/T_FX_P_*.png (colour + alpha), shown by M_FX_Paint."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as nd
H = os.path.dirname(os.path.abspath(__file__)); REF = os.path.join(H, "../../../../Docs/Design/ref/astras-codex"); OUT = os.path.join(H, "../FX")
step = lambda x, a, b: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
COL, ROW = ((3, 554), (561, 1111), (1118, 1669)), ((3, 466), (473, 938))


def cut(name, board, col, row, box, body=0.0, lo=0.035, hi=0.22, floor=None, close=4, size=1024, soft=(0.03, 0.03, 0.03, 0.03), body_line=None, tint=None, only=None):
    """box = part of the panel, 0..1. body = how solid the inside of the shape is. floor = where the ground line fades out.
    body_line = the body traced by hand, for glass as dark as the ground.
    only = keep what is inside this hand-traced line. soft = how far each side fades (left, top, right, bottom)"""
    im = np.asarray(Image.open(os.path.join(REF, board)).convert("RGB")).astype(float) / 255
    p = im[ROW[row][0]:ROW[row][1], COL[col][0]:COL[col][1]]; h, w = p.shape[:2]
    bg = np.median(np.concatenate([p[:, 4:16], p[:, -16:-4]], 1), 1); bg = nd.gaussian_filter1d(bg, 12, axis=0)[:, None]   # the ground, row by row
    d = np.clip(p - bg, 0, 1); lum = d.max(-1); a = step(lum, lo, hi)
    solid = nd.binary_closing(np.pad(a > 0.35, 20), iterations=close)[20:-20, 20:-20]; solid = nd.binary_fill_holes(solid); lab, n = nd.label(solid)
    if n:
        sz = nd.sum(solid, lab, range(1, n + 1)); solid = np.isin(lab, 1 + np.flatnonzero(sz > 900))
    solid = nd.binary_opening(solid, iterations=5); near = nd.gaussian_filter(lum, 5)                                          # only where there is light close by: not the gaps between drops
    near = step(near, 0.02, 0.10)
    if body_line:
        line = Image.new("L", (w, h)); ImageDraw.Draw(line).polygon([(u * w, v * h) for u, v in body_line], fill=255); solid = np.asarray(line) > 0; near = 1.0
    a = np.maximum(a, nd.gaussian_filter(solid.astype(float), 2.5) * body * near)
    if only:
        line = Image.new("L", (w, h)); ImageDraw.Draw(line).polygon([(u * w, v * h) for u, v in only], fill=255); a *= nd.gaussian_filter(np.asarray(line) / 255.0, 2.5)
    y, x = np.mgrid[0:h, 0:w]; y = y / h; x = x / w
    if floor: a *= 1 - step(y, floor - 0.02, floor + 0.05)
    x0, y0, x1, y1 = box; a *= step(x, x0, x0 + soft[0]) * step(x1 - x, 0, soft[2]) * step(y, y0, y0 + soft[1]) * (1 if floor else step(y1 - y, 0, soft[3]))
    # colour without the ground showing through it
    rgb = np.clip((p - bg * (1 - a[..., None])) / np.maximum(a[..., None], 0.12), 0, 1); rgb = np.where(a[..., None] > 0.02, rgb, nd.gaussian_filter(rgb, (6, 6, 0)))
    if tint: rgb = np.maximum(rgb, np.array(tint) * np.clip(solid, 0, 1)[..., None])   # clear cloth keeps its colour over a bright sky
    s = lambda t, n: slice(int(t[0] * n), int(t[1] * n)); out = np.concatenate([rgb, a[..., None]], -1)[s((y0, y1), h), s((x0, x1), w)]
    im = Image.fromarray((out * 255).astype(np.uint8), "RGBA"); k = size / max(im.size); dim = [max(4, round(v * k / 4) * 4) for v in im.size]
    im = im.resize(dim, Image.LANCZOS).filter(ImageFilter.UnsharpMask(2.2, 60, 2)); im.save(os.path.join(OUT, f"T_FX_P_{name}.png")); print(name, im.size); return name, im


def unwrap(name, board, col, row, left, right, outline, size, cloth=0.66):
    """Cloth laid flat for the 3D coat: each row of the picture runs from the line `left` to the line `right` (points (x, y), 0..1 of the panel, same count).
    outline = the cloth's edge, traced by hand; outside it only what shines is kept"""
    im = Image.open(os.path.join(REF, board)).convert("RGB").crop((COL[col][0], ROW[row][0], COL[col][1], ROW[row][1])); k = 4; w, h = im.width * k, im.height * k
    p = np.asarray(im.resize((w, h), Image.LANCZOS)).astype(float) / 255
    line = Image.new("L", (w, h)); ImageDraw.Draw(line).polygon([(u * w, v * h) for u, v in outline], fill=255); body = nd.gaussian_filter(np.asarray(line) / 255.0, 2.5)
    gold = step(p[..., 0] - 0.55 * p[..., 2], 0.16, 0.42)                                                                                # thread is warm, cloth is green
    a = np.maximum(gold * np.maximum(body, 0.0), cloth * body); fold = nd.gaussian_filter(p.max(-1), 3)[..., None]
    green = np.array((0.015, 0.25, 0.165)) * (0.6 + 2.2 * fold); thread = p * np.array((1.3, 1.05, 0.65)); g = gold[..., None]; rgb = green * (1 - g) + thread * g   # its own emerald, so a bright floor cannot wash it out
    L, R = np.array(left), np.array(right); W, H = size; t = np.linspace(0, len(L) - 1, H); at = lambda q, c: np.interp(t, range(len(q)), q[:, c])[:, None]; u = np.linspace(0, 1, W)[None]
    xx = (at(L, 0) * (1 - u) + at(R, 0) * u) * w; yy = (at(L, 1) * (1 - u) + at(R, 1) * u) * h
    out = np.stack([nd.map_coordinates(c, [yy, xx], order=1, mode="nearest") for c in (*np.moveaxis(np.clip(rgb, 0, 1), -1, 0), a)], -1)
    im = Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8), "RGBA"); im.save(os.path.join(OUT, f"T_FX_P_{name}.png")); print(name, im.size); return name, im


T, B = "15-tide-and-thread.png", "16-brass-and-rain.png"
WAVE = [(0, .42), (.05, .35), (.12, .28), (.2, .24), (.28, .21), (.35, .18), (.42, .21), (.47, .28), (.485, .33), (.45, .33), (.41, .32), (.36, .36), (.33, .43), (.32, .5), (.33, .58), (.36, .66), (.41, .73), (.45, .79), (.45, .83), (0, .83)]
ELEPHANT = [(0, .35), (.1, .28), (.2, .2), (.35, .15), (.42, .09), (.5, .055), (.57, .055), (.63, .1), (.7, .12), (.76, .15), (.8, .2), (.84, .28), (.88, .335), (.93, .345), (.955, .31), (.95, .27), (.97, .28), (.975, .33), (.94, .375), (.88, .375), (.8, .335), (.78, .32), (.775, .36), (.74, .35), (.7, .355), (.66, .39), (.62, .45), (.62, .5), (.68, .55), (.72, .62), (.74, .7), (.79, .77), (.82, .84), (0, .84)]
FORM = [(.12, .26), (.35, .145), (.47, .145), (.57, .185), (.64, .24), (.7, .32), (.75, .39), (.82, .455), (.88, .46), (.91, .42), (.93, .42), (.92, .47), (.86, .5), (.78, .49), (.71, .44), (.65, .42), (.62, .46), (.58, .56), (.5, .49), (.42, .37), (.3, .32)]
# the left half of the coat from collar (y .035) to hem (y .915): U 0 = the side seam, U 1 = the front edge. build_astra_fx.py uses the same heights
YS = [.035 + .88 * i / 22 for i in range(23)]
SIDE = [(.035, .441), (.083, .437), (.10, .345), (.16, .325), (.175, .39), (.25, .41), (.30, .43), (.35, .425), (.40, .395), (.45, .375), (.50, .35), (.55, .325), (.60, .295), (.65, .265), (.70, .235), (.755, .185), (.92, .185)]
EDGE = [(.035, .47), (.06, .483), (.10, .486), (.20, .491), (.30, .497), (.40, .497), (.50, .477), (.55, .470), (.60, .468), (.70, .470), (.80, .479), (.92, .489)]
on = lambda q: [(float(np.interp(y, [a for a, _ in q], [b for _, b in q])), y) for y in YS]
HEM = [(.487, .915), (.45, .865), (.375, .835), (.355, .80), (.335, .885), (.28, .84), (.30, .805), (.265, .80), (.225, .795), (.185, .755)]
SLEEVE_L = [(.345, .115), (.318, .20), (.285, .265), (.24, .325), (.205, .375), (.176, .412)]
SLEEVE_R = [(.402, .165), (.372, .25), (.338, .31), (.315, .37), (.300, .42), (.288, .470)]
made = [
    unwrap("CoatCloth", T, 1, 1, on(SIDE), on(EDGE), [(x, y) for x, y in on(EDGE) if y < .9] + HEM + [(x, y) for x, y in on(SIDE)[::-1] if y < .75], (512, 1024)),
    unwrap("CoatSleeve", T, 1, 1, SLEEVE_L, SLEEVE_R, SLEEVE_L + SLEEVE_R[::-1], (256, 512)),
    cut("Curl", T, 0, 0, (0.02, 0.42, 0.50, 0.86), body=0.75, floor=0.83),                  # Undertow: the first low curl (left one)
    cut("Wave", T, 1, 0, (0.0, 0.06, 0.505, 0.86), body=0.95, floor=0.82, soft=(0.14, 0.03, 0.02, 0.03), body_line=WAVE, tint=(0.015, 0.15, 0.10)),                  # the tall wave (left one)
    cut("Seam", T, 2, 0, (0.08, 0.0, 0.96, 0.92), body=0.0, floor=0.88),                    # the white seam in its splash
    cut("DustRing", B, 2, 0, (0.06, 0.0, 0.98, 0.92), body=0.13, tint=(0.56, 0.50, 0.42), floor=0.90),               # Borrowed Thunder: the broken ring
    cut("ElephantForm", B, 0, 1, (0.0, 0.06, 0.97, 0.62), body=0.85, lo=0.08, hi=0.32, soft=(0.2, 0.1, 0.03, 0.16), body_line=FORM, tint=(0.015, 0.14, 0.10)),     # Monsoon: the rain takes a shape
    cut("Elephant", B, 1, 1, (0.0, 0.02, 0.99, 0.885), body=0.95, lo=0.07, hi=0.30, floor=0.86, soft=(0.3, 0.04, 0.03, 0.03), body_line=ELEPHANT, tint=(0.015, 0.14, 0.10)),
    cut("Threads", T, 1, 1, (0.5, 0.2, 0.98, 0.68), lo=0.16, hi=0.42, only=[(.5, .235), (.56, .28), (.62, .365), (.7, .40), (.8, .37), (.96, .31), (.98, .44), (.96, .62), (.90, .67), (.85, .64), (.72, .56), (.66, .48), (.60, .45), (.5, .44)]),   # Empty Coat: the threads that stream from its front
    cut("Button", T, 2, 1, (0.28, 0.0, 0.78, 0.90), body=0.95, lo=0.06, hi=0.28, floor=0.82, body_line=[(.5 + .058 * np.cos(i * .4), .752 + .07 * np.sin(i * .4)) for i in range(16)]),      # all that is left of it
    cut("Splash", B, 2, 1, (0.02, 0.12, 0.98, 0.74), body=0.0, lo=0.06, hi=0.30, floor=0.70),
]
W, N = 480, len(made); sheet = Image.new("RGB", (W * 4, 400 * ((N + 3) // 4)), (96, 104, 92))
for i, (n, im) in enumerate(made):
    t = im.copy(); t.thumbnail((W - 10, 390)); sheet.paste(t, (i % 4 * W + 5, i // 4 * 400 + 5), t)
sheet.save(os.path.join(H, "../../../Saved/Review/fx_paint.png"))
