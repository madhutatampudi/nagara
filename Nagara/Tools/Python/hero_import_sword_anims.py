"""
Nagara - Imports Eternal Warrior sword attack FBXs exported by Tools/Blender/build_sword_anims.py,
configures per-clip root motion flags, creates/updates sword montages with exact hit-trace and
combo-check notifies, wires DA_SwordCombo, and verifies step bindings.

Run with editor closed:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="D:/AI/Game/Nagara/Tools/Python/hero_import_sword_anims.py" -unattended -nullrhi
"""

import os
import unreal

FBX_DIR = r"D:\AI\Blender\Meshy\EternalWarrior_work\export_sword_anims"
DEST_PATH = "/Game/Characters/EternalWarrior/Anims"
SKEL_PATH = "/Game/Characters/EternalWarrior/EW_Hero_Body_Skeleton"
SKM_PATH = "/Game/Characters/EternalWarrior/EW_Hero_Body"
COMBO_DATA_PATH = "/Game/Combat/Data/DA_SwordCombo"
BP_HERO_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"

# (clip_name, enable_root_motion, force_root_lock, hit_frame, combo_frame_or_None)
CLIP_SPECS = [
    ("EW_MM_Sword_Light01",      False, True,   8, 12),
    ("EW_MM_Sword_Light02",      False, True,   8, 12),
    ("EW_MM_Sword_Light03",      False, True,  10, 15),
    ("EW_MM_Sword_Heavy",        True,  False, 11, 17),
    ("EW_MM_Sword_Finisher",     True,  False, 14, None),
    ("EW_MM_Sword_Charged",      True,  False, 28, 34),
    ("EW_MM_Sword_RisingSlash",  False, True,   9, 13),
    ("EW_MM_Sword_Cleave",       True,  False, 11, 16),
    ("EW_MM_Sword_Skyfall",      True,  False, 15, None),
    ("EW_MM_Sword_Earthshaker",  True,  False, 15, None),
    ("EW_MM_Sword_DashStrike",   False, True,   7, 11),
    ("EW_MM_Sword_EvasiveSlash", False, True,   7, 11),
    ("EW_MM_Sword_Riposte",      False, True,   9, None),
]

DEFENSE_DODGE_SPECS = [
    ("EW_MM_Block_Raise",      False, True),
    ("EW_MM_Block_Deflect",    False, True),
    ("EW_MM_Block_Hit",        False, True),
    ("EW_MM_Block_GuardBreak", False, True),
    ("EW_MM_Dodge_Fwd",        False, True),
    ("EW_MM_Dodge_Back",       False, True),
    ("EW_MM_Dodge_Left",       False, True),
    ("EW_MM_Dodge_Right",      False, True),
]

FPS = 30.0


def import_anim_fbx(fbx_path, anim_name, skel):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("skeleton", skel)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property("override_full_name", True)

    ad = ui.get_editor_property("anim_sequence_import_data")
    ad.set_editor_property("import_meshes_in_bone_hierarchy", False)
    ad.set_editor_property("use_default_sample_rate", True)
    ad.set_editor_property("convert_scene", True)
    ad.set_editor_property("force_front_x_axis", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx_path)
    task.set_editor_property("destination_path", DEST_PATH)
    task.set_editor_property("destination_name", anim_name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    seq = unreal.load_asset(f"{DEST_PATH}/{anim_name}")
    if not seq:
        raise RuntimeError(f"Failed to import {fbx_path} -> {DEST_PATH}/{anim_name}")
    return seq


def set_montage_blend(m, blend_in=0.05, blend_out=0.09):
    bi = m.get_editor_property("blend_in")
    bo = m.get_editor_property("blend_out")
    bi.set_editor_property("blend_time", blend_in)
    bo.set_editor_property("blend_time", blend_out)
    m.set_editor_property("blend_in", bi)
    m.set_editor_property("blend_out", bo)


def build_single_montage(montage_name, seq, skel, skm, hit_frame, combo_frame):
    pkg_path = f"{DEST_PATH}/{montage_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(pkg_path):
        m = unreal.load_asset(pkg_path)
        tracks = m.get_editor_property("slot_anim_tracks")
        if tracks and len(tracks) > 0:
            segs = tracks[0].get_editor_property("anim_track").get_editor_property("anim_segments")
            if segs and len(segs) > 0:
                segs[0].set_editor_property("anim_reference", seq)
                segs[0].set_editor_property("anim_start_time", 0.0)
                segs[0].set_editor_property("anim_end_time", seq.get_play_length())
                segs[0].set_editor_property("anim_play_rate", 1.0)
    else:
        factory = unreal.AnimMontageFactory()
        factory.set_editor_property("source_animation", seq)
        factory.set_editor_property("target_skeleton", skel)
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            montage_name, DEST_PATH, unreal.AnimMontage, factory
        )
    if not m:
        raise RuntimeError(f"Failed to create/load montage {pkg_path}")

    if skm:
        m.set_preview_skeletal_mesh(skm)
    set_montage_blend(m, 0.05, 0.09)

    # Rebuild notify tracks cleanly
    al = unreal.AnimationLibrary
    al.remove_all_animation_notify_tracks(m)
    al.add_animation_notify_track(m, unreal.Name("Combat"), unreal.LinearColor(1.0, 0.65, 0.15, 1.0))
    hit_t = min(seq.get_play_length() - 0.02, hit_frame / FPS)
    al.add_animation_notify_event(m, unreal.Name("Combat"), hit_t, unreal.AnimNotify_DoAttackTrace)
    if combo_frame is not None:
        combo_t = min(seq.get_play_length() - 0.02, combo_frame / FPS)
        al.add_animation_notify_event(m, unreal.Name("Combat"), combo_t, unreal.AnimNotify_CheckCombo)

    m.modify()
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m


def update_charged_montage(charged_seq, skel, skm):
    mp = f"{DEST_PATH}/EW_AM_ChargedAttack"
    m = unreal.load_asset(mp) if unreal.EditorAssetLibrary.does_asset_exist(mp) else None
    seq_len = charged_seq.get_play_length()
    if not m:
        factory = unreal.AnimMontageFactory()
        factory.set_editor_property("source_animation", charged_seq)
        factory.set_editor_property("target_skeleton", skel)
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "EW_AM_ChargedAttack", DEST_PATH, unreal.AnimMontage, factory
        )
    tracks = m.get_editor_property("slot_anim_tracks")
    if tracks and len(tracks) > 0:
        anim_track = tracks[0].get_editor_property("anim_track")
        segs = list(anim_track.get_editor_property("anim_segments"))
        if len(segs) > 1:
            # Purge stale extra unarmed punch segments cleanly while rewriting segments in-place
            for i in range(1, len(segs)):
                segs[i].set_editor_property("anim_reference", charged_seq)
                segs[i].set_editor_property("anim_start_time", 0.0)
                segs[i].set_editor_property("anim_end_time", 0.001)
            anim_track.set_editor_property("anim_segments", [segs[0]])
        elif len(segs) == 1:
            pass
        segs = list(anim_track.get_editor_property("anim_segments"))
        if segs:
            segs[0].set_editor_property("anim_reference", charged_seq)
            segs[0].set_editor_property("anim_start_time", 0.0)
            segs[0].set_editor_property("anim_end_time", seq_len)
            segs[0].set_editor_property("anim_play_rate", 1.0)
            anim_track.set_editor_property("anim_segments", [segs[0]])
    if skm:
        m.set_preview_skeletal_mesh(skm)
    set_montage_blend(m, 0.05, 0.09)

    al = unreal.AnimationLibrary
    al.remove_all_animation_notify_tracks(m)
    al.add_animation_notify_track(m, unreal.Name("Charge"), unreal.LinearColor(0.2, 0.85, 0.55, 1.0))
    al.add_animation_notify_track(m, unreal.Name("Combat"), unreal.LinearColor(1.0, 0.65, 0.15, 1.0))
    # Snappy Sekiro charge gate checks: 0.16s quick-tap threshold + 0.78s loop end (0.447s per loop inside Charge 0.333..0.800s -> ~1.50s max charge)
    al.add_animation_notify_event(m, unreal.Name("Charge"), 0.16, unreal.AnimNotify_CheckChargedAttack)
    al.add_animation_notify_event(m, unreal.Name("Charge"), 0.78, unreal.AnimNotify_CheckChargedAttack)
    al.add_animation_notify_event(m, unreal.Name("Combat"), min(seq_len - 0.02, 28.0 / FPS), unreal.AnimNotify_DoAttackTrace)
    al.add_animation_notify_event(m, unreal.Name("Combat"), min(seq_len - 0.02, 34.0 / FPS), unreal.AnimNotify_CheckCombo)

    m.modify()
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m


def update_legacy_combo_montage(seqs, skm):
    """Also keeps EW_AM_ComboAttack populated with Light01/02/03 instead of old punch clips."""
    mp = f"{DEST_PATH}/EW_AM_ComboAttack"
    m = unreal.load_asset(mp)
    if not m:
        return None
    tracks = m.get_editor_property("slot_anim_tracks")
    segs = tracks[0].get_editor_property("anim_track").get_editor_property("anim_segments")
    s1, s2, s3 = seqs["EW_MM_Sword_Light01"], seqs["EW_MM_Sword_Light02"], seqs["EW_MM_Sword_Light03"]
    if len(segs) >= 3:
        segs[0].set_editor_property("anim_reference", s1)
        segs[0].set_editor_property("anim_start_time", 0.0)
        segs[0].set_editor_property("anim_end_time", s1.get_play_length())
        segs[0].set_editor_property("anim_play_rate", 1.0)

        segs[1].set_editor_property("anim_reference", s2)
        segs[1].set_editor_property("anim_start_time", 0.0)
        segs[1].set_editor_property("anim_end_time", s2.get_play_length())
        segs[1].set_editor_property("anim_play_rate", 1.0)

        segs[2].set_editor_property("anim_reference", s3)
        segs[2].set_editor_property("anim_start_time", 0.0)
        segs[2].set_editor_property("anim_end_time", s3.get_play_length())
        segs[2].set_editor_property("anim_play_rate", s3.get_play_length() / 1.666667)

    al = unreal.AnimationLibrary
    al.remove_all_animation_notify_tracks(m)
    al.add_animation_notify_track(m, unreal.Name("Combat"), unreal.LinearColor(1.0, 0.65, 0.15, 1.0))
    al.add_animation_notify_event(m, unreal.Name("Combat"), 8.0 / FPS, unreal.AnimNotify_DoAttackTrace)
    al.add_animation_notify_event(m, unreal.Name("Combat"), 12.0 / FPS, unreal.AnimNotify_CheckCombo)
    al.add_animation_notify_event(m, unreal.Name("Combat"), 1.0 + 8.0 / FPS, unreal.AnimNotify_DoAttackTrace)
    al.add_animation_notify_event(m, unreal.Name("Combat"), 1.0 + 12.0 / FPS, unreal.AnimNotify_CheckCombo)
    al.add_animation_notify_event(m, unreal.Name("Combat"), 2.0 + (10.0 / FPS) / (s3.get_play_length() / 1.666667), unreal.AnimNotify_DoAttackTrace)

    if skm:
        m.set_preview_skeletal_mesh(skm)
    m.modify()
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m


def wire_combo_data(montages, charged_montage):
    da = unreal.load_asset(COMBO_DATA_PATH)
    if not da:
        raise RuntimeError(f"Missing {COMBO_DATA_PATH}")

    # Step index -> (montage_key_or_object, section_name, play_rate)
    step_map = {
        0:  (montages["EW_AM_Sword_Light01"],      "Default", 1.05),
        1:  (montages["EW_AM_Sword_Light02"],      "Default", 1.05),
        2:  (montages["EW_AM_Sword_Light03"],      "Default", 1.00),
        3:  (montages["EW_AM_Sword_Heavy"],        "Default", 1.00),
        4:  (montages["EW_AM_Sword_Finisher"],     "Default", 1.00),
        5:  (charged_montage,                      "Attack",  1.00),
        6:  (montages["EW_AM_Sword_RisingSlash"],  "Default", 1.00),
        7:  (montages["EW_AM_Sword_Cleave"],       "Default", 1.05),
        8:  (montages["EW_AM_Sword_Skyfall"],      "Default", 1.00),
        9:  (montages["EW_AM_Sword_Earthshaker"],  "Default", 1.00),
        10: (montages["EW_AM_Sword_DashStrike"],   "Default", 1.05),
        11: (montages["EW_AM_Sword_EvasiveSlash"], "Default", 1.10),
        12: (montages["EW_AM_Sword_Riposte"],      "Default", 1.00),
    }

    steps = list(da.get_editor_property("Steps"))
    for idx, (m_obj, sec, rate) in step_map.items():
        if idx >= len(steps):
            raise RuntimeError(f"DA_SwordCombo only has {len(steps)} steps, expected > {idx}")
        st = steps[idx]
        st.set_editor_property("Montage", m_obj)
        st.set_editor_property("Section", unreal.Name(sec))
        st.set_editor_property("PlayRate", rate)
        steps[idx] = st
        unreal.log(f"WIRED STEP[{idx}] {st.get_editor_property('Name')} -> {m_obj.get_name()}:{sec} @ {rate:.2f}x")

    da.set_editor_property("Steps", steps)
    da.set_editor_property("ChargeMontage", charged_montage)
    da.modify()
    unreal.EditorAssetLibrary.save_loaded_asset(da)
    unreal.log("SAVED DA_SwordCombo with all 13 hand-authored Eternal Warrior sword montages.")


def rescale_imported_anim_cm(seq):
    """Interchange FBX import keeps raw meter translations on Eternal Warrior clips (~-0.83 pelvis)
    and can leave scale=(100,100,100) on the top EW_Rig container bone.
    Convert meter translations x100 to UE5 cm (zeroing root frame 0) and normalize all bone scales to (1,1,1).
    """
    al = unreal.AnimationLibrary
    nframes = int(al.get_num_frames(seq))
    if nframes <= 0:
        raise RuntimeError(f"{seq.get_name()}: get_num_frames returned {nframes}")

    bones = [str(n) for n in seq.get_skeleton().get_reference_pose().get_bone_names()]
    bnames = [unreal.Name(b) for b in bones]
    p0 = al.get_bone_poses_for_frame(seq, bnames, 0, False)
    pelvis_idx = bones.index("pelvis")
    needs_pos_scale = abs(p0[pelvis_idx].translation.y) < 10.0
    needs_scl_norm = any(
        abs(tr.scale3d.x - 1.0) > 1e-3 or abs(tr.scale3d.y - 1.0) > 1e-3 or abs(tr.scale3d.z - 1.0) > 1e-3
        for tr in p0
    )
    if not needs_pos_scale and not needs_scl_norm:
        return False

    unit_scale = unreal.Vector(1.0, 1.0, 1.0)
    per_bone_pos = {b: [] for b in bones}
    per_bone_rot = {b: [] for b in bones}
    per_bone_scl = {b: [] for b in bones}
    root_f0 = None
    for fi in range(nframes):
        poses = al.get_bone_poses_for_frame(seq, bnames, fi, False)
        for b, tr in zip(bones, poses):
            t = tr.translation * 100.0 if needs_pos_scale else tr.translation
            if needs_pos_scale and b == "root":
                if fi == 0:
                    root_f0 = unreal.Vector(t.x, t.y, t.z)
                t = unreal.Vector(t.x - root_f0.x, t.y - root_f0.y, t.z - root_f0.z)
            per_bone_pos[b].append(t)
            per_bone_rot[b].append(tr.rotation)
            per_bone_scl[b].append(unit_scale)

    ctrl = seq.controller
    ctrl.open_bracket("RescaleToCm", should_transact=False)
    for b, bn in zip(bones, bnames):
        if not ctrl.set_bone_track_keys(bn, per_bone_pos[b], per_bone_rot[b], per_bone_scl[b], should_transact=False):
            ctrl.close_bracket(should_transact=False)
            raise RuntimeError(f"{seq.get_name()}: set_bone_track_keys failed on bone {b}")
    ctrl.close_bracket(should_transact=False)
    return True


def main():
    skel = unreal.load_asset(SKEL_PATH)
    skm = unreal.load_asset(SKM_PATH)
    if not skel or not skm:
        raise RuntimeError(f"Missing skeleton or mesh: {SKEL_PATH} / {SKM_PATH}")

    al = unreal.AnimationLibrary
    seqs = {}
    montages = {}
    for clip_name, rm, lock, hit_f, combo_f in CLIP_SPECS:
        fbx_path = os.path.join(FBX_DIR, f"{clip_name}.fbx")
        if not os.path.exists(fbx_path):
            raise RuntimeError(f"Missing FBX: {fbx_path}")
        seq = import_anim_fbx(fbx_path, clip_name, skel)
        rescaled = rescale_imported_anim_cm(seq)
        al.set_root_motion_enabled(seq, rm)
        al.set_is_root_motion_lock_forced(seq, lock)
        if rm:
            seq.set_editor_property("root_motion_root_lock", unreal.RootMotionRootLock.ANIM_FIRST_FRAME)
        else:
            seq.set_editor_property("root_motion_root_lock", unreal.RootMotionRootLock.REF_POSE)
        seq.modify()
        unreal.EditorAssetLibrary.save_loaded_asset(seq)

        pel0 = al.get_bone_pose_for_time(seq, unreal.Name("pelvis"), 0.0, False).translation
        hr0 = al.get_bone_pose_for_time(seq, unreal.Name("hand_r"), 0.0, False).translation
        rt0 = al.get_bone_pose_for_time(seq, unreal.Name("root"), 0.0, False).translation
        rt1 = al.get_bone_pose_for_time(seq, unreal.Name("root"), max(0.0, seq.get_play_length() - 0.01), False).translation
        delta_cm = (rt1 - rt0).length()
        unreal.log(
            f"IMPORTED {clip_name:24s} len={seq.get_play_length():.3f}s cmScaled={rescaled} "
            f"pelvis0=({pel0.x:.1f},{pel0.y:.1f},{pel0.z:.1f}) hand_r0=({hr0.x:.1f},{hr0.y:.1f},{hr0.z:.1f}) "
            f"rm={rm} lock={lock} rootTravel={delta_cm:.1f}cm"
        )
        seqs[clip_name] = seq

        if clip_name != "EW_MM_Sword_Charged":
            m_name = clip_name.replace("EW_MM_Sword_", "EW_AM_Sword_")
            montages[m_name] = build_single_montage(m_name, seq, skel, skm, hit_f, combo_f)

    # Import Sekiro Defense & 4-Way Dodge AnimSequences (in-place over code-driven DodgeDir velocity)
    def_seqs = {}
    for clip_name, rm, lock in DEFENSE_DODGE_SPECS:
        fbx_path = os.path.join(FBX_DIR, f"{clip_name}.fbx")
        if not os.path.exists(fbx_path):
            raise RuntimeError(f"Missing FBX: {fbx_path}")
        seq = import_anim_fbx(fbx_path, clip_name, skel)
        rescaled = rescale_imported_anim_cm(seq)
        al.set_root_motion_enabled(seq, rm)
        al.set_is_root_motion_lock_forced(seq, lock)
        seq.set_editor_property("root_motion_root_lock", unreal.RootMotionRootLock.REF_POSE)
        seq.modify()
        unreal.EditorAssetLibrary.save_loaded_asset(seq)
        def_seqs[clip_name] = seq
        unreal.log(f"IMPORTED_DEF {clip_name:24s} len={seq.get_play_length():.3f}s cmScaled={rescaled} rm={rm} lock={lock}")

    charged_m = update_charged_montage(seqs["EW_MM_Sword_Charged"], skel, skm)
    update_legacy_combo_montage(seqs, skm)
    wire_combo_data(montages, charged_m)

    # Wire calibrated weapon_r sword orientation & all 8 Sekiro Defense/Dodge AnimSequences onto BP_ThirdPersonCharacter
    if unreal.EditorAssetLibrary.does_asset_exist(BP_HERO_PATH):
        bp = unreal.load_asset(BP_HERO_PATH)
        if bp:
            cdo = unreal.get_default_object(bp.generated_class())
            sword_comp = cdo.get_editor_property("sword")
            if sword_comp:
                sword_comp.set_editor_property("override_materials", [])
                sword_comp.set_editor_property("relative_location", unreal.Vector(-2.8, 6.0, -1.4))
                sword_comp.set_editor_property("relative_rotation", unreal.Rotator(90.0, 0.0, -90.0))
            combat = cdo.get_editor_property("combat")
            if combat:
                combat.set_editor_property("dodge_anim", def_seqs["EW_MM_Dodge_Fwd"])
                combat.set_editor_property("dodge_back_anim", def_seqs["EW_MM_Dodge_Back"])
                combat.set_editor_property("dodge_left_anim", def_seqs["EW_MM_Dodge_Left"])
                combat.set_editor_property("dodge_right_anim", def_seqs["EW_MM_Dodge_Right"])
                combat.set_editor_property("block_raise_anim", def_seqs["EW_MM_Block_Raise"])
                combat.set_editor_property("block_deflect_anim", def_seqs["EW_MM_Block_Deflect"])
                combat.set_editor_property("block_hit_anim", def_seqs["EW_MM_Block_Hit"])
                combat.set_editor_property("block_guard_break_anim", def_seqs["EW_MM_Block_GuardBreak"])
            unreal.BlueprintEditorLibrary.compile_blueprint(bp)
            unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
            unreal.log(f"Updated Sword CDO, Sekiro Block/Dodge anims, and compiled {BP_HERO_PATH}")


if __name__ == "__main__":
    main()
