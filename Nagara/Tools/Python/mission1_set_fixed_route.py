"""NAGARA - turn on the fixed mission 1 route in Lvl_Mission1: sets bFixedRoute on its map generator and saves.
Idempotent. Needs the editor built with NagaraTerrainRoute.cpp (CarvePath, Mission1Route)."""
import unreal

def log(m):
    unreal.log("NAGARA: " + str(m))

MAP = "/Game/Maps/Lvl_Mission1"
GEN_CLASS = "/Script/Nagara.NagaraMapGenerator"
# True = carve the fixed path; False = plain open-world terrain (used to isolate a crash)
FIXED_ROUTE_ON = False

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAP)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
cls = unreal.load_class(None, GEN_CLASS)
if cls is None:
    log("ERROR: class %s not found (build the editor first)" % GEN_CLASS)
    raise SystemExit(1)

gens = [a for a in actors.get_all_level_actors() if a.get_class() == cls]
if not gens:
    log("ERROR: no NagaraMapGenerator in %s" % MAP)
    raise SystemExit(1)
for g in gens:
    g.set_editor_property("bFixedRoute", FIXED_ROUTE_ON)
    log("%s bFixedRoute=%s" % (g.get_actor_label(), g.get_editor_property("bFixedRoute")))
les.save_current_level()
log("DONE")
