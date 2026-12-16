# NAGARA - cuts the HUD art out of the owner's component sheet (Docs/Concept/UI/04_Owner_HUD_Component_Sheet_2026-11-28.jpg).
# Run with Blender's Python (it has numpy):  D:\AI\Blender\blender.exe -b --factory-startup --python Nagara/Tools/UIArt/src/hud_art.py
# Writes Nagara/Tools/UIArt/HUD/T_HUD_*.png and a contact sheet _hud_contact.png (on grey) to look at.
# Coordinates are SHEET pixels (1376 x 768), measured on gridded close-ups. The rectangles the HUD code draws into
# (bar troughs, the map hole) are listed in HUD_LAYOUT at the end and copied into NagaraHUD.cpp.
# Design: Docs/Design/2026-11-28-hud-and-items-design.md
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from imgio import load, save
import numpy as np

SHEET = r"D:\AI\Game\Docs\Concept\UI\04_Owner_HUD_Component_Sheet_2026-11-28.jpg"
OUT = r"D:\AI\Game\Nagara\Tools\UIArt\HUD"
os.makedirs(OUT, exist_ok=True)
a = load(SHEET)                      # rows top-down, RGBA float
BG = np.median(a[5:30, 5:60, :3].reshape(-1, 3), axis=0)


def blur(F, k=9, axes=(0, 1)):
    for ax in axes:
        pad = [(0, 0)] * F.ndim; pad[ax] = (k // 2, k // 2)
        Fp = np.pad(F, pad, mode='edge'); cs = np.cumsum(Fp, axis=ax, dtype=np.float64)
        z = np.zeros_like(np.take(cs, [0], axis=ax)); cs = np.concatenate([z, cs], axis=ax); n = F.shape[ax]
        F = ((np.take(cs, range(k, k + n), axis=ax) - np.take(cs, range(0, n), axis=ax)) / k).astype(np.float32)
    return F


class Piece:
    """A crop of the sheet; edits take SHEET coordinates."""
    def __init__(self, x0, y0, x1, y1):
        self.x0, self.y0 = x0, y0
        self.c = a[y0:y1, x0:x1].copy()
        self.keep = np.zeros(self.c.shape[:2], bool)     # forced opaque (inside a frame)
        self.clear = np.zeros(self.c.shape[:2], bool)    # forced transparent (labels, callout lines)

    def box(self, x0, y0, x1, y1):
        return slice(y0 - self.y0, y1 - self.y0), slice(x0 - self.x0, x1 - self.x0)

    def keep_rect(self, *r): self.keep[self.box(*r)] = True
    def clear_rect(self, *r): self.clear[self.box(*r)] = True

    def fill_cols(self, x0, y0, x1, y1, k=15):
        """Replace a box by blending the columns just left and right of it, then smooth along x."""
        ys, xs = self.box(x0, y0, x1, y1)
        L = self.c[ys, xs.start - 3:xs.start, :3].mean(axis=1); R = self.c[ys, xs.stop:xs.stop + 3, :3].mean(axis=1)
        t = np.linspace(0, 1, xs.stop - xs.start)[None, :, None]
        F = (1 - t) * L[:, None] + t * R[:, None]
        self.c[ys, xs, :3] = blur(F, k, axes=(1,))

    def fill_rows(self, x0, y0, x1, y1, k=31):
        """Replace a box by blending the rows just above and below it, then smooth heavily along x."""
        ys, xs = self.box(x0, y0, x1, y1)
        T = self.c[ys.start - 3:ys.start, xs, :3].mean(axis=0); B = self.c[ys.stop:ys.stop + 3, xs, :3].mean(axis=0)
        t = np.linspace(0, 1, ys.stop - ys.start)[:, None, None]
        F = (1 - t) * T[None] + t * B[None]
        self.c[ys, xs, :3] = blur(F, k, axes=(1,))

    def trough(self, x0, y0, x1, y1, sx0, sx1):
        """Empty a bar: every row of the box takes the mean colour of the same row between sx0 and sx1 (the empty part)."""
        ys, xs = self.box(x0, y0, x1, y1)
        _, ss = self.box(sx0, y0, sx1, y1)
        row = self.c[ys, ss, :3].mean(axis=1)
        self.c[ys, xs, :3] = row[:, None, :]

    def glow_rect(self, x0, y0, x1, y1, lo=0.03, hi=0.35):
        """A glow over the sheet inside this box: alpha from brightness above the background (not a solid box)."""
        ys, xs = self.box(x0, y0, x1, y1)
        c = self.c[ys, xs]
        d = np.clip((c[..., :3] - BG).max(axis=2), 0, None)
        al = np.clip((d - lo) / (hi - lo), 0, 1)
        c[..., :3] = np.clip(BG + (c[..., :3] - BG) / np.maximum(al[..., None], 1e-3), 0, 1)
        if not hasattr(self, 'glow_alpha'):
            self.glow_alpha = np.ones(self.c.shape[:2], np.float32)
        self.glow_alpha[ys, xs] = al
        self.clear[ys, xs] = False
        self.keep[ys, xs] = True

    def hole(self, cx, cy, r, soft=2.0):
        """A round hole (the minimap draws its map in it)."""
        h, w = self.c.shape[:2]
        yy, xx = np.mgrid[0:h, 0:w]
        d = np.hypot(xx - (cx - self.x0), yy - (cy - self.y0))
        self.hole_alpha = np.clip((d - r) / soft, 0, 1)

    def finish(self, tol=0.05):
        """Background connected to the crop's border becomes transparent; kept and cleared areas win."""
        c = self.c
        d = np.abs(c[..., :3] - BG).max(axis=2)
        like = (d < tol) & ~self.keep
        seed = np.zeros_like(like); seed[0, :] = like[0, :]; seed[-1, :] = like[-1, :]; seed[:, 0] = like[:, 0]; seed[:, -1] = like[:, -1]
        while True:
            g = seed.copy()
            g[1:, :] |= seed[:-1, :]; g[:-1, :] |= seed[1:, :]; g[:, 1:] |= seed[:, :-1]; g[:, :-1] |= seed[:, 1:]
            g &= like
            if (g == seed).all():
                break
            seed = g
        al = np.where(seed | self.clear, 0.0, 1.0).astype(np.float32)
        al = blur(al[..., None], 3)[..., 0]                  # one-pixel soft edge
        al[self.keep] = 1.0
        if hasattr(self, 'glow_alpha'):
            al = al * self.glow_alpha
        if hasattr(self, 'hole_alpha'):
            al = al * self.hole_alpha
        c = c.copy(); c[..., 3] = al
        return c


def glow(x0, y0, x1, y1, lo=0.02, hi=0.35, clear=()):
    """A glow on the dark sheet: alpha from how far each pixel stands above the background."""
    c = a[y0:y1, x0:x1].copy()
    d = np.clip((c[..., :3] - BG).max(axis=2), 0, None)
    al = np.clip((d - lo) / (hi - lo), 0, 1)
    for (cx0, cy0, cx1, cy1) in clear:
        al[cy0 - y0:cy1 - y0, cx0 - x0:cx1 - x0] = 0
    out = c.copy()
    out[..., :3] = np.clip(BG + (c[..., :3] - BG) / np.maximum(al[..., None], 1e-3), 0, 1)
    out[..., 3] = al
    return out


pieces = {}
def put(name, c):
    save(c, os.path.join(OUT, name + ".png")); pieces[name] = c; print(name, c.shape[1], "x", c.shape[0])


# 1. objective banner: text erased, the diamond kept; inside forced opaque so the dark panel is not cut away
p = Piece(424, 78, 826, 158)
p.keep_rect(434, 88, 814, 150)
p.fill_rows(462, 91, 790, 143)
put("T_HUD_ObjectiveFrame", p.finish())

# 2. the chevrons beside the distance (without the "337 m")
put("T_HUD_Chevrons", glow(903, 84, 1062, 150, clear=((1040, 84, 1062, 150),)))

# 3. compass bar: the band behind the letters and ticks erased either side of the crest; the "337 m" label and the
#    marker line above removed; the crest and its glow kept
p = Piece(343, 186, 1028, 292)
p.keep_rect(392, 236, 980, 263)
p.fill_cols(396, 239, 640, 260)
p.fill_cols(740, 239, 976, 260)
p.clear_rect(343, 186, 1028, 196)       # the marker line
p.clear_rect(540, 186, 600, 214)        # "337 m"
p.clear_rect(343, 186, 356, 292); p.clear_rect(1015, 186, 1028, 292)   # callout arrow tips at the ends
p.clear_rect(590, 186, 664, 236); p.clear_rect(716, 186, 812, 236)   # the haze and sparkles beside the crest (drawn live later)
p.glow_rect(664, 186, 716, 233, lo=0.10, hi=0.28)                    # the crest above the bar: metal kept, haze faded out
put("T_HUD_CompassBar", p.finish())
import compass_crest; compass_crest.recut()   # the crest and its carved rail along their true outline

# 4. vitals (the clean lower copy): medallion, long bar emptied, small bar emptied, three diamonds
p = Piece(18, 653, 562, 764)
p.keep_rect(116, 700, 410, 729)
p.trough(117, 700, 357, 729, 362, 404)   # long bar: the painted fill replaced by the empty trough
p.trough(133, 734, 183, 748, 186, 206)   # small bar
p.clear_rect(420, 653, 530, 666)         # the status-effect glow above
put("T_HUD_VitalsFrame", p.finish())

# 5. quick-slot icons with their frames (the x5 badge is covered by the HUD's own count)
put("T_HUD_ItemHealthPotion", Piece(658, 387, 765, 497).finish())
p = Piece(829, 387, 937, 497); put("T_HUD_ItemAstraElixir", p.finish())
put("T_HUD_ItemHerbPouch", Piece(658, 577, 765, 687).finish())
put("T_HUD_ItemRation", Piece(829, 577, 937, 687).finish())

# 6. minimap ring, its painted map cut out. The sheet ends at x 1376, which clips the ring's right-hand glow, so the
#    right half is rebuilt as the mirror of the left half (it joins without a seam down the centre line; turning it
#    180 degrees instead left seams at the top and bottom triangles)
p = Piece(1128, 521, 1376, 768)
p.hole(1252, 645, 76)
p.clear_rect(1266, 521, 1282, 529)     # callout line above the top triangle
p.clear_rect(1128, 521, 1188, 568)     # label text
p.clear_rect(1128, 568, 1146, 768)     # the Tab/Shift callout bits at the left edge
ring = p.finish()
cx, cy = 1252 - 1128, 645 - 521                       # 124, 124
size = 2 * cx
sq = np.zeros((size, size, 4), np.float32)
h = min(size, ring.shape[0])
sq[:h, :] = ring[:h, :size]
left = sq[:, :cx].copy()
sq[:, cx:] = left[:, ::-1]
# the outer glow fades out round, not at the crop's straight edges
yy, xx = np.mgrid[0:size, 0:size]
dist = np.hypot(xx - cx + 0.5, yy - cy + 0.5)
sq[..., 3] *= np.clip((108.0 - dist) / 9.0, 0, 1)   # the metal ends near 95 px and the arrow tips near 103
put("T_HUD_MinimapRing", sq)

# 7. the painted fills of the bars (drawn stretched to the health and energy shares), the bright tip of the long one
put("T_HUD_HealthFill", Piece(117, 700, 338, 729).c)
put("T_HUD_HealthTip", Piece(330, 700, 353, 729).c)
put("T_HUD_SmallFill", Piece(133, 735, 180, 748).c)
# 8. one Astra diamond (the HUD draws four), and the Tab keycap beside the minimap
put("T_HUD_AstraDiamond", Piece(433, 693, 472, 732).finish())
p = Piece(1050, 644, 1114, 690)
put("T_HUD_KeyTab", p.finish(tol=0.06))

# contact sheet on a mid grey so alpha is visible
W = 1150; sheet = np.zeros((900, W, 4), np.float32); sheet[..., :3] = 0.5; sheet[..., 3] = 1
x = 10; y = 10; rowh = 0
for name, c in pieces.items():
    h, w = c.shape[:2]
    if x + w > W - 10:
        x = 10; y += rowh + 10; rowh = 0
    al = c[..., 3:4]
    sheet[y:y + h, x:x + w, :3] = sheet[y:y + h, x:x + w, :3] * (1 - al) + c[..., :3] * al
    x += w + 10; rowh = max(rowh, h)
save(sheet[:y + rowh + 10], os.path.join(OUT, "_hud_contact.png"))

# where the HUD code draws, in each texture's own pixels (copied into NagaraHUD.cpp)
HUD_LAYOUT = {
    "VitalsFrame.HealthTrough": (117 - 18, 700 - 653, 408 - 18, 729 - 653),
    "VitalsFrame.SmallTrough": (133 - 18, 734 - 653, 210 - 18, 748 - 653),
    "VitalsFrame.MedallionCentre": (75 - 18, 712 - 653),
    "VitalsFrame.Diamonds": [(452 - 18, 712 - 653), (494 - 18, 712 - 653), (536 - 18, 712 - 653)],
    "CompassBar.Band": (396 - 343, 239 - 186, 976 - 343, 260 - 186),
    "CompassBar.Crest": (690 - 343, 245 - 186),
    "MinimapRing.Centre": (124, 124, 76),   # in the rebuilt 248 x 248 ring
    "ObjectiveFrame.Text": (462 - 424, 91 - 78),
}
print("HUD_LAYOUT", HUD_LAYOUT)
print("done")
