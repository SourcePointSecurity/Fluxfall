"""Generate /Game/Finish/M_AtlasWake in an isolated Unreal content project.

One depth-tested surface for the curved atmospheric meshes in AtlasVisual.
UV0 goes across and away from an emitter. UV1 stores its family and offset.
Vertex RGB is a linear tint, A a density. AtlasState is controlled by the arena.
"""
import unreal as u

root='/Game/Finish'
title='M_AtlasWake'
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
assert not assets.does_asset_exist(root+'/'+title),'M_AtlasWake already present'
m=u.AssetToolsHelpers.get_asset_tools().create_asset(title,root,u.Material,u.MaterialFactoryNew())
assert m
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
def node(kind,x,y,**params):
    n=lib.create_material_expression(m,kind,x,y)
    assert n
    for k,v in params.items():n.set_editor_property(k,v)
    return n
paint=node(u.MaterialExpressionVertexColor,-850,64)
params=[
    ('Ribbon',node(u.MaterialExpressionTextureCoordinate,-850,-300,coordinate_index=0),''),
    ('Recipe',node(u.MaterialExpressionTextureCoordinate,-850,-118,coordinate_index=1),''),
    ('PaintRGB',paint,''),
    ('Veil',paint,'A'),
    ('StageRGB',node(u.MaterialExpressionVectorParameter,-850,260,parameter_name='AtlasState',
                     default_value=u.LinearColor(0.,.6,1.,1.)),'')]
code="""
float u=Ribbon.x;
float v=saturate(Ribbon.y);
float x=u*2.-1.;
float seed=Recipe.y;
float kind=floor(Recipe.x+.5);
float time=StageRGB.x;
float lift=saturate(StageRGB.y);
float light=saturate(StageRGB.z);
float3 dye=PaintRGB.rgb;
float3 c=0.;
float a=0.;
float footprint=clamp(fwidth(u),.001,.15);
float fall=1.-smoothstep(.72,1.,v);
float edge=1.-smoothstep(.74,1.,abs(x));
[branch] if(kind<.5){
    // A beam widens through the rain. Fine streaks die out below a pixel.
    float phase=x*10.6+seed;
    float curtain=.77+.16*sin(phase+v*.81)+.07*sin(2.33*phase+time*.46);
    float rain=sin(x*62.+seed*5.)*sin(74.*v-time*11.+phase);
    float rim=1.-smoothstep(.05,1.,abs(x));
    float streak=1.-smoothstep(.016,.055,footprint);
    a=(.16+.51*rim)*edge*curtain*(1.-v*.76)*fall;
    c=dye*(1.09+.31*lift+.11*rain*streak);
}else if(kind<1.5){
    // Warm steam, ash or blowing snow. The profile is advected up the
    // mesh as successive eddies expand. A soft rim catches reflected light.
    float flow=v*8.6-time*.97+seed;
    float drift=.18*sin(flow*1.1)+.09*cos(flow*2.37+2.3*x);
    float side=abs(x+drift*(v+.26));
    float billow=.54+.19*sin(flow*1.62+3.4*x)+.12*cos(flow*2.6-7.7*x)+.08*sin(flow*5.1+11.6*x);
    float d=1.-smoothstep(.03,.62+.44*billow,side);
    float crown=smoothstep(.0,.19,v)*(1.-smoothstep(.43,.98,v));
    a=edge*crown*(.55+.35*lift)*d*(.54+.53*billow);
    c=dye*(.65+.31*billow+.52*side);
}else if(kind<2.5){
    // Lava flows fastest at the centre. Dark rafts deform as they cool.
    // Bounded, periodic shear avoids indefinitely tightening stripes in long visits.
    float flow=76.*v-1.68*time+seed+x*x*(1.63+.65*sin(14.*v-.55*time+seed));
    float crossflow=8.6*x+.51*sin(1.35*flow+seed)+.45*sin(flow*.91-5.*x);
    float field=sin(flow+1.5*sin(crossflow))+.53*sin(crossflow*1.77-flow*1.36);
    field+=.35*cos(crossflow*2.73+flow*1.82);
    float crust=smoothstep(.07,.86,field+.71*v+.55*abs(x)-.38*lift);
    float seam=1.-smoothstep(.03,.48,abs(field+.71*v+.55*abs(x)-.02));
    float heat=saturate(.82+.18*lift-.34*v-.24*abs(x)-.81*crust);
    c=lerp(float3(.065,.016,.011),dye*(1.12+.36*light),heat);
    c+=float3(.63,.34,.053)*(heat*heat+.53*seam)*(.52+.48*light);
    a=edge*(1.-smoothstep(.91,1.,v))*.96;
}else if(kind<3.5){
    // A broad gas mantle rolls above the broken lip of the volcano.
    float flow=seed+time*1.23;
    float shear=x+.14*v*sin(9.*v-flow+4.*x);
    float rolling=sin(11.*shear-flow)+.45*cos(19.*shear+flow*1.65)+.23*sin(29.*shear-flow*1.92);
    float h=.42+.18*rolling+.27*lift-.29*shear*shear-v;
    float core=smoothstep(-.11,.52,h);
    a=edge*smoothstep(-.08,.14,h)*smoothstep(.0,.10,v)*fall;
    c=dye*(.59+.72*core)+float3(.61,.31,.076)*core*core*light;
}else{
    // The aurora starts at the oxygen band and fades towards violet.
    float roll=6.9*u+seed-.19*time;
    float arc=.18+.055*sin(roll)+.043*cos(roll*2.84+.24*time);
    float height=v-arc;
    float fold=16.*roll+2.34*sin(roll*2.1)+height*.47;
    float rays=.76+.12*cos(roll*5.65)+.12*sin(fold)*(1.-smoothstep(.008,.029,footprint));
    float band=exp2(-16.*abs(height));
    float veil=smoothstep(-.055,.11,height)*(1.-smoothstep(.15,.78,height));
    float tail=1.-smoothstep(.57,1.,abs(x));
    a=tail*fall*rays*(.54+.31*lift)*(.78*band+.86*veil);
    c=lerp(dye*1.23,float3(.37,.22,.88),smoothstep(.04,.51,height));
    c+=float3(.41,.67,.52)*band*light;
}
return float4(min(c,float3(2.28,1.93,1.73)),saturate(a*Veil)*(.72+.28*light));
"""
inputs=[]
for key,source,pin in params:
    p=u.CustomInput()
    p.set_editor_property('input_name',key)
    inputs.append(p)
custom=node(u.MaterialExpressionCustom,-395,-100,description='Atlas · rain, steam, lava, gas and ice',
            inputs=inputs,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,code=code)
for key,source,pin in params:
    assert lib.connect_material_expressions(source,pin,custom,key),key
for alpha in (False,True):
    mask=node(u.MaterialExpressionComponentMask,4,167 if alpha else -116)
    for k in 'rgba':mask.set_editor_property(k,alpha==(k=='a'))
    assert lib.connect_material_expressions(custom,'',mask,'')
    target=u.MaterialProperty.MP_OPACITY if alpha else u.MaterialProperty.MP_EMISSIVE_COLOR
    assert lib.connect_material_property(mask,'',target)
lib.recompile_material(m)
assert assets.save_loaded_asset(m,False)
u.log('ATLAS WAKE READY channels=5')
