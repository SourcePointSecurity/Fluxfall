"""Unreal PythonScript commandlet for the six optional operator finishes.

Requires all six 2048x2048 T_Outfit*.tga files created by WardrobeTiles.py
and /Game/Finish/T_Lacquer. Run inside an empty staging copy of Finish
with the lacquer present. Existing M_Wardrobe is never overwritten.
The original portrait and weapon shaders are left alone.
"""
import sys, struct
from pathlib import Path
import unreal as u

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
LIB=u.MaterialEditingLibrary
EAL=u.EditorAssetLibrary
TOOLS=u.AssetToolsHelpers.get_asset_tools()
DEST='/Game/Finish'
NAME='M_Wardrobe'
KINDS=('Cerulean','Gilt','Mangrove','Arcadia','Kintsugi','Ember')
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Wardrobe already baked. Refusing to overwrite.'
lacquer=u.load_asset(DEST+'/T_Lacquer')
assert isinstance(lacquer,u.Texture2D) and not lacquer.get_editor_property('srgb')

SIDE=2048
# The alpha channel stores metallic leaf coverage. All four channels are
# linear data, so use a wrap sampler and ordinary 2x2 averaging down to 1x1.
SETTINGS=(
    ('compression_settings',u.TextureCompressionSettings.TC_BC7),
    ('srgb',False),('virtual_texture_streaming',False),('compression_no_alpha',False),
    ('address_x',u.TextureAddress.TA_WRAP),('address_y',u.TextureAddress.TA_WRAP),
    ('lod_bias',0),('max_texture_size',0),('preserve_border',False),
    ('do_scale_mips_for_alpha_coverage',False),('flip_green_channel',False),
    ('mip_gen_settings',u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE),
)

def source_path(kind):
    source=HERE/('T_Outfit'+kind+'.tga')
    assert source.is_file() and source.stat().st_size-4*SIDE*SIDE in (18,44),source
    with source.open('rb') as infile:
        header=infile.read(18)
    assert header[:3]==b'\x00\x00\x02' and header[17]&15==8,source
    assert struct.unpack_from('<HHB',header,12)==(SIDE,SIDE,32),source
    return source

def import_pattern(source):
    target=DEST+'/'+source.stem
    create=not EAL.does_asset_exist(target)
    if create:
        task=u.AssetImportTask()
        for key,val in [('filename',str(source)),('destination_path',DEST),('automated',True),
                        ('replace_existing',False),('save',False)]:
            task.set_editor_property(key,val)
        TOOLS.import_asset_tasks([task])
    tex=u.load_asset(target)
    assert isinstance(tex,u.Texture2D),'Outfit texture import failed '+target
    if create:
        for key,val in SETTINGS:
            tex.set_editor_property(key,val)
        assert EAL.save_loaded_asset(tex,False)
    for key,val in SETTINGS:
        current=tex.get_editor_property(key)
        assert current==val,(target,key,current,val)
    return tex

# Preflight the complete set before creating any packages.
sources=[source_path(k) for k in KINDS]
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
patterns=[import_pattern(source) for source in sources]
if hasattr(u,'AssetCompilingManager'):
    cm=u.AssetCompilingManager
    if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'):
        cm.get().finish_all_compilation()
for kind,tex in zip(KINDS,patterns):
    w,h=tex.blueprint_get_size_x(),tex.blueprint_get_size_y()
    # The editor can briefly report an async checker texture. Accept that
    # only if the imported asset itself reports the correct dimensions.
    if w==h==32:
        registry=u.AssetRegistryHelpers.create_asset_data(tex)
        dims=str(registry.get_tag_value('Dimensions')).replace(' ','')
        assert dims==f'{SIDE}x{SIDE}',(kind,w,h,dims)
        u.log('FLUX WARDROBE '+kind+' temporary async texture, registry '+dims)
    else:
        assert w==h==SIDE,(kind,w,h)
    u.log(f'FLUX WARDROBE {kind} {SIDE}x{SIDE} BC7 linear, full averaged mip chain')

mat=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert mat
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)
mat.set_editor_property('tangent_space_normal',True)

def node(cls,x,y,**attrs):
    n=LIB.create_material_expression(mat,cls,x,y)
    assert n
    for key,val in attrs.items():n.set_editor_property(key,val)
    return n
def wire(a,b,pin,out=''):
    assert LIB.connect_material_expressions(a,out,b,pin),(out,pin)
def prop(n,k):
    assert LIB.connect_material_property(n,'',k),k
def vector(name,rgb,y):
    return node(u.MaterialExpressionVectorParameter,-1600,y,parameter_name=name,default_value=u.LinearColor(*rgb,1))
def custom(label,sources,code,x,y,typ=u.CustomMaterialOutputType.CMOT_FLOAT3):
    args=[]
    for key,_ in sources:
        entry=u.CustomInput()
        entry.set_editor_property('input_name',key)
        args.append(entry)
    n=node(u.MaterialExpressionCustom,x,y,description=label,inputs=args,output_type=typ,code=code)
    for key,src in sources:
        if isinstance(src,tuple):wire(src[0],n,key,src[1])
        else:wire(src,n,key)
    return n

# One shared contact texture plus a single packed normal / pigment / foil
# sample. Local UVs match the tangent basis on both gloves and portrait parts.
uv=node(u.MaterialExpressionTextureCoordinate,-2450,-774)
wear_uv=node(u.MaterialExpressionMultiply,-2140,-803,const_b=.375)
wire(uv,wear_uv,'A')
surface=vector('Surface',(.39,.06,.0),265)
base=vector('Color',(.005,.060,.135),-293)
dye=vector('Overprint',(.011,.54,.55),-72)
foil=vector('Foil',(.71,.93,1.),145)
pattern=node(u.MaterialExpressionVectorParameter,-2450,-403,parameter_name='Tailor',
             default_value=u.LinearColor(1.19,1.15,.96,1.))
p_uv=custom('Cloth repeat',[('Tex',uv),('Tailoring',pattern)],
            'return Tex*Tailoring.x+float2(.125,.24);',-2110,-513,u.CustomMaterialOutputType.CMOT_FLOAT2)
def sample(name,image,coord,y):
    n=node(u.MaterialExpressionTextureSampleParameter2D,-1620,y,parameter_name=name,texture=image,
           sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wire(coord,n,'UVs')
    return n
tile=sample('OutfitTile',patterns[0],p_uv,-621)
wear=sample('LacquerTile',lacquer,wear_uv,-985)
data=[('LocalUV',uv),('Tailoring',pattern),('Cut',surface),
      ('Loom',tile),('Leaf',(tile,'A')),('Grit',wear),('Chip',(wear,'A'))]
light_params=[('BaseDye',base),('Pigment',dye),('FoilDye',foil)]
# Distance filtering stabilizes the raised lines in the orbit view. Coarser
# mips retain the pattern. The normal and metal response fade independently.
common=r"""
float2 cm=LocalUV*25.;
float footprint=max(length(ddx(cm)),length(ddy(cm)));
float fine=1.-smoothstep(.088,.58,footprint);
float relief=1.-smoothstep(.18,1.21,footprint);
float coverage=saturate(Tailoring.z);
float cloth=saturate(Cut.b);
float gild=saturate(Leaf*coverage*(1.-.52*cloth));
float scrape=Chip*relief*(1.-cloth);
"""
albedo=custom('Dyed enamel, foil and wear',data+light_params,common+r"""
float3 body=lerp(BaseDye,Pigment,Loom.b*coverage);
float grain=(Grit.b-.5)*.31*fine;
float3 paint=lerp(body,FoilDye,gild);
float3 exposed=lerp(float3(.26,.32,.37),paint*.82,Cut.g);
return saturate(lerp(paint*(1.+grain),exposed,scrape*.35));
""",-931,-699)
prop(albedo,u.MaterialProperty.MP_BASE_COLOR)
normal=custom('Relief, twill and abrasion',data,common+r"""
float2 n=(Loom.xy*2.-1.)*Tailoring.y*relief*(.19+.81*coverage);
// Texture mips filter the weave. Independently fade each procedural stitch
// before it oscillates faster than half a cycle per screen pixel.
float2 phase=float2(cm.x+cm.y,cm.x-cm.y)*27.3;
float2 span=max(abs(ddx(phase)),abs(ddy(phase)));
float2 stitch=sin(phase)*(1.-smoothstep(1.35,3.14159,span));
n+=((Grit.xy*2.-1.)*float2(.342,.216)+cloth*stitch*.072)*fine;
return normalize(float3(n,1.));
""",-937,-296)
prop(normal,u.MaterialProperty.MP_NORMAL)
response=custom('Polished leaf and exposed metal',data,common+r"""
float rough=Cut.x+(.5-Grit.b)*fine*.28+.073*cloth;
float metal=saturate(Cut.y+scrape*.56);
return float2(clamp(rough-gild*.165-.051*scrape,.21,.91),saturate(lerp(metal,.83,gild*relief)));
""",-935,117,u.CustomMaterialOutputType.CMOT_FLOAT2)
for red,k,y in [(True,u.MaterialProperty.MP_ROUGHNESS,233),(False,u.MaterialProperty.MP_METALLIC,457)]:
    mask=node(u.MaterialExpressionComponentMask,-483,y,r=red,g=not red,b=False,a=False)
    wire(response,mask,'')
    prop(mask,k)
rim=node(u.MaterialExpressionFresnel,-1520,711)
edge=custom('Soft edge bounce',[('Dye',base),('EdgeLight',rim),('Cut',surface)],
            'return Dye*.018+(float3(.021,.043,.067)+sqrt(max(Dye,0.))*.089)*EdgeLight*(1.-.69*Cut.b);',-882,721)
prop(edge,u.MaterialProperty.MP_EMISSIVE_COLOR)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
# Validate the material interface used by FPatina::Apply, including the
# two default textures needed before runtime overrides are applied.
assert set(map(str,LIB.get_texture_parameter_names(mat)))=={'OutfitTile','LacquerTile'}
assert set(map(str,LIB.get_vector_parameter_names(mat)))=={'Color','Overprint','Foil','Surface','Tailor'}
for key,expected in [('OutfitTile',patterns[0]),('LacquerTile',lacquer)]:
    current=LIB.get_material_default_texture_parameter_value(mat,key)
    assert current and current.get_path_name()==expected.get_path_name(),key
for output in ('BASE_COLOR','NORMAL','METALLIC','ROUGHNESS','EMISSIVE_COLOR'):
    assert LIB.get_material_property_input_node(mat,getattr(u.MaterialProperty,'MP_'+output)),output
assert mat.get_editor_property('tangent_space_normal')
u.log('FLUX MATERIAL BUILT M_Wardrobe')

