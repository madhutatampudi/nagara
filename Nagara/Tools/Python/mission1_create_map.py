"""NAGARA - create the mission 1 map Lvl_Mission1 as a copy of the open world level (Lvl_ForestWorldV2), so it
uses the same terrain, materials and generator. Idempotent: if Lvl_Mission1 exists, nothing is copied.
The old handcrafted Lvl_ForgottenForest is left in place (it stays in git history)."""
import unreal

def log(m):
    unreal.log("NAGARA: " + str(m))

SRC = "/Game/Maps/Lvl_ForestWorldV2"
DST = "/Game/Maps/Lvl_Mission1"

if unreal.EditorAssetLibrary.does_asset_exist(DST):
    log("%s already exists; nothing copied" % DST)
else:
    ok = unreal.EditorAssetLibrary.duplicate_asset(SRC, DST)
    log("copied %s -> %s: %s" % (SRC, DST, ok))
    saved = unreal.EditorAssetLibrary.save_asset(DST)
    log("saved %s: %s" % (DST, saved))
log("DONE")
