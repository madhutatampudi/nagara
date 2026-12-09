"""NAGARA skeleton shrine round 2: seamless 2K tiling texture sets for the Bone and Porcelain roles (procedural, numpy, no Cycles bake).
Periodic by construction (FFT-filtered noise and wrapped Voronoi), so they tile. Writes T_Shrine_<Role>_BC / _N (DirectX, -Y) / _ORM (R=AO,
G=rough, B=metal 0) to Downloads/Blender/POI/Textures. Run:  D:/AI/Blender/blender.exe -b --factory-startup --python bake_shrine_textures.py
"""
import os
import sys

import bpy
import numpy as np

OUT = "D:/AI/Game/Downloads/Blender/POI/Textures"
N = 2048


def hexc(h):
    h = h.lstrip("#")
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])


def noise(seed, beta=2.0, sx=1.0, sy=1.0, cutoff=None):
    """Periodic 1/f^beta noise in 0..1; sx, sy stretch the spectrum (sx < 1 = long features along x)."""
    rng = np.random.default_rng(seed)
    f = np.fft.fft2(rng.standard_normal((N, N)))
    ky = np.fft.fftfreq(N)[:, None] * N
    kx = np.fft.fftfreq(N)[None, :] * N
    k = np.sqrt((kx / sx) ** 2 + (ky / sy) ** 2)
    k[0, 0] = 1.0
    filt = k ** (-beta / 2.0)
    filt[0, 0] = 0.0
    if cutoff:
        filt *= np.exp(-(k / cutoff) ** 2)
    a = np.real(np.fft.ifft2(f * filt))
    a = (a - a.min()) / (a.max() - a.min())
    return a


def smooth(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def voronoi_edges(seed, cells):
    """Periodic F2 - F1 (small near cell borders) on an N x N grid, cells x cells jittered points."""
    rng = np.random.default_rng(seed)
    g = np.arange(cells)
    px = (g[None, :] + rng.random((cells, cells))).ravel() / cells
    py = (g[:, None] + rng.random((cells, cells))).ravel() / cells
    M = 1024                                                      # computed at half size, upsampled
    u = (np.arange(M) / M)[None, :]
    v = (np.arange(M) / M)[:, None]
    f1 = np.full((M, M), 9.0)
    f2 = np.full((M, M), 9.0)
    for x, y in zip(px, py):
        dx = np.abs(u - x)
        dx = np.minimum(dx, 1 - dx)
        dy = np.abs(v - y)
        dy = np.minimum(dy, 1 - dy)
        d = np.sqrt(dx * dx + dy * dy)
        new_f2 = np.minimum(f2, np.maximum(f1, d))
        f1 = np.minimum(f1, d)
        f2 = new_f2
    e = (f2 - f1) * cells
    return np.kron(e, np.ones((2, 2)))                          # nearest x2, then it is smoothed by the caller's thresholds


def normal_from_height(h, strength):
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5 * N * strength / 512.0
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5 * N * strength / 512.0
    n = np.stack([-dx, dy, np.ones_like(h)], -1)                # -Y: DirectX green
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


def save(name, rgb):
    path = os.path.join(OUT, name + ".png")
    img = bpy.data.images.new(name, N, N, alpha=False)
    img.colorspace_settings.name = "Non-Color"                  # we write final sRGB/linear bytes ourselves
    rgba = np.concatenate([np.clip(rgb, 0, 1), np.ones((N, N, 1))], -1)
    img.pixels.foreach_set(np.flipud(rgba).astype(np.float32).ravel())
    img.filepath_raw = path
    img.file_format = "PNG"
    img.save()
    seam = np.abs(rgb[:, 0] - rgb[:, -1]).mean() + np.abs(rgb[0] - rgb[-1]).mean()
    inner = np.abs(rgb[:, 1:] - rgb[:, :-1]).mean() + np.abs(rgb[1:] - rgb[:-1]).mean()
    print(f"SHRINE_TEX {name} seam={seam:.4f} neighbour={inner:.4f}")


def bone():
    stria = noise(1, 2.6, 0.12, 1.0)                              # long striations (stretched along x... the grain of a long bone)
    mid = noise(2, 2.0, 1.0, 1.0, cutoff=60)
    fine = noise(3, 1.4)
    pit = smooth(noise(4, 1.6, 1, 1, cutoff=140), 0.62, 0.8)      # small pits / worm holes
    h = 0.55 * stria + 0.3 * mid + 0.15 * fine - 0.35 * pit
    t = np.clip(0.5 * stria + 0.35 * mid + 0.15 * fine, 0, 1)
    t = (t - t.min()) / (t.max() - t.min())
    col = hexc("#8E8C82")[None, None] * (1 - t[..., None]) + hexc("#B5B0A1")[None, None] * t[..., None]
    grime = smooth(noise(5, 2.2, 1, 1, cutoff=40), 0.55, 0.85)[..., None]     # joint grime / brown staining
    col = col * (1 - 0.45 * grime) + hexc("#5A4A36")[None, None] * 0.45 * grime * 0.6
    col *= (1 - 0.35 * pit)[..., None]
    rough = np.clip(0.55 + 0.2 * (1 - t) + 0.1 * grime[..., 0], 0.55, 0.75)
    ao = np.clip(1.0 - 0.5 * pit - 0.25 * grime[..., 0], 0, 1)
    return col, h, rough, ao, 3.0


def porcelain():
    mid = noise(11, 2.4, 1, 1, cutoff=50)
    t = (mid - mid.min()) / (mid.max() - mid.min())
    col = hexc("#C8CCC9")[None, None] * (1 - t[..., None]) + hexc("#E2E5E2")[None, None] * t[..., None]
    warp = (noise(12, 2.0, 1, 1, cutoff=30) - 0.5)
    e = voronoi_edges(13, 7)
    e = e + warp * 0.6
    only = smooth(noise(14, 2.0, 1, 1, cutoff=12), 0.45, 0.6)     # only some borders crack
    crack = (1 - smooth(e, 0.0, 0.035)) * only
    crack = np.clip(crack, 0, 1)
    hair = (1 - smooth(np.abs(noise(15, 1.8, 1, 1, cutoff=300) - 0.5), 0.0, 0.012)) * smooth(noise(16, 2.0, 1, 1, cutoff=20), 0.5, 0.65)
    crack = np.clip(crack + hair * 0.8, 0, 1)
    col = col * (1 - 0.55 * crack[..., None]) + hexc("#7E827F")[None, None] * 0.55 * crack[..., None]
    h = 0.5 * mid - 0.5 * crack
    rough = np.clip(0.35 + 0.15 * (1 - t) + 0.2 * crack, 0.35, 0.5) 
    ao = 1.0 - 0.5 * crack
    return col, h, rough, ao, 1.2


def write_set(role, fn):
    col, h, rough, ao, strength = fn()
    save(f"T_Shrine_{role}_BC", col)
    save(f"T_Shrine_{role}_N", normal_from_height(h, strength))
    save(f"T_Shrine_{role}_ORM", np.stack([ao, rough, np.zeros_like(rough)], -1))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    write_set("Bone", bone)
    write_set("Porcelain", porcelain)
    print("SHRINE_TEX done")
