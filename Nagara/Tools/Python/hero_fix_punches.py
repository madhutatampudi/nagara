"""
Nagara - 2026-12-10 "no punching": point the hero's charged-heavy montage at the sword clip (EW_MM_Sword_Charged) and
the Astra fallback anim at a sword clip. UE 5.9-safe struct writes (copy the segment, edit, assign back). Run:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script=<this> -unattended -nullrhi
Also lists the meshes the enemy blueprints carry (read only).
"""
import unreal
A = "/Game/Characters/EternalWarrior/Anims/"
seq = unreal.load_asset(A + "EW_MM_Sword_Charged")
m = unreal.load_asset(A + "EW_AM_ChargedAttack")
tracks = list(m.get_editor_property("slot_anim_tracks"))
t0 = tracks[0]
at = t0.get_editor_property("anim_track")
segs = list(at.get_editor_property("anim_segments"))
seg = segs[0]
seg.set_editor_property("anim_reference", seq)
seg.set_editor_property("anim_start_time", 0.0)
seg.set_editor_property("anim_end_time", seq.get_play_length())
seg.set_editor_property("anim_play_rate", 1.0)
at.set_editor_property("anim_segments", [seg])
t0.set_editor_property("anim_track", at)
tracks[0] = t0
m.set_editor_property("slot_anim_tracks", tracks)
m.modify()
unreal.EditorAssetLibrary.save_loaded_asset(m)
re = unreal.load_asset(A + "EW_AM_ChargedAttack")
rs = [sg.get_editor_property("anim_reference").get_path_name() for sg in re.get_editor_property("slot_anim_tracks")[0].get_editor_property("anim_track").get_editor_property("anim_segments")]
unreal.log(f"NAGARA: ChargedAttack segs now {rs} length={re.get_play_length():.3f}")
try:
    n = unreal.AnimationLibrary.get_montage_section_names(re) if hasattr(unreal.AnimationLibrary, "get_montage_section_names") else "n/a"
    unreal.log(f"NAGARA: sections {[str(x) for x in n]} " + str([re.get_section_start_and_end_time(i) for i in range(re.get_num_sections())]) if hasattr(re, "get_num_sections") else "NAGARA: sections n/a")
except Exception as e:
    unreal.log(f"NAGARA: sections unreadable {e}")
# Astra fallback anim
bp = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
cdo = unreal.get_default_object(bp.generated_class())
combat = cdo.get_editor_property("combat")
combat.set_editor_property("astra_anim", unreal.load_asset(A + "EW_MM_Sword_Light03"))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
unreal.log("NAGARA: astra_anim now " + combat.get_editor_property("astra_anim").get_path_name())
for path in ["/Game/Combat/Blueprints/BP_ForestRaider", "/Game/Variant_Combat/Blueprints/AI/BP_CombatEnemy"]:
    b = unreal.load_asset(path)
    c = unreal.get_default_object(b.generated_class())
    for comp in c.get_components_by_class(unreal.MeshComponent):
        nm = comp.get_editor_property("skeletal_mesh_asset").get_name() if isinstance(comp, unreal.SkeletalMeshComponent) and comp.get_editor_property("skeletal_mesh_asset") else (comp.get_editor_property("static_mesh").get_name() if isinstance(comp, unreal.StaticMeshComponent) and comp.get_editor_property("static_mesh") else None)
        unreal.log(f"NAGARA: enemy {path.split('/')[-1]} mesh comp {comp.get_name()} = {nm}")
