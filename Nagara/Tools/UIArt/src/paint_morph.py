"""NAGARA - makes the Astras' painted layers move as one picture. A layer is a fine sheet whose points know where they sit in
every stage of Codex's board: A (how it starts), B (the painting itself), C and D (two swings round B), E (how it ends).
M_FX_PaintMorph slides the points between the stages and cross-fades picture A into picture B on the way, so the low curl IS
the tall wave a moment later; a flow map keeps the painted strands running along themselves.
Out: ../FX/morph/<name>.npz (read by Tools/Blender/build_paint_morph.py), ../FX/T_FX_F_<name>.png (flow), Saved/Review/fx_morph.png.
Units: B's picture, 0..1, y down, foot of the picture at y = 1."""
import os
import numpy as np
from PIL import Image
from scipy import ndimage as nd
from scipy.interpolate import RBFInterpolator, LinearNDInterpolator
H = os.path.dirname(os.path.abspath(__file__)); FX = os.path.join(H, "../FX"); N = 40
os.makedirs(os.path.join(FX, "morph"), exist_ok=True)
tex = lambda n: np.asarray(Image.open(os.path.join(FX, f"T_FX_P_{n}.png")).convert("RGBA")).astype(np.float32) / 255
G = np.stack(np.meshgrid(np.linspace(0, 1, N + 1), np.linspace(0, 1, N + 1)), -1).reshape(-1, 2)   # the sheet: row by row


def warp(pairs, smooth=1e-4):
    """where the sheet goes when the named points move; everything between follows softly"""
    a = np.array([p for p, _ in pairs], float); b = np.array([q for _, q in pairs], float)
    return G + RBFInterpolator(a, b - a, kernel="thin_plate_spline", smoothing=smooth)(G)


def layer(name, a_tex, b_tex, box_a, box_b, A, C=None, D=None, E=None, flow=None, still=()):
    """box_* = the part of the board's panel each picture was cut from (paint_art.py). A, C, D, E = a function of the sheet or point pairs in panel units"""
    (ax0, ay0, ax1, ay1), (bx0, by0, bx1, by1) = box_a, box_b; s, o = np.array([bx1 - bx0, by1 - by0]), np.array([bx0, by0])
    pose = lambda p: G.copy() if p is None else p(G) if callable(p) else warp([((np.array(u) - o) / s, (np.array(v) - o) / s) for u, v in p])
    P = {"B": G, "A": pose(A), "C": pose(C), "D": pose(D), "E": pose(E)}
    P["uvA"] = (P["A"] * s + o - [ax0, ay0]) / [ax1 - ax0, ay1 - ay0]
    if a_tex == b_tex: P["uvA"] = G
    for k in "ACDE":                                              # a sheet that folds over itself would show the picture twice
        q = P[k].reshape(N + 1, N + 1, 2); e, f = np.diff(q, axis=1)[:-1], np.diff(q, axis=0)[:, :-1]; bad = (e[..., 0] * f[..., 1] - e[..., 1] * f[..., 0] <= 0)
        print(f"{name} {k}: {bad.sum()} folded of {bad.size}")
    # flow: along the painted strands, turned to agree with the rough directions given by hand
    t = tex(b_tex); h, w = t.shape[:2]; L = nd.gaussian_filter(t[..., :3].max(-1) * t[..., 3], 1.5); gx, gy = nd.sobel(L, 1), nd.sobel(L, 0); g = lambda q: nd.gaussian_filter(q, 9)
    xx, yy, xy = g(gx * gx), g(gy * gy), g(gx * gy); th = 0.5 * np.arctan2(2 * xy, xx - yy) + np.pi / 2; coh = np.sqrt((xx - yy) ** 2 + 4 * xy ** 2) / (xx + yy + 1e-5)
    Y, X = np.mgrid[0:h, 0:w]; uv = np.stack([X / w, Y / h], -1)
    if callable(flow): r = flow(uv)
    else: r = RBFInterpolator((np.array([p for p, _ in flow]) - o) / s, np.array([v for _, v in flow], float), kernel="linear")(uv[::8, ::8].reshape(-1, 2)).reshape(*uv[::8, ::8].shape); r = np.stack([nd.zoom(r[..., i], (h / r.shape[0], w / r.shape[1]), order=1)[:h, :w] for i in (0, 1)], -1)
    r = r / (np.linalg.norm(r, axis=-1, keepdims=True) + 1e-5); d = np.stack([np.cos(th), np.sin(th)], -1); dot = (d * r).sum(-1, keepdims=True)
    f = r + (d * np.sign(dot) - r) * np.clip(coh[..., None] * 1.6, 0, 1) * np.clip(np.abs(dot) * 2, 0, 1); f = np.stack([nd.gaussian_filter(f[..., i], 7) for i in (0, 1)], -1); f /= np.linalg.norm(f, axis=-1, keepdims=True) + 1e-5
    f[..., 1] *= (s[0] / s[1]) * (551 / 463)                       # the same speed across and up
    k = np.ones((h, w)); p = t[..., :3]; warm = nd.gaussian_filter(nd.binary_dilation((p[..., 0] > p[..., 1] * 1.25) & (t[..., 3] > .3), iterations=6).astype(float), 5); k -= np.clip(warm * 1.5, 0, 1) * (b_tex != "DustRing")   # leaves and the bell keep their shape
    for cx, cy, rad, hold in still: q = ((uv * s + o) - [cx, cy]) * [1.19, 1]; k *= 1 - hold * np.exp(-(q ** 2).sum(-1) / rad ** 2)
    fm = np.stack([f[..., 0] * .5 + .5, f[..., 1] * .5 + .5, np.clip(k, 0, 1)], -1); fm = Image.fromarray((np.clip(fm, 0, 1) * 255).astype(np.uint8)).resize((256, 256), Image.BILINEAR); fm.save(os.path.join(FX, f"T_FX_F_{name}.png"))
    np.savez(os.path.join(FX, "morph", name + ".npz"), n=N, **P); return dict(P=P, a=tex(a_tex), b=t, f=np.asarray(fm).astype(np.float32) / 255, asp=w / h, name=name)


def draw(q, m, c=0., d=0., e=0., T=0., flow=.05, speed=1.3, glow=2., px=300, pad=.12, life=1.):
    """the same sums as the material, for a look without the engine"""
    P = q["P"]; pos = P["A"] + (P["B"] - P["A"]) * m + (P["C"] - P["B"]) * c + (P["D"] - P["B"]) * d + (P["E"] - P["B"]) * e
    w, h = int(px * q["asp"] * (1 + 2 * pad)), int(px * (1 + 2 * pad)); Y, X = np.mgrid[0:h, 0:w]; at = np.stack([X / (px * q["asp"]) - pad, Y / px - pad], -1)
    uv = LinearNDInterpolator(pos, np.concatenate([P["B"], P["uvA"]], 1), fill_value=-9)(at)
    def get(t, u):
        H_, W_ = t.shape[:2]; ok = ((u >= 0) & (u <= 1)).all(-1)[..., None]; co = [u[..., 1] * (H_ - 1), u[..., 0] * (W_ - 1)]
        return np.stack([nd.map_coordinates(t[..., i], co, order=1, mode="nearest") for i in range(t.shape[2])], -1) * ok
    f = get(q["f"], uv[..., :2]); f = (f[..., :2] * 2 - 1) * f[..., 2:] * flow; p0 = (T * speed) % 1; p1 = (p0 + .5) % 1; k = abs(p0 * 2 - 1)
    def run(t, u):
        out = 0
        for p, g in ((p0, 1 - k), (p1, k)): s = get(t, u - f * p); s[..., :3] = s[..., :3] ** 2.2 * s[..., 3:]; out = out + s * g
        return out
    b = np.clip((m - .2) / .6, 0, 1); b = b * b * (3 - 2 * b); s = run(q["a"], uv[..., 2:]) * (1 - b) + run(q["b"], uv[..., :2]) * b
    return s[..., :3] * glow * life, s[..., 3:] * life


WAVE, CURL = (0.0, 0.06, 0.505, 0.86), (0.02, 0.42, 0.50, 0.86); ELE, FORM = (0.0, 0.02, 0.99, 0.885), (0.0, 0.06, 0.97, 0.62)
same = lambda P: [(p, p) for p in P]
BODY = [(0, .35), (.2, .2), (.4, .11), (.55, .05), (0, .55), (.2, .55), (.4, .5), (0, .84), (.4, .84), (.62, .86), (.99, .86), (0, .02), (.99, .02)]
sq = lambda x0, kx, ky, top=1.0: (lambda g: np.stack([x0 + (g[:, 0] - x0) * kx, 1 - (1 - g[:, 1]) * ky], -1))
made = dict(
    Wave=layer("Wave", "Curl", "Wave", CURL, WAVE,
        A=[((.49, .34), (.345, .715)), ((.42, .21), (.315, .70)), ((.35, .18), (.28, .695)), ((.2, .24), (.19, .715)), ((.1, .3), (.115, .68)), ((0, .4), (.05, .60)), ((0, .6), (.045, .72)), ((0, .83), (.07, .835)), ((.2, .82), (.21, .835)), ((.2, .5), (.19, .775)),
           ((.32, .5), (.355, .765)), ((.36, .66), (.385, .79)), ((.45, .81), (.465, .835)), ((.5, .84), (.5, .84)), ((.5, .08), (.39, .64)), ((0, .08), (.0, .5))],
        C=[((.49, .34), (.515, .41)), ((.42, .21), (.45, .235)), ((.35, .18), (.375, .165)), ((.2, .24), (.215, .215)), ((.1, .3), (.105, .285)), ((.32, .5), (.335, .5)), ((.2, .5), (.21, .495)), ((.36, .66), (.365, .665))] + same([(0, .4), (0, .6), (0, .83), (.2, .83), (.45, .82), (.5, .85), (0, .07)]),
        D=lambda g: np.stack([1 - (1 - g[:, 0]) * (.42 + .25 * g[:, 1]), 1 - (1 - g[:, 1]) * (1.12 + .25 * g[:, 0])], -1),
        E=sq(.8, 1.1, .2),
        flow=[((.35, .78), (-.5, -1)), ((.25, .65), (-.1, -1)), ((.3, .5), (0, -1)), ((.2, .45), (.2, -1)), ((.3, .3), (.8, -.5)), ((.2, .25), (1, -.35)), ((.4, .22), (1, .35)), ((.48, .32), (.4, 1)), ((.05, .35), (1, -.6)), ((.05, .6), (.2, -1)), ((.1, .8), (1, -.1))]),
    Beast=layer("Beast", "ElephantForm", "Elephant", FORM, ELE,
        A=[((.91, .245), (.865, .365)), ((.975, .32), (.93, .42)), ((.9, .38), (.87, .495)), ((.82, .32), (.75, .435)), ((.79, .22), (.70, .33)), ((.72, .12), (.655, .255)), ((.65, .1), (.6, .2)), ((.55, .05), (.46, .145)), ((.4, .11), (.34, .155)), ((.2, .2), (.15, .24)), ((0, .35), (0, .36)),
           ((.52, .12), (.46, .21)), ((.455, .2), (.39, .315)), ((.54, .31), (.475, .475)), ((.615, .38), (.57, .565)), ((.66, .25), (.63, .38)), ((.77, .37), (.69, .48)), ((.7, .45), (.665, .57)), ((.62, .48), (.6, .63)), ((.7, .6), (.66, .71)), ((.79, .8), (.73, .84)), ((.4, .5), (.37, .60)), ((0, .55), (0, .58)), ((0, .84), (0, .86)), ((.4, .84), (.4, .86)), ((.99, .86), (.97, .86)), ((0, .02), (0, .06)), ((.99, .02), (.97, .16))],
        C=[((.79, .8), (.735, .69)), ((.73, .68), (.725, .585)), ((.7, .58), (.725, .505)), ((.62, .5), (.63, .465)), ((.66, .25), (.67, .225)), ((.79, .22), (.8, .19)), ((.9, .38), (.91, .355)), ((.975, .32), (.985, .295)), ((.91, .245), (.92, .22)), ((.55, .05), (.555, .03)), ((.5, .3), (.505, .28))] + same([(0, .35), (.2, .2), (0, .55), (.2, .55), (0, .84), (.4, .84), (.62, .86), (.99, .87), (0, .02)]),
        D=[((.975, .32), (.975, .19)), ((.91, .245), (.895, .125)), ((.9, .38), (.91, .275)), ((.82, .32), (.825, .27)), ((.455, .2), (.415, .185)), ((.54, .31), (.495, .325)), ((.615, .38), (.595, .425)), ((.7, .45), (.715, .455)), ((.72, .12), (.722, .105)), ((.79, .22), (.792, .2)), ((.77, .37), (.772, .365)), ((.66, .25), (.66, .245)), ((.62, .48), (.62, .48)), ((.7, .6), (.7, .6)), ((.79, .8), (.79, .8))] + same(BODY),
        E=sq(.62, 1.12, .22),
        flow=[((.5, .08), (-1, .1)), ((.3, .17), (-1, .35)), ((.1, .3), (-1, .5)), ((.3, .35), (-1, .5)), ((.1, .5), (-1, .3)), ((.4, .45), (-1, .1)), ((.6, .55), (-.7, -.8)), ((.72, .7), (-.6, -1)), ((.3, .6), (-1, .4)), ((.3, .8), (-1, -.05)), ((.8, .78), (.5, -1)), ((.9, .35), (-1, -.3)), ((.75, .15), (-1, -.3)), ((.55, .25), (-.5, .9))],
        still=[(.74, .24, .10, 1.), (.56, .22, .12, .75), (.9, .32, .09, .5), (.7, .45, .07, 1.)]),
    Seam=layer("Seam", "Seam", "Seam", (0, 0, 1, 1), (0, 0, 1, 1), A=lambda g: np.stack([.5 + (g[:, 0] - .5) * (.35 + .25 * g[:, 1]), 1 - (1 - g[:, 1]) * .16], -1),
        E=lambda g: np.stack([.5 + (g[:, 0] - .5) * 1.28, 1 - (1 - g[:, 1]) * (.42 + .25 * np.abs(g[:, 0] - .5))], -1),
        flow=lambda u: np.stack([(u[..., 0] - .5) * np.where(u[..., 1] > .6, 2.2, .25), np.full(u.shape[:2], -1.)], -1)),
    Splash=layer("Splash", "Splash", "Splash", (0, 0, 1, 1), (0, 0, 1, 1), A=lambda g: np.stack([.5 + (g[:, 0] - .5) * .42, 1 - (1 - g[:, 1]) * .12], -1),
        E=lambda g: np.stack([.5 + (g[:, 0] - .5) * 1.3, 1 - (1 - g[:, 1]) * .38], -1), flow=lambda u: np.stack([(u[..., 0] - .5) * 1.8, u[..., 1] - 1.15], -1)),
    Dust=layer("Dust", "DustRing", "DustRing", (0, 0, 1, 1), (0, 0, 1, 1), A=lambda g: .5 + (g - .5) * (.12 + .2 * np.linalg.norm(g - .5, axis=1, keepdims=True)),
        E=lambda g: .5 + (g - .5) * (1.18 + .3 * np.linalg.norm(g - .5, axis=1, keepdims=True)), flow=lambda u: u - .5),
    Threads=layer("Threads", "Threads", "Threads", (0, 0, 1, 1), (0, 0, 1, 1), A=lambda g: np.stack([g[:, 0] * .12, .35 + (g[:, 1] - .35) * (.5 + .1 * g[:, 0])], -1),   # held at the chest (u = 0), the ends wave
        C=lambda g: np.stack([g[:, 0], g[:, 1] + .11 * g[:, 0] * np.sin(g[:, 0] * 5.5)], -1), D=lambda g: np.stack([g[:, 0] * (1 - .05 * g[:, 0]), g[:, 1] + .10 * g[:, 0] * np.cos(g[:, 0] * 7 + g[:, 1] * 2)], -1),
        E=lambda g: np.stack([g[:, 0] * 1.35, .35 + (g[:, 1] - .35) * (1 + .5 * g[:, 0])], -1), flow=lambda u: np.stack([np.ones(u.shape[:2]), u[..., 1] * 0], -1)),
    Button=layer("Button", "Button", "Button", (0, 0, 1, 1), (0, 0, 1, 1), A=lambda g: np.stack([.5 + (g[:, 0] - .5) * .5, g[:, 1] * .55], -1),
        C=lambda g: np.stack([g[:, 0] + .13 * (1 - g[:, 1]) * np.sin(g[:, 1] * 6), g[:, 1]], -1), D=lambda g: np.stack([g[:, 0] + .10 * (1 - g[:, 1]) * np.cos(g[:, 1] * 8), g[:, 1]], -1),
        E=lambda g: np.stack([g[:, 0], 1 - (1 - g[:, 1]) * .3], -1), flow=lambda u: np.stack([u[..., 0] * 0, -np.ones(u.shape[:2])], -1), still=[(.40, .84, .2, 1.)]),
)
if __name__ == "__main__":
    S = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1)); rows = []
    rows.append([draw(made["Wave"], m=S(t / .42), c=S((t - .42) / .3) * .8, d=0 if t < .78 else S((t - .78) / .22), T=t * .64, flow=.07) for t in (0, .12, .24, .36, .55, .74, .9, 1)])
    rows.append([draw(made["Seam"], m=1 - (1 - min(t / .3, 1)) ** 3, e=S((t - .45) / .6), T=t, life=1 - S((t - .6) / .5)) for t in (0, .05, .1, .2, .35, .6, .8, .95)])
    rows.append([draw(made["Beast"], m=S((t - .5) / .4), c=0 if t < .9 else .5 - .5 * np.cos((t - .9) * 9), d=0 if t < .9 else .5 - .5 * np.cos((t - .9) * 6), e=S((t - 2) / .5), T=t) for t in (0, .6, .68, .78, .95, 1.25, 1.6, 2.2)])
    rows.append([draw(made["Dust"], m=1 - (1 - min(t / .25, 1)) ** 3, e=S((t - .25) / .9), T=t, flow=.03, life=1 - S((t - .5) / .6)) for t in (0, .04, .08, .16, .3, .6, .8, .95)])
    rows.append([draw(made["Threads"], m=S(t / .3), c=np.sin(t * 5), d=np.sin(t * 3.4), T=t, flow=.03) for t in (0, .1, .2, .4, .7, 1, 1.3)] + [draw(made["Button"], m=1, c=.5, T=0)])
    W = 330; out = []
    for r in rows:
        line = []
        for rgb, a in r:
            bg = np.linspace(.42, .10, a.shape[0])[:, None, None] * np.array([.8, .95, .9]); c = np.clip(rgb + bg * (1 - np.clip(a, 0, 1)), 0, 1) ** (1 / 2.2); line.append(np.asarray(Image.fromarray((c * 255).astype(np.uint8)).resize((W, int(W * r[0][1].shape[0] / r[0][1].shape[1])))))
        out.append(np.concatenate(line, 1))
    Image.fromarray(np.concatenate(out)).save(os.path.join(H, "../../../Saved/Review/fx_morph.png"))
