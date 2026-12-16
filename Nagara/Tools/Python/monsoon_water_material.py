"""The see-through water of World 1's Astras (the Storm's elephant, the Serpent's waves).

Run after import_torrent.py, with -AllowCommandletRendering:
  UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script=<this file> -unattended -AllowCommandletRendering
Only the nearest surface is drawn (the parts also write custom depth), so overlapping limbs read as one body of water.
"""
import unreal as u
dst='/Game/World1/Monsoon'; a=u.EditorAssetLibrary; lib=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
atlas=a.load_asset(dst+'/T_W1_Torrent')
SURFACE="""
// the wave field laid on from three sides in the effect's own space, so it runs on across every joint
float t = frac(Clock / 1.65) * 64.0;
float2 fa = float2(fmod(floor(t),8.),floor(t/8.));
float nb = fmod(floor(t)+1.,64.);
float2 fb = float2(fmod(nb,8.),floor(nb/8.));
float3 P = Pos / 210. + float3(0,0,.55*Clock);
float3 W = pow(abs(SurfaceN),4.); W /= W.x+W.y+W.z;
float2 uvs[3] = { P.yz, P.xz, P.xy };
float3 f = 0, g = 0; // the swell, and the fine water on it
for (int i=0;i<3;i++)
{
  float2 q = .01 + .98*frac(uvs[i]), k = .01 + .98*frac(uvs[i]*2.7+.31);
  f += W[i]*lerp(Texture2DSampleLevel(Field,FieldSampler,(fa+q)/8.,0).rgb,Texture2DSampleLevel(Field,FieldSampler,(fb+q)/8.,0).rgb,frac(t));
  g += W[i]*lerp(Texture2DSampleLevel(Field,FieldSampler,(fa+k)/8.,0).rgb,Texture2DSampleLevel(Field,FieldSampler,(fb+k)/8.,0).rgb,frac(t));
}
float2 s = f.rg-.5 + .6*(g.rg-.5);
float strand = pow(saturate(1.-26.*abs(s.x+.35*s.y)),2.); // thin white threads where the slopes turn over
float3 N = normalize(SurfaceN + 1.1*float3(s.x*(1.-W.x), s.y*(1.-W.y), (s.x*W.x+s.y*W.y)));
float rim = pow(saturate(1.-dot(N,ViewDir)),2.2);
float crest = smoothstep(.45,.98,SurfaceN.z)*(.35+.65*smoothstep(.2,.7,f.b+.25*s.x));
float foam = saturate(.62*rim*(.4+.6*strand+g.b) + crest*(.10+.9*strand) + .38*strand + .8*Trim);
float front = step(Depth, Nearest + 5.);
float erode = saturate((Life*1.45 - .45*saturate(.5+1.6*s.y+.5*s.x)) * 3.);
float2 off = mul(N,(float3x3)ResolvedView.TranslatedWorldToView).xy * float2(-.035,.05);
"""
OUT1=SURFACE+"return float4(off, foam, front*erode*saturate(Life*4.));"
OUT2=SURFACE+"""
float thick = saturate(dot(N,ViewDir));
float3 through = Behind * lerp(float3(.30,.80,.54),float3(.05,.34,.18),thick);
float3 depthGlow = float3(.002,.034,.019)*(.5+thick) + float3(.004,.050,.027)*saturate(.5+N.z*.5)*(1.-thick);
float spark = pow(saturate(dot(reflect(-ViewDir,N),normalize(float3(.42,-.54,.77)))),24.);
float3 white = float3(.74,.95,.85)*(.62+.38*saturate(N.z*.5+.5));
return lerp(through + InvExposure*(depthGlow + .9*spark), InvExposure*white, foam*.82) * (.8+.2*Glow);
"""
name='M_W1_Tide'
if a.does_asset_exist(dst+'/'+name): a.delete_asset(dst+'/'+name)
m=tools.create_asset(name,dst,u.Material,u.MaterialFactoryNew())
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
def node(kind,x,y,**kw):
    e=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for p,v in kw.items(): e.set_editor_property(p,v)
    return e
def wire(i,j,k,o=''):
    if not lib.connect_material_expressions(i,o,j,k): raise RuntimeError(f'cannot connect {k}')
rel=node('Subtract',-1000,0); wire(node('WorldPosition',-1250,0),rel,'A'); wire(node('ActorPositionWS',-1250,90),rel,'B')
near=node('SceneTexture',-1250,820,scene_texture_id=u.SceneTextureId.PPI_CUSTOM_DEPTH)
near1=node('ComponentMask',-1000,820,r=True,g=False,b=False,a=False); wire(near,near1,'','Color')
pins=dict(Field=node('TextureObject',-1000,130,texture=atlas,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    Pos=rel,Clock=node('Time',-1000,260),SurfaceN=node('VertexNormalWS',-1000,350),ViewDir=node('CameraVectorWS',-1000,440),
    Depth=node('PixelDepth',-1000,720),Nearest=near1)
for i,(n,v) in enumerate((('Life',1.),('Trim',0.),('Glow',1.))): pins[n]=node('ScalarParameter',-1000,530+60*i,parameter_name=n,default_value=v)
def custom(code,extra,y,out):
    p={**pins,**extra}; ins=[]
    for n in p:
        c=u.CustomInput(); c.set_editor_property('input_name',n); ins.append(c)
    e=node('Custom',-600,y,code=code,inputs=ins,output_type=out)
    for n,s in p.items(): wire(s,e,n)
    return e
one=custom(OUT1,{},0,u.CustomMaterialOutputType.CMOT_FLOAT4)
off=node('ComponentMask',-380,0,r=True,g=True,b=False,a=False); wire(one,off,'')
al=node('ComponentMask',-380,120,r=False,g=False,b=False,a=True); wire(one,al,'')
behind=node('SceneColor',-200,0); wire(off,behind,'')
two=custom(OUT2,dict(Behind=behind,InvExposure=node('EyeAdaptationInverse',-1000,920)),420,u.CustomMaterialOutputType.CMOT_FLOAT3)
lib.connect_material_property(two,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.connect_material_property(al,'',u.MaterialProperty.MP_OPACITY)
lib.recompile_material(m); a.save_loaded_asset(m,False)
for n,trim in (('Water',0.),('Ivory',1.)):
    i=a.load_asset(f'{dst}/MI_W1_{n}')
    lib.set_material_instance_parent(i,m)
    lib.set_material_instance_scalar_parameter_value(i,'Trim',trim)
    lib.update_material_instance(i); a.save_loaded_asset(i,False)
# the waves' modelled stripes are plain water now: the foam comes from the material
w=a.load_asset(dst+'/SM_W1_Billow')
for k in range(len(w.get_editor_property('static_materials'))): w.set_material(k,a.load_asset(dst+'/MI_W1_Water'))
a.save_loaded_asset(w,False)
u.log('NAGARA_TIDE DONE')
