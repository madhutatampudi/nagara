"""World 1 villagers: Hunyuan3D body + UniRig weights -> a mesh on Unreal's standard mannequin skeleton, so every mannequin clip plays on it without a retarget.
blender -b --factory-startup --python-exit-code 1 -P build_villagers.py -- <results folder> <SKM_Manny_Simple.fbx> <out folder> [names]
INTERNAL ONLY until the owner has decided on Tencent's Hunyuan 2.1 licence, section 5(c): no use in the EU, the UK or South Korea."""
import bpy, sys, os, numpy as np
from mathutils import Vector, Matrix
from mathutils.kdtree import KDTree
SRC, MANNY, OUT, *ONLY = sys.argv[sys.argv.index('--') + 1:]
HEIGHT = dict(Kavi=169, Maren=159, Ysa=170, Torvan=188, Haddu=171, Nesh=174, Oru=176, Surveyor=166)   # cm, from Codex's cast sheet
def load(op, path, kind='MESH'):
    old = set(bpy.data.objects); op(filepath=path); new = [o for o in bpy.data.objects if o not in old]; bpy.context.view_layer.update(); return new, next(o for o in new if o.type == kind)
def pts(o): return np.array([tuple(o.matrix_world @ v.co) for v in o.data.vertices])
def solo(*obs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active = obs[-1]
def build(who):
    bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; out = os.path.join(OUT, who); os.makedirs(out, exist_ok=True)
    _, low = load(bpy.ops.wm.obj_import, f'{SRC}/out/textured/{who}/{who}.obj'); _, hi = load(bpy.ops.import_scene.gltf, f'{SRC}/out/shapes2/{who}-hi.glb'); rigobs, skin = load(bpy.ops.import_scene.fbx, f'{SRC}/rig_out/{who}B_auto.skin.fbx')
    arm = next(o for o in rigobs if o.type == 'ARMATURE'); V = pts(low); H, U = pts(hi), pts(skin)
    for o in (low, hi):                                            # work in plain world space
        o.data.transform(o.matrix_world); o.parent = None; o.matrix_world = Matrix(); o.data.polygons.foreach_set('use_smooth', [True] * len(o.data.polygons)); o.data.update()
    def onto(A, B):                                                # same body in another scale: match the boxes
        k = (B.max(0) - B.min(0))[2] / (A.max(0) - A.min(0))[2]; return k, (B.max(0) + B.min(0)) / 2 - k * (A.max(0) + A.min(0)) / 2
    kh, th = onto(H, V); hi.data.transform(Matrix.Translation(th) @ Matrix.Scale(kh, 4)); ku, tu = onto(U, V)
    # fine detail from the dense body into a normal map (Unreal's green channel points down)
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 4; sc.cycles.device = 'CPU'; mat = low.data.materials[0]; img = bpy.data.images.new('N', 2048, 2048, is_data=True); n = mat.node_tree.nodes.new('ShaderNodeTexImage'); n.image = img; mat.node_tree.nodes.active = n
    solo(hi, low); b = sc.render.bake; b.use_selected_to_active = True; b.cage_extrusion = .012; b.max_ray_distance = .03; b.normal_g = 'NEG_Y'; b.margin = 8; bpy.ops.object.bake(type='NORMAL')
    img.filepath_raw = f'{out}/T_{who}_N.png'; img.file_format = 'PNG'; img.save()
    # weights, copied point to point
    kd = KDTree(len(U)); [kd.insert(p * ku + tu, i) for i, p in enumerate(U)]; kd.balance(); hit = [kd.find(v) for v in V]; far = max(h[2] for h in hit)
    P = {bn.name: np.array(arm.matrix_world @ bn.head_local) * ku + tu for bn in arm.data.bones}; R = arm.data.bones
    s = HEIGHT[who] / (V[:, 2].max() - V[:, 2].min()); V = V * s; P = {k: v * s for k, v in P.items()}
    # which joint is which, by how they hang together
    hip = next(x for x in R if not x.parent); side = lambda bs, sg: next(x for x in bs if P[x.name][0] * sg > 2); mid = lambda bs: min(bs, key=lambda x: abs(P[x.name][0]))
    sp = [hip]; leg, armj, M = {}, {}, {}
    while len([c for c in sp[-1].children if abs(P[c.name][0]) > 2]) < 2 or sp[-1] is hip: sp.append(mid(sp[-1].children))
    neck = mid(sp[-1].children); head = neck.children[0]
    def down(x, names, sf):
        got = {}
        for nm in names: got[nm + sf] = x; x = max(x.children, key=lambda c: len(c.children_recursive)) if x.children else x
        return got
    main = {}
    for sg, sf in ((1, '_l'), (-1, '_r')): main |= down(side(sp[-1].children, sg), ['clavicle', 'upperarm', 'lowerarm', 'hand'], sf) | down(side(hip.children, sg), ['thigh', 'calf', 'foot', 'ball'], sf)
    # the standard skeleton
    mobs, _ = load(bpy.ops.import_scene.fbx, MANNY); rig = next(o for o in mobs if o.type == 'ARMATURE'); body = [o for o in mobs if o.type == 'MESH']; std = {x.name: np.array(x.head_local) for x in rig.data.bones}
    scale = P[neck.name][2] / 1.0; J = {k: P[x.name].copy() for k, x in main.items()}; turn = {}
    def rot(a, b): return np.array(Vector(a).rotation_difference(Vector(b)).to_matrix())
    for sf in ('_l', '_r'):                                        # limbs take the standard rest directions, keep their own lengths
        ha = main['hand' + sf]; fingers = np.mean([P[c.name] for c in ha.children], axis=0) if ha.children else P[ha.name] + P[ha.name] - P[ha.parent.name]
        for chain, end, endto in ((['upperarm', 'lowerarm', 'hand'], fingers, 'middle_01'), (['thigh', 'calf', 'foot'], None, None)):
            at = J[chain[0] + sf].copy()
            for i, nm in enumerate(chain):
                k = nm + sf; J[k] = at.copy(); own = (P[main[chain[i + 1] + sf].name] if i + 1 < len(chain) else end); to = std[(chain[i + 1] if i + 1 < len(chain) else endto or 'ball') + sf] - std[k]
                if own is None: turn[k] = np.eye(3); J['ball' + sf] = at + P[main['ball' + sf].name] - P[main[k].name]; turn['ball' + sf] = np.eye(3); continue
                d = own - P[main[k].name]; turn[k] = rot(d, to); at = at + turn[k] @ d
    bone = {}                                                       # every server joint -> (standard bone, turn, old place, new place)
    hipz = np.mean([J['thigh_l'], J['thigh_r']], axis=0); J['pelvis'] = np.array([0, P[hip.name][1], hipz[2] + 2.4]); J['neck_01'] = P[neck.name]; J['head'] = P[head.name]; J['neck_02'] = (J['neck_01'] + J['head']) / 2
    line = [J['pelvis']] + [P[x.name] for x in sp[1:]] + [J['neck_01']]; line = [line[0]] + [p for p in line[1:] if p[2] > line[0][2] + 1]
    for i in range(1, 6):
        f = (std[f'spine_0{i}'][2] - std['pelvis'][2]) / (std['neck_01'][2] - std['pelvis'][2]); z = J['pelvis'][2] + f * (J['neck_01'][2] - J['pelvis'][2]); J[f'spine_0{i}'] = np.array([0, np.interp(z, [p[2] for p in line], [p[1] for p in line]), z])
    for x in sp[1:]: bone[x.name] = min((f'spine_0{i}' for i in range(1, 6)), key=lambda k: abs(J[k][2] - P[x.name][2]))
    bone |= {hip.name: 'pelvis', neck.name: 'neck_01', head.name: 'head'} | {c.name: 'head' for c in head.children_recursive}
    for k, x in main.items():
        bone[x.name] = k
        if k.startswith(('hand', 'ball')): bone |= {c.name: k for c in x.children_recursive}
    assert not [x.name for x in R if x.name not in bone], 'joint without a home'
    names = {g.index: g.name for g in skin.vertex_groups}; new = np.zeros_like(V); W = []
    for i, h in enumerate(hit):
        w = {}
        for g in skin.data.vertices[h[1]].groups:
            if g.weight > .004 and names[g.group] in bone: w[bone[names[g.group]]] = w.get(bone[names[g.group]], 0) + g.weight
        t = sum(w.values()); W.append({k: a / t for k, a in w.items()})
        for k, a in W[-1].items(): new[i] += a * (turn[k] @ (V[i] - P[main[k].name]) + J[k] if k in turn else V[i])
    lift = -new[:, 2].min(); new[:, 2] += lift; J = {k: v + [0, 0, lift] for k, v in J.items()}
    for k, q in std.items():                                       # helpers ride on their segment, fingers on the hand
        if '_twist_' in k:
            a = k.split('_')[0] + k[-2:]; c = {'upperarm': 'lowerarm', 'lowerarm': 'hand', 'thigh': 'calf', 'calf': 'foot'}[k.split('_')[0]] + k[-2:]; f = np.dot(q - std[a], std[c] - std[a]) / np.dot(std[c] - std[a], std[c] - std[a]); J[k] = J[a] + f * (J[c] - J[a])
        elif k.startswith(('index', 'middle', 'ring', 'pinky', 'thumb')): J[k] = J['hand' + k[-2:]] + (q - std['hand' + k[-2:]]) * HEIGHT[who] / 181
        elif k.startswith('ik_foot_') and k != 'ik_foot_root': J[k] = J['foot' + k[-2:]]
        elif k in ('ik_hand_gun', 'ik_hand_r'): J[k] = J['hand_r']
        elif k == 'ik_hand_l': J[k] = J['hand_l']
    for o in body: bpy.data.objects.remove(o)
    top = rig.parent; rig.parent = None; rig.matrix_world = Matrix(); [bpy.data.objects.remove(o) for o in (top, hi, skin, arm) if o]
    solo(rig); bpy.ops.object.mode_set(mode='EDIT')
    for e in rig.data.edit_bones: e.use_connect = False
    for e in rig.data.edit_bones:
        if e.name in J: d = Vector(J[e.name]) - e.head; m = e.matrix.copy(); m.translation = J[e.name]; e.matrix = m
    bpy.ops.object.mode_set(mode='OBJECT')
    low.data.vertices.foreach_set('co', new.ravel()); low.data.update(); low.name = low.data.name = f'SKM_{who}'; mat.name = f'M_{who}'; groups = {k: low.vertex_groups.new(name=k) for k in std}
    for i, w in enumerate(W): [groups[k].add([i], a, 'REPLACE') for k, a in w.items()]
    md = low.modifiers.new('rig', 'ARMATURE'); md.object = rig; low.parent = rig; rig.name = 'root'; sc.unit_settings.scale_length = .01; solo(low, rig)
    bpy.ops.export_scene.fbx(filepath=f'{out}/SKM_{who}.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=False)
    bpy.ops.wm.save_as_mainfile(filepath=f'{out}/{who}.blend', compress=True)
    turned = {k: round(float(np.degrees(np.arccos(np.clip((np.trace(t) - 1) / 2, -1, 1))))) for k, t in turn.items() if k.endswith('_l')}
    print('VILLAGER', who, 'tris', len(low.data.polygons), 'match', round(far * 100, 2), 'cm, height', round(float(new[:, 2].max()), 1), 'hip', round(float(J['pelvis'][2])), 'most influences', max(map(len, W)), 'turned', turned, flush=True)
for w in ONLY or HEIGHT: build(w)
