"""Executable Blender node graphs for the five curved surface families.
Clock and vent output arrive from the posed object's colour and alpha.
"""
import bpy
from Sculpt import *
class Expr:
    def __init__(self,link):self.link=link
    def __mul__(self,q):return op('MULTIPLY',self,q)
    def __rmul__(self,q):return self*q
    def __add__(self,q):return op('ADD',self,q)
    def __radd__(self,q):return self+q
    def __sub__(self,q):return op('SUBTRACT',self,q)
    def __rsub__(self,q):return op('SUBTRACT',q,self)
    def __neg__(self):return self*(-1.)
    def __abs__(self):return op('ABSOLUTE',self)
def link(a,b):
    if isinstance(a,Expr):graph.links.new(a.link,b)
    elif hasattr(a,'node'):graph.links.new(a,b)
    else:b.default_value=a
def node(kind,*sources,**options):
    layer=max([depth.get(id(a.link),0) for a in sources if isinstance(a,Expr)]+[-1])+1
    line=used.get(layer,0);used[layer]=line+1
    n=graph.nodes.new('ShaderNode'+kind)
    for k,v in options.items():setattr(n,k,v)
    n.location=(layer*215-3030,-line*344)
    for i,a in enumerate(sources):link(a,n.inputs[i])
    return n
def result(socket,source):
    e=Expr(socket)
    depth[id(e.link)]=round((source.location.x+3030)/215)
    cache.append(e)
    return e
def op(kind,*a):
    n=node('Math',*a,operation=kind)
    return result(n.outputs[0],n)
def channel(kind,n,i):return result(n.outputs[i],n)
def sine(a):return op('SINE',a)
def cosine(a):return op('COSINE',a)
def smooth(lo,hi,x):
    n=node('MapRange',x,lo,hi,0.,1.,interpolation_type='SMOOTHSTEP')
    return result(n.outputs[0],n)
def clamp(a):return op('MINIMUM',1.,op('MAXIMUM',0.,a))
def fx(kind):
    global graph,depth,used,cache
    label=('Cold vent light','Condensation','Moving crust','Overheated gas','Aurora')[kind]
    name='Atmosphere · '+label
    if name in bpy.data.materials:return bpy.data.materials[name]
    m=bpy.data.materials.new(name)
    m.diffuse_color=srgb(('B1FFFF','E0B8AC','FF6713','F35214','68E3DA')[kind])+(.32,)
    graph=m.node_tree;graph.nodes.clear()
    depth={};used={};cache=[]
    vertex=node('VertexColor',layer_name='Density')
    channels=node('SeparateXYZ',result(vertex.outputs['Color'],vertex))
    pigment=[channel('RGB',channels,j) for j in range(3)]
    strength=channel('A',vertex,1)
    uv=node('UVMap',uv_map='Across')
    uv2=node('UVMap',uv_map='Design')
    coords=node('SeparateXYZ',result(uv.outputs[0],uv))
    seedSource=node('SeparateXYZ',result(uv2.outputs[0],uv2))
    u,v=[channel('UV',coords,i) for i in range(2)]
    seed=channel('Seed',seedSource,1)
    info=node('ObjectInfo');clock=node('SeparateXYZ',result(info.outputs['Color'],info))
    time=channel('seconds',clock,0)*108.
    lift=result(info.outputs['Alpha'],info)
    x=2.*u-1.
    fall=1.-smooth(.72,1.,v)
    edge=1.-smooth(.74,1.,abs(x))
    if kind==0:
        phase=x*10.6+seed
        curtain=.77+.16*sine(phase+v*.81)+.07*sine(2.33*phase+time*.46)
        rain=sine(x*62.+seed*5.)*sine(74.*v-time*11.+phase)
        rim=1.-smooth(.05,1.,abs(x))
        a=(.16+.51*rim)*edge*curtain*(1.-v*.76)*fall
        d=1.09+.31*lift+.11*rain
        rgb=[p*d for p in pigment]
    elif kind==1:
        flow=v*8.6-time*.97+seed
        drift=.18*sine(flow*1.1)+.09*cosine(flow*2.37+2.3*x)
        side=abs(x+drift*(v+.26))
        billow=.54+.19*sine(flow*1.62+3.4*x)+.12*cosine(flow*2.6-7.7*x)+.08*sine(flow*5.1+11.6*x)
        d=1.-smooth(.03,.62+.44*billow,side)
        crown=smooth(.0,.19,v)*(1.-smooth(.43,.98,v))
        a=edge*crown*(.55+.35*lift)*d*(.54+.53*billow)
        mood=.65+.31*billow+.52*side
        rgb=[p*mood for p in pigment]
    elif kind==2:
        flow=76.*v-1.68*time+seed+x*x*(1.63+.65*sine(14.*v-.55*time+seed))
        cross=8.6*x+.51*sine(1.35*flow+seed)+.45*sine(flow*.91-5.*x)
        field=sine(flow+1.5*sine(cross))+.53*sine(cross*1.77-flow*1.36)+.35*cosine(cross*2.73+flow*1.82)
        crust=smooth(.07,.86,field+.71*v+.55*abs(x)-.38*lift)
        seam=1.-smooth(.03,.48,abs(field+.71*v+.55*abs(x)-.02))
        heat=clamp(.82+.18*lift-.34*v-.24*abs(x)-.81*crust)
        sheen=heat*heat+.53*seam
        rgb=[base*(1.-heat)+p*1.48*heat+k*sheen for p,base,k in zip(pigment,(.065,.016,.011),(.63,.34,.053))]
        a=edge*(1.-smooth(.91,1.,v))*.96
    elif kind==3:
        flow=seed+time*1.23
        shear=x+.14*v*sine(9.*v-flow+4.*x)
        rolling=sine(11.*shear-flow)+.45*cosine(19.*shear+flow*1.65)+.23*sine(29.*shear-flow*1.92)
        h=.42+.18*rolling+.27*lift-.29*shear*shear-v
        core=smooth(-.11,.52,h)
        a=edge*smooth(-.08,.14,h)*smooth(.0,.10,v)*fall
        rgb=[p*(.59+.72*core)+q*core*core for p,q in zip(pigment,(.61,.31,.076))]
    else:
        roll=6.9*u+seed-.19*time
        arc=.18+.055*sine(roll)+.043*cosine(roll*2.84+.24*time)
        h=v-arc
        fold=16.*roll+2.34*sine(roll*2.1)+h*.47
        rays=.76+.12*cosine(roll*5.65)+.12*sine(fold)
        band=op('POWER',2.,-16.*abs(h))
        veil=smooth(-.055,.11,h)*(1.-smooth(.15,.78,h))
        tail=1.-smooth(.57,1.,abs(x))
        a=tail*fall*rays*(.54+.31*lift)*(.78*band+.86*veil)
        s=smooth(.04,.51,h)
        rgb=[p*1.23*(1.-s)+k*s+b*band for p,k,b in zip(pigment,(.37,.22,.88),(.41,.67,.52))]
    rgba=node('CombineXYZ',*rgb)
    color=node('Emission',result(rgba.outputs[0],rgba))
    clear=node('BsdfTransparent')
    union=node('MixShader',clamp(strength*a),result(clear.outputs[0],clear),result(color.outputs[0],color))
    output=node('OutputMaterial',result(union.outputs[0],union))
    clear.location=union.location+V((-239.,-210.))
    cache=[]
    return m

def make(art,sheets,g):
    points=[];faces=[];recipes=[];uv=[];uv2=[];colors=[]
    for r in sheets:
        data,tri,st=r.grid()
        i=len(points)
        points.extend(data)
        faces.extend([(a+i,b+i,c+i) for a,b,c in tri])
        recipes.extend([r.kind]*len(tri))
        uv.extend(st);uv2.extend([(r.kind,r.phase)]*len(data))
        for _,v in st:
            alpha=r.density*min(1.,8.*v) if r.kind==4 else r.density
            colors.append(tuple(k/255. for k in bytes.fromhex(r.color))+(alpha,))
    m=bpy.data.meshes.new(art.name+'   /   atmospheric surfaces')
    m.from_pydata(points,[],faces)
    layers=[m.uv_layers.new(name=k) for k in ('Across','Design')]
    attr=m.color_attributes.new(name='Density',domain='POINT',type='FLOAT_COLOR')
    for i,c in enumerate(colors):attr.data[i].color=c
    for i,l in enumerate(m.loops):
        m.uv_layers['Across'].data[i].uv=uv[l.vertex_index]
        m.uv_layers['Design'].data[i].uv=uv2[l.vertex_index]
    ids=sorted(set(recipes))
    for k in ids:m.materials.append(fx(k))
    m.polygons.foreach_set('material_index',[ids.index(k) for k in recipes])
    m.update()
    obj=bpy.data.objects.new(m.name,m)
    obj.visible_shadow=False
    # Leave the moving solids visible while editing in solid display mode.
    obj.display_type='WIRE'
    g.objects.link(obj)
    return obj
