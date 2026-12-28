"""Build the four next-generation finishes in an isolated UE commandlet.

Run -run=pythonscript -script=.../Art/SilverLayer.py -AllowCommandletRendering
on a project with no finished surfaces of these four names. The original graphs
stay available for lower-cost rendering and comparisons. All texture inputs are
shared with the old graphs except the runtime 11x22 roof lookup on Rill.
"""
import sys, runpy
from pathlib import Path
import unreal as u
HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
Props=u.MaterialProperty
ONE=u.CustomMaterialOutputType.CMOT_FLOAT1
TWO=u.CustomMaterialOutputType.CMOT_FLOAT2
LIB=u.MaterialEditingLibrary
PRESETS=[('WorkshopMaterial','Temper'),('PassageMetal','Hearth'),
         ('GalleriaMaterial','Rivet'),('StratoGraph','Rill')]

class Layers:
    @staticmethod
    def steel(g):
        """Gloss varnish on enamel, dry rubber and scratched conductive rails."""
        g['mat'].set_editor_property('shading_model',u.MaterialShadingModel.MSM_CLEAR_COAT)
        g['mat'].set_editor_property('two_sided',False)
        node,custom,prop=(g[k] for k in ('node','custom','prop'))
        # Existing tangent normal, metal coverage and engravings remain intact.
        # A dielectric top layer on paint, with its own roughness and abrasion.
        clear=custom('Worn transparent varnish',
            [('Mask',g['flags']),('Metallic',g['exposed']),('Motif',g['finish']),
             ('Brush',g['grain']),('Wear',(g['grain'],'A')),('UV',g['uv'])],
            r"""float2 st=UV*25;
float nearWeight=1-smoothstep(.11,.84,max(length(ddx(st)),length(ddy(st))));
float exposed=saturate(Metallic+Mask.g);
float scratches=saturate(Wear*4.1)*nearWeight;
float film=lerp(.49,.87,step(.5,Motif))*(1-exposed)*(1-.76*scratches);
float scatter=abs(Brush.b-.5)*.23+scratches*.21;
float blur=lerp(.295,.183,step(.5,Motif))+scatter+.115*(1-nearWeight);
return float2(film,clamp(blur,.16,.63));""",145,755,TWO)
        for i in range(2):
            part=node(u.MaterialExpressionComponentMask,530,778+165*i,r=i==0,g=i==1,b=False,a=False)
            g['wire'](clear,part,'')
            prop(part,(Props.MP_CUSTOM_DATA0,Props.MP_CUSTOM_DATA1)[i])
        # Fine machining highlights stay local to bare stock. A broad diffuse
        # grip stays stable at grazing angles, including during fast ADS moves.
        sheen=custom('Polished rail / mottled dry grip',
            [('Previous',g['rough']),('Grain',g['grain']),('Mask',g['flags']),
             ('Rail',g['exposed']),('UV',g['uv'])],r"""
float2 q=UV*25;
float footprint=max(length(ddx(q)),length(ddy(q)));
float smoothing=smoothstep(.09,.58,footprint);
float satin=clamp(.23+.19*Grain.b,.24,.49);
float rubber=.71+.14*Grain.b;
return lerp(lerp(Previous,satin,Rail)+.105*smoothing,rubber,Mask.g);""",480,424,ONE)
        prop(sheen,Props.MP_ROUGHNESS)
    @staticmethod
    def armor(g):
        """Reflective hardware and softer fired paint. Preserve emissive masks."""
        custom,prop=(g[k] for k in ('custom','prop'))
        args=[('Paint',g['v']),('Lamp',(g['v'],'A')),('ReliefMap',g['atlas']),
              ('Patina',(g['atlas'],'A'))]
        alloy=custom('Warm brass and cool steel inlay',args,r"""
float3 p=Paint.rgb;
float hi=max(p.r,max(p.g,p.b)), lo=min(p.r,min(p.g,p.b));
float warm=smoothstep(.095,.24,p.r-p.b)*smoothstep(.16,.45,p.g/max(p.r,.02))*
    (1-smoothstep(.74,.86,p.g/max(p.r,.02)))*(1-smoothstep(.32,.51,p.b/max(p.r,.02)));
float silver=(1-smoothstep(.14,.34,(hi-lo)/max(hi,.02))) *
    smoothstep(.105,.34,hi)*(1-smoothstep(.69,.89,hi));
float rim=smoothstep(.54,.75,Patina)*smoothstep(.075,.205,hi);
return saturate(max(warm,silver)*.94+rim*.28)*(1-saturate(Lamp*4));""",48,990,ONE)
        prop(alloy,Props.MP_METALLIC)
        base=custom('Honed substrate and cavities',args+[('Foundation',g['base']),('Metallic',alloy)],
            r"""float3 substrate=lerp(Foundation,sqrt(max(.003,Foundation)),.55*Metallic);
float occlusion=.83+.17*smoothstep(.08,.49,Patina);
return saturate(substrate*lerp(occlusion,1,saturate(4*Lamp)));""",476,-303)
        prop(base,Props.MP_BASE_COLOR)
        rough=custom('Satin armor with polished inlay',args+[('Metallic',alloy)],
            r"""float r=clamp(ReliefMap.b,.16,.93);
float micro=lerp(.055,-.064,smoothstep(.24,.78,Patina));
return clamp(lerp(.265+.57*r,.136+.351*r,Metallic)+micro,.205,.84);""",515,684,ONE)
        prop(rough,Props.MP_ROUGHNESS)
        # Modulate the tangent normal without flattening the silhouette.
        normal=custom('Rolled plate and punched texture',
            [('Slopes',g['atlas']),('Depth',g['detail']),('Lamp',(g['v'],'A'))],
            r"""float2 slope=(Slopes.rg*2-1)*Depth*1.52;
return normalize(float3(slope*(1-saturate(Lamp*3)),1));""",498,408)
        prop(normal,Props.MP_NORMAL)
    @staticmethod
    def course(g):
        """World-locked film on deck faces. The texture is already resident."""
        node,custom,prop=(g[k] for k in ('node','custom','prop'))
        field=g['vector']('Exposure',(0.,.4,1.),1487)
        time=node(u.MaterialExpressionTime,-1954,1770)
        # Deck and panel batches can contain tall sides as well as level
        # surfaces. Project onto the actual face to avoid vertical streaks.
        plane=custom('Vertical sheets and horizontal decks',
            [('P',g['position']),('N',g['face'])],r"""
float3 a=abs(N);
return a.z>.63?P.xy:(a.x>a.y?P.yz:P.xz);""",-2128,-897,TWO)
        macro=custom('Off axis coverage',[('P',plane),('N',g['face'])],
            'return float2(P.x*.74+P.y*.63, P.y*.74-P.x*.63)*(abs(N.z)>.63?.00039:.00148);',-1770,-899,TWO)
        stock=custom('Riveted panel, gasket and salt line',
            [('ST',plane),('N',g['face'])],r"""
float side=1.-smoothstep(.54,.73,abs(N.z));
float2 period=float2(180.,112.);
float2 cell=ST/period;
float2 edge=abs(frac(cell+.5)-.5)*period;
float fw=max(fwidth(ST.x),fwidth(ST.y));
float detail=(1.-smoothstep(.87,6.55,fw))*side;
float joinWidth=min(edge.x,edge.y);
float inset=1.-smoothstep(.46,1.11+.62*fw,joinWidth);
float ridge=smoothstep(.88,1.73,joinWidth)*(1.-smoothstep(1.73,3.85+.66*fw,joinWidth));
float rivet=1.-smoothstep(.7,1.72+.57*fw,length(edge-float2(5.2,5.2)));
float2 seed=frac(floor(cell)*float2(.1193,.1091));
seed+=dot(seed.xy,seed.yx+17.38);
float metal=frac((seed.x+seed.y)*seed.y)-.5;
float stripe=(1.-smoothstep(3.,5.8+fw,abs(edge.y-14.5)))*.108;
float salt=1.-smoothstep(8.,104.,ST.y);
return float3(side,detail*(ridge*.31-inset*.51-rivet*.42-stripe)+
       side*(metal*.145-salt*.224),saturate(inset+rivet)*detail);
""",-824,-2052)
        broad=node(u.MaterialExpressionTextureSampleParameter2D,-1420,-945,
                parameter_name='Surface',texture=g['tex'],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        g['wire'](macro,broad,'UVs')
        # Arena's spatial index, with the same world-space orientation as
        # impacts and footsteps. The lower half stores heights. Use point
        # sampling at LOD 0 so adjacent buildings never share a roof.
        parcels=node(u.MaterialExpressionTextureObjectParameter,-2320,-1560,
                parameter_name='Parcels',texture=g['tex'],
                sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        eaves=custom('Overhang, drip line and worn floor joints',
            [('P',g['position']),('RoofMap',parcels),('Ng',g['face']),
             ('Mapped',g['scalar']('Covered',0.,-1780))],r"""
float2 cell=clamp(floor(P.xy*.0005+5.5),0,10);
float2 uv=(cell+.5)/float2(11,22);
float4 footprint=Texture2DSampleLevel(RoofMap,RoofMapSampler,uv,0);
float2 roof=Texture2DSampleLevel(RoofMap,RoofMapSampler,uv+float2(0,.5),0).rg;
float2 rel=P.xy-(cell-5.)*2000.-footprint.xy;
float2 edge=footprint.zw-abs(rel);
float shelter=smoothstep(-22.,28.,min(edge.x,edge.y))*Mapped*roof.y*
    smoothstep(3.,25.,roof.x-P.z)*smoothstep(.75,.97,Ng.z);
float2 plate=P.xy*float2(.005,.01);
float2 pixel=max(fwidth(plate),.0001);
float2 joint=abs(frac(plate+.5)-.5)/pixel;
float seam=1.-smoothstep(.45,1.4,min(joint.x,joint.y));
float grain=sin(plate.x*384.+sin(plate.y*1.4)*.08);
grain*=1.-smoothstep(.001,.008,pixel.x);
float visibility=1.-smoothstep(.025,.18,max(pixel.x,pixel.y));
return float3(shelter,seam*visibility,grain);""",-912,-1482)
        env=[('Eaves',eaves),('Climate',field),('Slopes',g['tile']),('Patch',(broad,'A')),
             ('Broad',broad),('Ng',g['face']),('Terrain',(g['tile'],'A')),
             ('Mean',g['finish']),('P',g['position'])]
        film=custom('Seepage / wind burnish / ice pack / rain',env,r"""
float mask=smoothstep(.74,.982,Ng.z);
float low=(Mean.x-Patch)*3.35+(Mean.x-Terrain)*1.51;
low+=.19*sin(dot(P.xy,float2(.00187,.00261)))+.16*sin(dot(P.xy,float2(.0033,-.00144)));
float ice=1-saturate(abs(Climate.x-2));
float wet=smoothstep(.12,.55,low+Climate.y*.56);
float high=smoothstep(.07,.42,-low+.13);
return (1.-Eaves.x)*mask*float2(wet,ice*high);""",-211,-372,TWO)
        prop(custom('Saturation from water and a rime edge',
            [('Film',film),('SurfaceColor',g['base']),('Climate',field),('Eaves',eaves),('Panel',stock),
             ('Wide',broad),('Terrain',(g['tile'],'A'))],r"""
float foundry=1-saturate(abs(Climate.x-1));
float3 substrate=SurfaceColor*(.82+.33*Wide.b);
substrate*=max(.26,1.+Panel.y+(Wide.r-.5)*.48*Panel.x);
float3 heat=float3(1.04,.91,.78);
float3 filterColor=lerp(float3(.61,.72,.80),heat,foundry);
float3 damp=substrate*lerp(float3(1,1,1),filterColor,Film.x);
float3 snow=lerp(float3(.54,.64,.73),float3(.85,.91,.97),saturate(Terrain));
float3 steel=substrate*float3(.87,.92,1.01)*(1.-.32*Eaves.y+.035*Eaves.z);
return saturate(lerp(lerp(damp,snow,Film.y*.27),steel,Eaves.x));""",335,-595),Props.MP_BASE_COLOR)
        prop(custom('Weathered aggregate roughness',
            [('Film',film),('Existing',g['rough']),('Climate',field),('Wide',broad),('Eaves',eaves),('Panel',stock)],
            r"""float furnace=1-saturate(abs(Climate.x-1));
float ice=1-saturate(abs(Climate.x-2));
float pool=lerp(.148+.094*Wide.b,.315,furnace);
float baseline=clamp(.25+.64*Existing,.27,.82);
baseline=lerp(baseline,.42+.19*Wide.b+.23*Panel.z,Panel.x);
float dry=.35+.23*Wide.b+.16*Eaves.y+.035*Eaves.z;
return lerp(lerp(lerp(baseline,pool,Film.x),.46+.23*Wide.b,Film.y*ice),dry,Eaves.x);""",368,250,ONE),Props.MP_ROUGHNESS)
        prop(custom('Insulating film',
            [('Film',film),('Existing',g['metal']),('Climate',field),('Eaves',eaves),('Panel',stock)],
            r"""float furnace=1-saturate(abs(Climate.x-1));
float alloy=lerp(Existing,.31-.23*Panel.z,Panel.x);
return saturate(lerp(alloy*(1-Film.x)+.53*furnace*Film.x,.52-.28*Eaves.y,Eaves.x));""",378,0,ONE),Props.MP_METALLIC)
        normal=custom('Rain rings and calm film',
            [('Film',film),('Clock',time),('Climate',field),('Geometry',g['face']),
             ('Raised',g['normal']),('P',g['position']),('Wide',broad),('Panel',stock),('ST',plane)],
            r"""float rain=step(2.5,Climate.x)*Climate.z*Film.x;
float2 p=P.xy*.01085;
float2 id=floor(p);
float3 r=frac(id.xyx*float3(.1031,.11369,.13787));
r+=dot(r,r.yzx+19.19);
float3 seed=frac((r.xxy+r.yxx)*r.zyx);
float2 xy=frac(p)-(.31+.38*seed.xy);
float d=length(xy);
float age=frac(Clock*(.69+.52*seed.x)+seed.z);
float phase=d-(.025+age*.27);
float fw=max(length(ddx(p)),length(ddy(p)));
float fade=(1-smoothstep(.024,.075,fw))*(1-smoothstep(.24,.307,d));
float ring=sin(phase*111)*saturate(1-abs(phase)*14.)*saturate(age*15.)*(1-age);
float2 wave=rain*ring*(xy/max(.013,d))*.082*fade;
float3 base=lerp(Raised,normalize(Geometry),.73*Film.x);
float2 lip=(frac(ST/float2(180,112)+.5)-.5)*float2(180,112);
float2 raised=sign(lip)*(1.-smoothstep(.34,2.04,abs(lip)));
float2 ag=(Wide.rg-.5)*.183-.24*raised*(1.-smoothstep(1.,5.6,max(fwidth(ST.x),fwidth(ST.y))));
float3 forged=abs(Geometry.x)>abs(Geometry.y)?float3(0.,ag):float3(ag.x,0.,ag.y);
return normalize(base+float3(wave+(Wide.rg-.5)*.094*Film.x,0)+Panel.x*forged);""",388,955)
        prop(normal,Props.MP_NORMAL)
        prop(g['scalar']('Reflection level',.5,2070),Props.MP_SPECULAR)

for module,surface in PRESETS:
    runpy.run_path(str(HERE/(module+'.py')),
                   init_globals={'SilverLayer':Layers,'LayerAsset':'M_'+surface})
    assert u.EditorAssetLibrary.does_asset_exist('/Game/Finish/M_'+surface)
    u.log('FLUX LAYER BUILT '+surface)
u.log('SILVER READY 4')
