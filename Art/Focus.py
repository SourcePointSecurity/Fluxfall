"""Four wearable Wildhunt foci. Use Python for .tri output or Blender -b -t 1 to also save the source."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Wildhunt import *
palette.update(jet='151731',navy='153661',brass='d99032',gold='ffdb83',mint='72ffe8',glass='0e938f',
    crimson='93202c',ember='ff370e',sunset='ff951f',wine='52192d',slate='344184',frost='d3feff',
    iris='6f7bee',redgold='bd6236',jade='1a7572',ivory='fff2bd')
artists=['Prism Fork','Ember Snare','Squall','Pack Bell']
def relief(m,x,d,coords,label='Incised plaque',b=.09):
    y,z=map(lambda t:sum(t)/len(t),zip(*coords))
    b=min(.3,b)
    loft(label,m,[[(a,y+(u-y)*s,z+(v-z)*s) for u,v in coords] for a,s in [(x-d,1),(x-.38*d,1),(x,1-b)]])
def disc(m,x,y,z,r,d,n=12):
    relief(m,x,d,[(y+r*cos(tau*i/n),z+r*sin(tau*i/n)) for i in range(n)],'Machined boss',.14)
def gem(m,x,y,z,r,h,n=7):
    loft('Faceted crystal',m,[[(f,y+q*r*cos(tau*i/n+.28),z+q*r*sin(tau*i/n+.28)) for i in range(n)] for f,q in [(x-.17,.71),(x,1),(x+.76*h,.54),(x+h,.31)]])
def facet(m,x,d,points,s=1,b=.1):
    relief(m,x,d,[(s*y,z) for y,z in points],b=b)
def line(m,x,p,q,r=.035):
    beam(m,(x,*p),(x,*q),r,n=5,label='Filigree')
def studs(m,x,r,count,a=0):
    for i in range(count):
        theta=tau*i/count+a
        eye(m,x,r*cos(theta),r*sin(theta),.061,.07,5)
def back(name,m,face,r):
    part(name)
    disc('jet',.08,0,0,1.72,.77,10)
    disc(m,.22,0,0,r,.29,14)
    disc('jet',.34,0,0,r-.11,.19,14)
    disc(face,.45,0,0,r-.27,.17,14)
    rim(m,(.41,0,0),r-.18,.082,.13,18)
def fork():
    back('focus1','brass','navy',1.81)
    studs('gold',.52,1.52,14)
    for s in sides:
        # Broken outriggers and forward electrodes.
        facet('brass',.46,.5,[(1.04,1.12),(2.63,2.15),(2.55,.12),(1.41,-1.26),(.92,-.7)],s)
        facet('navy',.55,.27,[(1.37,.9),(2.42,1.78),(2.21,.11),(1.44,-.96)],s)
        for i in range(3):
            line('mint',.57,(s*1.61,.65-i*.4),(s*2.12,1.03-i*.4),.048)
        facet('gold',.67,.37,[(.03,-.44),(1.62,.41),(1.38,-1.55),(.06,-2.87)],s)
        facet('glass',.74,.23,[(.08,-.83),(1.31,-.01),(1.09,-1.4),(.11,-2.45)],s)
        for j in range(3):
            line('gold',.755,(s*.58,-1.66+j*.25),(s*.92,-1.29+j*.25),.024)
        facet('jet',.8,.56,[(.24,1.05),(1.73,2.94),(1.64,.52),(.32,-.05)],s)
        facet('brass',.9,.44,[(.4,1.13),(1.68,2.91),(1.48,.64),(.41,.23)],s)
        facet('mint',1,.23,[(.5,1.01),(1.51,2.53),(1.27,.87),(.55,.51)],s)
        disc('gold',.83,s*1.39,-.84,.25,.25,6)
        eye('jet',.86,s*1.39,-.84,.11,.09,6)
    relief('jet',1.04,.49,[(0,1.87),(.92,.28),(.29,-1.44),(-.7,-.44),(-.95,.44)])
    for m,x,k in [('gold',1.11,1.23),('mint',1.25,1)]:
        facet(m,x,.27,[(.34*k,1.97),(-.99*k,-.23),(-.13*k,-.29),(.59*k,.7)])
        facet(m,x+.03,.28,[(-.43*k,-.34),(.98*k,.29),(-.38*k,-2.19)])
    line('gold',1.32,(-.82,-.16),(-.16,1.04),.028)
def snare():
    back('focus2','redgold','wine',2.12)
    for s in sides:
        for j in range(3):
            k=j*.56
            facet('redgold',.54,.42,[(1.37,.9-k),(2.95,1.58-1.26*k),(2.34,.15-1.19*k),(1.71,-.48-k)],s)
            facet('gold',.6,.25,[(1.94,.71-k),(2.86,1.44-1.26*k),(2.2,.44-1.1*k)],s)
        rim('sunset',(.63,0,0),1.9,.16,.18,9,arc=(.22,2.92) if s<0 else (3.34,6.05))
        for j in range(4):
            t=-.32+j*.48
            a,b=s*cos(t),sin(t)
            disc('gold',.81,1.87*a,1.87*b,.137,.23,6)
        facet('redgold',.95,.4,[(.08,-2.3),(.76,-2.59),(2.32,-.89),(1.51,-.73)],s)
        facet('gold',1,.3,[(.24,-2.35),(.83,-2.37),(1.98,-1.02)],s)
        for j in range(3):
            q=.52*j
            facet('ivory',1.08,.3,[(.27+q,-2.1+q),(.2+q,-1.26+q),(.76+q,-1.72+q)],s)
    # Three curved tongues built from overlapping convex hot and cold facets.
    for s in sides:
        facet('crimson',.7,.4,[(0,-1.75),(1.43,-.23),(1.26,1.23),(.33,.77)],s)
    facet('ember',.91,.38,[(-.31,-1.53),(-1.34,-.34),(-1.37,1.33),(.01,.35),(.52,-.51)])
    facet('ember',.87,.4,[(.32,-1.36),(-.27,.04),(1.47,1.77),(1.32,-.56)])
    facet('sunset',.94,.42,[(-.54,-.78),(-.65,1.16),(.4,3.1),(.74,1.22),(.24,-.8)])
    facet('ember',1.01,.22,[(-.45,.61),(.43,3),(.13,1.41),(-.15,.52)])
    facet('ivory',1.14,.29,[(0,-1.22),(-.69,-.41),(.23,1.15),(.62,-.33)])
    gem('ember',1.2,0,-.38,.4,.29)
    disc('redgold',1.19,0,-2.31,.53,.58,8)
    gem('sunset',1.26,0,-2.31,.34,.31,6)
def vortex():
    back('focus3','frost','slate',1.65)
    for k in range(5):
        t=tau*k/5+.28
        def at(y,z):return (y*cos(t)-z*sin(t),z*cos(t)+y*sin(t))
        def petal(m,x,d,p):
            relief(m,x,d,[at(*v) for v in p],'Rime vane')
        petal('slate',.44,.45,[(.39,.2),(1.49,-.82),(2.34,-.73),(3.15,.48),(2.12,.65)])
        petal('iris',.56,.32,[(.8,.11),(1.86,-.67),(2.83,.04),(3.13,.53),(2.29,.42)])
        petal('frost',.7,.37,[(.69,.14),(1.87,-.23),(3.13,.5),(1.65,.5)])
        petal('sky',.79,.19,[(1.51,.22),(2.07,.02),(2.94,.47)])
        petal('frost',.8,.32,[(.8,.12),(1.4,.08),(2.46,1.4),(1.35,.96)])
        petal('iris',.91,.31,[(1.13,.23),(1.62,.55),(2.31,1.29),(1.4,.73)])
        line('sky',.79,at(1.05,.26),at(1.67,.35),.04)
        gem('gold',.87,*at(1.28,-.23),.16,.11,5)
    disc('slate',.95,0,0,1.09,.54,10)
    rim('gold',(.98,0,0),1,.1,.21,10)
    gem('sky',1.05,0,0,.84,.47,6)
    for k in range(3):
        a=.3+k*pi/3
        line('frost',1.53,(.38*cos(a),.38*sin(a)),(-.38*cos(a),-.38*sin(a)),.045)
def bell():
    back('focus4','redgold','jade',1.9)
    # Ridged bell with a single suspended chime and stylised wolf death mask.
    rim('gold',(.31,0,2.14),.58,.18,.34,12)
    disc('brass',.52,0,1.82,.47,.43,8)
    for s in sides:
        facet('redgold',.56,.5,[(0,2.07),(1.4,1.1),(1.76,-1.23),(.32,-1.71)],s)
        facet('brass',.83,.46,[(.13,1.01),(1.46,.61),(1.88,-1.3),(.11,-1.7)],s)
        facet('redgold',.77,.5,[(.78,1.15),(2.27,2.82),(1.89,-.53),(.55,.39)],s)
        facet('gold',.85,.2,[(.83,1.08),(2.29,2.81),(1.96,.68),(1.35,.24)],s)
        facet('jet',.96,.27,[(1.26,1.07),(2.03,2.22),(1.77,.71)],s)
        line('redgold',.98,(s*1.71,1.14),(s*1.98,2.04),.045)
        for j in range(2):
            zz=.4-j*.71
            facet('redgold',.99,.45,[(1.03,zz+.58),(1.88,zz+.51),(2.48,zz-.46),(1.47,zz-.24)],s)
            facet('ivory',1.08,.34,[(1.17,zz+.46),(1.88,zz+.35),(2.34,zz-.32),(1.46,zz-.12)],s)
        facet('jet',1.1,.58,[(0,1.05),(1.82,.91),(1.54,-.42),(.22,-1.4)],s)
        facet('mint',1.17,.17,[(.23,-.12),(1.52,.55),(1.12,-.22),(.47,-.54)],s)
        facet('ivory',1.22,.26,[(.1,.48),(.65,1.17),(1.9,.99),(.48,.09)],s)
        for j in range(3):
            line('redgold',1.24,(s*(.78+j*.18),.92),(s*(.69+j*.18),.71),.021)
        facet('brass',1.18,.35,[(.11,.12),(.85,-.54),(.43,-1.21),(0,-1.25)],s)
    relief('gold',1.31,.61,[(0,-.89),(-.49,.55),(0,1.88),(.49,.55)])
    gem('jade',1.4,0,.72,.28,.19,5)
    relief('jet',1.49,.44,[(-.48,-.81),(.48,-.81),(.26,-1.18),(-.26,-1.18)])
    relief('gold',1.1,.63,[(-1.84,-1.3),(1.84,-1.3),(2.28,-1.95),(-2.28,-1.95)])
    line('redgold',1.11,(-1.83,-1.67),(1.83,-1.67),.09)
    for i in range(-4,5):eye('ivory',1.2,i*.39,-1.64,.06,.08,5)
    disc('brass',.69,0,-2.2,.58,.58,10)
    gem('mint',.84,0,-2.33,.39,.32)
def design():
    models.clear()
    fork();snare();vortex();bell()
P=(-9.4,1.77,5.45)
U=unit((1,-.03,-.09))
V=unit(cross((0,.30,.954),U))
W=unit(cross(U,V))
def wrist(v):
    d,y,z=v
    return add(P,add(mul(W,1.94+.84*d),add(mul(U,.833*z),mul(V,-.93*y))))
def export():
    design()
    for name in models:
        models[name]=[(l,m,[wrist(v) for v in vs],fs) for l,m,vs,fs in models[name]]
    write()
def scene():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    s.render.threads_mode='FIXED';s.render.threads=1
    s.render.engine='BLENDER_WORKBENCH'
    s.render.resolution_x=1600;s.render.resolution_y=550
    s.display.shading.color_type='MATERIAL'
    s.display.shading.show_cavity=True
    s.view_settings.view_transform='Standard'
    design()
    mats={}
    for i,(name,parts) in enumerate(models.items()):
        collection=bpy.data.collections.new(artists[i])
        s.collection.children.link(collection)
        root=bpy.data.objects.new(name,None)
        root.empty_display_size=.24
        root['wrist_transform']='See Focus.py wrist(). Local highline telemetry display adapter.'
        root['file']=name+'.tri'
        collection.objects.link(root)
        root.location=(0,(i-1.5)*7.5,0)
        for title,m,verts,faces in parts:
            if m not in mats:
                mat=bpy.data.materials.new(m)
                raw=bytes.fromhex(palette[m])
                mat.diffuse_color=tuple(((q/255+.055)/1.055)**2.4 for q in raw)+(1,)
                mat['rgb']=list(raw)
                mats[m]=mat
            mesh=bpy.data.meshes.new(title)
            mesh.from_pydata(verts,[],faces)
            assert not mesh.validate(verbose=True)
            mesh.update()
            mesh.materials.append(mats[m])
            child=bpy.data.objects.new(title,mesh)
            collection.objects.link(child)
            child.parent=root
    camera=bpy.data.cameras.new('Focus gallery')
    camera.type='ORTHO';camera.ortho_scale=31
    obj=bpy.data.objects.new('Focus gallery',camera)
    obj.location=(42,-.1,6)
    obj.rotation_euler=(-Vector(obj.location)).to_track_quat('-Z','Y').to_euler()
    s.collection.objects.link(obj);s.camera=obj
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            a=area.spaces.active
            a.region_3d.view_perspective='CAMERA'
            a.overlay.show_overlays=False
            a.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Focus.blend'),compress=True)
if __name__=='__main__':
    export()
    if 'bpy' in sys.modules:scene()

