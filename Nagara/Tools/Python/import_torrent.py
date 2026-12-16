"""Import only the new World 1 fluid and mesh assets. Run with -AllowCommandletRendering."""
import unreal as u
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Review/World1Torrent'
dst='/Game/World1/Monsoon'
a=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
if not a.does_directory_exist(dst):a.make_directory(dst)
def ingest(f):
    name=f.stem
    if not a.does_asset_exist(dst+'/'+name):
        t=u.AssetImportTask();t.automated=True;t.save=True;t.destination_path=dst;t.filename=f.as_posix()
        t.destination_name=name
        if f.suffix=='.fbx':
            o=u.FbxImportUI();o.import_mesh=True;o.import_materials=o.import_textures=o.import_as_skeletal=o.import_animations=False
            o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
            d=o.static_mesh_import_data;d.combine_meshes=True;d.auto_generate_collision=False;d.generate_lightmap_u_vs=False;d.build_nanite=False
            d.force_front_x_axis=False
            t.options=o
        tools.import_asset_tasks([t])
    obj=a.load_asset(dst+'/'+name)
    if not obj:raise RuntimeError(name)
    return obj
atlas=ingest(src/'T_W1_Torrent.png')
atlas.set_editor_property('srgb',False)
atlas.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
a.save_loaded_asset(atlas,False)
code="""
float t = frac(Clock / 1.65) * 64.0;
float2 q = frac(TexUV * float2(1.45,1.15) + float2(0.055,-0.17) * Clock);
float2 a = float2(fmod(floor(t),8.),floor(t/8.));
float b = fmod(floor(t)+1.,64.);
float2 c = float2(fmod(b,8.),floor(b/8.));
float2 sampleuv = .01 + .98*q;
float3 fluid = lerp(Texture2DSampleLevel(Field,FieldSampler,(a+sampleuv)/8.,0).rgb,
                    Texture2DSampleLevel(Field,FieldSampler,(c+sampleuv)/8.,0).rgb,frac(t));
float3 N = normalize(SurfaceN + 0.46 * (float3(fluid.r,fluid.g,.5)-.5));
float rim=pow(saturate(1.-abs(dot(N,ViewDir))),2.7);
float sun = saturate(.32+.68*dot(N,normalize(float3(.42,-.54,.77))));
float foam = smoothstep(.18,1.,fluid.b)*.75 + .5*rim;
float3 river = lerp(float3(.006,.025,.055),float3(.015,.34,.29),sun) + float3(.23,.9,1.)*(foam + .14*fluid.r);
float3 lamella = lerp(float3(.012,.047,.05),float3(.024,.37,.21),sun) + float3(.18,1.,.65)*(rim+.28*foam);
float3 gleam = float3(.8,.49,.15) * (.55 + sun + .66*rim) + foam*.4;
float3 color = lerp(lerp(river,lamella,Metal),lerp(float3(.55,.9,1.)*(.47+.84*sun+foam),gleam,Metal),Trim);
float scanBand=1.-smoothstep(.0,.055,abs(frac(TexUV.y*.85 - Clock*.47)-.55));
color += Metal * scanBand * float3(.05,.4,.28);
float alpha = saturate(.69+.24*rim+.13*sun + .11*Trim);
return float4(color*Glow*(.52+.48*Life),saturate(alpha*Life));
"""
def material():
    key='M_W1_Flow'
    m=a.load_asset(dst+'/'+key) if a.does_asset_exist(dst+'/'+key) else tools.create_asset(key,dst,u.Material,u.MaterialFactoryNew())
    if m.get_editor_property('blend_mode')==u.BlendMode.BLEND_TRANSLUCENT:
        # Reauthor the custom code on our own generated graph without replacing the asset.
        custom=u.find_object(m, 'MaterialExpressionCustom_0')
        if not custom:
            custom=next((x for x in u.ObjectIterator(u.MaterialExpressionCustom) if x.get_outer()==m),None)
        if not custom: raise RuntimeError('Cannot locate flow material node')
        custom.set_editor_property('code',code)
        lib.recompile_material(m);a.save_loaded_asset(m,False)
        return m
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('two_sided',True)
    def node(kind,x=-770,y=0,**kw):
        e=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for p,v in kw.items():e.set_editor_property(p,v)
        return e
    def wire(i,j,k):
        if not lib.connect_material_expressions(i,'',j,k):raise ValueError(k)
    pins=dict(Field=node('TextureObject',texture=atlas,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
              TexUV=node('TextureCoordinate',y=140),Clock=node('Time',y=280),SurfaceN=node('PixelNormalWS',y=390),ViewDir=node('CameraVectorWS',y=510))
    for index,(name,val) in enumerate([('Life',1.),('Glow',1.),('Metal',0.),('Trim',0.)]):
        pins[name]=node('ScalarParameter',y=650+index*130,parameter_name=name,default_value=val)
    ins=[]
    for name in pins:
        p=u.CustomInput();p.set_editor_property('input_name',name);ins.append(p)
    custom=node('Custom',-450,240,code=code,inputs=ins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
    for name,e in pins.items():wire(e,custom,name)
    rgb=node('ComponentMask',-250,50,r=True,g=True,b=True,a=False);wire(custom,rgb,'')
    alpha=node('ComponentMask',-250,390,r=False,g=False,b=False,a=True);wire(custom,alpha,'')
    inv=node('EyeAdaptationInverse',-370,-90);mul=node('Multiply',-140,70);wire(rgb,mul,'A');wire(inv,mul,'B')
    lib.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(alpha,'',u.MaterialProperty.MP_OPACITY)
    lib.recompile_material(m);a.save_loaded_asset(m,False)
    return m
base=material()
def material_instance(name,metal,trim):
    n='MI_W1_'+name
    m=a.load_asset(dst+'/'+n) if a.does_asset_exist(dst+'/'+n) else tools.create_asset(n,dst,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(m,base)
    lib.set_material_instance_scalar_parameter_value(m,'Metal',metal)
    lib.set_material_instance_scalar_parameter_value(m,'Trim',trim)
    lib.update_material_instance(m);a.save_loaded_asset(m,False)
    return m
water=[material_instance('Water',0.,0.),material_instance('Ivory',0.,1.)]
armor=[material_instance('Jade',1.,0.),material_instance('Gilt',1.,1.)]
files=sorted(src.glob('SM_W1_*.fbx'))
for f in files:
    m=ingest(f); slots=m.get_editor_property('static_materials')
    colors=armor if f.stem in ('SM_W1_Cuirass','SM_W1_Aegis') else water
    for idx,slot in enumerate(slots):
        n=str(slot.get_editor_property('material_slot_name'))
        m.set_material(idx,colors[1 if 'Ivory' in n else 0])
    b=m.get_bounding_box()
    u.log(f'NAGARA_TORRENT {f.stem} {len(slots)} {b.min} {b.max}')
    a.save_loaded_asset(m,False)
if len(files)!=12:raise RuntimeError('Expected 12 meshes')
u.log('NAGARA_TORRENT IMPORT DONE')
