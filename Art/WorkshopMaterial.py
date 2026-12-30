"""Unreal PythonScript commandlet. Requires adjacent T_Workshop.tga.
Only creates /Game/Finish/T_Workshop and M_Workshop. Existing materials are never edited.
"""
import sys
from pathlib import Path
import unreal as u
HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
LIB=u.MaterialEditingLibrary
EAL=u.EditorAssetLibrary
TOOLS=u.AssetToolsHelpers.get_asset_tools()
DEST='/Game/Finish'
TILE='T_Workshop'
NAME=globals().get('LayerAsset','M_Workshop')
src=HERE/(TILE+'.tga')
assert src.stat().st_size==18+2048*2048*4,src
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Refusing to overwrite an existing Workshop material'
if EAL.does_asset_exist(DEST+'/'+TILE):
    tex=u.load_asset(DEST+'/'+TILE)
else:
    task=u.AssetImportTask()
    for k,v in [('filename',str(src)),('destination_path',DEST),('automated',True),('replace_existing',False),('save',False)]:
        task.set_editor_property(k,v)
    TOOLS.import_asset_tasks([task])
    tex=u.load_asset(DEST+'/'+TILE)
    assert isinstance(tex,u.Texture2D),'Tile import failed'
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('virtual_texture_streaming',False)
    tex.set_editor_property('compression_no_alpha',False)
    tex.set_editor_property('address_x',u.TextureAddress.TA_WRAP)
    tex.set_editor_property('address_y',u.TextureAddress.TA_WRAP)
    assert EAL.save_loaded_asset(tex,False)
assert isinstance(tex,u.Texture2D)
assert not tex.get_editor_property('srgb') and not tex.get_editor_property('virtual_texture_streaming')
assert not tex.get_editor_property('compression_no_alpha')
assert tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
assert all(tex.get_editor_property(k)==u.TextureAddress.TA_WRAP for k in ('address_x','address_y'))
assert tex.blueprint_get_size_x()==tex.blueprint_get_size_y()==2048
mat=TOOLS.create_asset(NAME,DEST,u.Material,u.MaterialFactoryNew())
assert mat
def node(cls,x,y,**attrs):
    n=LIB.create_material_expression(mat,cls,x,y)
    assert n
    for k,value in attrs.items():n.set_editor_property(k,value)
    return n
def wire(a,b,pin,out=''):
    assert LIB.connect_material_expressions(a,out,b,pin),(out,pin)
def prop(item,property):
    assert LIB.connect_material_property(item,'',property),property
def vector(name,rgb,y):
    return node(u.MaterialExpressionVectorParameter,-1510,y,parameter_name=name,default_value=u.LinearColor(*rgb,1))
def scalar(name,s,y):
    return node(u.MaterialExpressionScalarParameter,-1510,y,parameter_name=name,default_value=s)
def custom(label,bindings,code,x,y,typ=u.CustomMaterialOutputType.CMOT_FLOAT3):
    inputs=[]
    for key,srcnode in bindings:
        v=u.CustomInput()
        v.set_editor_property('input_name',key)
        inputs.append(v)
    op=node(u.MaterialExpressionCustom,x,y,description=label,inputs=inputs,output_type=typ,code=code)
    for key,source in bindings:
        if isinstance(source,tuple):wire(source[0],op,key,source[1])
        else:wire(source,op,key)
    return op

uv=node(u.MaterialExpressionTextureCoordinate,-1550,-1040)
uv2=node(u.MaterialExpressionMultiply,-1350,-1030,const_b=2.)
wire(uv,uv2,'A')
grain=node(u.MaterialExpressionTextureSampleParameter2D,-1100,-1080,parameter_name='WorkshopTile',texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
wire(uv2,grain,'UVs')
flags=node(u.MaterialExpressionVertexColor,-1540,-755)
base=vector('Color',(.07,.15,.22),-515)
foil=vector('Foil',(.85,.4,.15),-310)
metal=vector('Alloy',(.39,.45,.5),-118)
bare=vector('Substrate',(.08,.09,.12),84)
profile=vector('CutProfile',(1,.2,0),280)
finish=scalar('Finish',0,490)
strength=scalar('WorkshopDepth',1,654)
# Keep one texture-sample expression. Reuse its pins and the scalar exposure mask.
shared=[('Coord',uv),('Tags',flags),('Micro',grain),('Machining',profile)]
# All screen derivatives live in pixel expressions and are evaluated ahead of motif branches.
normal=custom('Milling and raised rubber',shared+[('DepthScale',strength)],r"""
float2 p=Coord*25;
float footprint=max(length(ddx(p)),length(ddy(p)));
float microFade=1-smoothstep(.048,.17,footprint);
float2 wave=float2(p.x+p.y,p.x-p.y)*Machining.x/.64;
float fade=1-smoothstep(.17,.54,max(fwidth(wave.x),fwidth(wave.y)));
float2 ribs=sin(6.283185*wave);
float2 rubber=float2(ribs.x+ribs.y,ribs.x-ribs.y)*.078*fade;
float2 slope=(Micro.rg*2-1)*microFade*float2(.105,.126);
float etch=p.y*1.95+p.x*.17+Machining.z;
float relief=1-smoothstep(.16,.45,fwidth(etch));
slope.y+=Tags.r*.034*sin(6.283185*etch)*relief;
return normalize(float3(lerp(slope,rubber,Tags.g)*DepthScale,1));
""",-482,546)
brdf=custom('Roughness and contact metal',shared+[('Abrasion',(grain,'A')),('Motif',finish)],r"""
float2 p=Coord*25;
float closeup=1-smoothstep(.055,.19,max(length(ddx(p)),length(ddy(p))));
float premium=step(6.5,Motif);
float exposed=saturate(Tags.r+Tags.b*Abrasion*closeup*lerp(1.6,.85,premium))*(1-Tags.g);
float enamel=.406-.082*premium-.046*(1-step(.4,abs(Motif-10)));
float r=lerp(lerp(enamel,.30,exposed),.755,Tags.g);
r+=(Micro.b-.5)*.17*closeup+.04*(1-closeup)+Machining.y*.028;
return float2(clamp(r,.23,.87),exposed);
""",-835,67,u.CustomMaterialOutputType.CMOT_FLOAT2)
def channel(red,y):
    m=node(u.MaterialExpressionComponentMask,-385,y,r=red,g=not red,b=False,a=False)
    wire(brdf,m,'')
    return m
rough=channel(True,220)
exposed=channel(False,350)
color=custom('Workshop pigment and engraved foil',shared+[
    ('BasePigment',base),('AccentInk',foil),('AlloyTint',metal),('Stock',bare),
    ('Motif',finish),('MetalMask',exposed)],r"""
float2 q=Coord*25;
float2 p=q*Machining.x;
float a=p.x+Machining.y*p.y+Machining.z;
float fw=max(.001,max(length(ddx(p)),length(ddy(p))));
float2 cell=floor((p+Machining.z)*.58);
float hashValue=frac(sin(dot(cell,float2(37.1,7.63)))*2131.33);
float m=0;
float gilt=0;
float fill=.40;
float w=clamp(fw*.28,.005,.18);
if(Motif<.5){fill=0;}
else if(Motif<1.5){m=1-smoothstep(.18-w,.18+w,abs(frac(a*.28)-.5));}
else if(Motif<2.5){m=step(.56,hashValue);}
else if(Motif<3.5){m=smoothstep(.49-w,.49+w,sin(p.y*1.9+1.66*sin(a*.81)));}
else if(Motif<4.5){m=1-smoothstep(.14-w,.14+w,abs(frac((abs(p.y)+a)*.29)-.5));}
else if(Motif<5.5){
    float2 z=abs(frac(p*.34)-.5);
    m=smoothstep(.41-w,.41+w,max(z.x,z.y));
}
else if(Motif<6.5){m=1-smoothstep(.21-w,.21+w,abs(frac((a+cos(p.y*1.42))*.45)-.5));}
else if(Motif<7.5){
    float sun=abs(frac(length(float2(a,p.y))*.27)-.5);
    m=1-smoothstep(.102-w,.102+w,sun);
    gilt=1-smoothstep(.024-w,.024+w,abs(sun-.21));
    fill=.23;
}
else if(Motif<8.5){
    float dunes=sin(a*1.28+hashValue*1.6+.8*sin(p.y*.72));
    m=smoothstep(.48-w,.48+w,dunes);
}
else if(Motif<9.5){
    float bearing=abs(frac((abs(p.x)*.18+abs(p.y)*.3))-.5);
    m=1-smoothstep(.15-w,.15+w,bearing);
    gilt=1-smoothstep(.019-w,.019+w,abs(bearing-.305));
}
else if(Motif<10.5){
    float glaze=abs(sin(a*.83+sin(p.y*.7)*1.2+.4*sin(a*1.37)));
    m=1-smoothstep(.15-2*w,.15+2*w,glaze);
    gilt=1-smoothstep(.032-w,.032+w,abs(glaze-.34));
    fill=.125;
}
else {
    float2 board=float2(a-p.y*.42,p.y+a*.22)*1.36;
    float2 z=sin(board);
    m=smoothstep(-2*w,2*w,z.x*z.y);
    gilt=1-smoothstep(.042-w,.042+w,min(abs(z.x),abs(z.y)));
    fill=.50;
}
float farFade=smoothstep(.32,1.15,fw);
float3 pigment=lerp(BasePigment.rgb,AccentInk.rgb,.895*lerp(m,fill,farFade));
pigment=lerp(pigment,float3(.95,.595,.205),saturate(gilt)*.56*(1-smoothstep(.033,.15,fw)));
pigment=lerp(pigment,Stock.rgb,Tags.g);
float detail=1+(Micro.b-.5)*.075*(1-smoothstep(.05,.18,fw));
return max(0,lerp(pigment,AlloyTint.rgb,MetalMask)*detail);
""",-395,-640)
for n,p in [(normal,u.MaterialProperty.MP_NORMAL),(rough,u.MaterialProperty.MP_ROUGHNESS),
            (exposed,u.MaterialProperty.MP_METALLIC),(color,u.MaterialProperty.MP_BASE_COLOR)]:
    prop(n,p)
if 'SilverLayer' in globals():
    SilverLayer.steel(globals())
    LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('FLUX WORKSHOP BUILT')

