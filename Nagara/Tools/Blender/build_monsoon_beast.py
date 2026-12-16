"""Original Monsoon spirit for World 1. Use background Blender. Geometry in Unreal local frames.
UV0 follows each surface. U wraps once around each tube, V flows along the form.
The source texture is handled by the separate Unreal material, never imported into this scene.
"""
import bpy, bmesh, hashlib, math, json
from pathlib import Path
from math import pi, sin, cos, tau
from mathutils import Vector

assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
out = Path(__file__).resolve().parents[2] / 'Saved/Review/World1Torrent'
out.mkdir(exist_ok=True, parents=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.
mats=[]
for name,col,metal,rough,emission in [('Water',(.016,.196,.278),.41,.22,.13),('Ivory',(.66,1,.85),.21,.24,.67)]:
    m=bpy.data.materials.new('M_W1_'+name)
    m.diffuse_color=(*col,1)
    m.use_nodes=True
    bs=next(k for k in m.node_tree.nodes if k.type=='BSDF_PRINCIPLED')
    for pin,val in [('Base Color',(*col,1)),('Metallic',metal),('Roughness',rough),
                    ('Emission Color',(*col,1)),('Emission Strength',emission)]:
        bs.inputs[pin].default_value=val
    mats.append(m)

def local(p):
    return Vector((p[0]*.01,-p[1]*.01,p[2]*.01))

def rings(rows,slot=0,vrange=(0,1)):
    count,n=len(rows),len(rows[0])
    # Arc length through section centres keeps the flow from stretching at uneven row spacing.
    centers=[sum(map(Vector,row),Vector())/n for row in rows]
    vs=[0]
    for a,b in zip(centers,centers[1:]):
        vs.append(vs[-1]+max((b-a).length,.35))
    vs=[vrange[0]+(vrange[1]-vrange[0])*v/vs[-1] for v in vs]
    ids=[[bm.verts.new(local(p)) for p in row] for row in rows]
    for i in range(count-1):
        for j in range(n):
            corners=((i,j),(i,j+1),(i+1,j+1),(i+1,j))
            face=bm.faces.new([ids[r][k%n] for r,k in corners])
            face.smooth=True
            face.material_index=slot
            for loop,(r,k) in zip(face.loops,corners):
                loop[uv].uv=(k/n,1-vs[r])
    for idx in [0,-1]:
        cap=bm.faces.new(ids[idx])
        cap.material_index=slot
        for j,loop in enumerate(cap.loops):
            a=tau*j/n
            loop[uv].uv=(.5+.49*cos(a),.5+.49*sin(a))

def stroke(path,slot=0,n=8):
    poles=[Vector(k[:3]) for k in path]
    sections=[]
    prev=Vector((0,1,0))
    for i,(p,k) in enumerate(zip(poles,path)):
        f=(poles[min(len(poles)-1,i+1)]-poles[max(0,i-1)]).normalized()
        if abs(prev.dot(f))>.97:
            prev=Vector((0,0,1)) if abs(f.z)<.9 else Vector((1,0,0))
        v=f.cross(prev).normalized()
        u=v.cross(f).normalized()
        prev=u
        sections.append([p+k[3]*(cos(j*tau/n)*u+sin(j*tau/n)*v) for j in range(n)])
    rings(sections,slot)

def ovoid(center,radii,slot=0,n=10):
    cx,cy,cz=center
    rx,ry,rz=radii
    rings([[(cx+rx*sin(a)*cos(j*tau/n),cy+ry*sin(a)*sin(j*tau/n),cz+rz*cos(a))
             for j in range(n)] for a in (.12,.65,1.14,pi/2,pi-1.14,pi-.65,pi-.12)],slot)

def barrel(profile,n=24,head=False):
    rows=[]
    for x,w,lo,hi in profile:
        row=[]
        for j in range(n):
            a=j*tau/n
            y=w*sin(a)
            z=(lo+hi)*.5-(hi-lo)*.5*cos(a)
            if head:
                # Distinct paired forehead domes and hollow immediately above the eyes.
                z+=7*math.exp(-((x-79)/42)**2)*max(0,-cos(a))**4*sin(2*a)**2
                z-=3.2*math.exp(-((x-80)/38)**2)*max(0,-cos(a))**14
                y*=1-.07*math.exp(-((x-100)/26)**2-((z-8)/11)**2)
            row.append((x,y,z))
        rows.append(row)
    rings(rows)

def Body():
    barrel([(-175,7,-9,6),(-172,29,-34,38),(-163,53,-51,59),(-149,74,-60,81),
        (-126,89,-66,93),(-105,94,-72,97),(-71,97,-87,99),(-32,100,-99,98),
        (4,100,-102.5,100),(42,99,-99,102.5),(69,94,-92,101),(98,90,-82,96),
        (118,87,-75,89),(138,76,-65,79),(154,61,-49,70),(168,38,-22,57),
        (175,14,2,42)],28)
    # Rear eddy follows the haunch, swept inside the animation envelope.
    stroke([(-155,0,39,10),(-166,8,18,7),(-168,19,-6,5),(-164,32,-30,4),
            (-152,51,-49,3.8),(-139,68,-63,4),(-128,79,-67,5.5),
            (-118,87,-64,4),(-110,92,-54,1.4)],0,8)
    for d in (-1,1):
        # Two foam streaks with droplets drawn into the wake.
        stroke([(110,62*d,59,.54),(86,74*d,56,1.67),(55,84*d,51,2.22),
                (24,90*d,46,2.1),(-10,95*d,34,1.54),(-36,98*d,23,.44)],1,6)
        stroke([(43,93*d,34,.42),(19,96*d,29,1.42),(-8,98*d,20,1.1),(-22,99.3*d,11,.32)],1,6)
        for x,y,z,r in [(-46,97,20,2.1),(-55,96.7,14,1.25),(-35,99,6,1.2)]:
            ovoid((x,d*y,z),(r*1.45,r*.55,r),1,6)

def Head():
    barrel([(-20,16,-5,22),(-10,43,-33,51),(10,61,-53,65),(33,72,-65,74),
            (54,75,-71,81),(73,73,-70,84),(90,65,-65,82),(105,55,-57,75),
            (116,44,-43,61),(126,35,-36,43),(134,27,-30,24),(142,18,-23,12),
            (146,9,-17,1)],28,True)
    # Jaw, temple arches and long sweeping spirit crescents.
    ovoid((92,0,-49),(30,34,25),0,16)
    for d in (-1,1):
        stroke([(96,d*39,-34,7),(106,d*44,-41,14),(126,d*49,-50,12.8),
                (151,d*54,-58,11.3),(178,d*56,-61,9.35),(204,d*54,-58,7.4),
                (225,d*48,-49,5.25),(242,d*40,-35,3.5),(254,d*32,-17,1.84),
                (260,d*29,-1,.32)],1,12)
        ovoid((101,d*43,-37),(18,18,19),0,12)
        # Set the eye in a raised brow with a luminous tear below.
        ovoid((107,d*49,8),(9.6,7.4,5.9),1,12)
        ovoid((114.5,d*51.4,8.5),(3.9,3.7,4.6),0,8)
        stroke([(91,d*62,20,2),(100,d*55,20,4.3),(110,d*49,16,3.6),(117,d*41,12,1.1)],0,8)
        stroke([(91,d*64,4,.47),(98,d*59,-.5,1.68),(106,d*54,-2,1.19),(111,d*50,-2,.28)],1,6)
        stroke([(77,d*52,67,.8),(95,d*40,67,2.2),(105,d*33,64,2.4),
                (114,d*23,59,2.3),(121,d*12,51,1.91),(126,0,41,.72)],1,8)
    # Small luminous lotus mark.
    ovoid((125,0,44),(3.5,4.4,9),1,8)
    ovoid((132,0,30),(2.64,2.84,3.3),1,8)

def Ear(sign):
    # A thin double-sided sculpted fan with gentle corrugation and a rolled border.
    profile=[(-11,-46,21,9),(0,-71,30,14),(16,-93,33,16),(33,-109,32,16),
             (48,-116,29,15),(62,-113,25,13),(76,-105,20,11),(90,-88,14,10),
             (100,-66,8,8),(110,-41,0,6),(115,-24,-10,3)]
    rows=[]
    for y,lo,hi,r in profile:
        row=[]
        for j in range(24):
            a=j*tau/24
            h=(1-cos(a))*.5
            z=lo+(hi-lo)*h
            bend=y*.45+(.21*(110-y)*(1-h))+.0018*y*y
            x=-bend+r*sin(a)+7.9*sin(h*5.2*pi)*sin(pi*max(y,0)/120)
            row.append((x,sign*y,z))
        rows.append(row)
    rings(rows)

def LegUpper():
    vertical([(0,23,12,10),(0,17,22,18),(0,6,28,27),(0,-9,30,30),
              (1,-26,30,29),(2,-43,29,28),(2,-60,26,26),(0,-78,23,23),
              (0,-92,22,22),(0,-100,20,20),(0,-110,14,14),(0,-116,7,7)],16)

def LegLower():
    vertical([(0,17,8,8),(0,10,16,16),(0,0,21,21),(0,-13,22,21),
              (-1,-29,21,20),(-2,-44,20,19),(-2,-58,19.4,19),(-1,-65,20.3,20),
              (0,-71,21,21),(1,-79,23,22.8),(1,-86,23,23),(1,-90,21.6,22)],16)
    for d in (-1,0,1):
        ovoid((20.8-3.4*abs(d),d*11,-84.2),(5.2,5.2,5.54-abs(d)),0,8)

def vertical(profile,n=16,span=(0,1)):
    rings([[(x+rx*cos(j*tau/n),ry*sin(j*tau/n),z) for j in range(n)] for x,z,rx,ry in profile],vrange=span)

def trunk(i):
    # Overlapping lips hide the rigid hinges during the running cycle.
    profile=[]
    for z,m in [(11,.52),(7,.84),(0,1),(-6,1),(-13,.99),(-20,1),(-24,.956),(-28,1),
                (-35,.989),(-43,.961),(-47,1),(-54,.986),(-60,1)]:
        r=(25-(60*i-z)*12.5/180)*m
        profile.append((0,z,r,r*.99))
    if i<2:
        r=profile[-1][2]
        profile.extend([(0,-66,r*.84,r*.84),(0,-70,r*.57,r*.57)])
    else:
        profile=profile[:-2]+[(0,-51,12.96,13),(0,-56,13.75,13.6),(0,-60,12.5,12.5),
                             (0,-59,9.6,9.6),(0,-50,8,8),(0,-45,5,5)]
    vertical(profile,16)

def bounds(ob):
    xyz=[ob.matrix_world@v.co for v in ob.data.vertices]
    return [[round(f(a)*100,4) for a in zip(*[(v.x,-v.y,v.z) for v in xyz])] for f in (min,max)]

def finish(part):
    name='SM_W1_'+part
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.faces.sort(key=lambda f:f.material_index)
    assert all(edge.is_manifold for edge in bm.edges)
    mesh=bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for m in mats[:2 if part in ('Body','Head') else 1]:
        mesh.materials.append(m)
    mesh.update()
    assert not mesh.validate(verbose=True)
    uvs=mesh.uv_layers.active.data
    for p in mesh.polygons:
        a,b,c=[uvs[k].uv.copy() for k in p.loop_indices]
        assert abs((b-a).cross(c-a))>1e-9 and p.area>1e-11,(name,p.index)
    ob=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    path=out/(name+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},
        global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_tspace=True,bake_anim=False)
    bb=bounds(ob)
    bpy.ops.import_scene.fbx(filepath=str(path),use_anim=False)
    copy,=[k for k in bpy.context.selected_objects if k.type=='MESH']
    assert all(abs(x-y)<.001 for a,b in zip(bb,bounds(copy)) for x,y in zip(a,b)),name
    assert copy.matrix_world.translation.length<.00001
    assert [m.name.split('.')[0] for m in copy.data.materials]==[m.name for m in mesh.materials]
    assert len(copy.data.uv_layers)==1 and len(copy.data.polygons)==len(mesh.polygons)
    bpy.data.objects.remove(copy,do_unlink=True)
    manifest[name]=dict(bounds=bb,slots=[m.name for m in mesh.materials],triangles=len(mesh.polygons),sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    parts[part]=ob
    print(name,bb,len(mesh.polygons),flush=True)

parts={}
manifest={}
for key,generate in [('Body',Body),('Head',Head),('EarL',lambda:Ear(-1)),('EarR',lambda:Ear(1)),
                     ('LegUpper',LegUpper),('LegLower',LegLower)]+[('Trunk'+str(i),lambda i=i:trunk(i)) for i in range(3)]:
    bm=bmesh.new()
    uv=bm.loops.layers.uv.new('UV0')
    generate()
    finish(key)

(out/'Beast.json').write_text(json.dumps(manifest,indent=2))
# Separate, posed gallery layout in the .blend only. Each FBX above is in its local frame.
parts['Body'].location=local((0,0,232))
parts['Head'].location=local((130,0,264))
parts['EarL'].location=local((160,-55,304))
parts['EarR'].location=local((160,55,304))
def duplicate(name,copy):
    if not copy:return parts[name]
    ob=parts[name].copy()
    scene.collection.objects.link(ob)
    return ob
for i,(x,y,a,b) in enumerate([(106,55,-22,-7),(106,-55,28,5),(-106,55,17,44),(-106,-55,-29,-18)]):
    u=duplicate('LegUpper',i)
    u.location=local((x,y,190))
    u.rotation_euler.y=math.radians(a)
    l=duplicate('LegLower',i)
    l.location=u.location+u.rotation_euler.to_matrix()@local((0,0,-100))
    l.rotation_euler.y=math.radians(b)
pos=local((255,0,254))
for i,angle in enumerate((-12,-31,-68)):
    ob=parts['Trunk'+str(i)]
    ob.location=pos
    ob.rotation_euler.y=math.radians(angle)
    pos=pos+ob.rotation_euler.to_matrix()@local((0,0,-60))

scene.world=bpy.data.worlds.new('Night')
scene.world.color=(.009,.016,.029)
def point(o):
    o.rotation_euler=(Vector((.87,0,1.89))-o.location).to_track_quat('-Z','Y').to_euler()
for loc,color,size,power in [((4,-5,6.4),(.8,.91,1),4,810),((-2,-4,2),(.33,.63,1),2,210),
                             ((1,4,6),(.19,1,.86),2,1210),((6,4,2),(.99,.88,.67),1,740)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    o=bpy.context.object
    o.data.energy=power
    o.data.size=size
    o.data.color=color
    point(o)
bpy.ops.object.camera_add(location=(5.7,-8,3.25))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=6.13
scene.camera=cam
point(cam)
scene.render.resolution_x=1250
scene.render.resolution_y=900
scene.render.resolution_percentage=100
scene.render.engine='CYCLES'
scene.cycles.samples=4
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=5
scene.render.filepath=str(out/'Beast.png')
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Monsoon.blend'),compress=True)
bpy.ops.render.render(write_still=True)
cam.location=(7.5,-1.4,2.92)
cam.data.ortho_scale=4.92
point(cam)
scene.render.resolution_y=1100
scene.render.filepath=str(out/'BeastFront.png')
bpy.ops.render.render(write_still=True)
