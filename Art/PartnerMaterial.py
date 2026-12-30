"""UE PythonScript commandlet for five 2048² partner colour and depth maps.

Run in an isolated project with /Game/Finish/T_Workshop available. Keep the
five T_Partner_*.tga files beside this script. Existing assets stay intact.
"""
import sys
from pathlib import Path
import unreal as u
sys.dont_write_bytecode=True
HOME=Path(__file__).resolve().parent
DEST='/Game/Finish'
NAME='M_Partner'
TOOLS=u.AssetToolsHelpers.get_asset_tools()
EDIT=u.MaterialEditingLibrary
LIB=u.EditorAssetLibrary
TYPE=u.CustomMaterialOutputType
P=u.MaterialProperty
assert not LIB.does_asset_exist(DEST+'/'+NAME),'Existing M_Partner preserved'
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')

def check(t):
    assert isinstance(t,u.Texture2D)
    assert t.get_editor_property('srgb')
    assert not t.get_editor_property('virtual_texture_streaming')
    assert not t.get_editor_property('compression_no_alpha')
    assert t.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
    assert all(t.get_editor_property(k)==u.TextureAddress.TA_CLAMP for k in ('address_x','address_y'))
    dim=t.blueprint_get_size_x(),t.blueprint_get_size_y()
    original=str(u.AssetRegistryHelpers.create_asset_data(t).get_tag_value('Dimensions')).replace(' ','')
    assert dim==(2048,2048) or original=='2048x2048',(t,dim,original)
    return t

def transfer(species):
    filename='T_Partner_'+species
    path=HOME/(filename+'.tga')
    assert path.stat().st_size==16777234,path
    key=DEST+'/'+filename
    if LIB.does_asset_exist(key):return check(u.load_asset(key))
    task=u.AssetImportTask()
    for k,v in (('filename',str(path)),('destination_path',DEST),('automated',True),
                ('replace_existing',False),('save',False)):
        task.set_editor_property(k,v)
    TOOLS.import_asset_tasks([task])
    t=u.load_asset(key)
    assert t,'Missing '+key
    for k,v in (('compression_settings',u.TextureCompressionSettings.TC_BC7),
                ('srgb',True),('virtual_texture_streaming',False),('compression_no_alpha',False),
                ('address_x',u.TextureAddress.TA_CLAMP),('address_y',u.TextureAddress.TA_CLAMP)):
        t.set_editor_property(k,v)
    assert LIB.save_loaded_asset(t,False)
    return check(t)

workshop=u.load_asset(DEST+'/T_Workshop')
assert isinstance(workshop,u.Texture2D) and not workshop.get_editor_property('srgb')
plates=[transfer(a) for a in ('Rime','Brim','Fin','Mica','Lux')]
material=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert material
material.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
material.set_editor_property('two_sided',False)

def make(cls,x,y,**settings):
    item=EDIT.create_material_expression(material,cls,x,y)
    assert item
    for k,v in settings.items():item.set_editor_property(k,v)
    return item
def connect(src,dst,key,output=''):
    assert EDIT.connect_material_expressions(src,output,dst,key),(output,key)
def custom(label,inputs,code,x,y,components=3):
    pins=[]
    for key,_ in inputs:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    expr=make(u.MaterialExpressionCustom,x,y,description=label,inputs=pins,code=code,
              output_type=TYPE.CMOT_FLOAT1 if components==1 else TYPE.CMOT_FLOAT3)
    for key,source in inputs:
        if isinstance(source,tuple):connect(source[0],expr,key,source[1])
        else:connect(source,expr,key)
    return expr

uv0=make(u.MaterialExpressionTextureCoordinate,-2120,-810,coordinate_index=0)
uv1=make(u.MaterialExpressionTextureCoordinate,-2120,-470,coordinate_index=1)
uv2=make(u.MaterialExpressionTextureCoordinate,-2120,-120,coordinate_index=2)
tint=make(u.MaterialExpressionVertexColor,-2120,200)
grain=make(u.MaterialExpressionTextureSampleParameter2D,-1720,-820,texture=workshop,
           parameter_name='Tooling',sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
art=make(u.MaterialExpressionTextureSampleParameter2D,-1720,-470,texture=plates[0],
         parameter_name='PartnerEnamel',sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
connect(uv0,grain,'UVs')
connect(uv1,art,'UVs')
registered=[('Registration',uv2),('Grain',grain),('Relief',(art,'A'))]
tone=custom('Species glaze over the local casting',
    registered+[('Tint',tint),('Drawing',art)],r"""
float mask=saturate(Registration.x);
float3 pigment=lerp(Tint.rgb,Drawing.rgb,mask*.963);
float gloss=1.+.12*(Grain.b-.5)+mask*.165*(Relief-.5);
return saturate(pigment*gloss);
""",-775,-970)
normal=custom('Engraved borders in the casting tangent frame',
    registered+[('PartUV',uv0)],r"""
float2 X=ddx(PartUV), Y=ddy(PartUV);
float k=X.x*Y.y-X.y*Y.x;
float hx=ddx(Relief), hy=ddy(Relief);
float2 offset=float2(hx*Y.y-hy*X.y,hy*X.x-hx*Y.x)*sign(k)/max(abs(k),1.e-8);
float nearWeight=1.-smoothstep(.026,.099,max(length(X),length(Y)));
float2 tool=(Grain.rg*2.-1.)*.165;
float2 cut=clamp(offset,-21.,21.)*.0083*saturate(Registration.x);
return normalize(float3((tool-cut)*nearWeight,1.));
""",-775,-52)
rough=custom('Ceramic glaze and bead blasted fittings',registered,r"""
float worn=.44+.23*(.5-Grain.b);
float enamel=.337+.113*(.54-Grain.b)+.172*(.58-Relief);
return clamp(lerp(worn,enamel,saturate(Registration.x)),.22,.77);
""",-775,-350,1)
metal=custom('Metal backing and fired glass',registered,r"""
float plate=.39+.26*(Grain.b-.5);
return saturate(lerp(plate,.11+.12*Relief,saturate(Registration.x)));
""",-775,-618,1)
light=custom('Constant indicator lenses',[('Tint',tint),('Glow',(tint,'A'))],
    'return Tint.rgb*Glow*1.83;',-775,340)
for item,prop in ((tone,P.MP_BASE_COLOR),(normal,P.MP_NORMAL),(rough,P.MP_ROUGHNESS),
                  (metal,P.MP_METALLIC),(light,P.MP_EMISSIVE_COLOR)):
    assert EDIT.connect_material_property(item,'',prop),prop
EDIT.recompile_material(material)
assert LIB.save_loaded_asset(material,False)
u.log('PARTNER MATERIAL built 1 M_Partner parent and 5 sRGB BC7 2048 plates with engraved alpha')
