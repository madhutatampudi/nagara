"""NAGARA world 1 places: build /Game/Maps/Test/Lvl_POIPreview, a look-dev map for the POI models in Unreal light.

Each model stands on the land it was designed for (the same ground profile its Blender render used), under a low warm sun,
a sky, and teal fog, with the game's sun/sky strengths (fab_update_maps.py). A 1.8 m hero stands at each door and at the
temple's stair foot. Cameras named POICam_<model>_<view> repeat the Blender render views; poi_shot_editor.py shoots them.

Run headless after poi_import.py (PowerShell):  Tools/run_game.ps1 -Script poi_preview_map.py
Model space -> Unreal: (x, y, z) m in Blender -> (100x, -100y, 100z) cm (the FBX import mirrors Y).
"""
import math
import unreal

MAP = "/Game/Maps/Test/Lvl_POIPreview"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
lvl = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
CUBE = "/Engine/BasicShapes/Cube"
GROUND_MAT = "/Game/World/Materials/MI_Forest_Moss"
HERO = "/Game/Characters/EternalWarrior/EW_Hero_Body"

# Blender build constants (Tools/Blender/build_poi_temple.py, build_poi_proof.py), metres, Blender axes
MODELS = {
    "SM_POI_GrandTemple": dict(
        at=(0.0, 0.0, 0.0),
        # (x, z) ground profile across Y: the rebuilt temple's poi_preview_ground (2026-12-01: stair toe -36 m at -12, terrace
        # -14..68 m at -5.05, back steps to 73 m), 5 cm into the model
        profile=[(-90.0, -12.1), (-37.0, -12.1), (-14.0, -5.1), (73.0, -5.1), (95.0, -7.0), (130.0, -11.0)],
        width=(-150.0, 200.0),     # the cameras stand on the -Y side; the proof piece stands on it at +150 m
        figures=[(24.0, 0.0, 0.0), (-37.0, -2.0, -12.0)],   # hall centre; stair foot
        # (eye xyz, target xyz, lens mm) from the model's poi_door_cam and poi_extra_cams (build_poi_temple.py)
        cams={"door": ((-9.0, -3.0, -1.3), (8.0, 0.0, 3.6), 26),
              "approach": ((-48.0, -9.0, -10.3), (10.0, 0.0, 10.0), 24),
              "hall": ((10.4, -12.9, 3.0), (33.0, 8.0, 3.5), 24),
              "back": ((86.0, 34.0, 4.0), (41.0, 12.75, 1.0), 24),
              "sanctum": ((44.5, 4.5, 2.0), (51.0, -0.6, 1.4), 24),
              "silhouette": ((-40.0, -110.0, 4.0), (20.0, 0.0, 16.0), 24)},
        # preview fill in the hall and sanctum (no fire in the city; the Task 6 mood): x, y, z, candela
        lights=[(24.0, 0.0, 8.0, 60.0), (32.0, 8.0, 6.0, 25.0), (51.0, 0.0, 6.0, 15.0)]),
    "SM_POI_Proof": dict(
        at=(0.0, 150.0, -2.5),     # on the temple's terrace band (ground -5 m): its stair foot (-2.5 m) lands there
        profile=None,              # stands on the temple's ground
        figures=[(-1.4, 1.2, 0.0)],
        cams={},
        lights=[]),
    # Raiders' Keep (2026-11-30): 200 m in front of the temple on its own level ground; cameras from build_poi_keep.py meta
    "SM_POI_RaidersKeep": dict(
        at=(-200.0, 0.0, -12.1),   # on the temple valley floor (-12.1 m) so the two grounds meet
        profile=[(-70.0, -0.03), (110.5, -0.03)],   # runs on to meet the temple ground at x = -90 m
        width=(-60.0, 60.0),
        figures=[(-1.5, 0.9, 0.0), (5.5, -0.6, 0.0)],      # at the gate and inside the passage
        cams={"door": ((-9.0, -3.2, 1.7), (10.2, 0.0, 2.6), 26),
              "passage": ((-1.5, 0.8, 1.7), (9.6, 0.0, 2.6), 24),
              "bastion": ((-14.0, 16.0, 2.0), (3.6, 8.4, 9.0), 24),
              "silhouette": ((-60.0, -22.0, 3.0), (3.6, 0.0, 7.0), 24),
              "raiders": ((-12.0, -6.5, 2.2), (-2.0, 1.0, 1.2), 24)},     # the raiders' marks at the gate
        lights=[]),
    # the raiders' marks at the keep's gate (keep-local x, y + the keep's placement)
    "SM_POI_Raider_Barricade": dict(at=(-200.0 - 2.4, 1.0, -12.1), profile=None, figures=[], cams={}, lights=[]),
    "SM_POI_Raider_Banner": dict(at=(-200.0 - 1.0, -3.7, -12.1), profile=None, figures=[], cams={}, lights=[]),
    "SM_POI_Raider_Brazier": dict(at=(-200.0 - 4.2, -2.4, -12.1), profile=None, figures=[], cams={}, lights=[]),
    "SM_POI_Raider_Rack": dict(at=(-200.0 - 3.6, 5.2, -12.1), profile=None, figures=[], cams={}, lights=[]),
}
VIEWS = {"front": (-1.0, -0.22, 0.30), "three_quarter": (-0.75, -0.85, 0.55), "top": (-0.35, -0.25, 1.0)}


def log(msg):
    unreal.log("NAGARA: " + str(msg))


def ue(p, origin=(0.0, 0.0, 0.0)):
    """Blender metres -> Unreal cm, Y mirrored, plus the model's placement (origin: Blender x, y, z metres)."""
    return unreal.Vector((p[0] + origin[0]) * 100.0, -(p[1] + origin[1]) * 100.0, (p[2] + origin[2]) * 100.0)


def spawn(cls, loc, rot=None, label=None):
    a = eas.spawn_actor_from_class(cls, loc, rot or unreal.Rotator(0, 0, 0))
    if label:
        a.set_actor_label(label)
    return a


def hfov(lens):
    return math.degrees(2.0 * math.atan(18.0 / lens))


def camera(label, eye, target, lens):
    rot = unreal.MathLibrary.find_look_at_rotation(eye, target)
    cam = spawn(unreal.CameraActor, eye, rot, label)
    cc = cam.camera_component
    cc.set_editor_property("field_of_view", hfov(lens))
    cc.set_editor_property("constrain_aspect_ratio", False)
    return cam


def ground(name, spec):
    """The profile as tilted slabs, 10 m thick, whose top faces follow the line."""
    cube = assets.load_asset(CUBE)
    mat = assets.load_asset(GROUND_MAT)
    y0, y1 = spec["width"]
    at = spec["at"]
    pts = spec["profile"]
    for i in range(len(pts) - 1):
        (x0, z0), (x1, z1) = pts[i], pts[i + 1]
        length = math.hypot(x1 - x0, z1 - z0)
        a = math.atan2(z1 - z0, x1 - x0)
        thick = 10.0
        cx = (x0 + x1) / 2 + math.sin(a) * thick / 2
        cz = (z0 + z1) / 2 - math.cos(a) * thick / 2
        slab = spawn(unreal.StaticMeshActor, ue((cx, (y0 + y1) / 2, cz), at),
                     unreal.Rotator(roll=0.0, pitch=math.degrees(a), yaw=0.0), f"Ground_{name}_{i}")
        smc = slab.static_mesh_component
        smc.set_static_mesh(cube)
        smc.set_material(0, mat)
        slab.set_actor_scale3d(unreal.Vector(length + 1.0, y1 - y0, thick))   # the cube is 1 m


if assets.does_asset_exist(MAP):
    # re-runs rebuild the same map: open it and clear it (deleting a map asset is refused in the commandlet)
    if not lvl.load_level(MAP):
        raise RuntimeError("could not open " + MAP)
    for old in eas.get_all_level_actors():
        if not isinstance(old, unreal.WorldSettings):
            eas.destroy_actor(old)
elif not lvl.new_level(MAP):
    raise RuntimeError("could not create " + MAP)

# light: low warm sun from the front-left (as the Blender renders), game-strength sky, teal fog (not emerald)
sun = spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(roll=0.0, pitch=-28.0, yaw=-30.0), "Sun")
lc = sun.light_component
lc.set_mobility(unreal.ComponentMobility.MOVABLE)
lc.set_editor_property("intensity", 8.8)
lc.set_editor_property("light_color", unreal.Color(r=255, g=226, b=186, a=255))
lc.set_editor_property("atmosphere_sun_light", True)
spawn(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), label="Sky")
sky = spawn(unreal.SkyLight, unreal.Vector(0, 0, 2000), label="SkyLight")
slc = sky.light_component
slc.set_mobility(unreal.ComponentMobility.MOVABLE)
slc.set_editor_property("real_time_capture", True)
slc.set_editor_property("intensity", 1.6)
fog = spawn(unreal.ExponentialHeightFog, unreal.Vector(0, 0, -1500), label="TealFog")
fc = fog.get_editor_property("component")
fc.set_editor_property("fog_density", 0.012)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.16, 0.33, 0.32, 1.0))
fc.set_editor_property("enable_volumetric_fog", True)
ppv = spawn(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), label="Look")
ppv.set_editor_property("unbound", True)
st = ppv.settings
st.set_editor_property("override_auto_exposure_bias", True)
st.set_editor_property("auto_exposure_bias", -0.1)
st.set_editor_property("override_vignette_intensity", True)
st.set_editor_property("vignette_intensity", 0.28)
ppv.settings = st

hero = assets.load_asset(HERO)
for name, spec in MODELS.items():
    sm = assets.load_asset(f"/Game/World/POI/{name}/{name}")
    if not sm:
        log(f"POI_PREVIEW FAIL {name} not imported (run poi_import.py)")
        continue
    at = spec["at"]
    origin = ue((0.0, 0.0, 0.0), at)
    actor = spawn(unreal.StaticMeshActor, origin, label=name)
    actor.static_mesh_component.set_static_mesh(sm)
    if spec["profile"]:
        ground(name, spec)
    for i, f in enumerate(spec["figures"]):
        fig = spawn(unreal.SkeletalMeshActor, ue(f, at), unreal.Rotator(roll=0.0, pitch=0.0, yaw=180.0), f"Figure_{name}_{i}")
        fig.skeletal_mesh_component.set_skeletal_mesh_asset(hero)
    for i, (x, y, z, cd) in enumerate(spec["lights"]):
        pl = spawn(unreal.PointLight, ue((x, y, z), at), label=f"Torch_{name}_{i}")
        plc = pl.light_component
        plc.set_mobility(unreal.ComponentMobility.MOVABLE)
        plc.set_editor_property("intensity", cd)
        plc.set_editor_property("light_color", unreal.Color(r=255, g=199, b=128, a=255))
        plc.set_editor_property("attenuation_radius", 1800.0)
    # framing views from the mesh bounds, as poi_render.py does (lens 32 mm, 16:9)
    box = sm.get_bounding_box()
    centre = (box.min + box.max) * 0.5 + origin
    radius = (box.max - box.min).length() * 0.5
    vfov = 2.0 * math.atan((36.0 * 9.0 / 16.0) / 2.0 / 32.0)
    dist = radius / math.sin(vfov / 2.0)
    for label, d in VIEWS.items():
        v = unreal.Vector(d[0], -d[1], d[2])
        v = v * (1.0 / v.length())
        camera(f"POICam_{name}_{label}", centre + v * dist, centre, 32)
    for label, (eye, target, lens) in spec["cams"].items():
        camera(f"POICam_{name}_{label}", ue(eye, at), ue(target, at), lens)
    log(f"POI_PREVIEW {name} placed at {origin} radius {radius:.0f} cm, cameras {len(VIEWS) + len(spec['cams'])}")

# hill city kit lineup (plan 2026-12-01 task 5; PLACEHOLDER names): every SM_City_* on flat ground past the temple's back,
# one row per family, a 1.8 m figure at each row's start and a camera per row (POICam_CityKit_<row>)
KIT_ROWS = [("houses", "SM_City_House_"), ("walls", "SM_City_Wall_"), ("gates", "SM_City_Gate_"),
            ("market", ("SM_City_Stall_", "SM_City_Awning_", "SM_City_Cart_", "SM_City_Scale_", "SM_City_PotSet_",
                        "SM_City_Chains_", "SM_City_Fountain_")),
            ("street", ("SM_City_Street", "SM_City_TerraceWall_", "SM_City_Paving_")), ("shrines", ("SM_City_Shrine_", "SM_City_Niche_"))]
KIT_AT = (250.0, -60.0, 0.0)          # Blender metres: the lineup's first piece
kit = sorted(p.split(".")[0] for p in assets.list_assets("/Game/World/City", recursive=True, include_folder=False)
             if p.split("/")[-1].split(".")[0].startswith("SM_City_"))
ground("CityKit", dict(at=(0.0, 0.0, 0.0), width=(KIT_AT[1] - 20.0, KIT_AT[1] + 160.0),
                       profile=[(KIT_AT[0] - 20.0, -0.03), (KIT_AT[0] + 260.0, -0.03)]))
row_y, placed = KIT_AT[1], 0
for row, prefix in KIT_ROWS:
    names = [k for k in kit if k.split("/")[-1].startswith(prefix)]
    if not names:
        continue
    x, depth = KIT_AT[0], 0.0
    for path in names:
        sm = assets.load_asset(path)
        box = sm.get_bounding_box()
        sx, sy = (box.max.x - box.min.x) / 100.0, (box.max.y - box.min.y) / 100.0
        a = spawn(unreal.StaticMeshActor, ue((x - box.min.x / 100.0, row_y, 0.0)), label=path.split("/")[-1])
        a.static_mesh_component.set_static_mesh(sm)
        if path.endswith("SM_City_Cart_Whole"):     # a close look at Rust (the cart's iron bands and tyres)
            c = ((box.min + box.max) * 0.5) / 100.0
            cx = x - box.min.x / 100.0 + c.x
            camera("POICam_CityKit_rust", ue((cx - 3.5, row_y - 4.0, 1.8)), ue((cx, row_y, 0.7)), 35)
        x += sx + 3.0
        depth = max(depth, sy)
        placed += 1
    fig = spawn(unreal.SkeletalMeshActor, ue((KIT_AT[0] - 2.0, row_y - 2.0, 0.0)), unreal.Rotator(roll=0.0, pitch=0.0, yaw=180.0),
                f"Figure_CityKit_{row}")
    fig.skeletal_mesh_component.set_skeletal_mesh_asset(hero)
    mid, span = (KIT_AT[0] + x) / 2.0, x - KIT_AT[0]
    camera(f"POICam_CityKit_{row}", ue((mid - span * 0.15, row_y - depth / 2.0 - span * 0.55, 6.0 + span * 0.12)),
           ue((mid, row_y, 3.0)), 24)
    row_y += depth + 12.0
log(f"POI_PREVIEW city kit lineup: {placed} pieces of {len(kit)}")

spawn(unreal.PlayerStart, unreal.Vector(-6000, 0, -1100), label="PlayerStart")
lvl.save_current_level()
log("POI_PREVIEW DONE " + MAP)
