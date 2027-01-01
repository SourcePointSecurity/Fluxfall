"""Spindrift, soft salt foam with wake, current and buoy cues on one material.

Bake with Unreal's PythonScript commandlet. Reuse the water field at two
largely unrelated scales. Both are anchored in world space so a moving crest
picks up bubbles without texture seams, even across disconnected quads.
"""
from pathlib import Path
import runpy
import unreal as ue

prepare = runpy.run_path(str(Path(__file__).with_name("CoastalGraph.py")))["configure"]
material, tile, node, connect, shade = prepare("M_Spindrift")
material.set_editor_property("two_sided", True)
material.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
world = node(ue.MaterialExpressionWorldPosition, -2360, 120)
edge = node(ue.MaterialExpressionTextureCoordinate, -1200, -706)
flags = node(ue.MaterialExpressionVertexColor, -1220, -484)


def field(y, name, body):
    pin = ue.CustomInput()
    pin.set_editor_property("input_name", "P")
    uv = node(ue.MaterialExpressionCustom, -1960, y, description=name,
              code=body, inputs=[pin], output_type=ue.CustomMaterialOutputType.CMOT_FLOAT2)
    connect(world, uv, "P")
    sample = node(ue.MaterialExpressionTextureSample, -1530, y, texture=tile,
                  sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    connect(uv, sample, "UVs")
    return sample


tide = field(-74, "Stretched ridges at the lip",
             "return (P.xy + float2(.17,-.27)*P.z)*float2(.00159,.00213);")
lace = field(424, "Splayed spray breaks up the long ridges",
             "return float2(.8*P.y-.6*P.x, .8*P.x+.6*P.y+.31*P.z)*.00539;")
prop = ue.MaterialProperty
# Flags are (guidance, head taper, spray drop). Alpha controls end softening.
# Keep a narrow bright core at the centre of gameplay cues even in flat mips.
shade(prop.MP_OPACITY, "Soft rim, broken edges, readable current", {
    "StripUV": edge, "Flags": flags, "Tip": (flags, "A"),
    "Tide": tide, "Lace": lace, "Whorl": (tide, "A"), "Bubbles": (lace, "A")
}, """
float2 st = saturate(StripUV);
float endDist = min(st.y, 1.-st.y);
float drift = clamp((Tide.r-.5)*1.19 + (Lace.g-.5)*.56, -.35, .35);
float ridge = (st.x*2.-1.) + drift*(1.-.67*Flags.r)*(1.-Flags.b);
float width = (1.-Flags.g*(.12+.66*(1.-st.y)))*lerp(1.,.6+.4*st.y,Flags.b);
float d = abs(ridge) / max(width,.18);
float fade = lerp(1., smoothstep(0., .26, endDist), Tip);
float wash = (Tide.b-.44)*.88 + (Lace.b-.44)*.67 + (Whorl-.25)*.84 + (Bubbles-.25)*.61;
float air = smoothstep(.09,.93, .82 - .87*d + wash*1.14);
float core = saturate(1.-d*d*1.94);
float film = max(.19*core, air*.79);
film = max(film, Flags.r*(core*.86 + .14*air));
float drop = 1.-smoothstep(.33,1., d*d+pow(abs(2.*st.y-1.),2.));
return saturate(lerp(fade*film, drop*.91, Flags.b) * (1.-smoothstep(.72,1.,abs(st.x*2.-1.))));
""", -389, True)
shade(prop.MP_EMISSIVE_COLOR, "Air, sea glass, pale tips", {
    "Flags": flags, "Lace": lace, "Whorl": (tide, "A")
}, """
float t = saturate(.11 + .74*Lace.b + .69*Whorl + .14*Flags.r + .16*Flags.b);
return lerp(float3(.19,.57,.63),float3(1.14,1.51,1.43),t);
""", 240)
ue.MaterialEditingLibrary.recompile_material(material)
assert ue.EditorAssetLibrary.save_loaded_asset(material, False)
ue.log("FAR SHORE M_Spindrift PASS 4096 BC7 soft cues")
