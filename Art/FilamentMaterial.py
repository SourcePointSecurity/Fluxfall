"""Create the two dual-density materials used in the suit preview.
Run in a copy with the two fresh procedural TGA fields adjacent.
"""
from pathlib import Path
import unreal as u
HOME=Path(__file__).resolve().parent
DEST='/Game/Finish'
TOOLS=u.AssetToolsHelpers.get_asset_tools()
EDIT=u.MaterialEditingLibrary
LIB=u.EditorAssetLibrary
TYPE=u.CustomMaterialOutputType
P=u.MaterialProperty
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
def build(key,res,woven):
    material_name='M_'+key
    filename='T_'+key
    assert not LIB.does_asset_exist(DEST+'/'+material_name)
    path=HOME/(filename+'.tga')
    assert path.stat().st_size==res*res*4+18
    src=DEST+'/'+filename
    if not LIB.does_asset_exist(src):
        task=u.AssetImportTask()
        for a,b in (('filename',str(path)),('destination_path',DEST),('automated',True),
                    ('replace_existing',False),('save',False)):task.set_editor_property(a,b)
        TOOLS.import_asset_tasks([task])
    tex=u.load_asset(src)
    assert isinstance(tex,u.Texture2D)
    for a,b in (('compression_settings',u.TextureCompressionSettings.TC_BC7),
                ('srgb',False),('virtual_texture_streaming',False),('compression_no_alpha',False),
                ('address_x',u.TextureAddress.TA_WRAP),('address_y',u.TextureAddress.TA_WRAP)):
        tex.set_editor_property(a,b)
    assert LIB.save_loaded_asset(tex,False)
    reported=str(u.AssetRegistryHelpers.create_asset_data(tex).get_tag_value('Dimensions')).replace(' ','')
    assert (tex.blueprint_get_size_x(),tex.blueprint_get_size_y())==(res,res) or reported==f'{res}x{res}',reported
    assert not tex.get_editor_property('srgb') and tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
    material=TOOLS.create_asset(material_name,DEST,u.Material,u.MaterialFactoryNew())
    assert material
    material.set_editor_property('two_sided',woven)
    material.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
    material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
    def make(cls,x,y,**settings):
        m=EDIT.create_material_expression(material,cls,x,y)
        assert m
        for a,b in settings.items():m.set_editor_property(a,b)
        return m
    def link(src,dst,key,output=''):
        assert EDIT.connect_material_expressions(src,output,dst,key),(key,output)
    uv=make(u.MaterialExpressionTextureCoordinate,-2200,-650,coordinate_index=0,
            u_tiling=1. if woven else 2.7,v_tiling=1. if woven else 2.7)
    tint=make(u.MaterialExpressionVertexColor,-1700,0)
    atlas=make(u.MaterialExpressionTextureSample,-1700,-650,texture=tex,
        sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    link(uv,atlas,'UVs')
    def prop(key,label,inputs,script,y,scalar=False):
        pins=[]
        for name,_,_ in inputs:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',name)
            pins.append(pin)
        expr=make(u.MaterialExpressionCustom,-780,y,description=label,inputs=pins,code=script,
            output_type=TYPE.CMOT_FLOAT1 if scalar else TYPE.CMOT_FLOAT3)
        for name,src,output in inputs:link(src,expr,name,output)
        assert EDIT.connect_material_property(expr,'',key),key
    grain=[('Etch',atlas,''),('DepthCode',atlas,'A')]
    color=[('Enamel',tint,''),('Lit',tint,'A')]
    prop(P.MP_BASE_COLOR,'Dyed jacquard' if woven else 'Brushed alloy',grain+color,
         'float glaze=saturate(Etch.b*1.2+DepthCode*.17); return Enamel*lerp(.45+glaze*.64,1.,Lit);',-1100)
    prop(P.MP_NORMAL,'Relief',grain,'float2 d=(Etch.rg-.5)*'+('1.72' if woven else '1.48')+
         '; return normalize(float3(d,1.));',-810)
    prop(P.MP_ROUGHNESS,'Warp and weft' if woven else 'Hammer polish',grain,
         'return clamp(.82-.23*DepthCode-.053*Etch.b,.48,.84);' if woven else
         'return clamp(.87-.52*Etch.b-.22*DepthCode,.23,.74);',-480,True)
    prop(P.MP_METALLIC,'Thread' if woven else 'Ceramic topcoat',grain,
          'return .075+.09*Etch.b;' if woven else 'return saturate(.27+.38*Etch.b);',-150,True)
    prop(P.MP_EMISSIVE_COLOR,'Three progression channels',color,'return Enamel*Lit*1.72;',180)
    EDIT.recompile_material(material)
    assert LIB.save_loaded_asset(material,False)
    u.log(f'FILAMENT MATERIAL built {material_name} {res}x{res} BC7')
build('Filament',2048,True)
build('Coinsmith',4096,False)
