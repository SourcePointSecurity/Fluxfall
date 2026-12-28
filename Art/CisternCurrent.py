"""Build /Game/Finish/M_Torrent in the project with the already imported Cistern tile.
One opaque, double-sided, two-sample surface for water, spray and ripples.
The non-colliding mesh carries its own tint, foam onset and flow coordinates.
Run via the Unreal 5.9 PythonScript commandlet after CisternMaterial.py.
"""
import unreal as u
LIB=u.MaterialEditingLibrary
EAL=u.EditorAssetLibrary
DEST='/Game/Finish'
NAME='M_Torrent'
TOOLS=u.AssetToolsHelpers.get_asset_tools()
tex=u.load_asset(DEST+'/T_Cistern')
assert isinstance(tex,u.Texture2D)
assert not tex.get_editor_property('srgb')
assert not EAL.does_asset_exist(DEST+'/'+NAME)
mat=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert mat
def node(cls,x,y,**attrs):
    n=LIB.create_material_expression(mat,cls,x,y)
    assert n
    for k,v in attrs.items():n.set_editor_property(k,v)
    return n
def wire(a,b,pin,out=''):
    assert LIB.connect_material_expressions(a,out,b,pin),(out,pin)
def custom(label,bindings,code,y,prop,scalar=False):
    inputs=[]
    for name,value in bindings:
        v=u.CustomInput();v.set_editor_property('input_name',name);inputs.append(v)
    typ=u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3
    op=node(u.MaterialExpressionCustom,-478,y,description=label,inputs=inputs,code=code,output_type=typ)
    for key,source in bindings:
        if isinstance(source,tuple):wire(source[0],op,key,source[1])
        else:wire(source,op,key)
    assert LIB.connect_material_property(op,'',prop)
def scroll(id,scale,rate,y):
    tx=node(u.MaterialExpressionTextureCoordinate,-2021,y,u_tiling=scale[0],v_tiling=scale[1])
    pan=node(u.MaterialExpressionPanner,-1746,y,speed_x=rate[0],speed_y=rate[1],fractional_part=True)
    wire(tx,pan,'Coordinate')
    sample=node(u.MaterialExpressionTextureSampleParameter2D,-1403,y,parameter_name=id,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wire(pan,sample,'UVs')
    return sample
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('two_sided',True)
c=node(u.MaterialExpressionVertexColor,-1366,-419)
a=scroll("Swirl",(1.39,.72),(.024,-.82),-14)
b=scroll("Shear",(.82,1.39),(-.054,-2.26),405)
albedo=[('Tint',c),('Foam',(c,'A')),('Surge',(a,'A')),('Tide',(b,'A'))]
custom("Painted water and bubbles",albedo,
    'float t=saturate(Foam*0.81+smoothstep(1.26,1.72,Surge+Tide)*0.86); return lerp(Tint*(0.46+0.70*Surge),float3(.57,.91,.92),t);',
    -403,u.MaterialProperty.MP_BASE_COLOR)
custom("Thin glints",albedo,
    'float shine=0.36*smoothstep(1.35,1.78,Surge+Tide);return Tint*0.16+float3(.31,.79,.9)*(shine+.38*Foam);',
    -72,u.MaterialProperty.MP_EMISSIVE_COLOR)
custom("Independent currents",[("A0",a),("A1",b)],
    'float2 slope=((A0.rg-0.5)*1.75+(A1.rg-0.5)*1.39);return normalize(float3(slope.x,slope.y*.52,1));',
    237,u.MaterialProperty.MP_NORMAL)
custom("Stream gloss",[("Film",(a,'B')),("Foam",(c,'A'))],
    'return clamp(.066+Film*.36+Foam*.39,.12,.77);',539,u.MaterialProperty.MP_ROUGHNESS,True)
LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log("FLUX MATERIAL BUILT M_Torrent")

