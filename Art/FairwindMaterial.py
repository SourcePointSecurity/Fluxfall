"""Unreal PythonScript commandlet for the fleet and island skyline.

Each mesh shares one material slot. An exact face ID in vertex alpha gives
brass, painted hulls, sandstone, canvas, lava and lamps separate responses.
No screen-space reflections, pixel-scrolling waves or runtime parameters.
"""
import runpy
from pathlib import Path
import unreal as ue

library = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
prop = ue.MaterialProperty
prepare = runpy.run_path(str(Path(__file__).with_name("CoastalGraph.py")))["configure"]
fleet, texture, make, wire, shade = prepare("M_Fairwind")
paint = make(ue.MaterialExpressionVertexColor, -1630, -610)
wear = make(ue.MaterialExpressionTextureSample, -1630, 6, texture=texture,
            sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
# Every triangle corner gets the same class. Bands are 32 steps apart for
# reliable decoding through vertex interpolation and platform precision.
inputs = dict(Grain=wear, Scale=(wear, "A"), Mark=(paint, "A"))
zones = """
float band = round(Mark * 7.96875);
float rock = 1. - saturate(band);
float steel = 1. - saturate(abs(band - 1.));
float canvas = 1. - saturate(abs(band - 2.));
float brass = 1. - saturate(abs(band - 3.));
float fire = 1. - saturate(abs(band - 4.));
float cabin = 1. - saturate(abs(band - 5.));
float salt = smoothstep(.35, .73, Grain.b * .65 + Scale * .35);
"""
shade(prop.MP_BASE_COLOR, "Sun-bleached canvas and mineral grain", dict(**inputs, Ink=paint), zones + """
float3 finish = Ink * (.83 + .23*Grain.g + .12*Grain.b);
float3 stone = Ink*(.66 + .49*Grain.b + .26*Scale);
finish = lerp(finish, stone, rock);
finish += float3(.074,.085,.084)*salt*(steel+.46*canvas+.63*rock);
return saturate(lerp(finish, float3(.115,.39,.354), brass*salt*.43));
""", -791)
shade(prop.MP_NORMAL, "Sand, pitted iron and stretched cloth", inputs, zones + """
float depth = .041+.42*rock+.185*steel+.124*brass+.054*canvas;
return normalize(float3((Grain.rg-.5)*depth,1.));
""", -384)
shade(prop.MP_ROUGHNESS, "Polished lanterns and salt wear", inputs, zones + """
return clamp(.31+.37*rock+.13*steel+.44*canvas+.08*fire-.12*cabin+.17*salt,.21,.92);
""", 8, True)
shade(prop.MP_METALLIC, "Oxidised brass and metal", inputs, zones + """
return (.28*steel + .84*brass)*(1.-.61*salt);
""", 421, True)
shade(prop.MP_EMISSIVE_COLOR, "Caldera veins and cold lookout light", dict(**inputs, Ink=paint), zones + """
float3 ember = float3(2.41,.446,.061) * fire * (.57 + .94*Grain.b);
float3 glass = float3(.575,1.44,1.72)*cabin;
return Ink*(.046+.053*canvas+.029*steel) + ember + glass;
""", 814)
graph.recompile_material(fleet)
assert library.save_loaded_asset(fleet, False)
ue.log("FAR SHORE M_Fairwind PASS 4096 BC7 surfaces=6")
