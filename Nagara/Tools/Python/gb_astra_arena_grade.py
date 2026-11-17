"""NAGARA - Astra arena grading (Grok Bot, 2026-11-17 polish). Reproducible: one unbound post-process volume in
Lvl_AstraArena with softer bloom and steadier exposure, so Astra flashes read as colour instead of blowing out white."""
import unreal
def log(m): unreal.log("NAGARA: " + str(m))
MAP = "/Game/Maps/Test/Lvl_AstraArena"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAP)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ppv = None
for a in actors.get_all_level_actors():
    if isinstance(a, unreal.PostProcessVolume):
        if a.get_actor_label() == "AstraGrade": ppv = a
        else: log("existing post-process volume: %s unbound=%s" % (a.get_actor_label(), a.get_editor_property("unbound")))
if ppv is None:
    ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("AstraGrade")
ppv.set_editor_property("unbound", True)
ppv.set_editor_property("priority", 10.0)
s = ppv.get_editor_property("settings")
vals = {
    "bloom_intensity": 0.35,          # engine default 0.675
    "bloom_threshold": 1.5,
    "auto_exposure_min_brightness": 0.8,
    "auto_exposure_max_brightness": 1.6,
    "auto_exposure_speed_up": 2.0,    # flashes should not pump the exposure
    "auto_exposure_speed_down": 1.0,
    "auto_exposure_bias": -0.3,
}
for k, v in vals.items():
    try:
        s.set_editor_property("override_" + k, True)
        s.set_editor_property(k, v)
    except Exception as e:
        log("skip %s: %s" % (k, e))
ppv.set_editor_property("settings", s)
les.save_current_level()
log("arena grade saved: %s" % vals)
log("DONE")
