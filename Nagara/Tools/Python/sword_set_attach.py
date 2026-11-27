"""NAGARA - set the sword's attach transform on the template of BP_ThirdPersonCharacter (persists). Edit ROT/LOC and run
to try another grip. The sword is attached to hand_r; ROT = relative rotation (pitch, yaw, roll), LOC = offset (cm)."""
import unreal

BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
ROT = (0.0, 0.0, 0.0)
LOC = (0.0, 0.0, 0.0)

def log(m):
    unreal.log("NAGARA: " + m)

ea = unreal.EditorAssetLibrary
bp = ea.load_asset(BP_PATH)
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
handles = sub.k2_gather_subobject_data_for_blueprint(bp)
done = 0
for h in handles:
    data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h)
    obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(data)
    if isinstance(obj, unreal.StaticMeshComponent) and "sword" in obj.get_name().lower():
        obj.set_relative_rotation(unreal.Rotator(ROT[0], ROT[1], ROT[2]), False, False)
        obj.set_relative_location(unreal.Vector(LOC[0], LOC[1], LOC[2]), False, False)
        done += 1
        log("sword %s rot %s loc %s" % (obj.get_name(), ROT, LOC))
log("sword components set: %d" % done)
ea.save_loaded_asset(bp)
log("DONE")
