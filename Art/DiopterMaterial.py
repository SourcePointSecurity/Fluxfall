"""Generate /Game/Finish/M_Diopter in a clean material-only Unreal project.
A very thin interference coating on the OBJECTIVE end of sealed sights. The
centre is an actual hole in the geometry. Never reads a color or a depth
buffer, displaces a frame, draws in front of steel, or magnifies a HUD item.
UV0 maps the envelope. UV1.x is the profile and y is reserved for coating.
"""
import unreal as u

dest='/Game/Finish'
title='M_Diopter'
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

view=editor.create_material_expression(m,u.MaterialExpressionCameraVectorWS,-1180,35)
eye=editor.create_material_expression(m,u.MaterialExpressionTransform,-830,35)
eye.set_editor_property('transform_source_type',u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
eye.set_editor_property('transform_type',u.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
assert editor.connect_material_expressions(view,'',eye,'')
nodes=[('UV',tex(0)),('Profile',tex(1)),('Eye',eye),('Ray',view)]
fx=editor.create_material_expression(m,u.MaterialExpressionCustom,-390,0)
inputs=[]
for key,node in nodes:
    pin=u.CustomInput()
    pin.set_editor_property('input_name',key)
    inputs.append(pin)
fx.set_editor_property('inputs',inputs)
fx.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
fx.set_editor_property('code',"""

// Keep gradients continuous in object space as the frame recoils or tilts.
float2 p=UV*2.-1.;
float style=Profile.x;
float rect=1.-step(.5,style);
float precisionGlass=step(1.5,style)*(1.-step(2.5,style));
float2 q=abs(p);
float radial=length(p);
float rounded=max(max(q.x,q.y),.566*(q.x+q.y));
float r=lerp(radial,rounded,rect);
float fw=clamp(fwidth(r),.001,.051);
float reach=smoothstep(.42,.92,r);
float depth=saturate(Eye.z);
float glance=saturate(1.-depth);
float2 scan=clamp(Eye.xy,float2(-.54,-.54),float2(.54,.54));
float2 a=p+scan*.68;
float shoulder=smoothstep(.11,.36,length(scan));
float2 normalTilt=p*.174-scan;
float fresnel=saturate(dot(normalTilt,normalTilt)*2.2);
float lift=clamp(-Ray.z,-.84,.84);
// Thin-film color shifts between cyan, blue-violet and a warm grazing angle.
float band=1.72*dot(a,a)+1.10*fresnel+.13*lift;
float3 spectral=.5+.5*cos(5.5*band+float3(.9,3.02,5.17));
float3 blue=float3(.034,.195,.243);
float3 amber=float3(.42,.178,.063);
float3 coat=lerp(blue,amber,rect*.45);
float3 edgeTint=lerp(coat,float3(.066,.063,.31),precisionGlass*.44);
float3 dye=edgeTint*(.55+.82*spectral)+float3(.012,.015,.027);
float2 drift=a+float2(.0,lift*.14);
float curve=drift.y+.27*drift.x-.19*dot(drift,drift);
float horizon=smoothstep(.23,.87,curve);
float bright=smoothstep(.46,.82,curve)*(1.-smoothstep(.83,.93,curve));
float stripe=1.-smoothstep(.018,.046+fw,abs(curve-.612));
float filament=1.-smoothstep(.007,.018+fw,abs(curve-.692));
float roll=1.-smoothstep(.09,.85,abs(a.x+.37));
float ridge=(.19*bright+.26*stripe+.14*filament)*roll;
float inner=1.-smoothstep(.002,.014+fw,abs(r-.878));
float rim=1.-smoothstep(.011,.054+fw,abs(r-.966));
float flare=saturate(.32-.53*a.x+.45*a.y);
float lip=(.13*inner+.36*rim)*flare;
float heel=1.-smoothstep(.017,.088+fw,abs(length(drift-float2(-.11,.27))-1.085));
float ghost=heel*smoothstep(.42,.95,-drift.y)*(.27+.53*saturate(a.x));
float2 g=a+float2(.62,-.495);
float spot=1.-smoothstep(.016,.176+fw,length(g*float2(.85,1.12)));
float reflection=ridge+lip+ghost*.39+spot*.52;
float shade=.13+.21*(1.-precisionGlass)+.48*horizon;
float3 color=dye*(shade+.41*shoulder)+
   reflection*(float3(.55,.82,1.24)+.48*spectral)+float3(1.0,.85,.56)*spot*.34;
float alpha=reach*(.036+.15*reach+.09*shoulder+.042*fresnel+.54*reflection);
alpha*=1.-smoothstep(.991,1.+fw,r);
// Soft eye box. Glass is never used to draw a crosshair.
return float4(min(color,float3(1.38,1.52,1.68)),min(.49,alpha));
"""
)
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
u.log('DIOPTER READY 4')
