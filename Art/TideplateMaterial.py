"""Unreal PythonScript commandlet. Create a new Tideplate parent and four mask textures.

Requires a linear 2048 /Game/Finish/T_Workshop and four adjacent 2048 T_Tide_*.tga files.
Use an isolated project. Existing material assets are never overwritten.
"""
import sys,struct
from pathlib import Path
import unreal as u
sys.dont_write_bytecode=True
BASE=Path(__file__).resolve().parent
DEST='/Game/Finish'
NAME='M_Tideplate'
SIZE=2048
CRESTS=('Hart','Crab','Drake','Chart')
HEADER=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,SIZE,SIZE,32,40)
TOOLS=u.AssetToolsHelpers.get_asset_tools()
LIB=u.MaterialEditingLibrary
EAL=u.EditorAssetLibrary
Props=u.MaterialProperty
ONE=u.CustomMaterialOutputType.CMOT_FLOAT1
TWO=u.CustomMaterialOutputType.CMOT_FLOAT2
RGB=u.CustomMaterialOutputType.CMOT_FLOAT3
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Existing Tideplate material preserved'
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
def verify(asset,size):
    assert isinstance(asset,u.Texture2D)
    assert not asset.get_editor_property('srgb') and not asset.get_editor_property('virtual_texture_streaming')
    assert not asset.get_editor_property('compression_no_alpha')
    assert asset.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
    assert all(asset.get_editor_property(k)==u.TextureAddress.TA_WRAP for k in ('address_x','address_y'))
    dims=(asset.blueprint_get_size_x(),asset.blueprint_get_size_y())
    authored=str(u.AssetRegistryHelpers.create_asset_data(asset).get_tag_value("Dimensions")).replace(' ','')
    assert dims==(size,size) or authored==('%dx%d'%(size,size)),(asset,dims,authored)
    return asset
def transfer(name):
    key='T_Tide_'+name
    path=BASE/(key+'.tga')
    if EAL.does_asset_exist(DEST+'/'+key):return verify(u.load_asset(DEST+'/'+key),SIZE)
    task=u.AssetImportTask()
    for k,v in [('filename',str(path)),('destination_path',DEST),('automated',True),('replace_existing',False),('save',False)]:
        task.set_editor_property(k,v)
    TOOLS.import_asset_tasks([task])
    tex=u.load_asset(DEST+'/'+key)
    assert tex,'Failed import '+key
    for k,v in [('compression_settings',u.TextureCompressionSettings.TC_BC7),
                ('srgb',False),('virtual_texture_streaming',False),('compression_no_alpha',False),
                ('address_x',u.TextureAddress.TA_WRAP),('address_y',u.TextureAddress.TA_WRAP)]:
        tex.set_editor_property(k,v)
    assert EAL.save_loaded_asset(tex,False)
    return verify(tex,SIZE)
# Check the entire set before importing any sheets.
for crest in CRESTS:
    path=BASE/('T_Tide_'+crest+'.tga')
    assert path.stat().st_size==len(HEADER)+4*SIZE*SIZE,path
    with path.open('rb') as source:
        assert source.read(len(HEADER))==HEADER,path
workshop=verify(u.load_asset(DEST+'/T_Workshop'),SIZE)
sheets=[transfer(k) for k in CRESTS]
mat=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert mat
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)

def node(cls,x,y,**properties):
    item=LIB.create_material_expression(mat,cls,x,y)
    assert item
    for k,v in properties.items():item.set_editor_property(k,v)
    return item
def connect(src,dst,pin,out=''):
    assert LIB.connect_material_expressions(src,out,dst,pin),(out,pin)
def output(src,property):
    assert LIB.connect_material_property(src,'',property),property
def vector(name,default,y):
    return node(u.MaterialExpressionVectorParameter,-2480,y,parameter_name=name,default_value=u.LinearColor(*default,1))
def scalar(name,default,y):
    return node(u.MaterialExpressionScalarParameter,-2120,y,parameter_name=name,default_value=default)
def custom(name,args,code,x,y,typ=RGB):
    ports=[]
    for k,item in args:
        pin=u.CustomInput();pin.set_editor_property('input_name',k);ports.append(pin)
    expr=node(u.MaterialExpressionCustom,x,y,description=name,inputs=ports,output_type=typ,code=code)
    for k,item in args:
        if isinstance(item,tuple):connect(item[0],expr,k,item[1])
        else:connect(item,expr,k)
    return expr

coord=node(u.MaterialExpressionTextureCoordinate,-2490,-1480)
cut=vector('CutProfile',(1,.14,0),-1210)
tags=node(u.MaterialExpressionVertexColor,-2490,-1010)
color=vector('Color',(.019,.097,.063),-850)
foil=vector('Foil',(.42,.89,.72),-625)
bare=vector('Substrate',(.08,.09,.12),-405)
alloy=vector('Alloy',(.39,.45,.5),-195)
trim=vector('TideInk',(.94,.74,.4),35)
drive=vector('TideDrive',(0.,-1000.,0.),278)
finish=scalar('Finish',20.,-919)
depth=scalar('WorkshopDepth',1.,-719)
seal=scalar('TideSeal',0.,-519)
timer=node(u.MaterialExpressionTime,-2100,230)

# The sheet and machining remain local to the animated part. Counter-shear the
# repeating lattice when sampling so the engraving follows the receiver axes.
uv=custom('Registration in receiver centimetres',[('LocalUV',coord),('Mill',cut)],r"""
float2 q=LocalUV*25.;
float2 mark=q*float2(.081,.099)*(.91+.09*Mill.x)+float2(.25+.093*Mill.z,.25);
mark.x+=.052*Mill.y*q.y-.5*mark.y;
return mark;
""",-2050,-1520,TWO)
grain_uv=node(u.MaterialExpressionMultiply,-1990,-1168,const_b=2.)
connect(coord,grain_uv,'A')
stencil=node(u.MaterialExpressionTextureSampleParameter2D,-1548,-1575,parameter_name='TideStencil',texture=sheets[0],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
grain=node(u.MaterialExpressionTextureSampleParameter2D,-1538,-1173,parameter_name='WorkshopTile',texture=workshop,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
connect(uv,stencil,'UVs');connect(grain_uv,grain,'UVs')
common=[('LocalUV',coord),('PrintRGB',stencil),('Tags',tags),('Grain',grain),('StyleID',finish),('Seal',seal)]
spec=custom('Registration mask and metal exposure',common+[('ToolAlpha',(grain,'A'))],r"""
float cutout=saturate(Tags.r+.35*Tags.g);
float paint=step(.5,StyleID)*(1.-cutout);
float hatch=saturate(PrintRGB.b);
float scrape=saturate((ToolAlpha-.53)*2.2+.46*Tags.b);
float rubbed=saturate(Tags.r+paint*.62*scrape*scrape);
float inlay=paint*hatch;
return lerp(float3(inlay,rubbed,paint),float3(Tags.r,.06,1.),Seal);
""",-1020,-1280)
tone=custom('Cold enamel, warm incisions and polished bevels',common+[('Mask',spec),('BodyInk',color),('PrintInk',foil),('BareInk',bare),('AlloyInk',alloy),('EdgeInk',trim)],r"""
float3 ground=lerp(BareInk.rgb,BodyInk.rgb,Mask.b);
float3 edge=lerp(PrintInk.rgb,EdgeInk.rgb,.72*smoothstep(.68,.95,PrintRGB.b));
float3 printColor=lerp(ground,edge,saturate(Mask.r*.96));
float3 metalColor=lerp(printColor,AlloyInk.rgb,Mask.g);
float value=1.+.139*(Grain.b-.5);
float3 plate=lerp(BodyInk.rgb*.35,BodyInk.rgb,smoothstep(.0,.32,Tags.r));
plate=lerp(plate,EdgeInk.rgb,smoothstep(.33,.6,Tags.r));
plate=lerp(plate,PrintInk.rgb,smoothstep(.67,.97,Tags.r));
return saturate(value*lerp(metalColor,plate,Seal));
""",-401,-1051)
normal=custom('Inscribed grooves, sanded nickel and checked grips',common+[('Depth',depth),('Mask',spec)],r"""
float2 q=LocalUV*25.;
float width=max(length(ddx(q)),length(ddy(q)));
float nearFade=1.-smoothstep(.035,.18,width);
float fine=1.-smoothstep(.09,.22,width);
float2 slope=PrintRGB.rg*2.-1.;
slope.y-=.49*slope.x;
float2 machined=(Grain.rg*2.-1.)*.118;
float2 rib=sin(float2(q.x+q.y,q.x-q.y)*10.4)*.11;
float2 tooling=lerp(machined,rib,Tags.g*(1.-Seal))*fine;
float2 raised=slope*(.395*nearFade)*Mask.b*(1.-Seal);
return normalize(float3((tooling+raised)*Depth,1.));
""",-445,352)
rough=custom('Waxed steel and mirror-polished wire',common+[('Mask',spec)],r"""
float value=.374+.17*(.54-Grain.b)+.081*Tags.b-.141*Mask.r;
value=lerp(value,.313,Mask.g);
value=lerp(value,.642,Tags.g*(1.-Seal));
return clamp(value,.173,.82);
""",-435,-47,ONE)
metal=custom('Inlaid brass and engraved trophy edges',[('Tags',tags),('Mask',spec),('Seal',seal)],r"""
float metallic=saturate(.24+.62*Mask.r+.55*Mask.g)*(1.-Tags.g);
return lerp(metallic,.62+.27*Tags.r,Seal);
""",-405,-360,ONE)
react=custom('Tide line follows the last shot, with accessibility strength',common+[
                     ('PrintA',(stencil,'A')),('ClockSeconds',timer),('Rate',drive),('Spark',foil),('Mask',spec)],r"""
float2 p=LocalUV*25.;
float k=max(0.,StyleID-20.);
float motion=saturate(Rate.x);
float idle=motion*ClockSeconds*(1.4+.29*k);
float trail=.5+.5*sin(idle-p.x*.41+p.y*.24+k*1.73);
float edge=trail*trail;
float delay=max(0.,ClockSeconds-Rate.y)-saturate((p.x+10.)/54.)*.131;
float shot=step(0.,delay)*exp2(-13.*max(0.,delay))*saturate(Rate.z)*motion;
float channel=lerp(PrintA*Mask.b*(1.-Mask.g),Tags.g,Seal);
float lift=.042+motion*(.128*edge*edge)+shot*.59;
return Spark.rgb*channel*lift;
""",-501,730)
for src,prop in ((tone,Props.MP_BASE_COLOR),(rough,Props.MP_ROUGHNESS),(metal,Props.MP_METALLIC),
                 (normal,Props.MP_NORMAL),(react,Props.MP_EMISSIVE_COLOR)):
    output(src,prop)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log(f'TIDEPLATE MATERIAL built 1 parent 4 linear BC7 sheets {SIZE}')
