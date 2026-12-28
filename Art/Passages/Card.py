"""Three standalone departure illustrations composed in Blender from the runtime meshes.
Frame coordinates are world centimetres. Use Study.cmd with BOARD=draft or release.
"""
import random
from math import sin,cos,pi,radians
rng=random.Random(888+dst)
scene.render.resolution_x,scene.render.resolution_y=(1280,720) if os.getenv('BOARD')=='release' else (720,405)
scene.render.image_settings.color_mode='RGB'
scene.render.image_settings.color_depth='8'
scene.render.film_transparent=False
scene.cycles.use_denoising=True;scene.cycles.adaptive_threshold=.014
scene.cycles.max_bounces=3
scene.view_settings.exposure=(-.51,-.51,-.12)[dst]

def dot(p,r,tint,k=2.):
    # Physical shard or disc seen in the camera.
    if (tint,k) not in media:
        mat=bpy.data.materials.new('Sky '+tint);mat.use_nodes=True
        n=mat.node_tree.nodes['Principled BSDF']
        if hasattr(mat.cycles,'emission_sampling'):mat.cycles.emission_sampling='NONE'
        n.inputs['Base Color'].default_value=color(tint)
        n.inputs['Emission Color'].default_value=color(tint)
        n.inputs['Emission Strength'].default_value=k
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=1)
        sphere=bpy.context.object;sphere.data.materials.append(mat);media[tint,k]=sphere.data
        bpy.data.objects.remove(sphere,do_unlink=True)
    o=bpy.data.objects.new('Dust',media[tint,k])
    scene.collection.objects.link(o);o.location=p;o.scale=r if isinstance(r,tuple)else(r,r,r)
    return o

def line(a,b,t,col=1):
    d=Vector(b)-Vector(a)
    o=stone(col,(Vector(a)+Vector(b))*.5,(d.length,t,t))
    o.rotation_euler=d.to_track_quat('X','Z').to_euler()
    return o
media={}
def change(code,tone,light):
    if 'Enamel '+code not in bpy.data.materials:return
    n=bpy.data.materials['Enamel '+code].node_tree.nodes['Principled BSDF']
    n.inputs['Emission Color'].default_value=color(tone)
    n.inputs['Emission Strength'].default_value=light
def car(x,y,z,a=0,p=0,lean=0):
    ob=place('vehicle',(x,y,z),(p,a,lean))
    d=Vector((cos(radians(a)),sin(radians(a)),sin(radians(p))))
    line(Vector((x,y,z))-d*7700.,Vector((x,y,z))+d*7700.,15 if dst!=2 else 46)
    return ob
def tower(x,y,z,yaw):
    place('shrine',(x,y,z),(0,yaw,0))
    place('array',(x,y,z+1642),(0,yaw,0))
    place('rotor',(x,y,z+(1274 if dst==0 else 1642)),(0,yaw+(-28 if dst==0 else 0),0 if dst==0 else 14))
    place('crest',(x+626*cos(radians(yaw)),y+626*sin(radians(yaw)),z+467),(0,yaw,0))
def home(x,y,z,yaw,size=1.):
    for label,level in [('house',0),('roof',946)]:
        place(label,(x,y,z+level*size),(0,yaw,0),(size,)*3)
    for label,level in [('sign',657),('window',175)]:
        place(label,(x+554*size*cos(radians(yaw)),y+554*size*sin(radians(yaw)),z+level*size),(0,yaw,0),(size,)*3)
def skyline(horizon,zenith,low,high):
    tree=scene.world.node_tree
    v=tree.nodes.new('ShaderNodeTexCoord')
    sep=tree.nodes.new('ShaderNodeSeparateXYZ')
    tree.links.new(v.outputs['Generated'],sep.inputs[0])
    scale=tree.nodes.new('ShaderNodeMapRange')
    scale.inputs['From Min'].default_value=low;scale.inputs['From Max'].default_value=high
    tree.links.new(sep.outputs['Z'],scale.inputs['Value'])
    c=tree.nodes.new('ShaderNodeValToRGB')
    c.color_ramp.elements[0].color=color(horizon)
    c.color_ramp.elements[1].color=color(zenith)
    tree.links.new(scale.outputs['Result'],c.inputs[0])
    tree.links.new(c.outputs[0],bg.inputs[0])
def haze():
    # Camera-space layering for the distant hills.
    far={}
    for o in list(scene.objects):
        if o.type!='MESH' or o.location.x<4150 or o.name.startswith('Dust'):continue
        q=min(8,int(o.location.x//1300))
        for slot in o.material_slots:
            m=slot.material
            if not m:continue
            if (m.name,q) not in far:
                copy=m.copy()
                n=copy.node_tree.nodes['Principled BSDF']
                h=Vector([(0.26,.52,.78),(.82,.24,.081),(.16,.092,.43)][dst])
                n.inputs['Emission Color'].default_value=(*h,1)
                n.inputs['Emission Strength'].default_value=q**2*(.008 if dst!=2 else .004)
                far[m.name,q]=copy
            key=(m.name,q);slot.link='OBJECT';slot.material=far[key]

if dst==0:
    # Dawn at the summit, with a two-tone passenger tram cresting the ridge.
    skyline('ffdeb2','168bc8',-.05,.34)
    bg.inputs[1].default_value=1.54
    sun.location=(-2400,5300,2100);face(sun,(0,0,0));sun.data.energy=8.1
    sun.data.color=(1.,.68,.37)
    for k in range(11):
        y=-13400+2610*k
        place('range',(13500+2100*cos(k),y,-3540.),(0,75*k,0),(4.75,4.9,6.63+1.9*sin(k*1.69)))
        place('needle',(6250+1119*cos(k*3),.63*y,-1670.),(0,33*k,0),(3.,3.,4.41+1.9*sin(7*k)))
        place('skirt',(6550,.56*y,-250.),(0,31*k,0),(2.56,3.,1.74))
    for k in range(5):
        y=2602.-1407*k
        if k<1 or k>=4:home(4230.,y,-371.+311*sin(k*2.74),183+11*sin(k),.94)
        place('cliff',(3300.,y,-2860),(0,53*k,0),(3.,2.,2.66))
    tower(1580.,-1540.,-52.,156.)
    stone(7,(1781,-1586,-227),(1920,2011,364))
    place('cliff',(1480,-1670,-2350),(0,148,0),(1.62,1.65,2.48))
    for i in range(7):
        place('rail',(930,-2421+i*258,-45),(0,90,0))
    home(1830,3410,-293.,207.,1.03)
    home(4890.,-740.,-932.,190.,.84)
    home(840,-3140.,-420.,147.,1.29)
    home(70.,2381.,-675.,221.,1.14)
    for i in range(14):
        x=132.+241*i
        y=1866+245*sin(i*1.12)
        place('tree',(x,y,-650.+57*i),(0,91*i,0),(1.35,1.35,1.34+.5*abs(sin(i))))
    for i in range(18):
        x=(-810.-256*sin(i*11.)) if i%2 else 510.
        y=(i*.94-8.5)*202.
        f=.9+abs(y)/2490.
        place('tree',(x,y,-1270+420*cos(i*.93)),(0,43*i,0),(f,f,f))
    place('tree',(-1920.,-1570.,-221.),(0,33,0),(1.81,1.89,1.31))
    place('tree',(-1430.,1870.,-455.),(0,45,0),(1.8,1.9,1.9))
    place('shrub',(-2140.,-1160.,239.),(0,15,0),(1.5,1.,1.4))
    for i in [-1,1]:
        place('horizon',(-1280.,i*1460.,-1120.),(0,45*i,0),(1.63,1.47,1.8))
        place('roofline',(2700.,i*2660.,467.),(0,170.,0),(.74,.86,.69))
    car(-1690.,658.,1490.,118.,.7,-1.)
    car(2390.,-7.,1264.,120.,.3,1.)
    for i in range(153):
        p=(rng.uniform(-2820.,2590),rng.uniform(-2470,2470),rng.uniform(130,2150))
        dot(p,rng.uniform(.8,3.1),'fff5cc',2.46)
    change('FF355C','ffdb76',6.)
    bulb((-2240,1020,1260),gold,1.8e7,241.)
    bulb((715.,-1440.,1330.),gold,1.14e8,541.)
    eye,target,lens=(-4220,-66,890),(0,0,1090),28.

exec((root/'Art/Passages/Fall.py').read_text('utf8'))
exec((root/'Art/Passages/AfterDark.py').read_text('utf8'))
haze()
stem=root/'Content'/'Portraits' if os.getenv('BOARD')=='release' else root/'Art/Passages/Samples'
stem.mkdir(exist_ok=True,parents=True)
render(stem/('Passage'+str(dst)+'.png'),eye,target,lens)

