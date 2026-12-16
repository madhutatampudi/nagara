"""World 1 cosmetic art. Background Blender only. No changes to the original EW asset."""
import bpy
import bmesh
import json
import math
import hashlib
from math import sin, cos, pi, tau
from mathutils import Vector
from pathlib import Path

assert bpy.app.background
ROOT = Path(__file__).resolve().parents[2]
DST = ROOT / 'Saved/Review/World1Cosmetics'
DST.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1
styles = ('Lotus', 'Moon', 'Sun')
palette = {
    'Primary': ((.048, .098, .14), .64, .33, .00),
    'Trim': ((.89, .48, .108), .83, .28, .00),
    'Gem': ((.026, .83, .57), .18, .23, 1.6)
}
materials = []
for key, (rgb, metal, rough, glow) in palette.items():
    mat = bpy.data.materials.new('M_W1_'+key)
    mat.diffuse_color = (*rgb, 1)
    mat.use_nodes = True
    shader = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    for pin, value in [('Base Color', (*rgb, 1)), ('Metallic', metal), ('Roughness', rough),
                       ('Emission Color', (*rgb, 1)), ('Emission Strength', glow)]:
        shader.inputs[pin].default_value = value
    materials.append(mat)

# Coordinates are the EW character art's local frame. Z is vertical.
def append_rings(rows, slots, loop=False):
    start = len(verts)
    count, n = len(rows), len(rows[0])
    verts.extend((x*.01, y*.01, z*.01) for row in rows for x, y, z in row)
    for i in range(count if loop else count-1):
        a = start+i*n
        b = start+(i+1)%count*n
        for j in range(n):
            k = (j+1)%n
            faces.append(((a+j, a+k, b+k, b+j), slots[j%len(slots)]))
    if not loop:
        faces.append((tuple(reversed(range(start, start+n))), slots[0]))
        end = start+(count-1)*n
        faces.append((tuple(range(end, end+n)), slots[0]))

def jewel(x, z, rx, rz, depth, slot=2, y=0, n=6, phase=0):
    rows = []
    for h, s in [(-1, .06), (-.13, 1), (.15, 1), (1, .06)]:
        rows.append([(x+rx*s*cos(j*tau/n+phase), y+depth*s*sin(j*tau/n+phase), z+h*rz) for j in range(n)])
    append_rings(rows, (slot,))

def band(z, r, thick, slot=1, n=10):
    rows = []
    for h, f in [(-.5,.89), (-.24,1), (.24,1), (.5,.89)]:
        rows.append([(r*f*cos(j*tau/n),r*f*sin(j*tau/n),z+thick*h) for j in range(n)])
    append_rings(rows, (slot,))

def petal(path, depth, slots=(0,1,1,0,0,1,1,0), y=0):
    rows = []
    peak = max(w for x,z,w in path)
    for i,(x,z,w) in enumerate(path):
        a,b = path[max(0,i-1)], path[min(i+1,len(path)-1)]
        u = Vector((b[1]-a[1],a[0]-b[0])).normalized()
        dy = depth * min(1, .22+1.1*w/peak)
        rows.append([(x+u.x*w*s,y+dy*t,z+u.y*w*s) for s,t in
                     [(0,-1),(.76,-.62),(1,0),(.76,.62),(0,1),(-.76,.62),(-1,0),(-.76,-.62)]])
    append_rings(rows, slots)

def halo(x,z,rx,rz,t,slot=1,n=16,y=0):
    rows = []
    for j in range(n):
        a = j*tau/n
        rows.append([(x+(rx+t*s)*cos(a), y+t*h, z+(rz+t*s)*sin(a)) for s,h in [(1,0),(0,1),(-1,0),(0,-1)]])
    append_rings(rows, (slot,), True)

def reflect(path, d):
    return [(d*x,z,w) for x,z,w in path]

def blade(style):
    if style=='Lotus':
        petal([(0,10,2.4),(0,19,4.5),(0,35,4.1),(0,67,3.3),(0,96,3.8),(0,118,3.1),(0,140,.08)],1.16)
        for d in (-1,1):
            petal(reflect([(2.5,15,.2),(5,24,1.15),(5.7,34,.74),(4.3,44,.08)],d),.64,(1,2,2,1))
            petal(reflect([(0,20,.22),(1.9,27,.40),(2.1,33,.27),(0,42,.08)],d),.35,(1,),d*.97)
        for y in (-1.09,1.09):
            jewel(0,30,1.21,5.2,.55,2,y)
            petal([(0,40,.08),(0,56,.40),(0,108,.28),(0,123,.05)],.28,(2,),y)
            for z in (48,87,109):
                jewel(0,z,.85,2.12,.36,1,y)
                jewel(0,z,.41,1.24,.50,2,y)
    elif style=='Moon':
        for d in (-1,1):
            path=[(1.1,10,1.4),(3.2,22,2),(5.3,37,1.18),(3.1,57,1.19),(1.1,70,1.4),
                  (1.8,94,1.5),(3.1,108,1.2),(1.9,124,.75),(.04,140,.065)]
            petal(reflect(path,d),.88,(0,1,1,0,0,2,2,0))
        halo(0,36,3.65,7.7,.36)
        jewel(0,36,1.83,5.1,1.36)
        for z, w in [(23,1.1),(49,1.3),(55,.88),(60,.57),(86,.46),(94,.65),(103,1),(112,.66),(119,.44)]:
            jewel(0,z,w,1.97,.92)
    else:
        petal([(0,10,2.2),(0,20,4),(0,37,3),(0,74,3.6),(0,107,2.6),(0,123,.25)],1.1)
        for d in (-1,1):
            for h, sx in [(0,1),(24,.79),(48,.64)]:
                petal(reflect([(2.1,17+h,.19),(4.4,24+h,1.6*sx),(6.8*sx,32+h,1.05*sx),(5.1*sx,44+h,.1)],d),.75,(1,0,0,1))
                jewel(d*6.8*sx,35+h,.65,2.11,.79)
        for y in (-1.06,1.06):
            petal([(0,14,.25),(0,28,.91),(0,73,.47),(0,110,.11)],.27,(2,),y)
            for z in (22,46,70):
                jewel(0,z,1.88,3.09,.61,1,y)
                jewel(0,z,.92,1.95,.73,2,y)
        jewel(0,119,2.42,7.4,1.23,1)
        jewel(0,134,1.47,6,.91)

def guard(style):
    # Outer floating accents keep the silhouettes within the source's preview box.
    for d in (-1,1):
        if style=='Lotus':
            petal(reflect([(0,9,1.32),(5.2,9,1.92),(9.7,11.5,1.05),(12.89,16,.095)],d),1.5)
            petal(reflect([(1,9,.22),(5.6,12,1.16),(7.5,17,.075)],d),.96,(1,2,2,1))
            jewel(d*10.5,8,.96,1.61,1.02,2)
        elif style=='Moon':
            petal(reflect([(0,10,1.68),(5,11,1.28),(9,10,.95),(11,7,.62),(10,4,.08)],d),1.4)
            jewel(d*12.16,11.6,.9,1.32,.81)
            halo(d*7.5,9.2,2.75,3.13,.48)
            jewel(d*7.5,8.25,.94,1.7,1.22)
        else:
            petal(reflect([(0,9,1.44),(4,9,2.61),(7,10,1.31),(13.03,10,.08)],d),1.3)
            for h in (-1,1):
                petal(reflect([(4,10,.16),(7,10+h*1.71,1.1),(10.7,10+4.81*h,.14)],d),1.02,(1,2,2,1))
    band(9.7,2.88,4.1,0)
    band(7.96,2.43,.69)
    for d in (-1,1):
        halo(0,10.2,2.5,2.75,.42,1,12,d*2.31)
        jewel(0,10.2,1.85,2.2,1.04,2,d*1.96)

def hilt(style):
    band(.29,1.51,16.28,0)
    for z in (-6.72,6.66):
        band(z,1.83,1.22)
        band(z*.84,1.68,.46,2)
    if style=='Lotus':
        for z in (-4,-2,0,2,4):
            band(z,1.57,.44,1,8)
        jewel(0,-8.28,2.85,2.72,2.84,1,n=8)
        for y in (-2.18,2.18):
            jewel(0,-8.39,1.34,1.96,.82,2,y)
    elif style=='Moon':
        halo(0,-8.3,2.59,2.27,.43)
        jewel(0,-8.51,1.45,1.95,1.6)
        for side in (-1,1):
            petal([(0,-5,.12),(0,0,.49),(0,5,.12)],.28,(1,),side*1.39)
            jewel(0,0,.33,2,.41,2,side*1.39)
    else:
        for z in (-4,0,4):
            band(z,1.59,.73)
        band(-7.35,2.44,1.14)
        for d in (-1,1):
            petal(reflect([(0,-7,.22),(1.42,-8,.62),(2.74,-10,.1)],d),.86,(1,))
        jewel(0,-9,1.34,2,1.64)

def object_for(name):
    # Put all slots in deterministic FBX section order, including on Interchange import.
    faces.sort(key=lambda f:f[1])
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],[f for f,s in faces])
    for m in materials:
        mesh.materials.append(m)
    for poly,(_,slot) in zip(mesh.polygons,faces):
        poly.material_index=slot
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    assert not mesh.validate(verbose=True) and all(poly.area>1e-10 for poly in mesh.polygons)
    ob=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    mesh.uv_layers.new(name='UV0')
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(58),island_margin=.003,scale_to_bounds=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    uv=mesh.uv_layers.active
    for p in mesh.polygons:
        a,b,c=[uv.data[j].uv.copy() for j in p.loop_indices]
        assert abs((b-a).cross(c-a))>1e-12,(name,p.index)
    return ob

def bounds(ob):
    xyz=[tuple(ob.matrix_world @ v.co) for v in ob.data.vertices]
    return [[round(f(row)*100,4) for row in zip(*xyz)] for f in (min,max)]

manifest={'slots':[m.name for m in materials], 'styles':styles, 'palette':palette,'parts':{}}
parts=[]
for i,style in enumerate(styles):
    for kind,fn in [('Blade',blade),('Guard',guard),('Hilt',hilt)]:
        verts,faces=[],[]
        fn(style)
        if kind=='Blade':
            verts=[(x,y,min(z,1.4)) for x,y,z in verts]
        name='SM_W1_'+kind+'_'+style
        ob=object_for(name)
        path=DST/(name+'.fbx')
        bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},
            global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
            axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',use_tspace=True, bake_anim=False)
        # Test each generated FBX independently and preserve the authored scene.
        bpy.ops.import_scene.fbx(filepath=str(path), use_anim=False)
        copy,=[k for k in bpy.context.selected_objects if k.type=='MESH']
        bb=bounds(ob)
        assert all(abs(x-y)<.001 for a,b in zip(bb,bounds(copy)) for x,y in zip(a,b)),name
        assert all(abs(v)<.00001 for v in copy.matrix_world.translation)
        assert [m.name.split('.')[0] for m in copy.data.materials]==manifest['slots']
        assert len(copy.data.uv_layers) and len(copy.data.polygons)==len(ob.data.polygons)
        bpy.data.objects.remove(copy,do_unlink=True)
        manifest['parts'][name]=dict(bounds=bb,triangles=len(ob.data.polygons),sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        print(name, bb,len(ob.data.polygons),flush=True)
        parts.append((i,ob))
for style in styles:
    assert manifest['parts']['SM_W1_Blade_'+style]['bounds'][1][2]==140
    assert manifest['parts']['SM_W1_Hilt_'+style]['bounds'][0][2]==-11
for part in manifest['parts'].values():
    for xyz in part['bounds']:
        assert abs(xyz[0])<=13.06 and abs(xyz[1])<=3.001
(DST/'manifest.json').write_text(json.dumps(manifest,indent=2))

# Non-exported gallery layout. The FBX assets above all share the original origin.
for i,ob in parts:
    ob.location.x=(i-1)*.415
    ob.rotation_euler.z=math.radians(10)
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.014,.019,.032)
def point(o):
    o.rotation_euler=(Vector((0,0,.65))-o.location).to_track_quat('-Z','Y').to_euler()
for loc,color,size,power in [((-1,-1.7,2.4),(1,.83,.6),1.4,115),((1,-.6,.06),(.77,.9,1),1,36),
                             ((0,1.2,1.1),(.18,1,.9),1,70)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    o=bpy.context.object
    o.data.energy=power
    o.data.size=size
    o.data.color=color
    point(o)
bpy.ops.object.camera_add(location=(0,-3,.65))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=1.66
scene.camera=cam
point(cam)
scene.render.resolution_x=1140
scene.render.resolution_y=1440
scene.render.resolution_percentage=100
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=5
scene.render.filepath=str(DST/'Trio.png')
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(DST/'World1Cosmetics.blend'),compress=True)
bpy.ops.render.render(write_still=True)
