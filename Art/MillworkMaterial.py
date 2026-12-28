"""Two procedural industrial surfaces, rebuilt in an empty Unreal project.
The single packed BC7 tile is shared by every opaque batch, with all hit
detection and instancing retained. Powered lenses never use world position,
so sliding doors and signals keep their details when they move.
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

u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
NAME='M_Refinery'

assert not EAL.does_asset_exist(DEST+'/'+NAME),'Existing material'
def bring(TILE):
    src=HERE/(TILE+'.tga')
    assert src.stat().st_size==16777234,src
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
    if hasattr(u, 'AssetCompilingManager'):
        cm=u.AssetCompilingManager
        if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'): cm.get().finish_all_compilation()
    u.log('FLUX WEAR edge %d x %d'%(tex.blueprint_get_size_x(),tex.blueprint_get_size_y()))
    assert tex.blueprint_get_size_x()==tex.blueprint_get_size_y()==2048
    
    return tex

tex=bring('T_Millwork')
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


def instanced():
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property('two_sided',False)
    mat.set_editor_property('tangent_space_normal',False)
    LIB.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
def complete():
    LIB.recompile_material(mat)
    assert EAL.save_loaded_asset(mat,False)

Props=u.MaterialProperty
Kind=u.CustomMaterialOutputType
ONE=Kind.CMOT_FLOAT1
TWO=Kind.CMOT_FLOAT2
FOUR=Kind.CMOT_FLOAT4
instanced()
tint=vector('Color',(.27,.34,.41),-1379)
sheet=vector('Sheet',(1.,.73,.54),-1100)
metal=vector('Foundry',(.34,.26,.6),-830)
world=node(u.MaterialExpressionWorldPosition,-2660,-556)
geom=node(u.MaterialExpressionVertexNormalWS,-2660,72)
normal=node(u.MaterialExpressionVertexInterpolator,-2336,60)
wire(geom,normal,'')
panel=custom('Fabric orientation, in centimeters',[('P',world),('N',normal),('Profile',sheet)],
   """float3 n=abs(N);
float2 st=n.z>.65?P.xy:(n.x>n.y?P.yz:P.xz);
return st*Profile.x;""",-1984,-542,TWO)
# Two correlated scales, sub-mm scratches respond to near light while
# long deposits describe weathering over several panels.
bind=[('ST',panel)]
fine=custom('Mill marks',[('ST',panel)],'return ST*float2(.00368,-.00368);',-1563,50,TWO)
wash=custom('Rain and steam carry',[('ST',panel)],
            'return ST*float2(.00132,-.00107)+float2(.31,.47);',-1552,390,TWO)
tiles=[]
for j,axis in enumerate((fine,wash)):
    m=node(u.MaterialExpressionTextureSample,-1230,32+j*409,texture=tex,
           sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wire(axis,m,'UVs')
    tiles.append(m)
    bind.extend([('Tool' if j==0 else 'Stain',m),('FineL' if j==0 else 'BroadL',(m,'A'))])

bind.extend([('Sheet',sheet),('TypeMask',metal),('InNormal',normal)])
joints=custom('Fasteners, recessed joints and burnished shoulders',bind,r"""
float2 period=float2(248.,124.);
float2 cell=ST/period;
float2 edge=abs(frac(cell+.5)-.5)*period;
float d=min(edge.x,edge.y);
float w=max(fwidth(ST.x),fwidth(ST.y));
float fade=(1.-smoothstep(.92,7.25,w))*Sheet.y;
float crease=1.-smoothstep(.38,.87+w*.72,d);
float lip=smoothstep(.58,1.9+w*.41,d)*(1.-smoothstep(1.9,3.3+w*.62,d));
float radius=length(edge-float2(5.8,5.8));
float bolt=1.-smoothstep(.71,1.28+.68*w,radius);
float collar=1.-smoothstep(.33,.78+.67*w,abs(radius-1.48));
float2 chunk=frac(floor(cell)*float2(.1207,.1013));
chunk+=dot(chunk.yx,chunk.xy+13.36);
float variation=frac((chunk.x+chunk.y)*chunk.x);
float exposed=saturate(Tool.b*(.23+.96*TypeMask.y)+Stain.b*.15+lip*(.12+Tool.b*.8));
return float4(fade*(crease+.56*collar+.36*bolt),fade*lip,
              exposed*Sheet.y,lerp(.5,variation,Sheet.y));
""",-662,-548,FOUR)
bind.append(('Joint',joints))
base=custom('Salt bloom, oil and chipped topcoat',bind+[('Pigment',tint)],r"""
float oxide=TypeMask.z;
float grain=(FineL-.53)*.54+(BroadL-.52)*.71;
float dirt=smoothstep(.085,.32,.52-BroadL+.34*Stain.b);
float3 substrate=lerp(float3(.19,.23,.28),float3(.38,.24,.16),oxide);
float3 paint=Pigment*max(.41, .98+(Joint.w-.5)*.145+grain);
float3 weather=lerp(float3(.67,.81,.91),float3(.75,.51,.36),oxide);
paint=lerp(paint,paint*weather,dirt*(.27+.63*TypeMask.y));
float3 coated=lerp(paint,substrate*(.51+.62*FineL),Joint.z*.68);
return saturate(coated*max(.26,1.-.57*Joint.x+.22*Joint.y));
""",-132,-768)
prop(base,Props.MP_BASE_COLOR)
prop(custom('Exposed alloy',bind,r"""
float stripped=lerp(TypeMask.x,.91,Joint.z);
return saturate(stripped*(1.-.52*Joint.x)+.17*Joint.y);""",-122,-424,ONE),Props.MP_METALLIC)
prop(custom('Surface finish after abrasion',bind,r"""
float coat=Sheet.z-.087*Sheet.y+.12*(.53-FineL)+.18*(.56-BroadL);
return clamp(coat+.17*Joint.x-.11*Joint.y-.21*Joint.z,.205,.93);""",-136,-87,ONE),Props.MP_ROUGHNESS)
norm=custom('World-space seams with filtered surface normals',bind,r"""
float3 n=normalize(InNormal);
float3 ab=abs(n);
float2 period=float2(248.,124.);
float2 slip=(frac(ST/period+.5)-.5)*period;
float2 ds=abs(slip);
float2 delta=slip-sign(slip)*float2(5.8,5.8);
float radius=length(delta);
float fw=max(fwidth(ST.x),fwidth(ST.y));
float nearWeight=1.-smoothstep(.64,4.9,fw);
float2 screw=delta/max(radius,.05)*(1.-smoothstep(.23,1.86,radius))*.19;
float2 lip=sign(slip)*(1.-smoothstep(.30,2.03,ds));
float2 profile=(-.235*lip+screw)*Sheet.y*nearWeight;
float2 rough=(Tool.rg-.5)*(.137+.22*Sheet.y)+(Stain.rg-.5)*.114;
float2 bump=profile+rough*float2(1,-1);
float3 offset=ab.z>.65?float3(bump,0):(ab.x>ab.y?float3(0,bump):float3(bump.x,0,bump.y));
return normalize(n+offset-n*dot(n,offset));
""",-155,286)
prop(norm,Props.MP_NORMAL)
prop(custom('Recess shadow',bind,'return 1.-.42*min(1.,Joint.x);',-160,612,ONE),Props.MP_AMBIENT_OCCLUSION)
complete()

assert not EAL.does_asset_exist(DEST+'/M_Louver')
mat=TOOLS.create_asset('M_Louver',DEST,u.Material,u.MaterialFactoryNew())
assert mat
instanced()
ng=node(u.MaterialExpressionVertexNormalWS,-2318,4)
nf=node(u.MaterialExpressionVertexInterpolator,-1990,4)
wire(ng,nf,'')
eye=node(u.MaterialExpressionCameraVectorWS,-1800,460)
lamp=vector('Color',(2.1,.79,.23),-540)
uv=node(u.MaterialExpressionTextureCoordinate,-1864,-300,coordinate_index=0)
shell=[('Local',uv),('Copper',lamp),('ViewDir',eye),('Surface',nf)]
light=custom('Rounded gasket, prismatic ribs and reflector cup',shell,r"""
float2 p=Local-.5;
float2 ray=abs(p);
float2 fw=fwidth(Local);
float angle=saturate(abs(dot(normalize(ViewDir),normalize(Surface))));
float2 glass=ray-float2(.442,.442);
float d=length(max(glass,0.))+min(max(glass.x,glass.y),0.)-.032;
float w=clamp(.47*max(fw.x,fw.y),.004,.075);
float arc=1.-smoothstep(-w,w,d);
float2 response=1.-smoothstep(.032,.11,fw);
float2 ridge=cos(Local*float2(75.398,43.982))*response;
float linework=1.-smoothstep(.003,.03+w,abs(d+.036));
float fresnel=pow(1.-angle,3.);
float frost=1.+.053*ridge.x+.078*ridge.y+.13*linework;
float hot=1.-smoothstep(.01,.45,length(p*float2(.63,1.05)));
float3 core=lerp(Copper,max(Copper,(Copper.gbr+Copper.brg)*.28),hot*.49);
float farGate=smoothstep(.026,.30,max(fw.x,fw.y));
float outputLevel=lerp(arc*(.856+.056*angle+.207*hot)*frost,.94,farGate);
return max(0.,core*outputLevel+.064*fresnel*arc);
""",-805,-248)
prop(light,Props.MP_EMISSIVE_COLOR)
prop(custom('Ceramic housing',shell,r"""
float edge=saturate(max(abs(Local.x-.5),abs(Local.y-.5))*2.);
return lerp(float3(.03,.046,.065),float3(.088,.109,.124),smoothstep(.84,.99,edge));
""",-796,11),Props.MP_BASE_COLOR)
prop(scalar('Alloy',.48,970),Props.MP_METALLIC)
prop(scalar('Glass',.215,1190),Props.MP_ROUGHNESS)
complete()
u.log('MILLWORK READY 3')
