"""NAGARA - world 1 ground look pass (2026-11-30, owner: "make the textures better ... visually pleasing").

World 1's ground read as one flat, uniform green carpet: its two layers are near-identical grasses (wild_grass, uncut_grass)
with near-identical tints. This sets a few parameters on MI_Ground_World1 only (no master change, no other world):
the second layer becomes sun-dried golden grass in clear patches, the large-scale variation is stronger, and the relief
reads. Reversible: env NAGARA_GROUND_W1=old writes back the values logged in OLD below (taken from the instance first).

Phase 4 of the hill city texture pass (2026-12-07, plan 2026-12-07-hill-city-texture-pass-plan.md): the forest floor. Layer B becomes forest_floor (soil,
leaf litter, twigs) with a bigger share than the dry-grass patches had, the wet layer
moist_fallen_leaves, two macro scales that never line up. NAGARA_GROUND_W1=pre4 restores the state before phase 4 (the NEW values of the pass above).
Run headless: Tools/run_game.ps1 -Script ground_w1_tune.py      (env NAGARA_GROUND_W1=dump only logs the current values)
"""
import os
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mel = unreal.MaterialEditingLibrary
MI = "/Game/World/Materials/MI_Ground_World1"
SCALARS = ("B_Threshold", "B_Softness", "NormalStrength", "HeightBlend", "MacroTile1", "MacroTile2", "ShadeLow", "ShadeHigh",
           "A_Tile", "B_Tile", "E_Tile", "W_Tile", "CanopyStrength", "CanopyLow", "CanopyHigh")
VECTORS = ("A_Tint", "B_Tint", "E_Tint", "W_Tint", "MacroTintLow", "MacroTintHigh")
GROUND_TEX = "/Game/World/Fab/Textures/Ground"

# values before this pass (from the dump run, 2026-11-30); "old" restores them
OLD = {"B_Threshold": 0.40, "B_Softness": 0.34, "NormalStrength": 1.0, "ShadeLow": 0.72, "ShadeHigh": 0.98, "A_Tile": 180.0, "MacroTile1": 6000.0,
       "B_Tile": 210.0, "A_Tint": (0.62, 0.80, 0.40), "B_Tint": (0.72, 0.74, 0.44), "MacroTintLow": (0.68, 0.78, 0.66),
       "MacroTintHigh": (0.88, 0.94, 0.82)}
# the pass (PROPOSED; attempt 2: threshold 0.48 made the dry patches rarer, so lower it): golden dry-grass patches with crisp edges against deeper green, stronger large-scale light and dark,
# the two layers tiled at different sizes so their repeats never line up, a little more relief
NEW = {"B_Threshold": 0.30, "B_Softness": 0.12, "NormalStrength": 1.5, "ShadeLow": 0.50, "ShadeHigh": 1.05, "A_Tile": 160.0, "MacroTile1": 4000.0,
       "B_Tile": 260.0, "A_Tint": (0.56, 0.78, 0.36), "B_Tint": (0.86, 0.74, 0.40), "MacroTintLow": (0.58, 0.70, 0.50),
       "MacroTintHigh": (0.98, 0.96, 0.78)}

# phase 4 (2026-12-07): state before it = the NEW above plus these (dump run 2026-12-07); PHASE4 is the forest floor recipe
PRE4 = {**NEW, "CanopyStrength": 0.0, "E_Tile": 300.0, "W_Tile": 350.0, "MacroTile2": 23000.0, "E_Tint": (0.74, 0.64, 0.48), "W_Tint": (0.66, 0.64, 0.58)}
PRE4_TEX = {"B": "uncut_grass", "E": "trampled_forest_path", "W": "gravel_on_soil"}
# lush grass in the light, forest floor as layer B with a bigger share (threshold 0.30 -> 0.20), crisp edges, the worn forest path
# for trails and camps, wet leaves by the water, two macro scales (4000 / 14000 cm) that never line up with the layer tiles
PHASE4 = {**NEW, "CanopyStrength": 0.0, "B_Threshold": 0.58, "B_Softness": 0.18, "B_Tile": 240.0, "E_Tile": 300.0, "W_Tile": 330.0, "MacroTile2": 14000.0,
          "A_Tint": (0.52, 0.82, 0.30), "B_Tint": (1.0, 0.98, 0.82), "E_Tint": (0.74, 0.64, 0.48), "W_Tint": (0.80, 0.74, 0.60)}
# round 1 (shots 2026-12-07): the first values (threshold 0.20, warm tints) turned the meadow into dark red-brown dirt; the forest_path
# set is orange-red and would not tint out, so the earth layer keeps trampled_forest_path. Round 2: B share back to the old patches' 0.30,
# lighter B tint, so the forest floor reads as litter between grass, not as bare soil
# phase 5 (2026-12-07, controller review: the street and gate floor read as orange sand): the earth layer (trails, camps, the city's
# street, market and court) becomes gravel_on_soil, a grey-brown soil with visible stones, tinted toward desaturated brown
# and forest floor (layer B) under the tree canopy at 60-80% (the terrain vertex alpha carries tree density; the noise stays a secondary breakup)
PHASE5 = {**PHASE4, "B_Threshold": 0.50, "A_Tint": (0.56, 0.70, 0.34), "E_Tint": (0.46, 0.49, 0.53), "CanopyStrength": 1.0, "CanopyLow": 0.06, "CanopyHigh": 0.42}
PHASE5_TEX_E = "gravel_on_soil"
# round 6 (2026-12-07, controller review: Loop1_middle still a lawn under the trees; debug tint shot showed forest floor only in
# pockets at the trunks): the canopy now reaches 13 m from each tree (C++ CanopyReachCm), so the mask can saturate sooner (High 0.42 -> 0.30)
# and edges follow the height maps a little harder
# try 3: CanopyLow below 0 lets a clearing keep a mottled share of forest floor (smoothstep(-0.25, 0.25, 0) = 0.5), so Loop1_middle is not lawn where the trees are 13 m+ away
PHASE6 = {**PHASE5, "CanopyLow": -0.25, "CanopyHigh": 0.25, "HeightBlend": 0.8}
# round 6.3: layer B is ambientCG Ground038 (forest floor with leaves and sticks, imported by ambientcg_ground_import.py): the dominant base
# under the trees (the canopy mask, CanopyStrength 1 keeps only 15% noise in the clearings, so grass is what is left in the light)
PHASE6_TEX = {"B": "ac_forest_floor"}
PHASE6["B_Tint"] = (0.52, 0.50, 0.40)   # try 1 (1.0, 0.98, 0.92) read as pale beige in the low sun
# round 6.6 (beyond the main gate the sunlit earth read as bright orange sand: layer E, gravel_on_soil, is warm brown and the low sun warms it more):
# E is ambientCG Gravel015, a grey gravel, with a neutral tint. Trails and camps share the layer: grey gravel paths
PHASE6_TEX["E"] = "ac_gravel"
PHASE6["E_Tint"] = (0.48, 0.50, 0.54)   # try 1 (0.78) and 2 (0.60): the sunlit gravel past the gate still read pale tan, so darker and a little cool
# round 7.1 (controller review: the forest floor read dry, dusty and bare): layer B is ac_damp_floor, baked by ambientcg_damp_floor_bake.py from
# Ground038 + ScatteredLeaves009 leaf patches + Ground037 moss in hollows, darkened and damper; NAGARA_GROUND_W1=p6 restores round 6
PHASE7 = {**PHASE6, "B_Tint": (0.96, 0.86, 0.74), "B_Tile": 170.0, "NormalStrength": 2.2}
PHASE7_TEX = {"B": "ac_damp_floor"}
PHASE4_TEX = {"B": "forest_floor", "E": "trampled_forest_path", "W": "moist_fallen_leaves"}


# diagnostic (round 6): on top of PHASE5 each layer is tinted a pure colour so a shot shows where it lands: B (forest floor) red,
# E (earth) blue, W (wet) green; grass A stays as is. Restore with NAGARA_GROUND_W1=new
DEBUG = {**PHASE6, "B_Tint": (6.0, 0.0, 0.0), "E_Tint": (0.0, 0.0, 6.0), "W_Tint": (0.0, 6.0, 0.0)}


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
    vals = {"orig": OLD, "pre4": PRE4, "old": PRE4, "pre5": PHASE4, "p5": PHASE5, "p6": PHASE6, "new": PHASE7, "debug": DEBUG}[mode]
    texs = PRE4_TEX if mode in ("orig", "pre4", "old") else PHASE4_TEX
    if mode in ("new", "debug", "p5"):
        texs = {**texs, "E": PHASE5_TEX_E}
    if mode in ("new", "debug", "p6"):
        texs = {**texs, **PHASE6_TEX}
    if mode == "new":
        texs = {**texs, **PHASE7_TEX}
    for layer, name in texs.items():
        for kind in ("DH", "NRA"):
            t = assets.load_asset(f"{GROUND_TEX}/{name}/T_{name}_{kind}")
            if not t:
                raise RuntimeError(f"missing {name} {kind}")
            mel.set_material_instance_texture_parameter_value(mi, f"{layer}_{kind}", t)
    for k, v in vals.items():
        if isinstance(v, tuple):
            mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(v[0], v[1], v[2], 1.0))
        else:
            mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi, False)
    log(f"GROUND_W1 {mode} applied ({len(vals)} values)")
