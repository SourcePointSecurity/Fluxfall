"""Unreal PythonScript commandlet. Requires adjacent T_Lacquer.tga.
Only creates /Game/Finish/T_Lacquer and M_Lacquer. Existing materials are never edited.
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
TILE='T_Lacquer'
SQUAD=globals().get('LifelineWear',False)
NAME='M_LifelineWear' if SQUAD else 'M_Lacquer'
src=HERE/(TILE+'.tga')
if SQUAD:
    assert EAL.does_asset_exist(DEST+'/'+TILE),'Lifeline reuses the installed clothing tile'
else:
    assert src.stat().st_size==67108882,src
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Refusing to overwrite an existing Lacquer material'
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
# A rendering commandlet may still be holding a 1x1 streaming placeholder.
# Check the imported dimensions in the asset registry before runtime size.
dims=str(u.AssetRegistryHelpers.create_asset_data(tex).get_tag_value('Dimensions')).replace(' ','')
u.log('FLUX LACQUER source %s'%dims)
assert dims=='4096x4096' or tex.blueprint_get_size_x()==tex.blueprint_get_size_y()==4096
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

# All values use local centimetres. A single tangent-space texture serves
# the original 16 characters, close-range enemy rigs and equipped weapon finishes.
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)
texel=node(u.MaterialExpressionTextureCoordinate,-2110,-785)
uv=node(u.MaterialExpressionMultiply,-1840,-785,const_b=.375)
wire(texel,uv,'A')
glaze=node(u.MaterialExpressionTextureSampleParameter2D,-1480,-785,parameter_name='LacquerTile',texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
wire(uv,glaze,'UVs')
if SQUAD:
    # Per-face constants use all four procedural UV sets. Every face has
    # three independent vertices, so the values never bleed across panels.
    def stream(index):
        return node(u.MaterialExpressionTextureCoordinate,-2400,-400+index*195,coordinate_index=index)
    first,second,third=stream(1),stream(2),stream(3)
    flag=node(u.MaterialExpressionVertexColor,-2040,740)
    color=custom('Linear garment tint',[('RG',first),('BRough',second)],
                 'return float3(RG.xy,BRough.x);',-1610,-297)
    params=custom('Per-face finish',[('BRough',second),('AlloyRubber',third)],
                  'return float3(BRough.y,AlloyRubber.xy);',-1610,169)
else:
    color=vector('Color',(.17,.24,.35),-245)
    params=vector('Surface',(.42,.0,.0),170)
response=scalar('Relief',1.,471)
data=[('UV0',texel),('Sheet',glaze),('Wear',(glaze,'A')),('Cut',params)]
# A set of machine grooves, compressed seals or crosshatch is chosen in C++ by
# the underlying swatch. Fades before minification so the rotating parts stay quiet.
code=r"""
float2 cm=UV0*25.;
float width=max(.001,max(length(ddx(cm)),length(ddy(cm))));
float close=1.-smoothstep(.12,.58,width);
float visible=1.-smoothstep(.36,1.02,width);
float rubber=saturate(Cut.b);
float hatched=saturate(1.-Cut.g-rubber);
float2 diag=float2(cm.x-cm.y,cm.x+cm.y)*.316;
float2 net=frac(diag+.27)-.5;
float2 bands=1.-smoothstep(.016,.062+width*.06,abs(net));
float paint=max(bands.x,bands.y)*hatched;
float grip=(.5+.5*cos(6.2831853*(cm.y*.86+cm.x*.135)))*rubber;
float rake=(.5+.5*sin(6.2831853*(cm.y*.345+cm.x*.014)))*Cut.g;
"""
pigment=custom('Contact wear and enamel coat',data+[('Dye',color)],code+r"""
float breakup=(Sheet.b-.5)*.34+.04*(.5-rake)-.084*grip;
float3 clean=Dye*(1.+breakup*close-.107*paint*visible);
float3 exposed=lerp(float3(.255,.312,.341),Dye*.76,step(.5,Cut.g));
return saturate(lerp(clean,exposed,Wear*.49*visible*(1.-rubber)));
""",-920,-510)
if SQUAD:
    pigment=custom('Lamp has no diffuse response',[('BaseInk',pigment),('Lamp',(flag,'A'))],
                    'return BaseInk*(1.-Lamp);',-484,-525)
prop(pigment,u.MaterialProperty.MP_BASE_COLOR)
normals=custom('Tactile grooves and sanding',data+[('Depth',response)],code+r"""
float2 d=float2(0,0);
float2 slopes=sin(net*6.2831853)*bands;
d+=float2(slopes.x+slopes.y,slopes.y-slopes.x)*hatched*.41;
d+=float2(.038,.224)*rubber*sin(6.2831853*(cm.y*.86+cm.x*.135));
d+=float2(.007,.057)*Cut.g*cos(6.2831853*(cm.y*.345+cm.x*.014));
d+=(Sheet.rg*2.-1.)*float2(.42,.29);
return normalize(float3(d*Depth*close,1.));
""",-920,-80)
prop(normals,u.MaterialProperty.MP_NORMAL)
brdf=custom('Brush polish and exposed metal',data,code+r"""
float glint=Wear*visible*(1.-rubber);
float rough=Cut.r+(.5-Sheet.b)*.36*visible+(paint*.076+grip*.052-rake*.045)*close;
return float2(clamp(rough-glint*.075,.19,.92),saturate(Cut.g+glint));
""",-919,312,u.CustomMaterialOutputType.CMOT_FLOAT2)
if SQUAD:
    brdf=custom('Black metal masks specular on the unlit signal',[('Terms',brdf),('Lamp',(flag,'A'))],
                'return lerp(Terms.xy,float2(1.,1.),Lamp);',-681,489,u.CustomMaterialOutputType.CMOT_FLOAT2)
for red,p,y in [(True,u.MaterialProperty.MP_ROUGHNESS,260),(False,u.MaterialProperty.MP_METALLIC,497)]:
    mask=node(u.MaterialExpressionComponentMask,-455,y,r=red,g=not red,b=False,a=False)
    wire(brdf,mask,'')
    prop(mask,p)
# Restrained cool edge light preserves dark contours against the title set.
fres=node(u.MaterialExpressionFresnel,-1510,868)
edge=custom('Edge bounce',[('Dye',color),('EdgeLight',fres),('Cut',params)],
    'return Dye*.018+(float3(.021,.043,.067)+sqrt(max(Dye,0.))*.089)*EdgeLight*(1.-.69*Cut.b);',-901,828)
if SQUAD:
    edge=custom('Match the fourfold M_Signal lamp',[('Rim',edge),('Tint',color),('Lamp',(flag,'A'))],
                'return lerp(Rim,Tint*4.,Lamp);',-435,892)
prop(edge,u.MaterialProperty.MP_EMISSIVE_COLOR)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX MATERIAL BUILT '+NAME)
