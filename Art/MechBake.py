"""Unreal PythonScript commandlet, next to T_MechPlate.tga.

Creates only /Game/Finish/M_MechPlate and /Game/Finish/T_MechPlate.
The armor's vertex colors are already linear. Alpha marks static lamps.
Live warning lights use their own existing M_Signal material slots.
"""
from pathlib import Path
import struct,sys
import unreal as u
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
SOURCE=HERE/'T_MechPlate.tga'
DEST='/Game/Finish'
TILE='T_MechPlate'
NAME='M_MechPlate'
TOOLS=u.AssetToolsHelpers.get_asset_tools()
LIB=u.MaterialEditingLibrary
EAL=u.EditorAssetLibrary
PROP=u.MaterialProperty
TYPE=u.CustomMaterialOutputType
assert SOURCE.stat().st_size==67108882
with SOURCE.open('rb') as source:
    assert struct.unpack_from('<HHBB',source.read(18),12)==(4096,4096,32,40)
assert not EAL.does_asset_exist(DEST+'/'+NAME),'MechPlate already built. Existing material left alone.'
spec=[
    ('compression_settings',u.TextureCompressionSettings.TC_BC7),('srgb',False),
    ('virtual_texture_streaming',False),('compression_no_alpha',False),
    ('address_x',u.TextureAddress.TA_WRAP),('address_y',u.TextureAddress.TA_WRAP)]
if not EAL.does_asset_exist(DEST+'/'+TILE):
    task=u.AssetImportTask()
    for key,val in [('filename',str(SOURCE)),('destination_path',DEST),('automated',True),
                    ('replace_existing',False),('save',False)]:
        task.set_editor_property(key,val)
    TOOLS.import_asset_tasks([task])
    tex=u.load_asset(DEST+'/'+TILE)
    assert isinstance(tex,u.Texture2D),'Unable to import MechPlate'
    for key,val in spec:tex.set_editor_property(key,val)
    assert EAL.save_loaded_asset(tex,False)
else:
    tex=u.load_asset(DEST+'/'+TILE)
assert isinstance(tex,u.Texture2D)
for key,val in spec:assert tex.get_editor_property(key)==val,key
if hasattr(u,'AssetCompilingManager'):
    cm=u.AssetCompilingManager
    if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'):cm.get().finish_all_compilation()
width,height=tex.blueprint_get_size_x(),tex.blueprint_get_size_y()
# The editor may still be showing a 32px proxy during asynchronous BC7
# compression. The rendered combat trial checks the finished texture.
assert width==height and width in (32,4096),(width,height)
u.log('FLUX MECH 4096x4096 source, editor resource %d x %d'%(width,height))
mat=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert mat
for key,val in [('blend_mode',u.BlendMode.BLEND_OPAQUE),
                ('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT),
                ('two_sided',False),('tangent_space_normal',True)]:
    mat.set_editor_property(key,val)
def node(cls,x,y,**attrs):
    item=LIB.create_material_expression(mat,cls,x,y)
    assert item
    for key,val in attrs.items():item.set_editor_property(key,val)
    return item
def connect(src,dst,pin):
    src,out=src if isinstance(src,tuple) else (src,'')
    assert LIB.connect_material_expressions(src,out,dst,pin),pin
def paint(target,label,sources,code,y,typ=TYPE.CMOT_FLOAT3):
    pins=[]
    for key,_ in sources:
        pin=u.CustomInput();pin.set_editor_property('input_name',key)
        pins.append(pin)
    op=node(u.MaterialExpressionCustom,-710,y,description=label,inputs=pins,output_type=typ,code=code)
    for key,source in sources:connect(source,op,key)
    assert LIB.connect_material_property(op,'',target),label
# The common EscortMetal tangent projection is local to the moving part.
# One UV unit is 24cm, the plate repeats after four units.
uv=node(u.MaterialExpressionTextureCoordinate,-2260,-272)
scale=node(u.MaterialExpressionMultiply,-2030,-272,const_b=.25)
connect(uv,scale,'A')
sample=node(u.MaterialExpressionTextureSampleParameter2D,-1670,-272,parameter_name='Plate',
            texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
connect(scale,sample,'UVs')
v=node(u.MaterialExpressionVertexColor,-1680,218)
fres=node(u.MaterialExpressionFresnel,-1700,720)
bind=[('BodyUV',uv),('SurfaceTile',sample),('AlloyMask',(sample,'A')),('Dye',v),('Lamp',(v,'A'))]
common=r"""
float pitchCm=24.*max(length(ddx(BodyUV)),length(ddy(BodyUV)));
float micro=1.-smoothstep(.22,1.85,pitchCm);
float detail=1.-smoothstep(.6,4.9,pitchCm);
float clearcoat=1.-step(.34,Lamp);
float polish=SurfaceTile.b-.5;
float wear=AlloyMask*detail*clearcoat;
float tone=max(Dye.r,max(Dye.g,Dye.b));
float ferrite=smoothstep(.11,.5,tone);
float dark=1.-smoothstep(.019,.087,tone);
"""
paint(PROP.MP_BASE_COLOR,'Enamel, contact wear and clipped bolt heads',bind,common+r"""
float3 enamel=Dye*(1.04+.49*polish*detail);
float3 metal=lerp(float3(.131,.163,.181),float3(.436,.502,.566),ferrite);
return saturate(lerp(enamel,metal,.67*wear*(1.-dark*.41)));
""",-710)
paint(PROP.MP_NORMAL,'Stamped steel and brushed grain',bind,common+r"""
float2 slope=(SurfaceTile.rg*2.-1.)*float2(.49,.49);
return normalize(float3(slope*(.21+.79*micro)*clearcoat,1.));
""",-337)
paint(PROP.MP_ROUGHNESS,'Satin polish inside the cut',bind,common+r"""
return clamp(.424+.145*dark-.093*ferrite-.197*polish*detail-.079*wear,.218,.76);
""",8,TYPE.CMOT_FLOAT1)
paint(PROP.MP_METALLIC,'Steel beneath fired paint',bind,common+r"""
return saturate((.43+.19*ferrite+.41*wear-.17*dark)*clearcoat);
""",288,TYPE.CMOT_FLOAT1)
paint(PROP.MP_EMISSIVE_COLOR,'Backlighting and fixed marker lamps',bind+[('Edge',fres)],common+r"""
float3 rim=(float3(.021,.037,.047)+.103*sqrt(max(Dye,0.)))*Edge;
return lerp(Dye*1.87,Dye*.071+rim,clearcoat);
""",597)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX MATERIAL BUILT M_MechPlate')
