"""NAGARA - read only: which pawn the game spawns, and which characters are placed in Lvl_Mission1."""
import unreal

gm = unreal.load_class(None, "/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode.BP_ThirdPersonGameMode_C")
cdo = unreal.get_default_object(gm)
dp = cdo.get_editor_property("default_pawn_class")
unreal.log("NAGARA: PAWN gamemode default pawn = %s" % (dp.get_name() if dp else None))
bpc = unreal.load_class(None, "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C")
pcdo = unreal.get_default_object(bpc)
for m in pcdo.get_components_by_class(unreal.SkeletalMeshComponent):
    sm = m.get_editor_property("skeletal_mesh_asset")
    ac = m.get_editor_property("anim_class")
    unreal.log("NAGARA: PAWN BP_ThirdPersonCharacter mesh %s anim %s" % (sm.get_name() if sm else None, ac.get_name() if ac else None))
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/Lvl_Mission1")
acts = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in acts.get_all_level_actors():
    if isinstance(a, unreal.Character) or isinstance(a, unreal.Pawn):
        meshes = a.get_components_by_class(unreal.SkeletalMeshComponent)
        names = [m.get_editor_property("skeletal_mesh_asset").get_name() if m.get_editor_property("skeletal_mesh_asset") else None for m in meshes]
        unreal.log("NAGARA: PAWN in level %s class %s meshes %s" % (a.get_actor_label(), a.get_class().get_name(), names))
unreal.log("NAGARA: PAWN DONE")
