"""Rebuild the brazier gas volume in a new Unreal project.
Supply Draft.py --write fields. The front faces carry the local position in
centimeters with UVs, and the world stays axis aligned. One shared draw.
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

u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
NAME='M_Draft'

assert not EAL.does_asset_exist(DEST+'/'+NAME),'Existing material'
def bring(TILE):
    src=HERE/(TILE+'.tga')
    assert src.stat().st_size==18+2048*2048*4,src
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
    u.log('DRAFT FLOW edge %d x %d'%(tex.blueprint_get_size_x(),tex.blueprint_get_size_y()))
    assert tex.blueprint_get_size_x()==tex.blueprint_get_size_y()==2048
    
    return tex

tex=bring('T_Draft')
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


mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided',False)

coords=lambda i:node(u.MaterialExpressionTextureCoordinate,-1160,-800+165*i,coordinate_index=i)
channel=node(u.MaterialExpressionTextureObject,-1160,-416,texture=tex,
    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
bindings=[('LocalXY',coords(0)),('HeightSeed',coords(1)),('FieldTex',channel),
          ('EyeVector',node(u.MaterialExpressionCameraVectorWS,-1160,-112)),
          ('EndDepth',node(u.MaterialExpressionSceneDepth,-1160,30)),
          ('StartDepth',node(u.MaterialExpressionPixelDepth,-1160,225)),
          ('ClockWind',vector('ClockWind',(0.,1.,1.),470)),
          ('Push',vector('Disturbance',(0.,0.,0.),668)),
          ('Quiet',scalar('Detail',1.,998))]
fx=custom('Integrate flame, soot and light along the camera ray',bindings,"""
// The camera sees only the box entry. Truncate at opaque geometry and
// clip each ray against the opposite faces in local geometric coordinates.
float3 p=float3(LocalXY,HeightSeed.x);
float3 dir=-normalize(EyeVector);
float3 farSide=lerp(float3(-69,-66,-4),float3(69,128,244),step(0,dir));
float3 edges=abs(farSide-p)/max(abs(dir),.00005);
float travel=min(min(edges.x,edges.y),min(edges.z,max(0.,EndDepth-StartDepth)));
float weight=smoothstep(0.,5.,travel)*smoothstep(4.,52.,StartDepth);
if(weight<.001)return 0;
float seed=HeightSeed.y;
// The time parameter wraps at exactly 128 game seconds. Both flow fields
// travel by a whole number of repeats on each axis within that interval.
float t=ClockWind.x/128.;
float2 scroll0=float2(1.,-45.)*t+float2(.347,.733)*seed;
float2 scroll1=float2(-2.,-99.)*t+float2(.917,.041)*seed;
float breeze=clamp(ClockWind.y,.3,1.9);
float intensity=saturate(ClockWind.z);
float gust=sin(6.2831853*(t*37.+seed))*.11+sin(6.2831853*(t*92.+seed*2.))*.083;
float lean=(.198+gust*.31)*breeze;
float2 impulse=Push.xy*max(0.,1.-abs(seed-Push.z)*10.);
float3 emitted=0.;
float remain=1.;
int samples=(Quiet>.5&&StartDepth<1710.)?12:6;
float dx=travel/float(samples);
float mip=clamp(log2(max(.001,StartDepth*.002)),0.,4.);
[loop]for(int i=0;i<samples;++i){
 float3 r=p+dir*(dx*(i+.5));
 float zz=max(r.z,0.);
 float e=saturate(zz*.0081);
 float u=smoothstep(-3.,7.,r.z)*(1.-smoothstep(165.,239.,zz));
 float2 flow=float2(r.x-.11*zz*gust,r.y-lean*zz);
 flow-=impulse*e;
 float2 s=float2(flow.x+.44*flow.y,zz+.25*flow.y);
 float4 a=Texture2DSampleLevel(FieldTex,FieldTexSampler,s*float2(.0031,.0021)+scroll0,mip);
 float2 delta=(a.rg-.5)*(8.+e*45.);
 float2 q=flow-delta;
 float2 crossFlow=float2(q.y-.61*q.x,zz+.22*q.x-delta.y);
 float4 b=Texture2DSampleLevel(FieldTex,FieldTexSampler,crossFlow*float2(.0069,.0038)+scroll1,mip+.23);
 float radial=length(q+float2(b.g-.5,b.r-.5)*e*7.);
 float baseRadius=34.+gust*14.;
 float border=baseRadius-radial-zz*.205+(a.b-.51)*(19.+e*49.)+(b.b-.5)*(14.+e*23.);
 float thermal=saturate((border+7.)/34.);
 float tongue=smoothstep(-8.,2.,border)*(1.-smoothstep(74.,149.,zz))*(1.-smoothstep(35.,54.,radial));
 float oxygen=saturate((thermal+.21*a.b-.023)*(.89+.22*b.a));
 float3 flame=lerp(float3(1.66,.084,.008),float3(3.3,.75,.042),smoothstep(.08,.48,oxygen));
 flame=lerp(flame,float3(6.6,3.1,.44),smoothstep(.47,.79,oxygen));
 flame=lerp(flame,float3(9.8,7.2,3.45),smoothstep(.71,1.,oxygen));
 float soot=smoothstep(.30,.79,.59*a.a+.41*b.a)*smoothstep(33.,116.,zz);
 soot*=1.-smoothstep(10.,39.+e*17.,radial);
 float3 ash=float3(.085,.088,.114)+float3(.62,.168,.021)*saturate(1.-zz/132.);
 float fire=tongue*(.031+.082*oxygen);
 float dark=soot*.0075*(.29+.71*saturate(Quiet));
 float depth=fire+dark;
 float absorb=1.-exp2(-u*dx*depth*1.4427);
 float3 color=(fire*flame*(.58+.42*intensity)+dark*ash)/max(.00001,depth);
 emitted+=color*(absorb*remain);
 remain*=1.-absorb;
}
float alpha=1.-remain;
return float4(min(emitted/max(alpha,.002),10.),saturate(alpha*weight));
""",-739,-172,u.CustomMaterialOutputType.CMOT_FLOAT4)
for alpha in (False,True):
    mask=node(u.MaterialExpressionComponentMask,-271,153 if alpha else -170)
    for key in 'rgba':mask.set_editor_property(key,alpha==(key=='a'))
    wire(fx,mask,'')
    prop(mask,u.MaterialProperty.MP_OPACITY if alpha else u.MaterialProperty.MP_EMISSIVE_COLOR)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('DRAFT READY field=T_Draft volume=M_Draft')
