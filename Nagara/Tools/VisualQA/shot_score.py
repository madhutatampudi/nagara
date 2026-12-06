#!/usr/bin/env python
"""Score game screenshots with numbers (contrast, palette, detail, tiling, lawn, similarity to a reference).
Usage: shot_score.py --shot A.png [--ref R.png] [--before B.png] [--crop-hud] [--json out.json]
Each of --shot/--ref/--before may be a file or a folder (files paired by name; one ref file applies to all)."""
import argparse, json, os, sys
import numpy as np
from PIL import Image
from scipy import ndimage as ndi
from skimage import color, filters, metrics, transform

W = 512  # analysis width
BLACK, WHITE = 0.03, 0.97
GREEN_HUE = (0.17, 0.45)   # HSV hue 61..162 deg
LAWN_SAT, LAWN_VAR = 0.15, 0.025  # min saturation, max local luma std
EDGE_T = 0.06              # Sobel magnitude counted as an edge

MEANING = {
 "p5": "dark end of the image (0..1); near 0 = black floor", "p50": "median brightness (0..1)",
 "p95": "bright end (0..1); near 1 = hot highlights", "rms_contrast": "std of luminance; ~0.15 flat, 0.25+ punchy",
 "crushed": "share of pixels < 0.03 (pure black, detail lost)", "clipped": "share of pixels > 0.97 (blown white)",
 "sat": "mean saturation (0..1); how colourful", "warmth": "mean Lab b*; + warm/yellow, - cool/blue",
 "detail_ground": "edge density in ground region (bottom 40%, centre 60%); low = smooth/blurry",
 "detail_all": "edge density, whole frame", "var_ground": "mean local variance x1000, ground; texture richness",
 "tiling": "autocorr peak off zero lag in ground (0..1); high = visible repeats",
 "lawn": "share of ground that is green AND flat; high = flat green carpet",
 "ssim": "structure match with ref (greyscale 512w); low weight",
 "hist_lum": "luminance histogram overlap with ref (1 = same)", "hist_hue": "hue histogram overlap with ref (1 = same)",
 "pal_dist": "CIEDE2000 distance between palettes; 0 = same, >20 very different",
 "d_sat": "shot sat minus ref sat", "d_warmth": "shot warmth minus ref warmth",
}
# metrics that are meaningful as "closer to ref is better"; others are plain deltas
TO_REF = ["p5", "p50", "p95", "rms_contrast", "crushed", "clipped", "sat", "warmth", "detail_ground", "detail_all",
          "var_ground", "tiling", "lawn", "ssim", "hist_lum", "hist_hue", "pal_dist"]
HIGHER_BETTER = {"ssim", "hist_lum", "hist_hue"}
LOWER_BETTER = {"pal_dist"}

def load(path, crop_hud):
    im = Image.open(path).convert("RGB")
    im = im.resize((W, max(1, round(im.height * W / im.width))), Image.LANCZOS)
    rgb = np.asarray(im, dtype=np.float64) / 255.0
    valid = np.ones(rgb.shape[:2], bool)
    if crop_hud:
        h, w = valid.shape
        def box(x0, y0, x1, y1): valid[int(y0 * h):int(y1 * h), int(x0 * w):int(x1 * w)] = False
        box(0, 0, .22, .14); box(.3, 0, .7, .08); box(0, .78, .25, 1); box(.82, .75, 1, 1)
    return rgb, valid

def kmeans(px, k=6, iters=25, seed=0):
    rng = np.random.default_rng(seed)
    if len(px) > 20000: px = px[rng.choice(len(px), 20000, replace=False)]
    c = px[rng.choice(len(px), k, replace=False)]
    for _ in range(iters):
        lab = np.argmin(((px[:, None] - c[None]) ** 2).sum(2), 1)
        for i in range(k):
            if (lab == i).any(): c[i] = px[lab == i].mean(0)
    lab = np.argmin(((px[:, None] - c[None]) ** 2).sum(2), 1)
    share = np.bincount(lab, minlength=k) / len(px)
    o = np.argsort(-share)
    return c[o], share[o]

def palette_dist(pa, pb):
    (ca, sa), (cb, sb) = pa, pb
    d = color.deltaE_ciede2000(ca[:, None, :], cb[None, :, :])
    return float(0.5 * ((sa * d.min(1)).sum() + (sb * d.min(0)).sum()))

def autocorr_peak(g, valid):
    g = np.where(valid, g, g[valid].mean() if valid.any() else 0.5)
    g = g - ndi.gaussian_filter(g, 12)               # remove lighting gradients
    g = g * np.outer(np.hanning(g.shape[0]), np.hanning(g.shape[1]))
    f = np.fft.rfft2(g, s=(g.shape[0] * 2, g.shape[1] * 2))
    ac = np.fft.fftshift(np.fft.irfft2(f * np.conj(f)))
    ac /= ac.max() + 1e-12
    cy, cx = np.array(ac.shape) // 2
    yy, xx = np.ogrid[:ac.shape[0], :ac.shape[1]]
    r = np.hypot(yy - cy, xx - cx)
    ring = (r > 14) & (r < min(g.shape) * 0.45)     # skip the central lobe, ignore far unreliable lags
    return float(ac[ring].max())

def measure(rgb, valid):
    h, w, _ = rgb.shape
    lum = rgb @ np.array([0.2126, 0.7152, 0.0722])
    m = {}
    L = lum[valid]
    m["p5"], m["p50"], m["p95"] = [float(x) for x in np.percentile(L, [5, 50, 95])]
    m["rms_contrast"] = float(L.std()); m["crushed"] = float((L < BLACK).mean()); m["clipped"] = float((L > WHITE).mean())
    hsv = color.rgb2hsv(rgb); lab = color.rgb2lab(rgb)
    m["sat"] = float(hsv[..., 1][valid].mean()); m["warmth"] = float(lab[..., 2][valid].mean())
    sob = filters.sobel(lum)
    gm = np.zeros_like(valid); gm[int(h * .6):, int(w * .2):int(w * .8)] = True
    gv = gm & valid
    m["detail_all"] = float((sob[valid] > EDGE_T).mean()); m["detail_ground"] = float((sob[gv] > EDGE_T).mean())
    mu = ndi.uniform_filter(lum, 5); lvar = np.maximum(ndi.uniform_filter(lum ** 2, 5) - mu ** 2, 0)
    m["var_ground"] = float(lvar[gv].mean() * 1000)
    y0, y1, x0, x1 = int(h * .6), h, int(w * .2), int(w * .8)
    m["tiling"] = autocorr_peak(lum[y0:y1, x0:x1], valid[y0:y1, x0:x1])
    hue, s, v = hsv[..., 0], hsv[..., 1], hsv[..., 2]
    green = (hue > GREEN_HUE[0]) & (hue < GREEN_HUE[1]) & (s > LAWN_SAT) & (v > 0.08)
    m["lawn"] = float((green & (np.sqrt(lvar) < LAWN_VAR))[gv].mean())
    return m

def pair_metrics(m, rgb, valid, ref):
    """ref = (rgb, valid, metrics) or None; adds palette, similarity and ref-difference metrics."""
    lab = color.rgb2lab(rgb)
    pal = kmeans(lab[valid])
    out = {"_palette": [(color.lab2rgb(c[None, None])[0, 0] * 255).round().astype(int).tolist() + [round(float(s), 3)]
                        for c, s in zip(*pal)], "_pal_lab": pal}
    if ref is None: return out
    rrgb, rvalid, rm, rpal = ref
    out["pal_dist"] = palette_dist(pal, rpal)
    out["d_sat"] = m["sat"] - rm["sat"]; out["d_warmth"] = m["warmth"] - rm["warmth"]
    g = lambda a: transform.resize(color.rgb2gray(a), (288, 512), anti_aliasing=True)
    out["ssim"] = float(metrics.structural_similarity(g(rgb), g(rrgb), data_range=1.0))
    lum = lambda a, v: (a @ np.array([0.2126, 0.7152, 0.0722]))[v]
    hi = lambda x, rng, b: np.histogram(x, b, rng)[0] / max(1, len(x))
    out["hist_lum"] = float(np.minimum(hi(lum(rgb, valid), (0, 1), 64), hi(lum(rrgb, rvalid), (0, 1), 64)).sum())
    hh = lambda a, v: color.rgb2hsv(a)[..., 0][v & (color.rgb2hsv(a)[..., 1] > 0.1)]
    out["hist_hue"] = float(np.minimum(hi(hh(rgb, valid), (0, 1), 36), hi(hh(rrgb, rvalid), (0, 1), 36)).sum())
    return out

def analyse(path, crop, ref):
    rgb, valid = load(path, crop)
    m = measure(rgb, valid); m.update(pair_metrics(m, rgb, valid, ref)); return m

def prep_ref(path, crop):
    rgb, valid = load(path, crop); m = measure(rgb, valid)
    return (rgb, valid, m, kmeans(color.rgb2lab(rgb)[valid]))

def files(p):
    if os.path.isdir(p): return {f: os.path.join(p, f) for f in sorted(os.listdir(p)) if f.lower().endswith((".png", ".jpg", ".jpeg"))}
    return {os.path.basename(p): p}

def pick(d, name, single_ok=True):
    if name in d: return d[name]
    return next(iter(d.values())) if single_ok and len(d) == 1 else None

def better(k, v, b, r):
    """Is the change before->v moving toward the ref? Only meaningful for TO_REF metrics."""
    if k not in TO_REF or (r is None and k not in HIGHER_BETTER | LOWER_BETTER): return ""
    if k in HIGHER_BETTER: d = v - b
    elif k in LOWER_BETTER: d = b - v
    else: d = abs(b - r) - abs(v - r)
    return "closer" if d > 1e-4 else ("farther" if d < -1e-4 else "same")

def report(name, m, ref_m, bef_m):
    print(f"\n== {name} ==")
    print("palette (r,g,b,share): " + "  ".join(f"({a},{b},{c},{s})" for a, b, c, s in m["_palette"]))
    cols = ["shot"] + (["ref"] if ref_m else []) + (["before", "delta", "toward ref"] if bef_m else [])
    print(f"{'metric':<14}" + "".join(f"{c:>11}" for c in cols) + "  meaning")
    keys = [k for k in MEANING if k in m or (ref_m and k in ref_m)]
    for k in keys:
        row = f"{k:<14}{m[k]:>11.3f}" if k in m else f"{k:<14}{'':>11}"
        if ref_m: row += f"{ref_m.get(k, float('nan')):>11.3f}" if k in ref_m and k in TO_REF else f"{'':>11}"
        if bef_m:
            b = bef_m.get(k)
            if b is None or k not in m: row += f"{'':>11}{'':>11}{'':>11}"
            else:
                rv = ref_m.get(k) if ref_m else None
                row += f"{b:>11.3f}{m[k] - b:>+11.3f}{better(k, m[k], b, rv):>11}"
        print(row + "  " + MEANING[k])

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--shot", required=True); ap.add_argument("--ref"); ap.add_argument("--before")
    ap.add_argument("--crop-hud", action="store_true"); ap.add_argument("--json")
    a = ap.parse_args()
    shots = files(a.shot); refs = files(a.ref) if a.ref else {}; befs = files(a.before) if a.before else {}
    ref_cache, results = {}, {}
    for name, path in shots.items():
        rp = pick(refs, name) if refs else None
        ref = None
        if rp:
            if rp not in ref_cache: ref_cache[rp] = prep_ref(rp, a.crop_hud)
            ref = ref_cache[rp]
        m = analyse(path, a.crop_hud, ref)
        bp = pick(befs, name) if befs else None
        bm = analyse(bp, a.crop_hud, ref) if bp else None
        report(name, m, ref[2] if ref else None, bm)
        clean = lambda d: {k: v for k, v in d.items() if k != "_pal_lab"}
        results[name] = {"shot": clean(m), **({"ref": clean(ref[2])} if ref else {}), **({"before": clean(bm)} if bm else {})}
        if a.crop_hud: results[name]["hud_masked"] = True
    if a.json:
        with open(a.json, "w") as f: json.dump(results, f, indent=1)

if __name__ == "__main__":
    main()
