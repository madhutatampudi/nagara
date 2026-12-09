"""NAGARA - read-only inventory of the Fab packs and plugin content the owner added (2026-11-30).
For each folder: asset counts by class, the Niagara systems, Blueprints, maps, animations (with their skeleton), skeletal
meshes and master materials, so each pack can be judged for the game before anything is used. Changes nothing.
Writes the report to Saved/FabInventory/inventory.txt. Run headless: run_game.ps1 -Script fab_inventory.py"""
import os
from collections import Counter, defaultdict

import unreal

ROOTS = ["/Game/_SplineVFX", "/Game/Vefects", "/Game/UnpackBlueprints", "/Game/UltimateBridgeCreator", "/Game/StylizedBarrierShader",
         "/Game/SliderX", "/Game/Knife_light", "/Game/Imortal_Loot_Drop_VFX", "/Game/GroundFire01", "/Game/GoodSkyV3", "/Game/Free_Magic",
         "/Game/Free_Interaction_Animation", "/Game/FogOfWar", "/Game/FogArea", "/Game/DrapEffet", "/Game/ArrowTrail",
         "/Game/Advanced_Auto_Material", "/AnimGenExample", "/ModularWeaponTrailsLite",
         "/MotionLLMAssistant"]
reg = unreal.AssetRegistryHelpers.get_asset_registry()
out_dir = os.path.join(unreal.Paths.project_saved_dir(), "FabInventory")
os.makedirs(out_dir, exist_ok=True)
lines = []
KEEP = {"NiagaraSystem": 30, "Blueprint": 25, "World": 10, "AnimSequence": 25, "AnimMontage": 10, "SkeletalMesh": 10,
        "Material": 20, "Skeleton": 5, "SoundWave": 10, "SoundCue": 10, "MetaSoundSource": 10, "StaticMesh": 15, "EditorUtilityWidgetBlueprint": 5}
for root in ROOTS:
    assets = reg.get_assets_by_path(root, recursive=True)
    if not assets:
        lines.append("== %s: (nothing registered)" % root)
        continue
    by = defaultdict(list)
    for a in assets:
        by[str(a.asset_class_path.asset_name)].append(str(a.asset_name))
    counts = Counter({k: len(v) for k, v in by.items()})
    lines.append("== %s: %d assets: %s" % (root, len(assets), ", ".join("%s %d" % kv for kv in counts.most_common(12))))
    for cls, n in KEEP.items():
        if cls in by:
            lines.append("   %s: %s%s" % (cls, ", ".join(sorted(by[cls])[:n]), " ..." if len(by[cls]) > n else ""))
    # animations: which skeleton (decides whether they can reach the hero)
    skels = Counter()
    for a in assets:
        if str(a.asset_class_path.asset_name) in ("AnimSequence", "AnimMontage"):
            tag = a.get_tag_value("Skeleton")
            skels[str(tag).split(".")[-1].rstrip("'") if tag else "?"] += 1
    if skels:
        lines.append("   animation skeletons: %s" % dict(skels))
path = os.path.join(out_dir, "inventory.txt")
open(path, "w", encoding="utf-8").write("\n".join(lines))
unreal.log("NAGARA: FABINV wrote %s (%d lines)" % (path, len(lines)))
