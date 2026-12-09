"""NAGARA texture pass round 7.1 - bake the damp, leafy forest floor (world 1 layer B) from three ambientCG (CC0) 2K sets.
Plain Python (numpy + Pillow), run:  "C:/Program Files/Python313/python.exe" Tools/Python/ambientcg_damp_floor_bake.py
Base Ground038 (leaves, sticks), dry-leaf breakup from ScatteredLeaves009 in tileable noise patches, moss patches from Ground037 where the
noise is high AND the base height is low (so moss sits in hollows and the sticks and leaves stand out of it). The base is darkened and its
roughness lowered (damp). Every input tiles and the masks are periodic noise, so the result tiles. Zero shader cost: it replaces layer B's pair.
Output D:/AI/Game/Downloads/ambientCG_packed/ac_damp_floor/ac_damp_floor_{DH,NRA}.png  (DH = rgb + height, NRA = normal x, y, roughness, ao; DX normals)
Imported by ambientcg_ground_import.py. Reversible: ground_w1_tune.py NAGARA_GROUND_W1=p6 puts ac_forest_floor back."""
import os
import numpy as np
from PIL import Image

SRC = "D:/AI/Game/Downloads/ambientCG"
OUT = "D:/AI/Game/Downloads/ambientCG_packed/ac_damp_floor"
N = 2048


def load(i, k, gray=False):
    im = Image.open(f"{SRC}/{i}/{i}_2K-JPG_{k}.jpg")
    if gray:
        im = im.convert("L")
    else:
        im = im.convert("RGB")
    if im.size != (N, N):
        im = im.resize((N, N), Image.LANCZOS)
    return np.asarray(im, dtype=np.float32) / 255.0


def periodic_noise(seed, cells):
    """tileable noise 0..1: random spectrum, power falling with frequency, band limited around `cells` periods across the tile"""
    r = np.random.default_rng(seed)
    f = np.fft.fftfreq(N) * N
    fx, fy = np.meshgrid(f, f)
    k = np.sqrt(fx * fx + fy * fy)
    amp = np.exp(-((np.log(np.maximum(k, 1e-3) / cells)) ** 2) / 0.8)
    spec = amp * np.exp(2j * np.pi * r.random((N, N)))
    n = np.real(np.fft.ifft2(spec))
    n = (n - n.mean()) / (n.std() + 1e-6)
    return n


def smooth(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


F = {k: (load("Ground038", k) if k in ("Color", "NormalDX") else load("Ground038", k, True)) for k in ("Color", "Displacement", "NormalDX", "Roughness", "AmbientOcclusion")}
L = {k: (load("ScatteredLeaves009", k) if k in ("Color", "NormalDX") else load("ScatteredLeaves009", k, True)) for k in ("Color", "Displacement", "NormalDX", "Roughness", "AmbientOcclusion")}
M = {k: (load("Ground037", k) if k in ("Color", "NormalDX") else load("Ground037", k, True)) for k in ("Color", "Displacement", "NormalDX", "Roughness", "AmbientOcclusion")}

n_leaf = periodic_noise(11, 6)
n_moss = periodic_noise(23, 5)
n_fine = periodic_noise(37, 40)
# height-blended masks: noise plus each layer's own height, so edges follow leaves and soil grains, not a soft gradient
w_leaf = smooth(n_leaf + 0.55 * (L["Displacement"] - F["Displacement"]) * 2.0 + 0.2 * n_fine, 0.05, 0.55)
w_moss = smooth(n_moss + 0.7 * (0.5 - F["Displacement"]) * 2.0 + 0.2 * n_fine, 0.75, 1.15)
w_moss = w_moss * (1 - 0.6 * w_leaf)   # leaves lie over moss

def mix(key):
    a, b, c = F[key], L[key], M[key]
    if a.ndim == 3:
        wl, wm = w_leaf[..., None], w_moss[..., None]
    else:
        wl, wm = w_leaf, w_moss
    r = a * (1 - wl) + b * wl
    return r * (1 - wm) + c * wm

col = mix("Color")
grey = col.mean(axis=2, keepdims=True)
col = grey + (col - grey) * 0.85   # a little less colour: moss and leaves read as damp earth, not as a green or orange carpet
# damp: darker base, a touch of cool brown, richer value range (contrast about the mean)
col = col * np.array([0.66, 0.68, 0.60], dtype=np.float32)
m = col.mean()
col = np.clip((col - m) * 1.4 + m, 0, 1)
col = np.clip(col * (1.0 + 0.30 * (n_fine[..., None] * 0.5)), 0, 1)   # fine grain in the value, so the floor is not flat at the hero's feet
h = mix("Displacement")
nrm = mix("NormalDX")
rough = np.clip(mix("Roughness") * 0.85, 0, 1)
ao = mix("AmbientOcclusion")

os.makedirs(OUT, exist_ok=True)
dh = np.dstack([col, h])
nra = np.dstack([nrm[..., 0], nrm[..., 1], rough, ao])
Image.fromarray((np.clip(dh, 0, 1) * 255 + 0.5).astype(np.uint8), "RGBA").save(f"{OUT}/ac_damp_floor_DH.png")
Image.fromarray((np.clip(nra, 0, 1) * 255 + 0.5).astype(np.uint8), "RGBA").save(f"{OUT}/ac_damp_floor_NRA.png")
print("leaf share %.2f moss share %.2f mean colour %s" % (w_leaf.mean(), w_moss.mean(), col.reshape(-1, 3).mean(0)))
Image.fromarray((np.clip(col, 0, 1) * 255).astype(np.uint8)).resize((512, 512)).save(f"{OUT}/preview.png")
