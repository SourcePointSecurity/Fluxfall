"""Build the coastal material using the original 4K Whitewater height field.

Run this file in a Flux editor Python commandlet. No modifications to the source
texture or the materials used by earlier districts. The alpha in the procedural
mesh is a varying coverage mask for run-up, shoals, breakers and rowing wakes.
"""
import runpy
from pathlib import Path
import unreal as ue

library = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
prop = ue.MaterialProperty
prepare = runpy.run_path(str(Path(__file__).with_name("CoastalGraph.py")))["configure"]
sea, texture, make, wire, shade = prepare("M_Lagoon")


def layer(y, scale, velocity):
    uv = make(ue.MaterialExpressionTextureCoordinate, -2320, y, u_tiling=scale[0], v_tiling=scale[1])
    track = make(ue.MaterialExpressionPanner, -2010, y, speed_x=velocity[0], speed_y=velocity[1], fractional_part=True)
    wire(uv, track, "Coordinate")
    color = make(ue.MaterialExpressionTextureSample, -1690, y, texture=texture,
                 sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wire(track, color, "UVs")
    return color


vertex = make(ue.MaterialExpressionVertexColor, -1650, -993)
eye = make(ue.MaterialExpressionCameraVectorWS, -1625, -695)
swell = layer(-455, (.63, .489), (.031, -.017))
ripple = layer(-31, (1.91, 2.38), (-.047, .055))
flecks = layer(413, (3.63, 4.88), (.054, .096))
parts = dict(Swell=swell, Chop=ripple, Lace=flecks, Foam=(vertex, "A"), Edge=(swell, "A"), Curl=(flecks, "A"))
surface = dict(**parts, Ink=vertex, EyeDir=eye)
# The blue channel stores refracted light. Use the coarser field to thin
# the crest first so distant mips still show the direction of the waves.
mix = """
float focus = 0.57*Swell.b + 0.32*Chop.b + 0.11*Lace.b;
float cut = .47*Edge + .29*Curl + .24*Chop.b;
float bubbles = smoothstep(.53, .86, cut + Foam*.54);
float froth = saturate(.92*bubbles + Foam*(.18+.29*Lace.b));
"""
shade(prop.MP_BASE_COLOR, "Sand shelf, suspended silt and the aerated lip", surface, mix + """
float tilt = 1. - saturate(abs(EyeDir.z));
float3 blue = Ink*(.38+.75*focus+.22*Swell.g);
float3 horizon = float3(.072,.229,.312);
float3 scene = lerp(blue, horizon, .34*tilt*tilt);
return lerp(scene, float3(.61,.843,.86), froth);
""", -1041)
shade(prop.MP_NORMAL, "Wind chop over opposing capillary ripples", parts, mix + """
float2 slope = (Swell.rg-.5)*1.06 + (Chop.gr-.5)*float2(.48,-.59) + (Lace.rg-.5)*.195;
return normalize(float3(slope*(1.-froth*.48),1.));
""", -538)
shade(prop.MP_EMISSIVE_COLOR, "Caustic threads, flurries and pale sand", surface, mix + """
float reed = smoothstep(.53,.823,focus+.17*Chop.b) * (1.-froth);
float sky = .12*pow(1.-saturate(abs(EyeDir.z)),4.);
return Ink*(.039+sky+.25*reed) + float3(.35,.73,.67)*(.15*froth+.16*reed);
""", -66)
shade(prop.MP_ROUGHNESS, "Matte froth and blue glass", parts, mix + """
return clamp(.148 + Chop.b*.142 + .423*froth, .15, .81);
""", 411, True)
specular = make(ue.MaterialExpressionConstant, -391, 924, r=.325)
assert graph.connect_material_property(specular, "", prop.MP_SPECULAR)
graph.recompile_material(sea)
assert library.save_loaded_asset(sea, False)
ue.log("FAR SHORE M_Lagoon PASS 4096 BC7 layers=3")
