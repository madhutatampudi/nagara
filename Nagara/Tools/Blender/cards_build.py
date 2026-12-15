"""NAGARA - crossed-card plants for world 1 (round 10, step 3). Builds a few intersecting bent quads per plant, UV'd into the
existing Fab atlases (lady_fern, wild_grass), and exports one FBX each. Meters, Z up; UE imports them as cm.
Run: D:\AI\Blender\blender.exe -b --python cards_build.py -- <out_dir>
"""
import math
import sys

import bpy

OUT = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else "."
GRASS_ONLY = "--grass-only" in sys.argv
T = 1024.0

# frond / panel rects in the atlas, pixels (x, y, w, h), y down. Found by connected-component boxes of the alpha channel.
FERN = {
    "F1": (9, 7, 264, 532), "F2": (263, 9, 149, 428), "F3": (413, 19, 196, 374), "F4": (560, 205, 160, 415), "F5": (705, 87, 198, 486),
    "F6": (831, 378, 181, 382), "F7": (337, 294, 175, 372), "F8": (145, 396, 200, 386), "F9": (273, 610, 191, 406), "F10": (455, 493, 173, 408),
}
GRASS = {"P1": (784, 205, 126, 406), "P2": (906, 492, 104, 296), "P3": (784, 623, 133, 383), "P4": (905, 35, 105, 299)}
ROOT_ON_RIGHT = {"P2", "P3"}


def card(bm_verts, bm_faces, uvs, rect, length, width, yaw_deg, tilt_deg, bend_deg,
         segs=3, lift=0.0, sideways_grass=None):
    x, y, w, h = rect
    u0, u1 = x / T, (x + w) / T
    vb, vt = 1.0 - (y + h) / T, 1.0 - y / T
    yaw = math.radians(yaw_deg)
    cy, sy = math.cos(yaw), math.sin(yaw)
    r = z = 0.0
    z = lift
    base = len(bm_verts)
    for j in range(segs + 1):
        if j > 0:
            ang = math.radians(tilt_deg + bend_deg * ((j - 0.5) / segs))
            r += math.sin(ang) * length / segs
            z += math.cos(ang) * length / segs
        for s in (-0.5, 0.5):
            # radial direction (cy, sy), tangent (-sy, cy)
            bm_verts.append((r * cy - s * width * sy, r * sy + s * width * cy, z))
        if sideways_grass is not None:
            # The atlas packs these tufts sideways. Map each root edge to the bottom of the mesh.
            root, tip = (u1, u0) if sideways_grass else (u0, u1)
            u = root + (tip - root) * (j / segs)
            uvs.extend([(u, vt), (u, vb)] if sideways_grass else [(u, vb), (u, vt)])
        else:
            v = vb + (vt - vb) * (j / segs)
            uvs.extend([(u0, v), (u1, v)])
    for j in range(segs):
        a = base + j * 2
        bm_faces.append((a, a + 1, a + 3, a + 2))


def build(name, cards):
    verts, faces, uvs = [], [], []
    for c in cards:
        card(verts, faces, uvs, **c)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    uv = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        for li in poly.loop_indices:
            uv.data[li].uv = uvs[mesh.loops[li].vertex_index]
    # soft foliage shading: every normal points up so the card lights like a plant, not like a sheet
    mesh.normals_split_custom_set_from_vertices([(0.0, 0.0, 1.0)] * len(mesh.vertices))
    mat = bpy.data.materials.new("M_Card")
    mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=f"{OUT}/{name}.fbx", use_selection=True, add_leaf_bones=False, object_types={"MESH"}, axis_forward="-Y", axis_up="Z")
    print("CARDS", name, "tris", len(faces) * 2, "verts", len(verts), "bbox z", max(v[2] for v in verts))


def fern(name, keys, seed):
    import random
    rng = random.Random(seed)
    cards = []
    n = len(keys)
    for i, k in enumerate(keys):
        rect = FERN[k]
        L = 0.50 * rng.uniform(0.85, 1.1)
        cards.append(dict(rect=rect, length=L, width=L * rect[2] / rect[3], yaw_deg=i * 360.0 / n + rng.uniform(-18, 18),
                          tilt_deg=rng.uniform(28, 55), bend_deg=rng.uniform(25, 45), segs=4, lift=0.0))
    # one more small upright frond in the heart
    k = keys[0]
    cards.append(dict(rect=FERN[k], length=0.28, width=0.28 * FERN[k][2] / FERN[k][3], yaw_deg=rng.uniform(0, 360), tilt_deg=12, bend_deg=20, segs=3))
    build(name, cards)


def grass(name, keys, seed):
    import random
    rng = random.Random(seed)
    cards = []
    n = 4
    for i in range(n):
        key = keys[i % len(keys)]
        rect = GRASS[key]
        h = 0.40 * rng.uniform(0.8, 1.15)
        cards.append(dict(rect=rect, length=h, width=h * rng.uniform(1.0, 1.2),
                          yaw_deg=i * 90.0 + rng.uniform(-14, 14), tilt_deg=rng.uniform(9, 24),
                          bend_deg=rng.uniform(16, 32), segs=3, sideways_grass=key in ROOT_ON_RIGHT))
    build(name, cards)


bpy.ops.wm.read_factory_settings(use_empty=True)
if not GRASS_ONLY:
    fern("SM_Card_LadyFern_A", ["F1", "F5", "F9", "F8"], 1)
    fern("SM_Card_LadyFern_B", ["F2", "F6", "F10", "F7"], 2)
    fern("SM_Card_LadyFern_C", ["F3", "F4", "F9", "F6"], 3)
grass("SM_Card_WildGrass_A", ["P1", "P3", "P2"], 4)
grass("SM_Card_WildGrass_B", ["P3", "P4", "P1"], 5)
