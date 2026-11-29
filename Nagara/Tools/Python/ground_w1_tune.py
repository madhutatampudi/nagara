"""NAGARA - world 1 ground look pass (2026-11-30, owner: "make the textures better ... visually pleasing").

World 1's ground read as one flat, uniform green carpet: its two layers are near-identical grasses (wild_grass, uncut_grass)
with near-identical tints. This sets a few parameters on MI_Ground_World1 only (no master change, no other world):
the second layer becomes sun-dried golden grass in clear patches, the large-scale variation is stronger, and the relief
reads. Reversible: env NAGARA_GROUND_W1=old writes back the values logged in OLD below (taken from the instance first).
Run headless: Tools/run_game.ps1 -Script ground_w1_tune.py      (env NAGARA_GROUND_W1=dump only logs the current values)
"""
import os
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mel = unreal.MaterialEditingLibrary
MI = "/Game/World/Materials/MI_Ground_World1"
SCALARS = ("B_Threshold", "B_Softness", "NormalStrength", "HeightBlend", "MacroTile1", "MacroTile2", "ShadeLow", "ShadeHigh",
           "A_Tile", "B_Tile")
VECTORS = ("A_Tint", "B_Tint", "MacroTintLow", "MacroTintHigh")

# values before this pass (from the dump run, 2026-11-30); "old" restores them
OLD = {"B_Threshold": 0.40, "B_Softness": 0.34, "NormalStrength": 1.0, "ShadeLow": 0.72, "ShadeHigh": 0.98, "A_Tile": 180.0, "MacroTile1": 6000.0,
       "B_Tile": 210.0, "A_Tint": (0.62, 0.80, 0.40), "B_Tint": (0.72, 0.74, 0.44), "MacroTintLow": (0.68, 0.78, 0.66),
       "MacroTintHigh": (0.88, 0.94, 0.82)}
# the pass (PROPOSED; attempt 2: threshold 0.48 made the dry patches rarer, so lower it): golden dry-grass patches with crisp edges against deeper green, stronger large-scale light and dark,
# the two layers tiled at different sizes so their repeats never line up, a little more relief
NEW = {"B_Threshold": 0.30, "B_Softness": 0.12, "NormalStrength": 1.5, "ShadeLow": 0.50, "ShadeHigh": 1.05, "A_Tile": 160.0, "MacroTile1": 4000.0,
       "B_Tile": 260.0, "A_Tint": (0.56, 0.78, 0.36), "B_Tint": (0.86, 0.74, 0.40), "MacroTintLow": (0.58, 0.70, 0.50),
       "MacroTintHigh": (0.98, 0.96, 0.78)}


def log(m):
    unreal.log("NAGARA: " + m)


mi = assets.load_asset(MI)
if not mi:
    raise RuntimeError("missing " + MI)
cur = {}
for s in SCALARS:
    cur[s] = mel.get_material_instance_scalar_parameter_value(mi, s)
for v in VECTORS:
    c = mel.get_material_instance_vector_parameter_value(mi, v)
    cur[v] = (round(c.r, 3), round(c.g, 3), round(c.b, 3))
log("GROUND_W1 current " + " ".join(f"{k}={v}" for k, v in cur.items()))
mode = os.environ.get("NAGARA_GROUND_W1", "new")
if mode != "dump":
    vals = OLD if mode == "old" else NEW
    for k, v in vals.items():
        if isinstance(v, tuple):
            mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(v[0], v[1], v[2], 1.0))
        else:
            mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    log(f"GROUND_W1 {mode} applied ({len(vals)} values)")
