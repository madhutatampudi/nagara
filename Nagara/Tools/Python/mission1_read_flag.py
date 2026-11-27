"""NAGARA - read bFixedRoute on the map generator in Lvl_Mission1 (read only, nothing saved)."""
import unreal

cls = unreal.load_class(None, "/Script/Nagara.NagaraMapGenerator")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/Lvl_Mission1")
acts = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in acts.get_all_level_actors():
    if a.get_class() == cls:
        unreal.log("NAGARA: FLAG bFixedRoute=%s" % a.get_editor_property("bFixedRoute"))
