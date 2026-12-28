"""UE 5.9 PythonScript commandlet run from the Art folder containing T_Str_*.tga.
Builds a shared floor material and four linear BC7 maps. Does not replace existing art.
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
NAME=globals().get('LayerAsset','M_Strato')
MAPS=['T_Str_Celeste','T_Str_Ember','T_Str_Rime','T_Str_Lichen']
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Existing material'
def bring(TILE):
    src=HERE/(TILE+'.tga')
    assert src.stat().st_size==16777234,src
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
    
    return tex
all_maps=[bring(t) for t in MAPS]
tex=all_maps[0]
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

# Forward and deferred use a world normal. No tangent requirement on ISM cube faces.
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',False)
mat.set_editor_property('tangent_space_normal',False)
LIB.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
geom=node(u.MaterialExpressionVertexNormalWS,-2415,1120)
face=node(u.MaterialExpressionVertexInterpolator,-2119,1134)
wire(geom,face,'')
position=node(u.MaterialExpressionWorldPosition,-2374,-484)
uv=custom('Eight metre courses',[('P',position)],'return P.xy * .00125;',-2128,-332,u.CustomMaterialOutputType.CMOT_FLOAT2)
tile=node(u.MaterialExpressionTextureSampleParameter2D,-1780,-236,parameter_name='Surface',texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
wire(uv,tile,'UVs')
tint=vector('Color',(.23,.32,.43),-778)
finish=vector('Finish',(.524,.92,.18),560)
# Fade horizontal relief on side faces. Keep weathering aligned between stitched floor patches.
base=custom('Climate finish and trodden marks',
        [('Ink',tint),('Wear',(tile,'A')),('Grade',finish),('Ng',face),('P',position)],
        """float deck = smoothstep(.58, .94, abs(Ng.z));
float patina = .047 * sin(dot(P.xyz,float3(.00161,.00201,-.0013))) * sin(dot(P.xyz,float3(-.003,.00061,.00201)));
return saturate(Ink.rgb * max(.26, 1 + deck * (Wear - Grade.x) * 1.72 + patina));""",-750,-561)
prop(base,u.MaterialProperty.MP_BASE_COLOR)
normal=custom('Rebuild a world normal from slopes',
        [('Slopes',tile),('Grade',finish),('Ng',face)],
        """float3 n = normalize(Ng.xyz);
float2 xy = (Slopes.rg - .5) * Grade.y * smoothstep(.58,.94,abs(n.z));
return normalize(n + float3(xy,0));""",-840,1219)
prop(normal,u.MaterialProperty.MP_NORMAL)
rough=custom('Brushed finish',[('Atlas',tile),('Ng',face)],
              'return lerp(.68,clamp(Atlas.b,.165,.95),smoothstep(.58,.94,abs(Ng.z)));',-785,476,u.CustomMaterialOutputType.CMOT_FLOAT1)
prop(rough,u.MaterialProperty.MP_ROUGHNESS)
metal=custom('Alloy',[('Grade',finish)],'return Grade.b;',-790,114,u.CustomMaterialOutputType.CMOT_FLOAT1)
prop(metal,u.MaterialProperty.MP_METALLIC)
prop(scalar('Specular reflection',.43,1880),u.MaterialProperty.MP_SPECULAR)
LIB.recompile_material(mat)
if 'SilverLayer' in globals():
    SilverLayer.course(globals())
    LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('Strato CREATED 4 linear tiles and M_Strato')
