"""NAGARA UI - the dark menu set (our own, drawn here; no source art), white in alpha so the game tints it:
T_HUD_Veil  the smoke band behind the chosen word
T_HUD_Rule  a tapered, worn line
T_HUD_Sigil_<Branch>  four etched marks for the boon branches (geometric; no religious signs)"""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, "..", "HUD")


def save(name, al):
    al = Image.fromarray((np.clip(al, 0, 1) * 255).astype(np.uint8))
    w = Image.new("L", al.size, 255)
    Image.merge("RGBA", [w, w, w, al]).save(os.path.join(OUT, name + ".png")); print(name, al.size)


smoke = np.asarray(Image.open(os.path.join(OUT, "T_HUD_SmokeA.png")).split()[3].resize((1024, 512), Image.LANCZOS)).astype(float) / 255
grain = np.random.default_rng(5)

W, H = 1024, 128
x = np.linspace(-1, 1, W)[None, :]; y = np.linspace(-1, 1, H)[:, None]
fall = np.clip(1 - np.abs(x) ** 2.2, 0, 1) ** 1.6 * np.exp(-(y / 0.42) ** 2)
save("T_HUD_Veil", fall * (0.42 + 0.9 * smoke[300:300 + H, :]))

W, H = 1024, 8
x = np.linspace(-1, 1, W); worn = np.interp(np.arange(W), np.arange(0, W, 7), grain.uniform(0.55, 1, len(range(0, W, 7))))
line = np.zeros((H, W)); taper = np.clip(1 - np.abs(x), 0, 1) ** 0.8 * worn
line[3] = taper; line[4] = taper * 0.6
save("T_HUD_Rule", line)

S = 1024; C = S / 2
pt = lambda r, deg: (C + r * np.sin(np.radians(deg)), C - r * np.cos(np.radians(deg)))


def sigil(name, draw):
    im = Image.new("L", (S, S), 0); d = ImageDraw.Draw(im)
    for r, w in ((470, 7), (440, 3)): d.ellipse([C - r, C - r, C + r, C + r], outline=255, width=w)
    for k in range(48):                                  # a worn, graduated rim
        d.line([pt(440, k * 7.5), pt(424 if k % 4 else 400, k * 7.5)], fill=255, width=4)
    draw(d)
    a = np.asarray(im.filter(ImageFilter.GaussianBlur(1.6))).astype(float) / 255
    n = np.asarray(Image.fromarray((grain.random((128, 128)) * 255).astype(np.uint8)).resize((S, S), Image.BICUBIC)).astype(float) / 255
    n2 = np.asarray(Image.fromarray((grain.random((24, 24)) * 255).astype(np.uint8)).resize((S, S), Image.BICUBIC)).astype(float) / 255
    a *= np.clip((0.6 * n + 0.6 * n2 - 0.28) * 4, 0.12, 1)   # chipped like an old engraving
    al = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).resize((256, 256), Image.LANCZOS)
    save("T_HUD_Sigil_" + name, np.asarray(al).astype(float) / 255)


def protector(d):   # a round shield behind a planted blade
    for r, w in ((300, 12), (250, 4), (90, 8)): d.ellipse([C - r, C - r, C + r, C + r], outline=255, width=w)
    for k in range(8): d.polygon([pt(105, k * 45 - 9), pt(236, k * 45), pt(105, k * 45 + 9)], outline=255, width=5)
    d.polygon([(C - 26, 190), (C, 118), (C + 26, 190), (C + 18, 800), (C, 880), (C - 18, 800)], fill=255)
    d.line([(C, 200), (C, 800)], fill=0, width=5)
    d.rectangle([C - 110, 262, C + 110, 284], fill=255)


def scout(d):       # two crossing crescents: a turn out of the way
    for a0, off in ((200, -70), (20, 70)):
        d.arc([C - 290 + off, C - 290, C + 290 + off, C + 290], a0, a0 + 150, fill=255, width=26)
        d.arc([C - 230 + off, C - 230, C + 230 + off, C + 230], a0 + 12, a0 + 130, fill=255, width=5)
    d.polygon([pt(330, 45), pt(40, 135), pt(330, 225), pt(40, 315)], outline=255, width=9)
    d.ellipse([C - 22, C - 22, C + 22, C + 22], fill=255)


def worker(d):      # a hammer head over split stone
    d.polygon([(330, 250), (694, 250), (724, 330), (694, 410), (330, 410), (300, 330)], outline=255, width=14)
    d.line([(352, 290), (672, 290)], fill=255, width=5); d.line([(352, 370), (672, 370)], fill=255, width=5)
    d.rectangle([C - 22, 410, C + 22, 640], fill=255)
    for pts in ([(512, 650), (470, 720), (520, 770), (480, 880)], [(512, 690), (600, 730), (640, 800)], [(495, 720), (400, 750), (350, 810)]):
        d.line(pts, fill=255, width=11, joint="curve")
    d.line([(280, 660), (744, 660)], fill=255, width=9)


def scholar(d):     # an open eye with a burst of light in it
    for k, w in ((0, 13), (34, 5)):
        up = [(C + x, C - (190 - k) * np.cos(x / (330 - k) * np.pi / 2) ** 1.15) for x in np.linspace(-330 + k, 330 - k, 60)]
        d.line(up, fill=255, width=w, joint="curve"); d.line([(x, 2 * C - y) for x, y in up], fill=255, width=w, joint="curve")
    d.ellipse([C - 118, C - 118, C + 118, C + 118], outline=255, width=7)
    for k in range(14): d.line([pt(52, k * 360 / 14), pt(82 if k % 2 else 110, k * 360 / 14)], fill=255, width=6)
    d.ellipse([C - 32, C - 32, C + 32, C + 32], fill=255)
    for k in (-50, -25, 0, 25, 50): d.line([pt(232 + abs(k) * 0.6, k), pt(330 if k else 372, k)], fill=255, width=9); d.line([pt(232 + abs(k) * 0.6, k + 180), pt(330 if k else 372, k + 180)], fill=255, width=9)


for n, f in {"Protector": protector, "Scout": scout, "Worker": worker, "Scholar": scholar}.items(): sigil(n, f)
