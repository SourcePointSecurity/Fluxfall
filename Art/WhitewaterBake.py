"""Glazed trough and Single Layer Water for the four current channels."""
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
def build(key,res,water):
    material_name='M_'+key
    filename='T_Whitewater'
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
    material.set_editor_property('two_sided',False)
    material.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
    material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
    def make(cls,x,y,**settings):
        m=EDIT.create_material_expression(material,cls,x,y)
        assert m
        for a,b in settings.items():m.set_editor_property(a,b)
        return m
    def link(src,dst,key,output=''):
        assert EDIT.connect_material_expressions(src,output,dst,key),(key,output)
    def scroll(tiling,velocity,y):
        uv=make(u.MaterialExpressionTextureCoordinate,-2172,y,u_tiling=tiling[0],v_tiling=tiling[1])
        pan=make(u.MaterialExpressionPanner,-1875,y,speed_x=velocity[0],speed_y=velocity[1],fractional_part=True)
        link(uv,pan,"Coordinate")
        texel=make(u.MaterialExpressionTextureSample,-1564,y,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        link(pan,texel,"UVs")
        return texel
    a=scroll((1.17,.89),(.022,-.038),-1251)
    b=scroll((1.87,2.24),(-.031,.046),-834)
    tint=make(u.MaterialExpressionVectorParameter,-1610,-349,parameter_name='Tint',default_value=u.LinearColor(.053,.487,.51,.45))
    pulse=make(u.MaterialExpressionScalarParameter,-1624,-116,parameter_name='Crest',default_value=.45)
    uv=make(u.MaterialExpressionTextureCoordinate,-1583,122,u_tiling=1.,v_tiling=1.)
    def custom(label,values,code,y,scalar=False):
        pins=[]
        for name,_,_ in values:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',name)
            pins.append(pin)
        m=make(u.MaterialExpressionCustom,-746,y,description=label,inputs=pins,code=code,
                output_type=TYPE.CMOT_FLOAT1 if scalar else TYPE.CMOT_FLOAT3)
        for name,src,port in values:link(src,m,name,port)
        return m
    shades=[('Base',tint,''),('Low',a,''),('High',b,''),('Pulse',pulse,''),('Q',uv,''),('Breakers',a,'A')]
    def mp(prop,name,code,y,scalar=False):
        assert EDIT.connect_material_property(custom(name,shades,code,y,scalar),'',prop)
    common="""float d=length(Q-.5)*2.;
float band=smoothstep(.90,.94,d)*(1.-smoothstep(.96,1.,d));
float filament=saturate((Low.b+.72*High.b)*.65);
float foam=smoothstep(.64,1.26,Breakers+.49*Low.b)*(.25+.75*Pulse);
"""
    mp(P.MP_BASE_COLOR,'Scattered light',common+
       'return lerp(Base*(.41+.68*filament),lerp(Base,1.,.39),saturate(.40*foam+.30*band));',-1186)
    mp(P.MP_NORMAL,'Interlaced ripples',common+
       'float2 slope=(Low.rg-.5)*1.29+(High.gr-.5)*.84;return normalize(float3(slope*(.35+.81*Pulse),1.));',-896)
    mp(P.MP_ROUGHNESS,'Wind gloss',common+
       'return clamp(.156+.25*foam+.086*Low.b-.052*Pulse,.08,.39);',-574,True)
    mp(P.MP_EMISSIVE_COLOR,'Rising line',common+
       'float front=1.-smoothstep(.008,.037,abs(d-.21-.68*Pulse));return Base*((.052+.414*Pulse)*filament+.39*band+.55*front*Pulse)+.066*foam;',-303)
    if water:
        mp(P.MP_OPACITY,'Skin of water',common+'return saturate(.226+foam*.31+.163*Pulse+.096*filament);',31,True)
        render=make(u.MaterialExpressionSingleLayerWaterMaterialOutput,4,526)
        scatter=make(u.MaterialExpressionConstant3Vector,-632,659,constant=u.LinearColor(.006,.042,.055,1))
        absorb=make(u.MaterialExpressionConstant3Vector,-632,824,constant=u.LinearColor(.074,.024,.016,1))
        g=make(u.MaterialExpressionConstant,-571,982,r=.19)
        sun=custom('Focus on the pan',shades,common+'return float3(.63,.86,.91)*(.83+.69*filament);',1051)
        for node,names in [(scatter,['ScatteringCoefficients','Scattering Coefficients']),
                           (absorb,['AbsorptionCoefficients','Absorption Coefficients']),
                           (g,['PhaseG','Phase G']),(sun,['ColorScaleBehindWater','Color Scale Behind Water'])]:
            assert any(EDIT.connect_material_expressions(node,'',render,n) for n in names),names
    material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER if water else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    EDIT.recompile_material(material)
    assert LIB.save_loaded_asset(material,False)
    u.log(f'WHITEWATER MATERIAL {material_name} {res}x{res} BC7')
build('Whitewater',4096,True)
build('RainGlass',4096,False)
