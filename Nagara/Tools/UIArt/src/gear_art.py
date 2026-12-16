"""NAGARA UI - the inventory's item pictures and Astra cards, chosen from the pictures made on 2026-12-16
(SDXL base 1.0, scripts and all candidates in D:/AI/GridShare: items/, h2/, astras/). Hilts are painted over renders of the hero's own sword.
Writes Tools/UIArt/HUD/T_HUD_Gear_<slot>_<maker>.png (256, cut out) and T_HUD_Astra_<Name>.png (400 x 620)."""
from PIL import Image, ImageEnhance
SRC, OUT = "D:/AI/GridShare/", "D:/AI/Game/Nagara/Tools/UIArt/HUD/"
PICK = {"armour": dict(kingdom=7, salt=7, ash=21, toll=7, root=21), "helm": dict(kingdom=7, salt=21, ash=7, toll=21, root=7),
        "amulet": dict(kingdom=21, salt=7, ash=7, toll=21, root=21), "ring": dict(kingdom=21, salt=7, ash=7, toll=21, root=7)}
CARD = {"Breaker": "astras/astra_breaker_21", "Serpent": "astras/astra_serpent_21", "Bastion": "h2/astra_bastion2_126", "Storm": "astras/astra_storm_21"}
names = []


def save(im, name):
    im.save(OUT + name + ".png")
    names.append(name)


for slot, makers in PICK.items():
    for maker, seed in makers.items():
        im = Image.open(f"{SRC}items/cut_{slot}_{maker}_{seed}.png").convert("RGBA")
        im = im.crop(im.getchannel("A").point(lambda a: 255 if a > 24 else 0).getbbox())
        side = int(max(im.size) * 1.14)
        sq = Image.new("RGBA", (side, side))
        sq.paste(im, ((side - im.width) // 2, (side - im.height) // 2))
        save(sq.resize((256, 256), Image.LANCZOS), f"T_HUD_Gear_{slot}_{maker}")
for maker in ("kingdom", "salt", "ash", "toll", "root"):
    im = Image.open(f"{SRC}h2/cut_weapon_{maker}_72_{7 if maker == 'kingdom' else 21}.png").convert("RGBA")   # the blade runs off the frame on purpose
    rgb = ImageEnhance.Color(im.convert("RGB")).enhance(0.75)
    rgb.putalpha(im.getchannel("A"))
    save(rgb.resize((256, 256), Image.LANCZOS), f"T_HUD_Gear_weapon_{maker}")
for name, f in CARD.items():
    im = Image.open(f"{SRC}{f}.png").convert("RGB")
    w = int(im.height * 400 / 620)
    if w > im.width:
        h = int(im.width * 620 / 400); im = im.crop((0, (im.height - h) // 2, im.width, (im.height + h) // 2))
    else:
        im = im.crop(((im.width - w) // 2, 0, (im.width + w) // 2, im.height))
    im = ImageEnhance.Brightness(ImageEnhance.Color(im).enhance(0.7)).enhance(0.85).resize((400, 620), Image.LANCZOS)
    foot = Image.new("L", (1, 620))   # the card's name stands on a dark foot
    for y in range(620):
        foot.putpixel((0, y), int(225 * min(1.0, max(0.0, (y - 480) / 90))))
    im.paste((4, 7, 6), (0, 0), foot.resize((400, 620)))
    save(im, f"T_HUD_Astra_{name}")
# the carried items without the frame and the "x5" painted into the owner's component sheet: that corner fades out
for item in ("HealthPotion", "AstraElixir", "HerbPouch", "Ration"):
    im = Image.open(f"{OUT}T_HUD_Item{item}.png").convert("RGBA").resize((256, 256), Image.LANCZOS)
    a = Image.new("L", (256, 256))
    for y in range(256):
        for x in range(256):
            edge = min(x, y, 255 - x, 255 - y) - 18
            corner = ((x - 212) ** 2 + (y - 218) ** 2) ** 0.5 - 46
            a.putpixel((x, y), int(255 * max(0.0, min(1.0, edge / 30, corner / 14))))
    im.putalpha(a)
    save(im, f"T_HUD_Bag_{item}")
print(",".join(names))
