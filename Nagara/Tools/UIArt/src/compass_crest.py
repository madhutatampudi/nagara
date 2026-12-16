"""NAGARA UI - the compass crest and the carved rail beside it, cut from the owner's sheet along their outline
(colour keying left a haze box round the crest and broke the rail). Run by hud_art.py, or on its own."""
import os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
PNG = f"{HERE}/../HUD/T_HUD_CompassBar.png"
SHEET = f"{HERE}/../../../../Docs/Concept/UI/04_Owner_HUD_Component_Sheet_2026-11-28.jpg"
X0, Y0 = 343, 186          # the bar's corner on the sheet
PX = 200                   # the outline below is in 4x pixels from this column of the bar
LEFT = [(150, 177), (245, 175), (290, 167), (320, 155), (352, 169), (375, 165), (428, 142), (472, 166), (494, 166),
        (478, 138), (467, 90), (510, 108), (511, 92), (521, 59), (560, 77), (593, 42)]
RIGHT = [(628, 77), (668, 59), (677, 92), (679, 108), (722, 90), (713, 138), (696, 166), (716, 166), (762, 142),
         (812, 165), (835, 169), (870, 153), (912, 168), (960, 175), (1090, 177)]


def recut():
    bar = Image.open(PNG).convert("RGBA")
    sheet = Image.open(SHEET).convert("RGB").crop((X0, Y0, X0 + bar.width, Y0 + bar.height))
    mask = Image.new("L", (bar.width * 4, bar.height * 4), 0)
    ImageDraw.Draw(mask).polygon([(x + PX * 4, y) for x, y in LEFT + RIGHT + [(1090, 204), (150, 204)]], fill=255)
    mask = mask.resize(bar.size, Image.LANCZOS)
    bar.paste((0, 0, 0, 0), (PX + 48, 0, PX + 268, 48))      # the old key's leftovers above the band
    bar.paste((0, 0, 0, 0), (0, 0, bar.width, 12))
    cut = sheet.convert("RGBA"); cut.putalpha(mask)
    bar.alpha_composite(cut)
    bar.save(PNG)


if __name__ == "__main__":
    recut()
