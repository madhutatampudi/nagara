"""NAGARA - read only: does the Mannequin skeleton have a right-hand bone and a weapon socket (for the sword)?"""
import unreal

ea = unreal.EditorAssetLibrary
mesh = ea.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
sockets = [str(s.socket_name) for s in mesh.get_editor_property("sockets")]
unreal.log("NAGARA: HAND mesh sockets: %s" % sockets)
skel = mesh.get_editor_property("skeleton")
unreal.log("NAGARA: HAND skeleton %s" % (skel.get_name() if skel else None))
unreal.log("NAGARA: HAND DONE")
