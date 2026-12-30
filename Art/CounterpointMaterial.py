"""Generate M_Counterpoint in an empty Unreal 5.9 project using PythonScript.
The material contains no textures or external references. UV0 is a billboard,
UV1 contains age and luminous intensity, UV2 contains school and hemisphere.
The third UV pair is reserved for animation phase and distance filtering.
"""
import unreal as u
path='/Game/Finish'
asset='M_Counterpoint'
library=u.EditorAssetLibrary
editor=u.MaterialEditingLibrary
assert not library.does_asset_exist(path+'/'+asset),'Counterpoint already exists'
material=u.AssetToolsHelpers.get_asset_tools().create_asset(asset,path,u.Material,u.MaterialFactoryNew())
assert material
material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
material.set_editor_property('two_sided',True)
def tex(i):
    expression=editor.create_material_expression(material,u.MaterialExpressionTextureCoordinate,-1020,-420+170*i)
    expression.set_editor_property('coordinate_index',i)
    return expression
links=[('DiskUV',tex(0)),('LightUV',tex(1)),('VoiceUV',tex(2)),('MotionUV',tex(3)),
       ('Pigment',editor.create_material_expression(material,u.MaterialExpressionVertexColor,-1020,300))]
fx=editor.create_material_expression(material,u.MaterialExpressionCustom,-545,0)
pins=[]
for key,source in links:
    pin=u.CustomInput()
    pin.set_editor_property('input_name',key)
    pins.append(pin)
fx.set_editor_property('inputs',pins)
fx.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
fx.set_editor_property('code',"""
float2 q=DiskUV*2.0-1.0;
float r=length(q);
float a=atan2(q.y,q.x+0.00003);
float age=saturate(LightUV.x);
float power=max(0.0,LightUV.y);
float voice=VoiceUV.x;
float side=VoiceUV.y;
float t=MotionUV.x;
float tiny=saturate(MotionUV.y);
float edge=clamp(fwidth(r),.004,.064);
float3 ink=Pigment.rgb;
float3 white=float3(.93,.99,1.);
float cut=smoothstep(.32,.41,r)*(1.-smoothstep(.92,1.,r));
float halfMask=abs(side)<.5 ? 1. : smoothstep(-.09,.09,side*q.x);
float wave=cos(6.*a-t);
float shell=.553+.017*wave;
float band=abs(r-shell);
float core=1.-smoothstep(.008,.021+edge,band);
float glow=exp2(-22.*band);
float halo=0.;
float ray=0.;
float gold=0.;
if(voice<.5){
    // Two differently paced, piecewise linear lightning forks.
    float u=abs(frac(a*2.86479+t*.27)-.5)*2.;
    float v=abs(frac(a*1.75070-t*.16+.41)-.5)*2.;
    float arc=.55+.205*u+.088*v;
    float d=abs(r-arc);
    float twig=abs(r-(arc-.21*v));
    ray=exp2(-d*55.)+exp2(-twig*77.)*.87*smoothstep(.25,.56,u);
    halo=exp2(-d*17.)*.81;
    core*=.56+.44*v;
}else if(voice<1.5){
    // Outward sheet with sheared tongues and a second curling front.
    float bend=a+.49*(r-.45)+.058*sin(9.*a-2.*t);
    float f=.73+.102*sin(11.*bend+t)+.109*sin(7.*bend-t*1.6)+.058*cos(21.*bend+t);
    float d=f-r;
    float heat=smoothstep(-.013,.081,d)*smoothstep(.45,.61,r);
    ray=heat*(.36+.47*smoothstep(.06,.35,d));
    halo=exp2(-abs(d)*16.)*.49+heat*.74;
    gold=heat*.87+core*.4;
}else if(voice<2.5){
    float branch=abs(frac(a*1.909859+.08*t)-.5)*2.;
    float needle=abs(branch+.47*r-.46);
    float h=smoothstep(.39,.58,r)*(1.-smoothstep(.74,.9,r));
    ray=h*(1.-smoothstep(.038,.145+edge,needle));
    halo=exp2(-needle*12.)*h*.78;
    gold=.11*ray;
}else if(voice<3.5){
    float slash=abs(frac(a*.95493+.7*r+.04*t)-.5);
    float claw=min(slash,abs(slash-.117));
    ray=exp2(-claw*67.)*smoothstep(.45,.66,r)*(1.-smoothstep(.76,.96,r));
    halo=exp2(-claw*23.)*.8;
}else if(voice<4.5){
    float tide=.7+.12*sin(4.*a+t)+.045*sin(7.*a-.62*t);
    float contour=abs(r-tide);
    ray=exp2(-contour*44.);
    halo=smoothstep(.49,.71,r)*smoothstep(-.05,.04,tide-r)*.76;
}else if(voice<5.5){
    float bead=abs(r-.72-.112*cos(3.*a+t));
    float pearl=smoothstep(.05,.97,cos(3.*a+t));
    ray=exp2(-bead*51.)*pearl;
    halo=exp2(-abs(r-.68)*15.)*pearl;
    core+=exp2(-abs(r-.435)*56.)*(1.-pearl);
}else if(voice<6.5){
    float thorn=pow(saturate(.5+.5*cos(9.*a+.82*t)),6.);
    float v=abs(r-.59-.31*thorn);
    ray=exp2(-v*51.);
    halo=exp2(-v*16.)*.64;
    gold=.34*thorn;
}else{
    float spoke=pow(saturate(.5+.5*cos(12.*a-.57*t)),19.);
    float points=pow(saturate(.5+.5*cos(4.*a-.19*t)),9.);
    ray=(spoke+points)*smoothstep(.42,.57,r)*smoothstep(-.92,-.61,-r);
    halo=.51*exp2(-abs(r-.73)*21.);
    gold=.56*spoke;
}
float3 tint=lerp(ink,float3(1.,.69,.22),saturate(gold));
float3 light=tint*(glow*.72+halo*1.29)+lerp(tint,white,voice>.5&&voice<1.5?.19:.47)*(core*1.34+ray*1.28);
if(abs(side)<.5){
    // Primed. A disappearing outer dial shows the remaining reaction time.
    float turn=frac((a+1.5707963)*.15915494+1.);
    float dial=(1.-smoothstep(.02,.037+edge,abs(r-.88)))*step(age,turn);
    light=light*.57+tint*(.27+tiny*.36)*glow+white*dial*.81;
}
return min(light*power*halfMask*cut,4.4);
""")
for key,source in links:
    assert editor.connect_material_expressions(source,'',fx,key),key
assert editor.connect_material_property(fx,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
# Headless authoring persists the graph. The project cook compiles the shader.
assert library.save_loaded_asset(material,False)
u.log('COUNTERPOINT READY voices=8 channels=5')
