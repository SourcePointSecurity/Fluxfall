"""Non-exported studio and native filament preview. No external assets."""
import csv,bpy
from math import pi,tau,sin,cos
from Craft import Plate
def bridge(path,group,origin):
    with path.open(newline='') as source:
        rows=[[float(x) for x in r] for r in list(csv.reader(source))[1:]]
    m=bpy.data.meshes.new('Coronal loops · native ribbons')
    faces=[(i,i+1,i+2,i+3) for i in range(0,len(rows),4)]
    m.from_pydata([q[:3] for q in rows],[],faces)
    uv=m.uv_layers.new()
    for i,l in enumerate(m.loops):uv.data[i].uv=rows[l.vertex_index][3:]
    w=bpy.data.materials.new('Moonsail • Distant corona')
    n=w.node_tree.nodes;l=w.node_tree.links;n.remove(n.get('Principled BSDF'))
    def put(name,x,y):
        o=n.new('ShaderNode'+name);o.location=(x,y)
        return o
    src=put('TexCoord',-1550,71)
    diff=put('VectorMath',-1360,71);diff.operation='DISTANCE'
    l.new(src.outputs['UV'],diff.inputs[0]);diff.inputs[1].default_value=(.5,.5,0)
    def op(key,x,y,a,b):
        t=put('Math',x,y);t.operation=key
        for i,j in enumerate((a,b)):
            if isinstance(j,(float,int)):t.inputs[i].default_value=j
            else:l.new(j,t.inputs[i])
        return t
    radius=op('MULTIPLY_ADD',-1170,71,diff.outputs['Value'],-2)
    radius.inputs[2].default_value=1;radius.use_clamp=True
    glow=op('POWER',-978,71,radius.outputs[0],2.7)
    core=op('POWER',-978,-110,radius.outputs[0],8.)
    low=op('MULTIPLY',-781,71,glow.outputs[0],1.46)
    high=op('MULTIPLY',-781,-110,core.outputs[0],2.60)
    light=op('ADD',-584,71,low.outputs[0],high.outputs[0])
    objectInfo=put('ObjectInfo',-584,335)
    gain=op('MULTIPLY',-383,71,light.outputs[0],objectInfo.outputs['Alpha'])
    e=put('Emission',-193,71);l.new(gain.outputs[0],e.inputs['Strength'])
    l.new(objectInfo.outputs['Color'],e.inputs['Color'])
    glass=put('BsdfTransparent',-193,-125)
    sumLight=put('AddShader',12,71)
    l.new(glass.outputs[0],sumLight.inputs[0]);l.new(e.outputs[0],sumLight.inputs[1])
    l.new(sumLight.outputs[0],n.get('Material Output').inputs[0])
    m.materials.append(w);m.update()
    o=bpy.data.objects.new('Moon to meridian · two phase arcs',m)
    group.objects.link(o);o.parent=origin;o.visible_shadow=False
    return o

def plaza(group,origin):
    # Only for the studio camera. The game already owns the entire floor,
    # wall, suspended works, star chart, galleries and all navigable space.
    g=Plate('Studio base · excludes gameplay assets')
    g.z('ink',[(-5200,33000),(-84,33000),(-35,26700)],80)
    g.z('turret',[(-52,13400),(0,13398)],96)
    for i in range(42):
        a=tau*i/42
        r=12600;x,y=r*cos(a),r*sin(a)
        h=860+(i%4)*92
        g.z('ink',[(-7,427,444,x,y),(h-80,332,331,x,y),(h,186,219,x,y)],8,a)
        g.z('gold',[(h-108,338,338,x,y),(h-83,342,342,x,y)],8,a)
    g.lathe('ink',[(0,12120),(420,12120),(561,12240),(550,12810),(0,12910)],96)
    g.lathe('gold',[(428,12118),(484,12152),(474,12195),(425,12169)],96)
    for i in range(3):
        r=6920+i*1580
        g.lathe('petrol',[(0,r),(17,r+19),(18,r+169),(0,r+190)],96)
        g.lathe('gold',[(12,r+19),(20,r+29),(21,r+36),(12,r+53)],96)
    g.create(group).parent=origin
    # Concentric linework references the existing safe combat circle.
    pad=Plate('Studio base · 24 metre radius marker')
    for i in (905,1635,2365):
        pad.lathe('silver',[(0,i),(4,i),(4,i+22),(0,i+22)],80)
    obj=pad.create(group);obj.parent=origin;obj.location.x=3200
