"""Unreal PythonScript commandlet. Requires adjacent T_Galleria.tga.
Only creates /Game/Finish/T_Galleria and M_Galleria. Existing materials are never edited.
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
TILE='T_Galleria'
NAME=globals().get('LayerAsset','M_Galleria')
src=HERE/(TILE+'.tga')
assert src.stat().st_size==16777234,src
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Refusing to overwrite an existing Galleria material'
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
u.log('FLUX WEAR edge %d x %d'%(tex.blueprint_get_size_x(),tex.blueprint_get_size_y()))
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

# Shared opaque vertex-paint surface. One texture for all four relief kits.
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)
v=node(u.MaterialExpressionVertexColor,-2048,0)
atlas=node(u.MaterialExpressionTextureSampleParameter2D,-2048,317,parameter_name="Relief",texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
detail=scalar('Relief depth',.26,1250)
base=custom('Light abrasion on linear paint',[('Tint',v),('Wear',(atlas,'A'))],
            'return saturate(Tint * (0.65 + Wear * 0.61));',-908,-221)
prop(base,u.MaterialProperty.MP_BASE_COLOR)
glow=custom('Wayfinding light mask',[('Ink',v),('LightMask',(v,'A'))],
            'return 2.0 * Ink * LightMask;',-742,120)
prop(glow,u.MaterialProperty.MP_EMISSIVE_COLOR)
normal=custom('Rounded tangent detail',[('Slopes',atlas),('Depth',detail)],
              'return normalize(float3((Slopes.rg * 2 - 1) * Depth,1.));',-724,614)
prop(normal,u.MaterialProperty.MP_NORMAL)
rough=custom('Satin wear',[('Relief',atlas)],
             'return clamp(Relief.b,0.24,0.86);',-715,826,u.CustomMaterialOutputType.CMOT_FLOAT1)
prop(rough,u.MaterialProperty.MP_ROUGHNESS)
prop(scalar('Metal component',.19,1540),u.MaterialProperty.MP_METALLIC)
prop(scalar('Specular reflection',.42,1670),u.MaterialProperty.MP_SPECULAR)
LIB.recompile_material(mat)
if 'SilverLayer' in globals():
    SilverLayer.armor(globals())
    LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX MATERIAL BUILT M_Galleria')
