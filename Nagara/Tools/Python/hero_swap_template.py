"""NAGARA - set the Mesh component TEMPLATE in BP_ThirdPersonCharacter to the Manny skeletal mesh and the Mannequin anim
blueprint, then save. (The earlier swap only changed the runtime default object and did not persist.)"""
import unreal

BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
ANIM_BP = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"

def log(m):
    unreal.log("NAGARA: " + m)

ea = unreal.EditorAssetLibrary
bp = ea.load_asset(BP_PATH)
mesh = ea.load_asset(MESH)
anim_class = unreal.EditorAssetLibrary.load_blueprint_class(ANIM_BP)
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
handles = sub.k2_gather_subobject_data_for_blueprint(bp)
done = 0
for h in handles:
    data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h)
    obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(data)
    if isinstance(obj, unreal.SkeletalMeshComponent):
        obj.set_editor_property("skeletal_mesh_asset", mesh)
        obj.set_editor_property("anim_class", anim_class)
        done += 1
        log("template %s -> %s / %s" % (obj.get_name(), mesh.get_name(), anim_class.get_name() if anim_class else None))
log("template components changed: %d" % done)
ea.save_loaded_asset(bp)
log("DONE")
