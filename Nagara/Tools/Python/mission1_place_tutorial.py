"""NAGARA - place the mission 1 tutorial (ANagaraTutorial) at the start of Lvl_ForgottenForest.
Idempotent: if a tutorial actor already exists in the level, nothing is added. Saves the level."""
import unreal

def log(m):
    unreal.log("NAGARA: " + str(m))

MAP = "/Game/Maps/Lvl_ForgottenForest"
CLASS_PATH = "/Script/Nagara.NagaraTutorial"
LABEL = "MissionOneTutorial"

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAP)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

cls = unreal.load_class(None, CLASS_PATH)
if cls is None:
    log("ERROR: class %s not found (build the editor first)" % CLASS_PATH)
    raise SystemExit(1)

all_actors = actors.get_all_level_actors()
for a in all_actors:
    if a.get_actor_label() == LABEL:
        log("tutorial already placed at %s; nothing changed" % a.get_actor_location())
        raise SystemExit(0)

# start point: the first PlayerStart in the level, else the first actor labelled like a start
start = None
for a in all_actors:
    if isinstance(a, unreal.PlayerStart):
        start = a
        break
if start is None:
    for a in all_actors:
        if "start" in a.get_actor_label().lower():
            start = a
            break
if start is None:
    log("ERROR: no PlayerStart or start actor found; place the tutorial by hand")
    raise SystemExit(1)

loc = start.get_actor_location()
rot = start.get_actor_rotation()
tut = actors.spawn_actor_from_class(cls, loc, rot)
tut.set_actor_label(LABEL)
log("tutorial placed at %s (start: %s)" % (loc, start.get_actor_label()))

les.save_current_level()
log("DONE")
