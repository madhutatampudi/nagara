"""Read-only: list the Megaplant_Library tree assets, their classes, and the conversion APIs this engine has."""
import unreal
reg = unreal.AssetRegistryHelpers.get_asset_registry()
assets = reg.get_assets_by_path("/Game/Megaplant_Library", recursive=True)
from collections import Counter
c = Counter(str(a.asset_class_path.asset_name) for a in assets)
unreal.log("NAGARA: classes " + ", ".join(f"{k}={v}" for k, v in c.most_common()))
for a in assets:
    n = str(a.asset_name); cls = str(a.asset_class_path.asset_name)
    if str(a.package_path).count("/") <= 4 and (n.startswith("Tree_") or n.startswith("PVE_")) and not n.endswith("_Skeleton"):
        unreal.log(f"NAGARA: {a.package_path}/{n} [{cls}]")
for a in assets:
    if str(a.asset_class_path.asset_name) == "StaticMesh":
        unreal.log(f"NAGARA: static {a.package_name}")
m = unreal.load_asset("/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/Tree_Rowan_01_A")
unreal.log(f"NAGARA: rowan A class {type(m).__name__}")
if isinstance(m, unreal.SkeletalMesh):
    b = m.get_bounds(); unreal.log(f"NAGARA: rowan A bounds {b.box_extent}")
names = [x for x in dir(unreal) if any(k in x for k in ("SkeletalMeshEditorSubsystem", "MeshUtilities", "ProceduralVegetation", "PVE", "Pve", "MeshMerge", "StaticMeshEditorSubsystem"))]
unreal.log("NAGARA: apis " + ", ".join(names))
for cls in ("SkeletalMeshEditorSubsystem",):
    if hasattr(unreal, cls):
        unreal.log(f"NAGARA: {cls} methods " + ", ".join(x for x in dir(getattr(unreal, cls)) if not x.startswith("_")))
