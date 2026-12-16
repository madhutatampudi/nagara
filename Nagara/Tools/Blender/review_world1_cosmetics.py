"""Offline catalogue. Reimport the nine exported FBXs into a clean Blender scene."""
from pathlib import Path
from math import radians
from mathutils import Vector
import bpy, json
assert bpy.app.background
out=Path(__file__).resolve().parents[2]/'Saved/Review/World1Cosmetics'
manifest=json.loads((out/'manifest.json').read_text())
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.world=bpy.data.worlds.new('Indigo')
scene.world.color=(.009,.014,.023)
scene.world.use_nodes=True
next(n for n in scene.world.node_tree.nodes if n.type=='BACKGROUND').inputs['Color'].default_value=(.006,.014,.025,1)
styles=manifest['styles']
looks=('Jade','Moonlight','Amber')
glows=((.055,.94,.54),(.25,.62,1.),(1.,.43,.075))
def material(name,c,metal=0,rough=.8,power=1):
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    sh=next(k for k in mat.node_tree.nodes if k.type=='BSDF_PRINCIPLED')
    sh.inputs['Base Color'].default_value=(*c,1) if metal else (0,0,0,1)
    sh.inputs['Metallic'].default_value=metal
    sh.inputs['Roughness'].default_value=rough
    sh.inputs['Emission Color'].default_value=(*c,1)
    sh.inputs['Emission Strength'].default_value=power
    return mat
palette=manifest['palette']
base=[material(name,*palette[name]) for name in ('Primary','Trim')]
gems=[material(name,c,.18,.23,2.5) for name,c in zip(looks,glows)]
letter=[material('Light',(.94,.94,.83)),material('Warm',(.86,.56,.22)),material('Cool',(.31,.49,.54))]
names=['georgia.ttf','segoeuib.ttf','segoeui.ttf']
fonts=[bpy.data.fonts.load(str(Path('C:/Windows/Fonts')/n)) if (Path('C:/Windows/Fonts')/n).is_file() else bpy.data.fonts.get('Bfont') for n in names]
def label(title,x,z,size,color=0,face=1,align='CENTER'):
    d=bpy.data.curves.new(title,'FONT')
    ob=bpy.data.objects.new(title,d)
    scene.collection.objects.link(ob)
    ob.location=(x,-.055,z)
    ob.rotation_euler.x=radians(90)
    d.body=title
    if fonts[face]:d.font=fonts[face]
    d.materials.append(letter[color])
    d.size=size
    d.align_x=align
    d.align_y='CENTER'
sources={}
for name in manifest['parts']:
    bpy.ops.import_scene.fbx(filepath=str(out/(name+'.fbx')),use_anim=False)
    src,=[o for o in bpy.context.selected_objects if o.type=='MESH']
    src.hide_render=True
    sources[name]=src
label('NAGARA',-2.76,3.06,.16,1,0,'LEFT')
label('WORLD 1     /     APPEARANCES',2.70,3.06,.118,2,1,'RIGHT')
label('27 forms',-2.76,2.75,.136,0,0,'LEFT')
label('BLADE',-2.76,2.56,.092,2,1,'LEFT')
for i,s in enumerate(styles):
    label(s+' guard',.32+(i-1)*1.64,2.76,.148,1,0)
    label(s,-2.76,1.62-i*1.73,.139,1,0,'LEFT')
    label(looks[i],-2.76,1.46-i*1.73,.109,0,2,'LEFT')
    for j,h in enumerate(styles):
        x=.32+(i-1)*1.64+(j-1)*.475
        label(h+' hilt',x,2.56,.095,2,2)
        for k,b in enumerate(styles):
            for part,style in [('Blade',b),('Guard',s),('Hilt',h)]:
                ob=sources['SM_W1_'+part+'_'+style].copy()
                ob.data=ob.data.copy()
                ob.hide_render=False
                scene.collection.objects.link(ob)
                ob.location=(x,0,1-k*1.73)
                ob.rotation_euler.z=radians(9)
                for idx,m in enumerate(base+[gems[k]]):
                    ob.data.materials[idx]=m
for dx in (-1.27,.31,1.88):
    for y,z,c,w in [(-1.35,2.4,(1,.82,.61),76),(-1.85,-1.84,(.52,.78,.95),68),(.98,.35,(.17,.73,.88),67)]:
        bpy.ops.object.light_add(type='AREA',location=(dx-.87,y,z))
        l=bpy.context.object
        l.rotation_euler=(Vector((dx,0,z*.6))-l.location).to_track_quat('-Z','Y').to_euler()
        l.data.color=c
        l.data.size=2.2
        l.data.energy=w
bpy.ops.object.camera_add(location=(0,-9,.24))
scene.camera=bpy.context.object
scene.camera.rotation_euler.x=radians(90)
scene.camera.data.type='ORTHO'
scene.camera.data.ortho_scale=6.13
scene.render.resolution_x=1980
scene.render.resolution_y=1980
scene.render.resolution_percentage=100
scene.render.engine='CYCLES'
scene.cycles.samples=6
scene.cycles.max_bounces=2
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=5
scene.render.filepath=str(out/'AppearanceCatalogue.png')
bpy.ops.render.render(write_still=True)
