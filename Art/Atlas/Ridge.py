"""Unreal PythonScript commandlet for distant terraces and natural snowfields.
Build in an isolated project beside the linear T_AtlasStrata.tga tile.
No previously compiled engine assets are edited.
"""
from pathlib import Path
import sys,hashlib
import unreal as u
sys.dont_write_bytecode=True
root='/Game/Finish'
texture='T_AtlasStrata'
title='M_AtlasRidge'
lib=u.MaterialEditingLibrary
eal=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
size=2048
assert not eal.does_asset_exist(root+'/'+title),'Atlas ridge already exists'
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
if not eal.does_asset_exist(root+'/'+texture):
    source=Path(__file__).resolve().with_name(texture+'.tga')
    assert source.stat().st_size==size*size*4+18
    assert hashlib.sha256(source.read_bytes()).hexdigest()=='e55d08d39340dd486e15e7724fa4b00c05584f38dc12c5724179b00b98ffba9f'
    task=u.AssetImportTask()
    fields={'filename':str(source),'destination_path':root,'automated':True,
            'replace_existing':False,'save':False}
    for key,value in fields.items():task.set_editor_property(key,value)
    tools.import_asset_tasks([task])
    tile=u.load_asset(root+'/'+texture)
    assert isinstance(tile,u.Texture2D)
    fields={'compression_settings':u.TextureCompressionSettings.TC_BC7,'srgb':False,
            'virtual_texture_streaming':False,'compression_no_alpha':False,
            'address_x':u.TextureAddress.TA_WRAP,'address_y':u.TextureAddress.TA_WRAP}
    for key,value in fields.items():tile.set_editor_property(key,value)
    assert eal.save_loaded_asset(tile,False)
else:tile=u.load_asset(root+'/'+texture)
assert isinstance(tile,u.Texture2D)
assert tile.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
assert not any(tile.get_editor_property(k) for k in ('virtual_texture_streaming','compression_no_alpha','srgb'))
assert all(tile.get_editor_property(k)==u.TextureAddress.TA_WRAP for k in ('address_x','address_y'))
if hasattr(u,'AssetCompilingManager'):
    cm=u.AssetCompilingManager
    if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'):cm.get().finish_all_compilation()
assert tile.blueprint_get_size_x()==tile.blueprint_get_size_y()==size
mat=tools.create_asset(title,root,u.Material,u.MaterialFactoryNew())
assert mat
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)
mat.set_editor_property('tangent_space_normal',False)
property_id=u.MaterialProperty
kind=u.CustomMaterialOutputType
one,two,three,four=kind.CMOT_FLOAT1,kind.CMOT_FLOAT2,kind.CMOT_FLOAT3,kind.CMOT_FLOAT4
def make(node,x,y,**options):
    obj=lib.create_material_expression(mat,node,x,y)
    assert obj
    for key,value in options.items():obj.set_editor_property(key,value)
    return obj
def custom(name,x,y,output,bindings,expression):
    inputs=[]
    for label in bindings:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',label)
        inputs.append(pin)
    node=make(u.MaterialExpressionCustom,x,y,description=name,inputs=inputs,output_type=output,code=expression)
    for label,v in bindings.items():
        prev,socket=v if isinstance(v,tuple) else (v,'')
        assert lib.connect_material_expressions(prev,socket,node,label),label
    return node
def put(node,prop):
    assert lib.connect_material_property(node,'',prop),prop
def mask(node,x,y,rgb):
    split=make(u.MaterialExpressionComponentMask,x,y)
    for k in 'rgba':split.set_editor_property(k,k in rgb)
    assert lib.connect_material_expressions(node,'',split,'')
    return split

color=make(u.MaterialExpressionVectorParameter,-2260,-82,
           parameter_name='Color',default_value=u.LinearColor(.35,.49,.65,1.))
uv=[make(u.MaterialExpressionTextureCoordinate,-2260,-1012+296*i,coordinate_index=i+1) for i in range(3)]
pos=make(u.MaterialExpressionWorldPosition,-1478,1079)
vertex=make(u.MaterialExpressionVertexNormalWS,-2230,603)
normal=make(u.MaterialExpressionVertexInterpolator,-1718,601)
assert lib.connect_material_expressions(vertex,'',normal,'')
fine=custom('Secondary continuous bedding',-1950,-844,two,dict(Q=uv[0]),r"""
// The angular seam differs by an integer turn count on both samples.
return float2(2.*Q.x+.67*Q.y,1.79*Q.y-Q.x)+float2(.19,.72);
""")
def tap(axis,y):
    node=make(u.MaterialExpressionTextureSample,-1501,y,texture=tile,
              sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    assert lib.connect_material_expressions(axis,'',node,'UVs')
    return node
primary=tap(uv[0],-1091)
accent=tap(fine,-678)
args=dict(Altitude=uv[1],Fold=uv[2],FaceN=normal,Bed=primary,Rain=(primary,'A'),
          Detail=accent,Stain=(accent,'A'))
relief=custom('Wind deposition on ledges and lee slopes',-1071,-678,four,args,r"""
float height=Altitude.x;
float style=Altitude.y;
float cavity=Fold.y;
float upward=saturate(FaceN.z);
float shade=.52*Bed.r+.25*Detail.r+.23*Detail.b;
float bands=.64*Bed.b+.24*Detail.b+.12*Stain;
float wet=.67*Rain+.33*Stain;
float width=fwidth(height);
[branch] if(style<2.5){
    // Snow clings to shoulders and fills concavities. Smooth low-frequency
    // changes in the snow line keep the underlying triangular ridges legible.
    float level=style<.5?14.9:style<1.5?26.:61.;
    float high=saturate(.5+(height-level)/max(24.,level*1.96));
    float frost=.27*high+.51*upward+.21*bands+.35*shade+.091*cavity;
    float crack=smoothstep(.215,.63,Bed.g+.18*Detail.g+.073*Stain);
    float powder=smoothstep(.363,.756,frost-.19*crack);
    float furrow=(1.-powder*.62)*(.89*crack+.16*Detail.g);
    float bump=.81*(shade-.5)+.45*(bands-.5)-.365*furrow+.214*powder;
    return float4(shade,powder,furrow,bump);
}
// Fading terrace courses at high incidence. Only the already static
// towers use this response. Windows and suspended machinery are separate.
float spacing=style<3.5?9.45:style<4.5?7.8:8.;
float depth=abs(frac(height/spacing+.5)-.5)*spacing;
float bevel=(1.-smoothstep(.16,.61+.34*width,depth))*(1.-smoothstep(.68,2.14,width));
float patina=saturate(.28*bands+.72*wet);
return float4(shade,patina,bevel,.175*(shade-.5)-.14*bevel);
""")
paint=dict(Tint=color,Altitude=uv[1],Fold=uv[2],Relief=relief,FaceN=normal)
base=custom('Layered blue ice, exposed slate and mineral deposits',-700,-951,three,paint,r"""
float style=Altitude.y;
float grey=Relief.x-.485;
float cover=Relief.y;
float joint=Relief.z;
float weight=Fold.x;
float cavity=Fold.y;
float3 coat=Tint;
[branch] if(style<2.5){
    float cap=saturate(.5*(Tint.r+Tint.g));
    float3 shale=lerp(float3(.042,.087,.146),float3(.137,.284,.422),cap);
    float3 crystal=float3(.18,.437,.539)*(.94+.6*grey);
    float3 bed=lerp(shale,crystal,saturate(.27+grey+.26*cap));
    float3 peak=float3(.742,.863,.962)*(.985+.36*grey);
    float preserve=saturate(.28+.35*cap+.62*cover-.49*joint);
    float3 ice=lerp(bed,peak,preserve);
    ice*=clamp(1.+.61*grey-.29*joint-.24*cavity,.36,1.26);
    // The far cirque is cooler and less granular than the near moraine.
    float amount=style>1.5?.59:.805;
    coat=lerp(Tint,ice,amount);
}else{
    float rust=style>3.5&&style<4.5?1.:0.;
    float3 haze=lerp(float3(.713,.857,.916),float3(1.12,.675,.442),rust);
    float3 wash=lerp(1.,haze,saturate(.63-cover)*.75);
    coat=Tint*wash*(1.02+.69*grey+.37*(cover-.5)-.24*joint-.17*cavity);
    coat*=.95+.14*saturate(FaceN.z);
}
return saturate(lerp(Tint,coat,weight));
""")
put(base,property_id.MP_BASE_COLOR)
law=custom('Roughness, metallic response and recess shadow',-704,-448,three,paint,r"""
float style=Altitude.y;
float weight=Fold.x;
float cavity=max(Fold.y,0.);
float rough=.49;
float metal=.0;
[branch] if(style<2.5){
    rough=.386+.335*Relief.y+.123*Relief.z-.23*(Relief.x-.5);
    metal=.025;
}else{
    float lee=style>5.5?.078:0.;
    rough=.602-.227*Relief.y+Relief.z*.126-lee;
    metal=.233;
}
float occlusion=saturate(1.-weight*(.31*cavity+.19*Relief.z));
return float3(lerp(.5,clamp(rough,.33,.91),weight),weight*metal,occlusion);
""")
for i,prop in enumerate([property_id.MP_ROUGHNESS,property_id.MP_METALLIC,property_id.MP_AMBIENT_OCCLUSION]):
    put(mask(law,-366,-442+221*i,'rgb'[i]),prop)
slope=custom('World slope across the original hard faces',-706,363,three,
             dict(FaceN=normal,PointCM=pos,Fold=uv[2],Height=relief),r"""
float3 n=normalize(FaceN);
float3 dx=ddx(PointCM)*.01;
float3 dy=ddy(PointCM)*.01;
float3 u=cross(dy,n);
float3 v=cross(n,dx);
float area=dot(dx,u);
float3 grad=ddx(Height.w)*u+ddy(Height.w)*v;
grad*=sign(area)/max(.00001,abs(area));
float gate=Fold.x*(1.-smoothstep(1.47,4.6,max(length(dx),length(dy))));
return normalize(n-clamp(grad,-.195,.195)*gate);
""")
put(slope,property_id.MP_NORMAL)
lib.recompile_material(mat)
assert eal.save_loaded_asset(mat,False)
u.log('ATLAS RIDGE READY taps=2')
