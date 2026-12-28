"""Unreal PythonScript commandlet. Requires T_Millwork in the isolated project.
One opaque, lit material for static Blender-made props. Vertex rgb stores
the original palette and alpha flags a lamp. UVs are local to the assembly.
"""
import unreal as u
lib=u.MaterialEditingLibrary
eal=u.EditorAssetLibrary
dest='/Game/Finish'
title='M_Anneal'
props=u.MaterialProperty
kind=u.CustomMaterialOutputType
tex=u.load_asset(dest+'/T_Millwork')
assert tex and not tex.get_editor_property('srgb') and not eal.does_asset_exist(dest+'/'+title)
m=u.AssetToolsHelpers.get_asset_tools().create_asset(title,dest,u.Material,u.MaterialFactoryNew())
assert m
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
m.set_editor_property('two_sided',False)
m.set_editor_property('tangent_space_normal',True)
def node(cls,x,y,**attrs):
    o=lib.create_material_expression(m,cls,x,y)
    assert o
    for k,value in attrs.items():o.set_editor_property(k,value)
    return o
def wire(a,b,pin):
    z=a if isinstance(a,tuple) else (a,'')
    assert lib.connect_material_expressions(z[0],z[1],b,pin),pin
def custom(label,inputs,code,x,y,typ=kind.CMOT_FLOAT3):
    pins=[]
    for k,src in inputs:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',k)
        pins.append(pin)
    out=node(u.MaterialExpressionCustom,x,y,description=label,inputs=pins,output_type=typ,code=code)
    for k,src in inputs:wire(src,out,k)
    return out
def put(k,src):
    assert lib.connect_material_property(src,'',k)
def coord(j):
    return node(u.MaterialExpressionTextureCoordinate,-1740,-550+j*154,coordinate_index=j)
uv=coord(0)
tool=node(u.MaterialExpressionTextureSample,-1310,65,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
wire(uv,tool,'UVs')
v=node(u.MaterialExpressionVertexColor,-1625,480)
bind=[('Polar',coord(1)),('Meta',coord(2)),('Wear',tool),('Deposit',(tool,'A')),('Dye',v),('Hot',(v,'A'))]
# Evaluate the grate in the cylindrical coordinate system of the basin.
# Multiple-of-2*pi periodic functions remove the atan2 seam and the derivative
# filter is measured in centimeters, so the seam stays equally sharp.
ridge=custom('Perforated vent grille, heat bands, char and luminous enamel',bind,r"""
float r=length(Polar);
float q=atan2(Polar.y,Polar.x+.00001);
float z=Meta.x;
float pot=1.-step(.5,Meta.y);
float lamp=step(.5,Hot);
float f=max(fwidth(Polar.x),max(fwidth(Polar.y),fwidth(z)));
float nearMask=1.-smoothstep(.39,2.9,f);
float door=pot*lamp*step(60.,z)*(1.-step(73.,z));
float lip=smoothstep(61.7,63.9,z)*(1.-smoothstep(68.3,70.3,z));
float grill=1.-smoothstep(.28,.54,cos(36.*q));
float cut=door*(1.-lip*lerp(.60,grill,nearMask));
float ribs=(.75+.25*cos(20.*q+z*3.67))*nearMask;
float holes=1.-smoothstep(-.3,.4,cos(24.*q+.42)*cos(.491*z)-.67);
float rim=pot*(1.-lamp)*smoothstep(57.,86.,z);
float coal=pot*lamp*step(96.,z)*(1.-step(40.3,r));
float sparks=saturate((Wear.b-.09)*2.+.4+(.61-Deposit)*1.43);
float kiln=coal*(.27+.73*sparks);
float rimStripe=pot*(1.-lamp)*smoothstep(.13,.45,cos(z*1.4))*smoothstep(90.,93.,z)*(1.-smoothstep(95.,95.5,z));
float glow=lamp*(1.-cut)*lerp(1.,.86+.14*ribs,nearMask);
return float4(glow,rim,coal>0.?kiln:0.,saturate(cut+.28*rimStripe*(1.-holes)*nearMask));
""",-854,-210,kind.CMOT_FLOAT4)
bind.append(('Grille',ridge))
put(props.MP_BASE_COLOR,custom('Burnished steel with soot and copper heat stain',bind,r"""
float3 paint=pow(saturate((Dye+.055)/1.055),2.4);
float burner=1.-step(.5,Meta.y);
float zinc=smoothstep(.39,.82,Dye.b);
float3 bright=lerp(float3(.174,.217,.266),float3(.32,.28,.205),zinc);
float3 cast=lerp(paint*1.14+float3(.005,.007,.013),bright,.068+.11*burner);
float3 blued=lerp(float3(.093,.11,.146),float3(.27,.123,.048),smoothstep(.32,.75,Deposit));
float ash=saturate((.75-Deposit)*2.6);
float3 metal=lerp(cast,blued*max(.125,.89-.81*ash),Grille.y*.86);
metal=lerp(metal,float3(.087,.068,.049),Grille.w);
metal=lerp(metal,float3(.25,.218,.192),saturate(.56*Wear.b));
return saturate(metal*(.64+.69*Deposit)*(1.-.84*Grille.x));
""",-439,-704))
put(props.MP_METALLIC,custom('Metal beneath enamel',bind,r"""
float base=Meta.y<.5?.695:.44;
return saturate((base+.19*Grille.w+.24*Wear.b-.32*Grille.y)*(1.-.88*Grille.x));""",-452,-396,kind.CMOT_FLOAT1))
put(props.MP_ROUGHNESS,custom('Polished edges and oxidation',bind,r"""
return clamp(.32+.21*(1.-Deposit)+.17*Grille.y-.12*Wear.b-.18*Grille.x,.2,.69);
""",-456,-85,kind.CMOT_FLOAT1))
put(props.MP_NORMAL,custom('Machining and corrosion',bind,r"""
return normalize(float3((Wear.rg-.5)*float2(.54,-.54)*(1.-.79*Grille.x),1.));
""",-460,231))
put(props.MP_EMISSIVE_COLOR,custom('Hotbed and recessed safety lighting',bind,r"""
float pot=1.-step(.5,Meta.y);
float3 flag=pow(saturate((Dye+.055)/1.055),2.4);
float3 lamp=flag*(Meta.y>1.5?1.75:2.8);
float3 bronze=float3(1.63,.286,.018)*(1.+.67*Deposit);
float3 source=lerp(lamp,bronze,pot);
float3 fire=float3(1.37,.073,.003)*Grille.z;
float fringe=pot*(1.-Hot)*smoothstep(.36,.97,Deposit)*smoothstep(82.,109.,Meta.x);
return Grille.x*source+fire+float3(.18,.033,.005)*fringe;
""",-450,530))
lib.recompile_material(m)
assert eal.save_loaded_asset(m,False)
u.log("ANNEAL READY")
