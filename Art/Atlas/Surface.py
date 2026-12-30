"""Unreal PythonScript commandlet for the three Atlas solid landmarks.
Build in an isolated project beside the linear T_AtlasStrata.tga tile.
No previously compiled engine assets are edited.
"""
from pathlib import Path
import sys,hashlib
import unreal as u
sys.dont_write_bytecode=True
root='/Game/Finish'
texture='T_AtlasStrata'
title='M_AtlasSurface'
lib=u.MaterialEditingLibrary
eal=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
size=2048
source=Path(__file__).resolve().with_name(texture+'.tga')
assert source.stat().st_size==size*size*4+18
assert hashlib.sha256(source.read_bytes()).hexdigest()=='e55d08d39340dd486e15e7724fa4b00c05584f38dc12c5724179b00b98ffba9f'
assert not eal.does_asset_exist(root+'/'+title),'Atlas surface already exists'
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
if not eal.does_asset_exist(root+'/'+texture):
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
mat.set_editor_property('tangent_space_normal',True)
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

vertex=make(u.MaterialExpressionVertexColor,-2220,711)
power=make(u.MaterialExpressionVectorParameter,-2220,1036,
           parameter_name='Color',default_value=u.LinearColor(1.4,.31,.047,1.))
uv=[make(u.MaterialExpressionTextureCoordinate,-2220,-922+343*k,coordinate_index=k) for k in range(4)]
fabrics=dict(ST=uv[1],Domain=uv[2])
wide=custom('Cinder bed, cirque or waterworks',-1908,-753,two,fabrics,r"""
float span=Domain.x<.5?143.:(Domain.x<1.5?119.:52.);
return ST/span;
""")
short=custom('Dislocated secondary grain',-1908,-319,two,fabrics,r"""
float span=Domain.x<.5?54.:(Domain.x<1.5?48.:17.);
return float2(.85*ST.x+.54*ST.y,.85*ST.y-.54*ST.x)/span+float2(.19,.52);
""")
def tap(axis,y):
    node=make(u.MaterialExpressionTextureSample,-1533,y,texture=tile,
              sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    assert lib.connect_material_expressions(axis,'',node,'UVs')
    return node
coarse=tap(wide,-787)
detail=tap(short,-360)
recipe=dict(ST=uv[1],Domain=uv[2],Profile=uv[3],Bed=coarse,Wash=(coarse,'A'),Chip=detail,Vein=(detail,'A'))
weather=custom('Basalt breaks, glacial pressure and staggered hull strakes',-1110,-611,four,recipe,r"""
float tone=.59*Bed.r+.26*Chip.r+.15*Bed.b;
float width=max(fwidth(ST.x),fwidth(ST.y));
float cut=smoothstep(.166,.64,Bed.g+.22*Chip.g);
float strata=.71*Bed.b+.29*Chip.b;
float rise=Domain.y;
[branch] if(Domain.x<.5){
    // Both sections meet at the same heated shelf. Deposits and open
    // joints broaden its edge before the stream begins to shear downhill.
    float shelf=smoothstep(.13,.79,Profile.y+.31*(strata-.50)+.13*cut);
    float ember=lerp(Profile.x,1.,shelf);
    float seam=saturate(.82*cut+.31*Chip.g+.21*smoothstep(.61,.88,strata));
    float flux=saturate(.58+.67*(tone-.47)+.36*(Wash-.51)+.20*seam);
    float ht=.86*(tone-.48)+.44*(strata-.49)-.36*seam;
    return float4(tone,seam,ember*flux,ht);
}
[branch] if(Domain.x<1.5){
    float ridge=.49*strata+.30*tone+.21*Wash;
    float crystal=smoothstep(.21,.58,cut+.19*Vein)*Profile.x;
    float firn=smoothstep(.405,.81,ridge+.32*rise)*Profile.x;
    return float4(ridge,crystal,firn,(ridge-.47)*.82-crystal*.19+firn*.14);
}
// Local panel positions follow the moving hull or vane. Suppress both
// the joint and the shoulder when the lens cannot resolve the strake.
float2 period=float2(8.36,3.47);
float2 cells=ST/period;
cells.x+=floor(cells.y)*.41;
float2 edges=abs(frac(cells+.5)-.5)*period;
float d=min(edges.x,edges.y);
float fade=(1.-smoothstep(.36,1.22,width))*Profile.x;
float groove=(1.-smoothstep(.054,.19+.49*width,d))*fade;
float shoulder=(1.-smoothstep(.029,.13+.32*width,abs(d-.265)))*fade;
float chip=smoothstep(.57,.84,.53*Wash+.28*strata+.19*Vein);
float2 id=frac(floor(cells)*float2(.0837,.1152));
id+=dot(id,id.yx+9.12);
float lift=frac((id.x+id.y)*id.x)-.5;
float finish=saturate(tone+.33*fade*lift+.41*(Wash-.51)-.14*chip);
return float4(finish,groove,shoulder,(finish-.51)*.105-.096*groove+.045*shoulder);
""")

fields=dict(Pigment=vertex,Signal=(vertex,'A'),Domain=uv[2],Profile=uv[3],Facies=weather)
body=custom('Regional albedo and wetness',-699,-593,four,fields,r"""
float grit=Facies.x-.48;
float split=Facies.y;
float cover=Facies.z;
float up=saturate(Domain.y);
float3 paint=Pigment;
float rough=.48;
[branch] if(Domain.x<.5){
    float3 rock=Pigment*float3(1.14,.978,.898)*max(.39,1.08+1.23*grit-.35*split);
    float iron=saturate(.055+.57*grit+.06*up);
    float3 oxide=float3(.213,.069,.034)*iron;
    paint=lerp(rock+oxide,float3(.081,.013,.005),saturate(cover*1.93));
    rough=clamp(.755-.27*grit+.141*split-.26*cover,.40,.93);
}else if(Domain.x<1.5){
    float frost=Profile.x;
    float3 water=Pigment*float3(.78,.98,1.07)*max(.31,.98+.98*grit-.44*split);
    water+=float3(.005,.054,.108)*max(.0,.71+grit-.31*split);
    float3 glaze=lerp(water,float3(.778,.92,.947),cover*.48);
    float3 enamel=Pigment*(1.13+.59*grit);
    paint=lerp(enamel,glaze,frost);
    rough=clamp(.37+.15*frost+.16*cover+.11*split-.27*grit,.266,.725);
}else{
    // Cool deep paint and oxide below the cream service rail. The small
    // amount of diffuse lift keeps the underside readable at dusk.
    float3 hull=Pigment*float3(1.,1.13,1.23);
    hull+=sqrt(max(Pigment,0.))*.079;
    hull*=max(.51,1.05+.81*grit-.52*split+.29*cover);
    float scale=saturate(grit*.54+.022)*Profile.x;
    paint=lerp(hull,float3(.348,.127,.049),scale*.64);
    rough=clamp(.391-.21*grit+.167*split-.09*up-.042*cover,.276,.66);
}
return float4(saturate(lerp(paint,Pigment,Signal)),lerp(rough,.32,Signal));
""")
put(mask(body,-357,-578,'rgb'),property_id.MP_BASE_COLOR)
put(mask(body,-361,-376,'a'),property_id.MP_ROUGHNESS)
alloy=custom('Satin and patinated alloy',-695,-109,one,fields,r"""
float score=Domain.x<.5?.036:(Domain.x<1.5?lerp(.36,.052,Profile.x):.395+.086*Facies.z);
return max(.015,score*(1.-.89*Signal));
""")
put(alloy,property_id.MP_METALLIC)
emission=custom('Coal warmth, ice scatter and steady working lights',-694,245,three,dict(fields,PowerRGB=power),r"""
float3 shine=Pigment*Signal*2.;
[branch] if(Domain.x<.5){
    float peak=saturate((PowerRGB.r-1.02)*.96);
    float heat=saturate(Facies.z*(.915+.29*peak));
    float ember=Facies.y*Facies.z;
    float3 brick=float3(.225,.014,.003);
    float3 core=float3(1.21,.248,.016);
    float3 bed=lerp(brick,core,heat*heat);
    shine+=bed*heat+float3(.34,.061,.004)*ember*(.49+.51*peak);
}else if(Domain.x<1.5){
    float scatter=Profile.x*(.29+.71*Facies.x)*(1.-.72*Facies.y);
    shine+=float3(.007,.036,.068)*scatter;
}else{
    shine+=Pigment*(1.-Signal)*.039;
}
return shine;
""")
put(emission,property_id.MP_EMISSIVE_COLOR)
normal=custom('Filtered relief on the component tangent frame',-698,649,three,
              dict(FrameUV=uv[0],Relief=weather,Signal=(vertex,'A')),r"""
// RailArt puts the first texture coordinate in a 37.5 m tangent basis.
// Reconstruct physical slope from a smooth height field, damping facets
// near grazing incidence instead of creating sparkling bright edges.
float2 tx=ddx(FrameUV)*37.5;
float2 ty=ddy(FrameUV)*37.5;
float det=tx.x*ty.y-tx.y*ty.x;
float hx=ddx(Relief.w);
float hy=ddy(Relief.w);
float2 slope=float2(hx*ty.y-hy*tx.y,hy*tx.x-hx*ty.x);
float safe=sign(det)/max(abs(det),.001);
float fade=(1.-smoothstep(1.3,3.6,max(length(tx),length(ty))))*(1.-Signal);
return normalize(float3(-clamp(slope*safe,-.128,.128)*fade,1.));
""")
put(normal,property_id.MP_NORMAL)
lib.recompile_material(mat)
assert eal.save_loaded_asset(mat,False)
u.log('ATLAS SURFACE READY taps=2 linear=2048')
