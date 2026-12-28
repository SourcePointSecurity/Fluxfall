"""Generate /Game/Finish/M_Trace, a single draw for the ten Weatherline contacts.
UV0 is right/forward, UV1 contains the kind and a local age fraction. Vertex
RGB is linear scene color, A is a life envelope. Depth tested and two-sided.
Use an isolated content-only UE project. No external textures or post passes.
"""
import unreal as u

dest='/Game/Finish'
title='M_Trace'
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
v=editor.create_material_expression(m,u.MaterialExpressionVertexColor,-850,110)
nodes=[('UV',tex(0)),('Film',tex(1)),('Pigment',v),('Coverage',v)]
fx=editor.create_material_expression(m,u.MaterialExpressionCustom,-390,0)
inputs=[]
for key,node in nodes:
    pin=u.CustomInput()
    pin.set_editor_property('input_name',key)
    inputs.append(pin)
fx.set_editor_property('inputs',inputs)
fx.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
fx.set_editor_property('code',"""
float age=saturate(Film.y);
float kind=floor(.5+Film.x);
float2 st=UV*2.-1.;
float2 aa=max(fwidth(st),float2(.004,.004));
float fw=clamp(max(aa.x,aa.y),.006,.19);
float u=st.x, v=st.y;
float radial=length(st);
float3 dye=Pigment.rgb;
float mask=0.;
float light=1.;
float edge=1.-smoothstep(.945,1.,max(abs(u),abs(v)));
[branch] if(kind<.5){
 // Ribbed tread. Shape follows the toe, waisted instep and compressed heel.
 float toe=length(float2(u*(1.38+.12*v),(v-.39)*1.97))-.985;
 float waist=length(float2(u*1.93,(v+.14)*2.15))-.94;
 float heel=max(abs(u)*1.63,abs(v+.62)*3.17)-.88;
 float gutter=abs(frac(v*3.65+abs(u)*.58)-.5);
 float ridges=1.-smoothstep(.29-fw*.78,.29+fw*.78,gutter);
 float outline=min(min(toe,waist),heel);
 float boundary=smoothstep(-.15-fw,-.08+fw,outline);
 float inset=1.-smoothstep(-.056-fw,.003+fw,min(abs(u)-.056,abs(v+.29)-.043));
 mask=(1.-smoothstep(-fw,fw,outline))*lerp(.52,1.,max(ridges,boundary))*(1.-.47*inset);
 light=lerp(.66,1.45,boundary)+.13*ridges;
}else if(kind<1.5){
 // Split cloven hoof with heavier pressure at the outside rim.
 float2 foot=float2(abs(u)-(.386-.081*v),v);
 float shell=length(foot*float2(3.19-.57*v,1.16));
 mask=1.-smoothstep(.954-fw,1.+fw,shell);
 light=.55+.89*smoothstep(.67,.96,shell);
}else if(kind<2.5){
 // Rounded pad, paired toe impressions and a smaller pair further back.
 float pad=length(float2(u*1.69,(v+.37+.106*cos(u*6.))*2.42));
 float outer=length(float2((abs(u)-.62)*4.9,(v-.24)*3.55));
 float inner=length(float2((abs(u)-.22)*5.3,(v-.59)*3.58));
 float d=min(pad,min(inner,outer));
 mask=1.-smoothstep(.91-fw*1.8,1.+fw*1.8,d);
 light=lerp(.64,1.32,smoothstep(.58,.92,d));
}else if(kind<3.5){
 float w=abs(u+.031*sin(v*6.));
 float strip=1.-smoothstep(.67,.963,w);
 float scratch=saturate(.72+.18*sin(27.*u)+.078*sin(62.*u-v));
 mask=strip*scratch*(1.-smoothstep(.67,1.,abs(v)));
 light=.62+.56*smoothstep(.42,.74,w);
}else if(kind<4.5){
 float wobble=.023*sin(u*8.+v*5.)*sin(v*7.-age*1.4);
 float r=radial+wobble;
 float band=abs(r-.792);
 float second=abs(r-.576);
 float ring=1.-smoothstep(.012,.047+fw,band);
 float halo=1.-smoothstep(.007,.029+fw,second);
 mask=(ring+.36*halo)*saturate(.68+.28*u+.21*v);
 light=1.38+.53*smoothstep(-.7,.78,u-v);
}else if(kind<5.5){
 float d=length(float2(u*(1.37-.40*v),v)*1.055);
 mask=(1.-smoothstep(.63,.99,d))*.81;
 float lens=length(float2(u+.15,v-.27));
 light=.55+1.4*smoothstep(.5,.89,d)+1.72*(1.-smoothstep(.09,.34,lens));
}else if(kind<6.5){
 // Soft asymmetric cloud, no screen-space sampling or texture bandwidth.
 float cloud=1.-radial+.14*sin(7.6*u+age*2.)*cos(6.3*v-age*3.)+
          .069*sin(13.1*v-age*2.3)*sin(11.7*u+1.8*age);
 mask=smoothstep(.07,.95,cloud)*.86;
 light=.73+.26*(v+.45);
}else if(kind<7.5){
 float tip=saturate(.57+.43*v);
 float d=abs(u)/max(.2,tip);
 mask=(1.-smoothstep(.17,.86,d))*tip*(1.-smoothstep(.54,.98,v));
 light=2.24+2.16*tip;
}else if(kind<8.5){
 float crest=.17+.51*sin(11.*u+age*1.7)*sin(5.8*u-age*.78)+.125*cos(18.*u+age);
 float h=crest-v;
 mask=smoothstep(-.12,.08,h)*(1.-smoothstep(.06,.68,h))*(1.-smoothstep(.58,.99,abs(u)));
 light=1.1+.81*(1.-smoothstep(.0,.24,h));
}else{
 float d=abs(length(float2(u,v*1.28))-.623);
 mask=(1.-smoothstep(.05,.28,d))*smoothstep(-.23,.59,v);
 light=.85+.19*v;
}
return float4(min(dye*light,float3(4,4,4)),saturate(mask*edge*Coverage));
""")
for key,node in nodes:
    assert editor.connect_material_expressions(node,'A' if key=='Coverage' else '',fx,key),key
for alpha in (False,True):
    mask=editor.create_material_expression(m,u.MaterialExpressionComponentMask,0,180 if alpha else -90)
    for key in 'rgba':
        mask.set_editor_property(key,alpha==(key=='a'))
    assert editor.connect_material_expressions(fx,'',mask,'')
    assert editor.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY if alpha else u.MaterialProperty.MP_EMISSIVE_COLOR)
editor.recompile_material(m)
assert assets.save_loaded_asset(m,False)
u.log('TRACE READY 10')
