"""Original curved tide fronts and overlapping, openwork lotus armour. Units cm."""
import bpy,math,pathlib
from math import sin,cos,pi
out=pathlib.Path(__file__).resolve().parents[2]/'Saved/Review/World1Torrent'
out.mkdir(exist_ok=True,parents=True)
verts=[];faces=[];uvs=[];mats=[]
def surface(f,w,h,slot=0):
    start=len(verts)
    for j in range(h+1):
        for i in range(w+1):
            u,v=i/w,j/h
            x,y,z=f(u,v); verts.append((x*.01,-y*.01,z*.01));uvs.append((u,1-v))
            if i and j:
                q=len(verts)-1
                faces.append((q-w-2,q-w-1,q,q-1));mats.append(slot)
def save(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for s in ('M_W1_Water','M_W1_Ivory'):
        mesh.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s))
    uv=mesh.uv_layers.new()
    for p,s in zip(mesh.polygons,mats):
        p.material_index=s;p.use_smooth=True
        for l in p.loop_indices:uv.data[l].uv=uvs[mesh.loops[l].vertex_index]
    ob=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False)
    print(name,len(verts))
    for a in [verts,faces,uvs,mats]:a.clear()
# A breaking wave that curls in depth, with an irregular rim and narrow raised foam bands.
def wave(u,v):
    a=pi*(u-.5);b=v*3.78
    edge=sin(pi*u)**.52
    h=(.32+.68*edge)*(1+.052*sin(u*26)+.03*cos(u*57))
    return (270*(u-1)+47*cos(a*1.7)+35*sin(b),h*(101*sin(b)+97*v)+26*sin(a),h*(166*(1-cos(b)) + v*17*sin(37*u)))
surface(wave,54,28)
for v0 in (.71,.8,.92):
    surface(lambda u,v:tuple(c+d for c,d in zip(wave(u,v0+.022*v+.024*sin(32*u)),(0,0,2))),72,2,1)
save('SM_W1_Billow')
# Three staggered rows of overlapping curved lamellae. Slot one forms bright raised borders.
for row in range(3):
    for leaf in range(12):
        def plate(u,v,pad=0):
            a=2*pi*(leaf+.5*(row%2))/12+(u-.5)*.54*(.34+.66*sin(pi*v*.78)**.52)
            r=1+pad+.065*sin(u*pi)+.045*sin(pi*v)
            z=row*14+v*22-5*(1-sin(pi*u))*(1-v)-1
            return ((22+1.7*row)*cos(a)*r,(24+4*row)*sin(a)*r,z)
        surface(plate,8,6)
        for s in (0,1):
            surface(lambda u,v:plate(s+(1-2*s)*(.038*u),v,.016),1,7,1)
        surface(lambda u,v:plate(u,v*.043,.012),8,1,1)
save('SM_W1_Cuirass')
# Eight nested petals in an open circle. Local Z follows the wearer's spine.
for leaf in range(8):
    for sign in (-1,1):
        def rim(u,v):
            a=leaf*pi/4+sign*(.07+.26*sin(pi*u))
            radius=50+27*u+1.1*v
            return (radius*cos(a),radius*sin(a),8*sin(pi*u)+3*u)
        surface(rim,16,1,1)
    def shard(u,v):
        a=leaf*pi/4+(.5-u)*.37*sin(pi*v)
        r=52+19*v
        return (r*cos(a),r*sin(a),6*sin(pi*v))
    surface(shard,4,8)
for r in (48,78):
    surface(lambda u,v:((r+v*.85)*cos(u*2*pi),(r+v*.85)*sin(u*2*pi),0),96,1,1)
save('SM_W1_Aegis')
