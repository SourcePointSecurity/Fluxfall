"""UE PythonScript commandlet for M_Highcourt and its seven linear BC7
textures. Generate T_Highcourt*.tga with HighcourtFinish.py first.
Only missing assets are created. Existing imports retain their settings.
"""
from pathlib import Path
import struct,sys
import unreal as u
sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parent
DEST='/Game/Finish'
TOOLS=u.AssetToolsHelpers.get_asset_tools()
EAL=u.EditorAssetLibrary
spec=[
    ('compression_settings',u.TextureCompressionSettings.TC_BC7),('srgb',False),
    ('virtual_texture_streaming',False),('compression_no_alpha',False),
    ('address_x',u.TextureAddress.TA_WRAP),('address_y',u.TextureAddress.TA_WRAP)]
def ingest(label,dim):
    key='T_Highcourt'+label
    source=ROOT/(key+'.tga')
    assert source.stat().st_size==dim*dim*4+18
    with source.open('rb') as f:
        assert struct.unpack_from('<HHBB',f.read(18),12)==(dim,dim,32,40)
    name=DEST+'/'+key
    if not EAL.does_asset_exist(name):
        task=u.AssetImportTask()
        for attr,val in [('filename',str(source)),('destination_path',DEST),('automated',True),
                         ('replace_existing',False),('save',False)]:
            task.set_editor_property(attr,val)
        TOOLS.import_asset_tasks([task])
        tex=u.load_asset(name)
        assert isinstance(tex,u.Texture2D),'Unable to import '+name
        for attr,val in spec:tex.set_editor_property(attr,val)
        assert EAL.save_loaded_asset(tex,False)
    else:tex=u.load_asset(name)
    assert isinstance(tex,u.Texture2D),name
    for attr,val in spec:assert tex.get_editor_property(attr)==val,(name,attr)
    return tex
tiles=[('',4096)]+[('_'+name,2048) for name in ('Cinder','Arc','Brine','Sun','Void','Rime')]
resources=[ingest(*entry) for entry in tiles]
if hasattr(u,'AssetCompilingManager'):
    cm=u.AssetCompilingManager
    if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'):cm.get().finish_all_compilation()
for tex,(name,dim) in zip(resources,tiles):
    width,height=tex.blueprint_get_size_x(),tex.blueprint_get_size_y()
    # Resource can still be a checkerboard proxy during first async DDC build.
    assert width==height and width in (32,dim),(name,width,height)
    u.log('FLUX HIGHCOURT %s source %d, editor resource %d x %d'%(name,dim,width,height))

LIB=u.MaterialEditingLibrary
PROP=u.MaterialProperty
TYPE=u.CustomMaterialOutputType
NAME='M_Highcourt'
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Existing Highcourt material left alone.'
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
# UVs live on the moving component. Nominal press pitch 96 cm per unit,
# embellishment approximately 42 cm per repeat on a standard-size boss.
uv=node(u.MaterialExpressionTextureCoordinate,-2460,-236)
scale=node(u.MaterialExpressionMultiply,-2180,13,const_b=2.25)
connect(uv,scale,'A')
def tile(x,y,label,tex,pin):
    sampler=node(u.MaterialExpressionTextureSampleParameter2D,x,y,parameter_name=label,
        texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    connect(pin,sampler,'UVs')
    return sampler
stock=tile(-1840,-416,'Press',resources[0],uv)
foil=tile(-1840,22,'Die',resources[1],scale)
v=node(u.MaterialExpressionVertexColor,-1740,466)
fres=node(u.MaterialExpressionFresnel,-1750,759)
bind=[('BodyUV',uv),('PlateTex',stock),('Scuff',(stock,'A')),('DieTex',foil),('Leaf',(foil,'A')),('Dye',v),('Code',(v,'A'))]
# Vertex alpha is an eight-position finish selector. All ordinary faces
# share one material section. Warning lamps have distinct live sections.
common=r"""
float pitchCm=96.*max(length(ddx(BodyUV)),length(ddy(BodyUV)));
float micro=1.-smoothstep(.12,1.89,pitchCm);
float detail=1.-smoothstep(.36,5.8,pitchCm);
float stamp=1.-smoothstep(.67,7.4,pitchCm);
float kind=floor(8.*Code+.5);
float shell=1.-step(.5,abs(kind));
float ridge=1.-step(.5,abs(kind-1.));
float dark=1.-step(.5,abs(kind-2.));
float metal=1.-step(.5,abs(kind-3.));
float optic=1.-step(.5,abs(kind-4.));
float cloth=1.-step(.5,abs(kind-5.));
float tusk=1.-step(.5,abs(kind-6.));
float steel=1.-step(.5,abs(kind-7.));
float stampWeight=(shell*.83+cloth+ridge*.62+metal*.24+optic*.43+tusk*.18)*stamp;
float wear=Scuff*detail*(1.-optic-.89*cloth-.78*tusk);
float gloss=(PlateTex.b-.5)*detail;
float inlay=Leaf*stampWeight;
float press=(.35*metal+.59*dark+.86*shell+.55*ridge+.94*steel+.16*tusk);
"""
paint(PROP.MP_BASE_COLOR,'Enamel, brocade and gilt inlay',bind,common+r"""
float grain=.77+.57*DieTex.b;
float3 base=Dye*(1.05+gloss*.43*(1.-.64*optic))*lerp(1.,grain,stampWeight);
float3 silver=lerp(float3(.39,.47,.54),float3(.086,.109,.13),dark);
float3 gold=lerp(float3(.89,.55,.173),saturate(Dye*1.28+.27),metal+.53*optic);
float3 patina=lerp(base,silver,wear*(.51-.17*metal));
return saturate(lerp(patina,gold,saturate(inlay*(.72+.19*cloth))));
""",-867)
paint(PROP.MP_NORMAL,'Pressed and engraved relief',bind,common+r"""
float2 bevel=(PlateTex.rg*2.-1.)*(.12+.47*press);
float2 carving=(DieTex.rg*2.-1.)*stampWeight*.51;
return normalize(float3((bevel+carving)*(.23+.77*micro),1.));
""",-444)
paint(PROP.MP_ROUGHNESS,'Combed, hammered, polished, glazed',bind,common+r"""
return clamp(.399+.171*dark+.22*cloth+.074*tusk-.152*optic-.123*metal
             -.054*steel-.16*gloss-.079*wear-.12*inlay,.137,.776);
""",-71,TYPE.CMOT_FLOAT1)
paint(PROP.MP_METALLIC,'Alloy below enamel',bind,common+r"""
float steelBase=.47*shell+.54*ridge+.38*dark+.87*metal+.18*optic+.025*cloth+.078*tusk+.76*steel;
return saturate(steelBase+wear*.26+inlay*(.34+.29*cloth));
""",298,TYPE.CMOT_FLOAT1)
paint(PROP.MP_EMISSIVE_COLOR,'Rim reflection and faceted glass',bind+[('Edge',fres)],common+r"""
float3 rim=float3(.023,.041,.055)+.129*sqrt(max(Dye,0.));
float glaze=.085+.373*optic+.053*inlay+.29*optic*inlay;
return Dye*glaze+rim*Edge*(.64+.77*metal+1.52*optic);
""",712)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX MATERIAL BUILT M_Highcourt with seven BC7 finish tiles')
