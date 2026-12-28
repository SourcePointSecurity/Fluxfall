"""Rebuild the in-world weapon impressions and their floating appraisal dial.

Run from an isolated PythonScript commandlet. Both materials share a small
set of instance parameters, with no render targets, reflection actors or
collision. Age and animation intensity are supplied by the local game clock.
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

tex=bring('T_Assay')
lib=u.MaterialEditingLibrary
asset=u.EditorAssetLibrary
props=u.MaterialProperty
typ=u.CustomMaterialOutputType
def material(name,lit):
    global mat
    assert not asset.does_asset_exist('/Game/Finish/'+name)
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Finish',u.Material,u.MaterialFactoryNew())
    assert mat
    mat.set_editor_property('two_sided',True)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT if lit else u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE if lit else u.BlendMode.BLEND_TRANSLUCENT)
def node(kind,x,y,**kwargs):
    new=lib.create_material_expression(mat,kind,x,y)
    for k,v in kwargs.items():new.set_editor_property(k,v)
    return new
def vector(label,xyz,y):return node(u.MaterialExpressionVectorParameter,-1480,y,parameter_name=label,default_value=u.LinearColor(*xyz,1.))
def bind():
    return [('Plate',node(u.MaterialExpressionTextureCoordinate,-1480,-520,coordinate_index=0)),
            ('Tint',vector('AlloyTint',(.21,.77,.99),-265)),
            ('Clock',vector('Progress',(.47,.82,4.),-55))]
def code(title,sources,body,x,y,out=typ.CMOT_FLOAT3):
    pins=[]
    for key,source in sources:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    op=node(u.MaterialExpressionCustom,x,y,description=title,inputs=pins,code=body,output_type=out)
    for key,source in sources:assert lib.connect_material_expressions(source,'',op,key),key
    return op
def emit(op,prop):assert lib.connect_material_property(op,'',prop)
def finish():
    lib.recompile_material(mat)
    assert asset.save_loaded_asset(mat,False)
material('M_Intaglio',True)
base=bind()+[('Edge',node(u.MaterialExpressionTextureCoordinate,-1480,212,coordinate_index=1))]
# The receiver index is a flat UV1 attribute. Isolate the footprint from
# adjacent atlas cells and fade the smallest details in distant views.
index=code('Caster row and column',base,r"""
float slot=floor(Edge.y);
float2 tile=float2(fmod(slot,8.),floor(slot*.125));
return (tile+clamp(Plate+.5,.006,.994))*.125;
""",-1796,668,typ.CMOT_FLOAT2)
stock=node(u.MaterialExpressionTextureSample,-1398,782,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
assert lib.connect_material_expressions(index,'',stock,'UVs')
base.append(('Stamp',stock))
# UV scale is proportional to body length. Anisotropic hairlines on the
# milled face are softened by derivative width before subpixel aliasing.
cut=code('Milled lines, cut edges, travelling assay band',base,r"""
float2 p=Plate*float2(1.0,1.06);
float rail=p.y+(.031+sin(Clock.z*.94)*.024)*sin(p.x*18.3+Clock.z);
float soft=max(.0001,fwidth(rail));
float fine=(sin(rail*740.+.16*sin(p.x*12.1))*.5+.5)*(1.-smoothstep(.001,.008,soft));
float cut=1.-smoothstep(.003,.008+soft,abs(rail+.018));
float inlay=1.-smoothstep(.004,.012+soft,abs(p.y-.046));
float facet=frac(dot(floor(float2(p.x-p.y*.55,p.y)*float2(12,11)),float2(.413347,.62311)));
float plate=.31+.135*facet+.108*fine+.06*sin(dot(p,float2(21.,13.)));
float age=lerp(.51,Clock.x,Clock.y);
float beam=abs(p.x-.37*p.y-lerp(-.75,.75,saturate(age*1.52)));
float eye=exp2(-205.*beam*beam)*Clock.y;
float rarity=saturate(Clock.z/8.);
float fan=1.-smoothstep(.025,.094,max(fwidth(p.x),fwidth(p.y)));
float relief=(Stamp.r-.48)*1.39+(Stamp.b-.48)*.62-Stamp.g*.55;
float casting=clamp(plate+.69*relief*fan,.053,.935);
float fill=lerp(cut+.56*inlay,Stamp.g*.72+smoothstep(.58,.95,Stamp.r),fan);
return float4(casting,fill,eye,rarity);
""",-1018,-333,typ.CMOT_FLOAT4)
base.append(('Metal',cut))
emit(code('Enamel inset on dark gold',base,r"""
float3 alloy=lerp(float3(.28,.35,.42),float3(.78,.46,.19),Metal.w);
float3 lacquer=lerp(float3(.008,.011,.031),Tint.rgb*.153,.80)*Metal.x;
float face=saturate(Edge.x*.54+Metal.y*.155);
return saturate(lerp(lacquer,alloy,face));
""",-464,-616),props.MP_BASE_COLOR)
emit(code('Metal and glass',base,r"""
return saturate(.59+Edge.x*.39+Metal.y*.21);
""",-464,-280,typ.CMOT_FLOAT1),props.MP_METALLIC)
emit(code('Polished edge',base,r"""
return clamp(.52-Metal.x*.12-.21*Edge.x-.07*Metal.z,.19,.52);
""",-464,-40,typ.CMOT_FLOAT1),props.MP_ROUGHNESS)
emit(code('Thin interference and moving reflection',base+[
     ('ViewDir',node(u.MaterialExpressionCameraVectorWS,-982,449)),
     ('FaceNormal',node(u.MaterialExpressionPixelNormalWS,-980,668))],r"""
float angle=abs(dot(normalize(ViewDir),normalize(FaceNormal)));
float grazing=pow(saturate(1.-angle),2.35);
float3 rainbow=.5+.5*cos(6.283*(angle*.71+Plate.x*.53+float3(0,.31,.66)));
float3 body=pow(saturate(Tint.rgb),2.05);
float3 emissive=body*(.010+Metal.x*.206+.058*Metal.y+Metal.w*.028);
emissive+=smoothstep(.66,.94,Stamp.r)*(.18*Tint+.025);
float3 trimLight=lerp(float3(.91,.61,.25),Tint.rgb,.61)*(.006+.29*Edge.x+.089*Metal.y);
float3 sheen=.006*rainbow*Metal.w+Metal.z*(.11*Tint+.018+.044*rainbow);
return min(.95,emissive+trimLight+sheen*(.33+.73*Clock.y)+(.063+.19*Metal.w)*grazing);
""",-470,326),props.MP_EMISSIVE_COLOR)
finish()

material('M_AssayDial',False)
dial=code('Split sweep, tier ticks and mint light',bind(),r"""
float2 p=(Plate-.5)*2.;
float d=length(p);
float width=max(.009,fwidth(d));
float t=lerp(.42,Clock.x,Clock.y);
float power=saturate(Clock.y);
float3 ink=pow(saturate(Tint.rgb),1.9);
float3 gold=float3(1.05,.77,.41);
float inside=saturate(1.-d);
float angle=atan2(p.y,p.x+.00001)*.15915494+.5;
float rotation=frac(angle+.54*t);
float ring=max(0.,1.-smoothstep(.014,.024+width,abs(d-.718)));
float outer=max(0.,1.-smoothstep(.007,.014+width,abs(d-.86)));
float wingtips=smoothstep(.38,.46,abs(frac(2.*rotation+.25)-.5));
float crown=saturate(Clock.z/6.);
float minor=smoothstep(.37,.44,abs(frac(18.*angle)-.5));
float ticks=minor*smoothstep(.665,.705,d)*(1.-smoothstep(.784,.84,d));
float segment=frac((floor(Clock.z)+1.)*angle+t);
float tail=pow(segment,5.);
float pulse=lerp(.12,.33,crown)*(.72+.28*cos(5.*t));
float cut=ring*(.31+tail*.8)+outer*wingtips+ticks*.44*crown;
float3 glint=lerp(ink*1.14,gold,.72*wingtips)*cut;
float3 ground=ink*inside*inside*pulse*.44;
float bed=(1.-smoothstep(.735,.84,d))*.42;
float intensity=(.62+.38*power)*smoothstep(0.,.18,Clock.x)*(1.-smoothstep(.72,.99,Clock.x));
float alpha=saturate(bed+cut+inside*pulse)*intensity*(1.-smoothstep(.89,.998,d));
return float4(min((glint+ground)/max(.13,bed+cut+inside*pulse)*.92,1.25),alpha*.96);
""",-769,-210,typ.CMOT_FLOAT4)
for channel in (0,1):
    mask=node(u.MaterialExpressionComponentMask,-330,-230+215*channel)
    for k in 'rgba':mask.set_editor_property(k,(k=='a')==bool(channel))
    assert lib.connect_material_expressions(dial,'',mask,'')
    emit(mask,props.MP_OPACITY if channel else props.MP_EMISSIVE_COLOR)
finish()
u.log('INTAGLIO READY 2')
