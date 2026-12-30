"""Unreal PythonScript commandlet. Requires adjacent T_Nightglass.tga.
Only creates /Game/Finish/T_Nightglass and M_Nightglass. Existing materials are never edited.
"""
import sys
from pathlib import Path
import unreal as u
HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
LIB=u.MaterialEditingLibrary
EAL=u.EditorAssetLibrary
TOOLS=u.AssetToolsHelpers.get_asset_tools()
DEST='/Game/Finish'
TILE='T_Nightglass'
NAME='M_Nightglass'
src=HERE/(TILE+'.tga')
assert src.stat().st_size==18+2048*2048*4,src
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Refusing to overwrite an existing Nightglass material'
if EAL.does_asset_exist(DEST+'/'+TILE):
    tex=u.load_asset(DEST+'/'+TILE)
else:
    task=u.AssetImportTask()
    for k,v in [('filename',str(src)),('destination_path',DEST),('automated',True),('replace_existing',False),('save',False)]:
        task.set_editor_property(k,v)
    TOOLS.import_asset_tasks([task])
    tex=u.load_asset(DEST+'/'+TILE)
    assert isinstance(tex,u.Texture2D),'Tile import failed'
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('virtual_texture_streaming',False)
    tex.set_editor_property('compression_no_alpha',False)
    tex.set_editor_property('address_x',u.TextureAddress.TA_WRAP)
    tex.set_editor_property('address_y',u.TextureAddress.TA_WRAP)
    assert EAL.save_loaded_asset(tex,False)
assert isinstance(tex,u.Texture2D)
assert not tex.get_editor_property('srgb') and not tex.get_editor_property('virtual_texture_streaming')
assert not tex.get_editor_property('compression_no_alpha')
assert tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
assert all(tex.get_editor_property(k)==u.TextureAddress.TA_WRAP for k in ('address_x','address_y'))
if hasattr(u, 'AssetCompilingManager'):
    cm=u.AssetCompilingManager
    if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'): cm.get().finish_all_compilation()
u.log('FLUX SKY edge %d x %d'%(tex.blueprint_get_size_x(),tex.blueprint_get_size_y()))
assert tex.blueprint_get_size_x()==tex.blueprint_get_size_y()==2048
mat=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert mat
def node(cls,x,y,**attrs):
    n=LIB.create_material_expression(mat,cls,x,y)
    assert n
    for k,value in attrs.items():n.set_editor_property(k,value)
    return n
def wire(a,b,pin,out=''):
    assert LIB.connect_material_expressions(a,out,b,pin),(out,pin)
def prop(item,property):
    assert LIB.connect_material_property(item,'',property),property
def vector(name,rgb,y):
    return node(u.MaterialExpressionVectorParameter,-1510,y,parameter_name=name,default_value=u.LinearColor(*rgb,1))
def scalar(name,s,y):
    return node(u.MaterialExpressionScalarParameter,-1510,y,parameter_name=name,default_value=s)
def custom(label,bindings,code,x,y,typ=u.CustomMaterialOutputType.CMOT_FLOAT3):
    inputs=[]
    for key,srcnode in bindings:
        v=u.CustomInput()
        v.set_editor_property('input_name',key)
        inputs.append(v)
    op=node(u.MaterialExpressionCustom,x,y,description=label,inputs=inputs,output_type=typ,code=code)
    for key,source in bindings:
        if isinstance(source,tuple):wire(source[0],op,key,source[1])
        else:wire(source,op,key)
    return op

mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('use_translucency_vertex_fog', False)
inputs = [
 ('Atlas',node(u.MaterialExpressionTextureObjectParameter,-1900,-1360,
              parameter_name='SkyNoise',texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)),
 ('TowardCamera',node(u.MaterialExpressionCameraVectorWS,-1510,-1100)),
 ('Zenith',vector('Zenith',(.121,.311,.528),-950)),
 ('Horizon',vector('Horizon',(.428,.691,.921),-715)),
 ('Backlight',vector('Backlight',(1.31,1.28,1.05),-490)),
 ('Strata',vector('Strata',(.123,.185,.247),-220)),
 ('SolarVector',vector('SolarVector',(-.4,.32,.71),26)),
 ('AirState',vector('AirState',(0,.49,0),253)),
 ('Drift',vector('Drift',(.824,.566,.31),478))]
shade=custom('Chromatic strata',inputs,'''
// Analytical sky rays through a shallow advected slab. Original Nightglass data.
// The dusk curtain uses unit XY to avoid a longitude seam. Everything lives
// behind depth-tested world geometry and below the UI.
float3 D = normalize(-TowardCamera);
float3 S = normalize(SolarVector);
float H = saturate(D.z);
float t = AirState.x;
float cover = saturate(AirState.y);
float night = saturate(AirState.z);
float2 stream = float2(Drift.x,Drift.y);
float2 patch = float2(Drift.z,.62 - .39*Drift.z);
float2 A = stream * (t*.00165);
float2 P = D.xy * (.174 / (H+.112));
float3 outSky = 0.;
float transmit=1.;
float3 DuskTint=Strata.rgb;
float3 SunTint=Backlight.rgb;
float haze=pow(saturate(dot(S,D)),9.);
float silver = saturate((.7+haze*.6) * (1.-night*.72));
float4 upper = Texture2DSample(Atlas, AtlasSampler,P*.37+patch-A*.61);
float2 bending = float2(upper.r-.46,upper.a-.55)*.071;
float cut = .605 - .225*cover;
float4 detail = Texture2DSample(Atlas,AtlasSampler, P*2.3+patch+A*1.34+bending);
float erode = (.51-detail.g)*.119+(.51-detail.b)*.078;
[unroll]
for(int k=0;k<5;k++)
{
    float h = (k+.5)*.2;
    float2 pos = P*(.88+h*.28)+patch+A*(1.+h*.19)+bending;
    float4 v = Texture2DSample(Atlas,AtlasSampler,pos);
    float noise = .79*v.r + .16*v.g + .13*v.a;
    float base = (noise - cut) - erode - .14*abs(h-.53);
    float mass = saturate((base+.035)*3.15) * saturate(1.42-abs(h-.5)*2.36);
    float a = 1.-exp2(-mass*1.64);
    float lit = saturate(.31+.37*h+.43*(1.-mass)+.14*haze+.27*(v.g-.62));
    float3 c = lerp(DuskTint,SunTint,smoothstep(.17,1.02,lit));
    c += SunTint*silver*.35*saturate(.56-mass)*2.;
    outSky += a * transmit * c;
    transmit *= 1.-a;
}
float3 col = outSky + transmit * lerp(Horizon.rgb,Zenith.rgb,smoothstep(.01,.68,H));
float twirl = upper.b + .28*detail.a + .16*upper.a;
float strands=smoothstep(.88,1.17,twirl);
col += transmit*(.15*strands+.032*(detail.a-.4))*SunTint;
// Starboard light leaks through thin wisps or a gap in the bank.
float facing = saturate(dot(D,S));
col += (.14*haze+.47*pow(facing,96.))*SunTint*transmit*silver;
// Needle-thin ribbons grow out of the green belt at the pole.
float2 unit=normalize(D.xy+float2(.0001,0.));
float u = dot(unit,float2(.84,.54));
float arc = .328+.05*sin(u*15.+t*.041)+.034*sin(24.*unit.x-4.*unit.y)-.07*unit.y;
float filaments=Texture2DSample(Atlas,AtlasSampler,float2(u*.97+.09*H-t*.004,.14+.56*unit.x+t*.0005)).b;
float edge=H-arc+.032*(filaments-.43);
float strip = smoothstep(-.031,.013,edge)*exp2(-abs(edge)*13.);
float ribbon = .19*strip+.68*strip*filaments+.24*exp2(-abs(edge)*92.);
float3 aurora=lerp(float3(.038,.498,.342),float3(.415,.092,.55),smoothstep(.032,.187,edge));
col += night*aurora*ribbon*(.19+.81*transmit)*(1.-smoothstep(.69,.86,H));
// Subtle pin lights on clear nights, independent of screen resolution.
float2 st=unit*float2(127.,97.)+float2(61.,-123.)*H;
float2 cell=floor(st);
float rnd=frac(sin(dot(cell,float2(42.13,11.81)))*27397.237);
float dots=1.-smoothstep(.025,.13,length(frac(st)-.5));
col+=night*transmit*step(.944,rnd)*dots*.43*(1.-smoothstep(.7,.87,H));
float gate = smoothstep(.025,.214,H);
float skyOpacity = min(.93,(.44+.39*(1.-transmit)+.26*night)*gate);
// Keep the native directional light source, easing the cloud over its corona.
skyOpacity *= 1.-.77*smoothstep(.996,1.,facing);
return float4(max(col,0.),skyOpacity);
''',-835,-210,u.CustomMaterialOutputType.CMOT_FLOAT4)
for alpha in (True,False):
    mask=node(u.MaterialExpressionComponentMask,-264,267 if alpha else -25,r=not alpha,g=not alpha,b=not alpha,a=alpha)
    wire(shade,mask,'')
    prop(mask,u.MaterialProperty.MP_OPACITY if alpha else u.MaterialProperty.MP_EMISSIVE_COLOR)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX MATERIAL BUILT M_Nightglass')
