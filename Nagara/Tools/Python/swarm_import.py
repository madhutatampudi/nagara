"""NAGARA - import the PLACEHOLDER swarm models (boss body Grave-Claw Scuttler on its own Mannequin-named skeleton, shield, looter
sack, hood, hook blade). Written, NOT yet run (2026-12-15). Source: D:/AI/Game_wt/models/Downloads/Blender/Swarm (git-ignored; built by
Tools/Blender/build_scuttler.py and build_swarm_props.py). Output: /Game/Characters/GraveClawScuttler and /Game/Combat/Props/Swarm.
The boss FBX has Armature + 3 meshes (Body, Mask, SpikedBall) -> one skeletal mesh with material slots per colour role. The Blender
materials are plain colours: Interchange creates materials from them; swap for M_NagaraCharacterArmor instances (used_with_skeletal_mesh)
if -game shows the checkerboard (GAME_NOTES 2026-11-27). Retargeting the raider clips: make an IK Rig on the new skeleton (Mannequin bone
names, A-pose) and an IK Retargeter from the raider skeleton; check the arm clearance (ARM_OUT_DEG in hero_retarget_anims.py).
Run headless: run_game.ps1 -Script swarm_import.py"""
import unreal

SRC = "D:/AI/Game_wt/models/Downloads/Blender/Swarm"
BOSS_DEST = "/Game/Characters/GraveClawScuttler"
PROP_DEST = "/Game/Combat/Props/Swarm"
STATIC = ["SM_Wpn_CartDoorShield", "SM_Looter_Sack", "SM_Looter_Hood", "SM_Wpn_LooterHookBlade"]
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(m):
    unreal.log("NAGARA: SWARM " + str(m))


def run_task(path, dest, name, options):
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = dest
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    t.options = options
    tools.import_asset_tasks([t])
    return [str(p) for p in t.imported_object_paths]


# ---- boss: skeletal mesh with its own skeleton (do not point at the Eternal Warrior's)
opts = unreal.FbxImportUI()
opts.set_editor_property("import_mesh", True)
opts.set_editor_property("import_as_skeletal", True)
opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
opts.set_editor_property("import_materials", True)
opts.set_editor_property("import_textures", False)
opts.set_editor_property("import_animations", False)
opts.set_editor_property("create_physics_asset", True)
sk = opts.get_editor_property("skeletal_mesh_import_data")
sk.set_editor_property("import_morph_targets", False)
sk.set_editor_property("update_skeleton_reference_pose", False)
paths = run_task(SRC + "/boss/SK_Boss_GraveClawScuttler.fbx", BOSS_DEST, "SK_Boss_GraveClawScuttler", opts)
log("boss imported: %s" % paths)
mesh = assets.load_asset(BOSS_DEST + "/SK_Boss_GraveClawScuttler")
if mesh is None:
    raise RuntimeError("boss mesh did not import")
bb = mesh.get_bounds()
log("boss bounds extent (cm): %s (expect about 225 cm tall: Z extent 112.5 about the centre)" % bb.box_extent)
skel = mesh.get_editor_property("skeleton")
log("slots: %s" % [str(s.get_editor_property("material_slot_name")) for s in mesh.get_editor_property("materials")])
log("check by hand in the editor: bone count 61 (Mannequin names + mask_attach, ropeend_l/r, hand_l/r_claw), sockets as bones")

# ---- static attachments: origin = grip / attach point, no collision generation (they are visual; the hit shapes belong to the owner)
for name in STATIC:
    so = unreal.FbxImportUI()
    so.set_editor_property("import_mesh", True)
    so.set_editor_property("import_as_skeletal", False)
    so.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    so.set_editor_property("import_materials", True)
    so.set_editor_property("import_textures", False)
    so.set_editor_property("import_animations", False)
    sm = so.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("auto_generate_collision", False)
    sm.set_editor_property("generate_lightmap_u_vs", False)
    log("%s: %s" % (name, run_task("%s/props/%s.fbx" % (SRC, name), PROP_DEST, name, so)))
    m = assets.load_asset("%s/%s" % (PROP_DEST, name))
    if m:
        log("%s extent (cm): %s" % (name, m.get_bounds().box_extent))
log("DONE")
