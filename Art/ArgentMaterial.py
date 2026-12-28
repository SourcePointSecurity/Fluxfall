"""Unreal PythonScript commandlet. Requires adjacent T_Argent.tga.
Only creates /Game/Finish/T_Argent and M_Argent. Existing materials are never edited.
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
TILE='T_Argent'
NAME='M_Argent'
src=HERE/(TILE+'.tga')
assert src.stat().st_size==16777234,src
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Refusing to overwrite an existing Argent material'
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
u.log('FLUX TWILL edge %d x %d'%(tex.blueprint_get_size_x(),tex.blueprint_get_size_y()))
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

# Painted knuckles, flex areas, sleeve fabric and metal share one packed texture.
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)
cloth=node(u.MaterialExpressionTextureSampleParameter2D,-1970,-45,parameter_name="Swatch",texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
tint=vector('Color',(.17,.22,.29),474)
weave=scalar('Weave',1.,735)
depth=scalar('Strength',1.,941)
rough=scalar('Roughness',.52,1167)
metal=scalar('Metal',.08,1320)
samples=[('Thread',cloth),('Brush',(cloth,'A')),('Weft',weave)]
base=custom('Yarn and enamel',samples+[('Dye',tint)],
            'float grain=lerp((Brush-.5)*.31,(Thread.b-.50)*.90,Weft);return saturate(Dye*(1.+grain));',-802,-182)
prop(base,u.MaterialProperty.MP_BASE_COLOR)
normal=custom('Warp, weft and machined grooves',samples+[('Depth',depth)],
              'float2 etch=float2(.048,.334)*(Brush-.5);float2 twill=(Thread.rg*2.-1.)*.42;return normalize(float3(lerp(etch,twill,Weft)*Depth,1.));',-775,187)
prop(normal,u.MaterialProperty.MP_NORMAL)
surface=custom('Roughness variation',samples+[('BaseR',rough)],
               'float variation=lerp((Brush-.5)*.38,(.5-Thread.b)*.27,Weft);return clamp(BaseR+variation,.17,.93);',-743,639,u.CustomMaterialOutputType.CMOT_FLOAT1)
prop(surface,u.MaterialProperty.MP_ROUGHNESS)
prop(metal,u.MaterialProperty.MP_METALLIC)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX MATERIAL BUILT M_Argent')
