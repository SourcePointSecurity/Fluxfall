"""Editor commandlet for the wearable Far Shore cape.

Two packets of two vectors drive current and previous motion. The previous
frame expression lets Unreal recover velocity for each vertex under temporal
upscaling. Both passes sample identical, pinned, normalized garment space.
"""
import runpy
from pathlib import Path
import unreal as u

graph = u.MaterialEditingLibrary
prop = u.MaterialProperty
setup = runpy.run_path(str(Path(__file__).with_name("CoastalGraph.py")))["configure"]
cloth, tile, make, wire, shade = setup("M_Mainsail")
cloth.set_editor_property("two_sided", True)

dye = make(u.MaterialExpressionVertexColor, -1530, -1403)
hull = make(u.MaterialExpressionTextureCoordinate, -1770, -918, coordinate_index=1)
weft = make(u.MaterialExpressionTextureSample, -1550, -1892, texture=tile,
            sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
# Four stripes on the shoulders, skill inlays and raised trim use the same
# vertex colours as the armour shop. World light moves over the woven base.
shade(prop.MP_BASE_COLOR, "Woven dye", {
    "Ink": dye, "Lit": (dye, "A"), "Thread": weft, "Etch": (weft, "A")},
    "return Ink*lerp(.51+.59*saturate(Thread.b*1.2+Etch*.17),1.,Lit);", -1926)
shade(prop.MP_ROUGHNESS, "Stitched satin", {"Thread": weft, "Etch": (weft, "A")},
      "return clamp(.82-.23*Etch-.053*Thread.b,.48,.84);", -1445, True)
shade(prop.MP_METALLIC, "Silver warp", {"Thread": weft},
      "return .075+.09*Thread.b;", -1087, True)
surge = make(u.MaterialExpressionVectorParameter, -1530, -1041, parameter_name="Burst",
             default_value=u.LinearColor(0., 0., 0., 0.))
shade(prop.MP_EMISSIVE_COLOR, "Pulse from the clasp when the equipped art fires", {
    "Ink": dye, "Lit": (dye, "A"), "Rise": surge, "Location": (surge, "A"), "Panel": hull}, """
float wave = saturate(1.-abs(Panel.y - Location)*6.);
return Ink*Lit*1.72 + Rise*wave*wave*(.46+.54*abs(Panel.x));
""", -711)

def packet(name, y):
    load = make(u.MaterialExpressionVectorParameter, -1912, y, parameter_name=name+"Load",
                default_value=u.LinearColor(0., 0., 0., 0.))
    basis = make(u.MaterialExpressionVectorParameter, -1500, y+116, parameter_name=name+"Bearing",
                 default_value=u.LinearColor(1., 0., 0., 0.))
    return dict(Panel=hull, Drag=load, Twist=(load, "A"), Axis=basis, WaveB=(basis, "A"))

current = packet("Live", 22)
prior = packet("Prior", 656)
# UV1.x is normalized cross-width in [-1,1]. UV1.y runs from the end of
# the rigid 12cm yoke to the longest authored hem. The basis is in world XY.
body = """
float x = clamp(Panel.x,-1.,1.);
float y = saturate(Panel.y);
float hem = y*y*(1.62-.62*y);
float phase = y*4.8-x*2.09;
float ripple = Axis.z*cos(phase) - WaveB*sin(phase);
float fan = x*Twist;
"""
# An analytical normal perturbation over the fine weave gives trailing folds
# a moving highlight. The yoke and clasps remain in their rest pose.
shade(prop.MP_NORMAL, "Moving hems and woven normals",
      dict(Thread=weft, **current), body+"""
float slope = Axis.z*sin(phase) + WaveB*cos(phase);
float2 tilt = float2((Twist+2.09*slope)*hem/36.,
                    (y*(3.24-1.86*y)*(Drag.x+fan+ripple)-4.8*hem*slope)/89.);
float2 d = (Thread.rg-.5)*1.72 + tilt*float2(.86,-.82);
return normalize(float3(d,1.));
""", -293)

turn = make(u.MaterialExpressionPreviousFrameSwitch, -318, 459)
for n, (pin_name, data) in enumerate([("Current Frame", current), ("Previous Frame", prior)]):
    pins = []
    for name in data:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    movement = make(u.MaterialExpressionCustom, -861, 147+n*585,
                    description="Pinned wind response "+pin_name, inputs=pins,
                    output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code=body+"""
float rear = max(0.,Drag.x + fan + ripple);
float side = Drag.y + .48*ripple;
float lift = max(0.,Drag.z + .42*fan + .54*ripple);
return hem*float3(-Axis.xy*rear + float2(-Axis.y,Axis.x)*side,lift);
""")
    for key, var in data.items():
        wire(var, movement, key)
    wire(movement, turn, pin_name)
assert graph.connect_material_property(turn, "", prop.MP_WORLD_POSITION_OFFSET)
graph.recompile_material(cloth)
assert u.EditorAssetLibrary.save_loaded_asset(cloth, False)
u.log("FAR SHORE M_Mainsail PASS weave=2048 passes=2")
