"""NAGARA - save the re-imported hero body (EW_Hero_Body) to disk. The import from hero_import_skirtfix.py was in
memory only; this writes it."""
import unreal

ASSET = "/Game/Characters/EternalWarrior/EW_Hero_Body"
ok = unreal.EditorAssetLibrary.save_asset(ASSET, only_if_is_dirty=False)
unreal.log("NAGARA: saved %s: %s" % (ASSET, ok))
