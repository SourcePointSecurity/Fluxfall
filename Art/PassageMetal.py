"""Create the four Passage finishes using the game's existing Workshop relief tile.
Run with Unreal's PythonScript commandlet on a copy of the project without M_Passage.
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
NAME=globals().get('LayerAsset','M_Passage')
assert not EAL.does_asset_exist(DEST+'/'+NAME),'Previous material preserved'
tex=u.load_asset(DEST+'/'+TILE)
assert isinstance(tex,u.Texture2D)
assert not tex.get_editor_property('srgb') and not tex.get_editor_property('virtual_texture_streaming')
assert not tex.get_editor_property('compression_no_alpha')
assert tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
assert all(tex.get_editor_property(k)==u.TextureAddress.TA_WRAP for k in ('address_x','address_y'))
dims=(tex.blueprint_get_size_x(),tex.blueprint_get_size_y())
info=u.AssetRegistryHelpers.create_asset_data(tex)
authored=str(info.get_tag_value("Dimensions")).replace(' ','')
u.log('PASSAGE METAL current={} authored={}'.format(dims,authored))
# Commandlets can still have a temporary mip while the texture compiles.
assert authored=="2048x2048" or dims==(2048,2048),(dims,authored)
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
edge=node(u.MaterialExpressionFresnel,-1338,842,exponent=3.15,base_reflect_fraction=.028)
color=custom('Passage awards | engraved color and enamel',shared+[
    ('BasePigment',base),('AccentInk',foil),('AlloyTint',metal),('Stock',bare),
    ('Motif',finish),('MetalMask',exposed),('EdgeGlaze',edge)],r"""
float2 p=Coord*25*Machining.x;
float x=p.x+Machining.z;
float y=p.y;
float a=x+Machining.y*y*.52;
float fw=max(.001,max(length(ddx(p)),length(ddy(p))));
float aa=clamp(fw*.25,.006,.16);
float printMask=0,wire=0,fill=.29;
float3 metalColor=float3(.90,.50,.13);
if(Motif<.5){
    // Factory alloy on unpainted parts and grips.
    fill=0;
} else if(Motif<16.5){
    // A serrated skyline with paired suspension wires and little lift cars.
    float ridge=abs(frac(a*.21)-.5);
    float altitude=frac(y*.23-.75*ridge+.19);
    float crest=abs(altitude-.485);
    printMask=1-smoothstep(.129-aa,.129+aa,crest);
    float wireY=abs(frac(y*.44+.071*cos(a*1.3))-.5);
    float tower=abs(frac(a*.21+.23)-.5);
    float car=max(tower*.92,abs(wireY-.12)*.55);
    printMask=max(printMask,1-smoothstep(.046-aa,.046+aa,car));
    wire=1-smoothstep(.019-aa,.019+aa,min(wireY,abs(crest-.23)));
    metalColor=float3(.88,.96,1.);
} else if(Motif<17.5){
    // The observatory's solar iris repeated as interlocking circular seals.
    float2 q=frac(float2(a,y)*.202+.5)-.5;
    float r=length(q);
    float arc=abs(abs(q.x)-abs(q.y));
    float axis=min(abs(q.x),abs(q.y));
    float ring=abs(r-.346);
    printMask=max(1-smoothstep(.055-aa,.055+aa,ring),1-smoothstep(.187-aa,.187+aa,r));
    float rays=1-smoothstep(.019-aa,.019+aa,min(arc,axis));
    wire=max(1-smoothstep(.012-aa,.012+aa,abs(r-.23)),rays*smoothstep(.22,.28,r));
    metalColor=float3(.99,.73,.22);
    fill=.34;
} else if(Motif<18.5){
    // Long rain marks, interrupted by charged rails and insulated contacts.
    float2 q=float2(x*.29-y*.12,y*.23+x*.081);
    float stagger=frac(floor(q.x)*.618)*.46;
    float2 s=abs(frac(float2(q.x,q.y-stagger))-.5);
    float run=1-smoothstep(.106-aa,.106+aa,s.x+max(0,s.y-.252));
    float slash=1-smoothstep(.035-aa,.035+aa,abs(s.x-.286));
    printMask=max(run,slash*smoothstep(.11,.22,s.y));
    float pin=length(float2(s.x-.287,s.y-.073));
    wire=max(1-smoothstep(.04-aa,.04+aa,pin),1-smoothstep(.017-aa,.017+aa,abs(s.x-.43)));
    metalColor=float3(.98,.038,.50);fill=.21;
} else{
    // The three-route prismatic star. Folded kites and gold compass points.
    float2 q=abs(frac(float2(a+y*.23,y-a*.23)*.15)-.5);
    float k=max(q.x,q.y)+min(q.x,q.y)*2.45;
    float border=abs(q.x+q.y-.484);
    printMask=1-smoothstep(.438-aa,.438+aa,k);
    printMask=max(printMask,1-smoothstep(.029-aa,.029+aa,border));
    wire=1-smoothstep(.023-aa,.023+aa,min(abs(k-.553),abs(k-.2)));
    metalColor=float3(.99,.613,.152);fill=.335;
}
float farWeight=smoothstep(.31,.91,fw);
float3 ground=BasePigment.rgb;
if(Motif>18.5)ground=lerp(ground,float3(.49,.22,.61),EdgeGlaze*.56);
float3 coat=lerp(ground,AccentInk.rgb,.915*lerp(printMask,fill,farWeight));
coat=lerp(coat,metalColor,saturate(wire)*.88*(1-smoothstep(.07,.29,fw)));
coat=lerp(coat,Stock.rgb,Tags.g);
float detail=1+(Micro.b-.5)*.085*(1-smoothstep(.05,.18,fw));
return saturate(lerp(coat,AlloyTint.rgb,MetalMask)*detail);
""",-355,-640)
sheen=custom('Soft grazing light on exposed enamel',[
    ('Pigment',color),('EdgeGlaze',edge),('Tags',flags),('Motif',finish)],r"""
float lacquer=(1-Tags.g)*(1-Tags.r)*step(15.5,Motif);
float amount=Motif>17.5?.153:.072;
return sqrt(max(0,Pigment.rgb))*lacquer*(.014+EdgeGlaze*amount);
""",118,216)
for n,p in [(normal,u.MaterialProperty.MP_NORMAL),(rough,u.MaterialProperty.MP_ROUGHNESS),
            (exposed,u.MaterialProperty.MP_METALLIC),(color,u.MaterialProperty.MP_BASE_COLOR),
            (sheen,u.MaterialProperty.MP_EMISSIVE_COLOR)]:
    prop(n,p)
if 'SilverLayer' in globals():
    SilverLayer.steel(globals())
    LIB.recompile_material(mat)
assert EAL.save_loaded_asset(mat,False)
u.log('PASSAGE METAL built')
