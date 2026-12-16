"""NAGARA UI - tileable smoke for the menus (our own, made from periodic noise; no source art).
Two 1024 sheets that wrap on every edge: white, with the smoke in alpha. NagaraGloom drifts them over each other."""
import os
import numpy as np
from PIL import Image
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "HUD")
N = 1024


def noise(rng, beta, low=1.0):
    """Periodic noise with a 1/f^beta spectrum, 0..1"""
    f = np.hypot(*np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N))
    amp = np.where(f < low, 0.0, 1.0 / np.maximum(f, 1.0) ** beta)
    z = np.real(np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * amp))
    return np.clip((z - z.mean()) / (z.std() * 5.0) + 0.5, 0, 1)


def warp(a, dx, dy, k):
    """Bilinear wrap-around lookup, pushed along dx/dy by k pixels: turns clouds into curling wisps"""
    y, x = np.mgrid[0:N, 0:N].astype(float)
    x = x + (dx - 0.5) * k; y = y + (dy - 0.5) * k
    x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int); fx, fy = x - x0, y - y0
    g = lambda yy, xx: a[yy % N, xx % N]
    return (g(y0, x0) * (1 - fx) + g(y0, x0 + 1) * fx) * (1 - fy) + (g(y0 + 1, x0) * (1 - fx) + g(y0 + 1, x0 + 1) * fx) * fy


def soften(a, px):
    fx, fy = np.meshgrid(np.fft.fftfreq(N), np.fft.fftfreq(N))
    return np.real(np.fft.ifft2(np.fft.fft2(a) * np.exp(-2 * (np.pi * px) ** 2 * (fx ** 2 + fy ** 2))))


def sheet(seed, stretch, k, cut, power):
    """Soft noise carried along a smooth swirling flow (the curl of a noise field), in many small steps"""
    rng = np.random.default_rng(seed)
    pot = soften(noise(rng, 2.6), 10) * 1000
    u = np.roll(pot, -1, 0) - np.roll(pot, 1, 0); v = np.roll(pot, 1, 1) - np.roll(pot, -1, 1)
    m = max(np.abs(u).max(), np.abs(v).max()); u, v = u / m + 0.5, v / m + 0.5
    a = noise(rng, 1.25, 3)
    for _ in range(stretch):
        a = warp(a, u, v, k)
    a = soften(a, 2.5) * (0.35 + 0.65 * soften(noise(rng, 2.4), 12))
    lo, hi = np.quantile(a, cut), np.quantile(a, 0.998)
    return np.clip((a - lo) / (hi - lo), 0, 1) ** power


for name, args in {"T_HUD_SmokeA": (7, 26, 9, 0.22, 1.35), "T_HUD_SmokeB": (31, 44, 8, 0.35, 1.5)}.items():
    al = (sheet(*args) * 255).astype(np.uint8)
    im = Image.merge("RGBA", [Image.new("L", (N, N), 255)] * 3 + [Image.fromarray(al)])
    im.save(os.path.join(OUT, name + ".png")); print(name, al.mean(), al.max())
