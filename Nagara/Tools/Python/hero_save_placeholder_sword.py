"""NAGARA - save the imported placeholder hero sword (EW_Sword) to disk."""
import unreal

ASSET = "/Game/Characters/EternalWarrior/EW_Sword"
ok = unreal.EditorAssetLibrary.save_asset(ASSET, only_if_is_dirty=False)
unreal.log("NAGARA: saved %s: %s" % (ASSET, ok))
