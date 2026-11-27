"""NAGARA - read only: list the assets that reference the Eternal Warrior body, sword and anim blueprint."""
import unreal

ea = unreal.EditorAssetLibrary
targets = ["/Game/Characters/EternalWarrior/EW_Hero_Body",
           "/Game/Characters/EternalWarrior/EW_Sword",
           "/Game/Characters/EternalWarrior/EW_ABP_Unarmed"]
for t in targets:
    refs = ea.find_package_referencers_for_asset(t, load_assets_to_confirm=False)
    unreal.log("NAGARA: REFS %s -> %s" % (t.split("/")[-1], [str(r) for r in refs][:20]))
unreal.log("NAGARA: REFS DONE")
