"""Colour, normal (DirectX) and AO/roughness/metal maps for the stone and wood tiles made on our rented GPU (SDXL, D:/AI/GridShare/tiles).
  python tile_maps.py      -> Downloads/OwnTiles/T_<name>_{D,N,ARM}.png, imported by Tools/Python/place_materials.py
Height is read from brightness (joints and cracks are dark in these pictures), wrapped at the edges so the maps tile like the picture."""
import os
import numpy as np
from PIL import Image
SRC, OUT = 'D:/AI/GridShare/tiles', 'D:/AI/Game/Downloads/OwnTiles'
# name: (source, normal strength, roughness dark, roughness light)
TILES = {'Basalt': ('basalt_masonry_11', 5.0, .95, .72), 'MossyBlocks': ('mossy_blocks_29', 5.0, .96, .78), 'Flagstones': ('flagstones_11', 5.0, .95, .68),
         'CaveRock': ('cave_rock_29', 5.0, .95, .70), 'Cloth': ('maroon_cloth_11', 3.0, .95, .85), 'Bark': ('palisade_bark_29', 3.5, .97, .80), 'Planks': ('timber_planks_11', 3.5, .97, .78)}
S = 1024
def blur(a, r):                                                  # wrapped gaussian
    f = np.fft.fftfreq(S); g = np.exp(-2 * (np.pi * r) ** 2 * (f[:, None] ** 2 + f[None, :] ** 2))
    return np.fft.ifft2(np.fft.fft2(a) * g).real
def save(a, p): Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(p)
os.makedirs(OUT, exist_ok=True)
for n, (src, k, r0, r1) in TILES.items():
    c = np.asarray(Image.open(f'{SRC}/{src}.png').convert('RGB').resize((S, S), Image.LANCZOS), np.float32) / 255
    lum = c @ np.array([.3, .59, .11], np.float32)
    flat = lum - blur(lum, 90)                                   # drop broad light and shade, keep the relief
    h = .6 * blur(flat, 1.2) + 1.4 * blur(flat, 5)
    x = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k * 4; y = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k * 4
    nrm = np.dstack([-x, -y, np.ones_like(x)]); nrm /= np.linalg.norm(nrm, axis=2, keepdims=True)
    t = np.clip((flat - np.percentile(flat, 2)) / (np.percentile(flat, 95) - np.percentile(flat, 2)), 0, 1)
    ao = np.clip(.35 + .65 * np.clip(1 + 5 * np.minimum(blur(flat, 2) - blur(flat, 14), 0), 0, 1), 0, 1)
    c = np.clip(c * (1 - .25 * blur(lum - lum.mean(), 120)[..., None] / max(lum.std(), .01)), 0, 1)
    save(c, f'{OUT}/T_{n}_D.png'); save(nrm * .5 + .5, f'{OUT}/T_{n}_N.png')
    save(np.dstack([ao, r0 + (r1 - r0) * t, np.zeros_like(t)]), f'{OUT}/T_{n}_ARM.png')
    assert abs(nrm[..., 2].mean()) > .6, n                       # a normal map this steep would read as noise
print('tiles', len(TILES))
