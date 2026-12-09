"""
Nagara - re-import only the named EW_MM_* sword/dodge FBXs (no montage rebuild; existing montages keep pointing at the
same asset). Clip names in env NAGARA_CLIPS (comma list). Root flags copied from hero_import_sword_anims specs.
2026-12-10 (the full importer's montage step fails on UE 5.9: AnimSegment anim_reference is read-only there).
"""
import os, sys, importlib.util
import unreal

here = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("hero_imp", os.path.join(here, "hero_import_sword_anims.py"))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)

want = [c for c in os.environ.get("NAGARA_CLIPS", "").split(",") if c]
flags = {c[0]: (c[1], c[2]) for c in m.CLIP_SPECS}
flags.update({c[0]: (c[1], c[2]) for c in m.DEFENSE_DODGE_SPECS})
skel = unreal.load_asset(m.SKEL_PATH)
al = unreal.AnimationLibrary
for name in want:
    rm, lock = flags[name]
    seq = m.import_anim_fbx(os.path.join(m.FBX_DIR, name + ".fbx"), name, skel)
    m.rescale_imported_anim_cm(seq)
    al.set_root_motion_enabled(seq, rm)
    al.set_is_root_motion_lock_forced(seq, lock)
    seq.set_editor_property("root_motion_root_lock", unreal.RootMotionRootLock.ANIM_FIRST_FRAME if rm else unreal.RootMotionRootLock.REF_POSE)
    seq.modify()
    unreal.EditorAssetLibrary.save_loaded_asset(seq)
    unreal.log(f"NAGARA: REIMPORTED {name} len={seq.get_play_length():.3f}s rm={rm} lock={lock}")
