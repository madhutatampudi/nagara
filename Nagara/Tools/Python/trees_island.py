"""NAGARA - put the Poly Haven island trees back on the open world (owner 2026-11-28: "use those tree textures",
pointing at the 2026-11-26 Lvl_ForestWorldV2 shot). Replaces the Electric Dreams hornbeams in tree_meshes and
cathedral_trunk_meshes, so only one tree set is loaded (video memory, C61). Touches Lvl_ForestWorldV2 only.

Run headless (build complete, no editor open):
  run_game.ps1 -Script trees_island.py
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

MAP = "/Game/Maps/Lvl_ForestWorldV2"
TREES = [
    "/Game/World/Models/island_tree_01/island_tree_01_1k/StaticMeshes/island_tree_01_1k",
    "/Game/World/Models/island_tree_02/island_tree_02_1k/StaticMeshes/island_tree_02_1k",
]


def log(msg):
    unreal.log("NAGARA: " + str(msg))


trees = [assets.load_asset(p) for p in TREES]
missing = [p for p, t in zip(TREES, trees) if not t]
if missing:
    raise RuntimeError("missing tree meshes: " + ", ".join(missing))
if not levels.load_level(MAP):
    raise RuntimeError("could not load " + MAP)
gens = 0
for a in actors_sub.get_all_level_actors():
    if a.get_class().get_name() == "NagaraMapGenerator":
        before = [m.get_name() for m in a.get_editor_property("tree_meshes") if m]
        a.set_editor_property("tree_meshes", trees)
        a.set_editor_property("cathedral_trunk_meshes", trees)
        gens += 1
        log(f"trees on {a.get_name()}: {before} -> {[t.get_name() for t in trees]}")
if gens != 1:
    raise RuntimeError(f"expected one NagaraMapGenerator in {MAP}, found {gens}")
levels.save_current_level()
log("saved " + MAP)
