"""NAGARA UI - HUD/T_HUD_Panel.png: a 9-slice panel cut from the owner's settings frame (its corners and edges; the two
header lines and the centre ornaments are left out). Draw it with NagaraUI::PanelBrush(). Margin = CORNER / SIZE."""
import os
from PIL import Image
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CORNER, SIZE = 96, 256
src = Image.open(f"{D}/T_UI_SettingsFrame.png").convert("RGBA")
src = src.crop((4, 4, src.width - 4, src.height - 4))  # the dark rim outside the gold
W, H = src.size
mid = SIZE - 2 * CORNER
out = Image.new("RGBA", (SIZE, SIZE), (5, 9, 8, 246))
C = CORNER
for (sx, dx) in ((0, 0), (W - C, SIZE - C)):
    for (sy, dy) in ((0, 0), (H - C, SIZE - C)):
        out.paste(src.crop((sx, sy, sx + C, sy + C)), (dx, dy))
# edges: one clean column / row of the frame, repeated
for (sy, dy) in ((0, 0), (H - C, SIZE - C)):
    out.paste(src.crop((300, sy, 301, sy + C)).resize((mid, C)), (C, dy))
for (sx, dx) in ((0, 0), (W - C, SIZE - C)):
    out.paste(src.crop((sx, H // 2, sx + C, H // 2 + 1)).resize((C, mid)), (dx, C))
# one even near-black green inside, so corners, edges and centre never show a seam
px = out.load()
for y in range(SIZE):
    for x in range(SIZE):
        r, g, b, a = px[x, y]
        if a > 200 and max(r, g, b) < 26:
            px[x, y] = (5, 9, 8, 246)
out.resize((192, 192), Image.LANCZOS).save(f"{D}/HUD/T_HUD_Panel.png")
