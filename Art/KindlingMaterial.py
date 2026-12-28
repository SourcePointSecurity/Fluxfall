"""Build M_Kindling in an Unreal PythonScript commandlet in a project without the asset.

This two-sided translucent surface draws the Sunforge effect batch in a single pass.
UV0 is placement across and along a strip. UV1 contains unwrapped age and energy.
UV2 selects the shape and a private seed. Color is the linear outer tint.
"""
import unreal as u

dest='/Game/Finish'
title='M_Kindling'
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
editor=u.MaterialEditingLibrary
assert not assets.does_asset_exist(dest+'/'+title), 'Only build into a fresh destination'
m=tools.create_asset(title,dest,u.Material,u.MaterialFactoryNew())
assert m
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('two_sided',True)
def tex(index):
    node=editor.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-850,-330+index*180)
    node.set_editor_property('coordinate_index',index)
    return node
nodes=[('Across',tex(0)),('FrameUV',tex(1)),('ShapeUV',tex(2)),
       ('TintRGB',editor.create_material_expression(m,u.MaterialExpressionVertexColor,-850,280))]
fx=editor.create_material_expression(m,u.MaterialExpressionCustom,-390,0)
inputs=[]
for key,node in nodes:
    pin=u.CustomInput()
    pin.set_editor_property('input_name',key)
    inputs.append(pin)
fx.set_editor_property('inputs',inputs)
fx.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
fx.set_editor_property('code',"""
float fuel=max(FrameUV.y,0.0);
float age=FrameUV.x;
float shape=ShapeUV.x;
float seed=ShapeUV.y;
float2 q=Across*2.0-1.0;
float d=abs(q.x);
float f=saturate(Across.y);
float3 outer=TintRGB.rgb;
float3 ice=float3(0.91,0.99,1.0);
float3 sun=float3(1.0,0.68,0.16);
float3 glow=0;
float shell=0;
if(shape<0.5){
 // Two traveling turbulent bands shear across the free edge. Adjacent
 // strips use independent phases, with no animated texture dependency.
 float u=q.x;
 float drift=seed+age*4.3;
 float shear=sin(4.0*f-drift+u*0.8)*0.36 + sin(9.7*f-drift*2.1+u*2.8)*0.23;
 float tilt=abs(u+shear*f);
 float flame=1.0-f-tilt*tilt*1.25;
 float lobe=0.69+0.23*sin(5.0*u+f*5.3-drift*1.77)+0.08*sin(8.0*u-f*9.0+drift*2.5);
 float heat=saturate(flame+f*0.96*(lobe-0.58));
 float edge=smoothstep(0.0,0.11,heat)*(1.0-smoothstep(0.73,1.0,d));
 float flicker=1.0+0.23*sin(6.4*f+u*4.2-drift*3.0);
 float3 c=lerp(outer*float3(1.,.41,.07),sun,smoothstep(0.39,0.95,heat));
 float plume=edge*smoothstep(0,0.08,f);
 shell=plume*(.73+.18*heat);
 glow=c*(0.62+heat*heat*2.01)*plume*flicker;
}else if(shape<1.5){
 // A stable narrow core with a softer ionized envelope. Preserve thin distant
 // lines across pixels. Silhouette motion is solved in world space.
 float footprint=clamp(fwidth(q.x),0.006,0.58);
 float core=(1.0-smoothstep(0.075,0.105+footprint,d))/(1.0+footprint*1.4);
 float width=saturate(1.0-d);
 float corona=width*width*width;
 float edgeTone=saturate(1.0-d*1.21);
 shell=0.89*smoothstep(.05,.7,edgeTone);
 glow=outer*(0.38*corona+1.14*exp(-d*5.3))+ice*(1.21*core);
}else if(shape<2.5){
 float r2=dot(q,q);
 float coat=exp2(-r2*5.3)*saturate(1.0-r2);
 shell=coat*.66;
 glow=lerp(outer,float3(1.0,0.95,0.79),0.58*exp2(-28.0*r2))*coat;
}else if(shape<3.5){
 float radius=length(q);
 float theta=atan2(q.y,q.x+0.00005);
 float stray=0.041*sin(theta*8.0-age*4.0)+0.017*cos(theta*19.0+seed);
 float rim=abs(radius-0.68+stray);
 float fringe=exp2(-rim*14.0)*saturate(5.0-5.0*radius);
 float dew=saturate(1.0-radius);
 shell=.7*fringe+.33*dew;
 glow=outer*(fringe+dew*dew*0.46);
}else{
 // Gradient around a descending bolt. The hue follows the actual damage source.
 float cone=saturate(1.0-d);
 glow=outer*cone*cone*(0.54+0.46*cos(9.0*f-age*3.0+seed))*saturate(f*(1.0-f)*5.0);
}
float alpha=saturate(max(glow.r,max(glow.g,glow.b))*.46+shell)*saturate(fuel*1.35);
return float4(min(glow*fuel/max(alpha,.015),7.5),min(alpha,.91));
""")
for key,node in nodes:
    assert editor.connect_material_expressions(node,'',fx,key),key
for alpha in (False,True):
    mask=editor.create_material_expression(m,u.MaterialExpressionComponentMask,0,180 if alpha else -90)
    for key in 'rgba':
        mask.set_editor_property(key,alpha==(key=='a'))
    assert editor.connect_material_expressions(fx,'',mask,'')
    assert editor.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY if alpha else u.MaterialProperty.MP_EMISSIVE_COLOR)
editor.recompile_material(m)
assert assets.save_loaded_asset(m,False)
u.log('KINDLING READY slots=4 channels=5')
