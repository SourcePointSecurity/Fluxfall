"""Fluxfall additive energy optics. Run via Unreal PythonScript commandlet."""
import unreal as u
lib=u.MaterialEditingLibrary
path='/Game/Finish/M_Corona'
m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Corona','/Game/Finish',u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
m.set_editor_property('two_sided',True)
uv=lib.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-710,-200)
col=lib.create_material_expression(m,u.MaterialExpressionVectorParameter,-710,0)
col.set_editor_property('parameter_name','Color')
col.set_editor_property('default_value',u.LinearColor(1,.25,.02,1))
kind=lib.create_material_expression(m,u.MaterialExpressionScalarParameter,-710,170)
kind.set_editor_property('parameter_name','Kind')
fx=lib.create_material_expression(m,u.MaterialExpressionCustom,-340,0)
links=[('Tex',uv),('LightTint',col),('ModeFX',kind)]
inputs=[]
for k,o in links:
    slot=u.CustomInput()
    slot.set_editor_property('input_name',k)
    inputs.append(slot)
fx.set_editor_property('inputs',inputs)
fx.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
fx.set_editor_property('code','''
float2 xy=Tex*2.-1.;
float r=length(xy);
float turn=atan2(xy.y,xy.x+0.00001);
float radial=saturate(1.-r);
float strength=pow(radial,3.);
float star=pow(saturate(.5+.5*cos(turn*6.+r*2.4)),16.);
if(ModeFX<0.5){
 strength+=radial*radial*(star*2.3+exp(-abs(xy.y)*55.)*1.8);
}else if(ModeFX<1.5){
 float wobble=.73+sin(turn*8.)*.04;
 strength=exp(-abs(r-wobble)*32.)*.72+pow(radial,5.)*.58;
 strength+=exp(-abs(r-.57)*74.)*smoothstep(-.4,.1,sin(turn*18.))*.9;
}else if(ModeFX<2.5){
 strength=exp(-abs(r-.61)*44.)*.84+exp(-abs(r-.78)*64.)*step(.7,cos(turn*28.));
 strength+=exp(-abs(r-.68)*26.)*smoothstep(.25,.5,cos(turn*4.));
}else{
 strength=pow(radial,2.7)*.73+pow(radial,8.)*1.3;
}
return strength*LightTint.rgb*saturate(radial*10.);
''')
for k,o in links:
    assert lib.connect_material_expressions(o,'',fx,k)
assert lib.connect_material_property(fx,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
u.log('FLUX CORONA BUILT')
