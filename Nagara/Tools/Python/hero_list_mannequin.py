"""NAGARA - read only: list the Mannequin skeletal meshes and their classes."""
import unreal

ea = unreal.EditorAssetLibrary
for p in ea.list_assets("/Game/Characters/Mannequins", recursive=True, include_folder=False):
    obj = p.split(".")[0]
    a = ea.load_asset(obj)
    if a is None:
        continue
    cls = a.get_class().get_name()
    if cls in ("SkeletalMesh", "Skeleton", "AnimBlueprint"):
        unreal.log("NAGARA: MANNY %s %s" % (cls, obj))
unreal.log("NAGARA: MANNY DONE")
