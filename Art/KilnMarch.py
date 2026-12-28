"""Optional hero plate for art review. Open the generated .blend before this
script. It constructs a temporary furnace hall around the real rig and uses
one CPU render thread. No set geometry is exported to gameplay.
"""
import sys,random
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import KilnFigures as k
from KilnFigures import *
from KilnPoses import pose
from FurnacebackStudio import linear,aim
import bpy
from mathutils import Vector
QA=ART.parent/'QA'
rng=random.Random(44019)
s=bpy.context.scene
# View coordinates, already oriented for the source portrait compositor.
a=radians(-31)
Wall=(sin(a),-cos(a),0)
Toward=(cos(a),sin(a),0)
def point(x,d,z):
    return (x*Wall[0]-Toward[0]*d,x*Wall[1]-Toward[1]*d,z)
def spot(x,d,z,r,energy,hue):
    b=bpy.data.lights.new('Firelight','POINT')
    b.energy=energy;b.color=hue;b.shadow_soft_size=r
    obj=bpy.data.objects.new('Coal bounce',b);back.objects.link(obj)
    obj.location=point(x,d,z)
def material(name,hue,metal=0,rough=.45,emitter=0):
    m=bpy.data.materials.new('Plate '+name)
    if not m.node_tree:m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=linear(hue)
    p.inputs['Metallic'].default_value=metal
    p.inputs['Roughness'].default_value=rough
    if emitter:
        p.inputs['Emission Color'].default_value=linear(hue)
        p.inputs['Emission Strength'].default_value=emitter
    if name in ('basalt','lava','iron','brick'):
        tex=m.node_tree.nodes.new('ShaderNodeTexNoise')
        tex.location=(-740,-30)
        tex.inputs['Scale'].default_value=.48 if name!='basalt' else .29
        tex.inputs['Detail'].default_value=4.8
        uv=m.node_tree.nodes.new('ShaderNodeTexCoord');uv.location=(-996,-30)
        bump=m.node_tree.nodes.new('ShaderNodeBump');bump.location=(-385,-60)
        bump.inputs['Distance'].default_value=.9
        bump.inputs['Strength'].default_value=.41
        links=m.node_tree.links
        links.new(uv.outputs['Object'],tex.inputs['Vector'])
        links.new(tex.outputs['Fac'],bump.inputs['Height'])
        links.new(bump.outputs['Normal'],p.inputs['Normal'])
    materials[name]=m

back=bpy.data.collections.new('Ember crossing | study');s.collection.children.link(back)
materials={}
material('basalt','1a2133',.34,.28)
material('brick','492a32',.28,.44)
material('ash','403849',.14,.79)
material('iron','252333',.64,.34)
material('cold','333953',.15,.56)
material('ring','b67644',.81,.41)
material('char','130f21',.1,.76)
material('fire','fe690b',0,.91,7)
material('gold','ffb229',0,.92,10)
material('lava','ff580c',0,.94,2.95)
material('ember','dc3814',0,.91,1.54)
material('cerulean','64c2ff',0,.77,1.9)
material('mist','314359',0,.95,.67)
material('distance','24283c',0,.91,.45)
material('stone','11131f',.2,.62)
def bake(name):
    vs=[];fs=[];ids=[]
    for label,mat,v,t in k.current:
        p=len(vs)
        vs.extend([point(*q)for q in v])
        for f in t:
            fs.append(tuple(p+i for i in f[::-1]))
            ids.append(list(materials).index(mat))
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(vs,[],fs)
    for m in materials.values():mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',ids);mesh.update()
    obj=bpy.data.objects.new(name,mesh);back.objects.link(obj)

# Powdered black pressure deck with copper rails.
part('deck')
box('char',0,80,-17,2100,1710,23)
for i in range(-5,6):
    for j in range(-4,6):
        x=154*i+(77 if j%2 else 0)
        crown('basalt',x,70*j,-5.3,153,68.8,10,5)
for radius,m,w in [(206,'iron',18),(203,'ring',1.8),(198,'lava',1.13),(207,'char',1.2),
                    (266,'iron',20),(258,'ring',4),(264,'ember',1.9)]:
    rim(m,(0,0,-.2 if m=='iron' else 0),radius,w,.9,120,2)
for i in range(72):
    ang=tau*(i+.5)/72
    if i%4:continue
    x,y,z=polar(256,ang,0)
    hub('char',(x,y,.18),4.7,.64,7,Z)
    hub('ring',(x,y,.6),2.6,.76,6,Z)
for side0 in sides:
    x=side0*343
    box('iron',x,0,5,49,1050,21)
    box('fire',x,0,17,21,1050,3)
    for i in range(-9,10):box('char',x,54*i,22,48,9,6)
    for i in range(10):
        p=154+i*9
        box('ring',side0*p,-324,0,4,34-2*i,1.3)
for i in range(280):
    x,y=rng.uniform(-580,580),rng.uniform(-405,286)
    if x*x+y*y<165**2:continue
    r=rng.uniform(.77,6.7)
    column(rng.choice(('char','ash','iron')),[(0,r),(r*rng.uniform(.34,1.33),r*.57)],5,rng.uniform(0,tau))
    fit_after(len(k.current)-1,lambda u,v,w:(u+x,v+y,w-1))
bake('Quenched iron')

# Back wall, double gates, overlapping ranks of tapered piers.
part('gate')
box('mist',0,1470,360,2600,24,1300)
for x in range(-970,1010,127):
    h=rng.randrange(120,533)
    box('distance',x,1080,h*.5,110,105,h)
    for j in range(5):box('cold',x+19*(j-2),1030,h-104,6,15,172)
    for z in range(20,h,117):box('cerulean',x,1010,z,4,3,42)
for sig in sides:
    x=382*sig
    box('brick',x,592,126,223,39,300)
    box('ember',x,563,111,173,28,238)
    for i in range(7):
        box('fire' if i%2==0 else 'lava',x+24*(i-3),543,96,18,16,198)
        box('iron',x+24*(i-3),527,141,10,16,327)
    for z in (27,139,225,267):box('iron',x,517,z,226,29,15)
    for r in (118,135,142):
        rim('ring' if r==135 else 'iron',(x,523,210),r,6 if r==135 else 15,35,24,1,(0,pi))
    for dx in (-109,109):
        side('iron',x+dx,515,107,36,59,226,11)
        side('ring',x+dx,472,102,15,13,218,4)
    for pos in (287,483):
        x=pos*sig
        beam('cold',(x,655,-6),(x+45*sig,745,732),69,37,9)
        beam('iron',(x-32*sig,592,0),(x+45*sig,683,732),24,11,8)
    # Bronze-chain windlasses. Superellipse treads orient on alternating axes.
    x=sig*258
    for i in range(10):
        p=(x+4*i*sig,311,242+29*i)
        rim('ring' if i%3==0 else 'iron',p,19,4.7,5,12,1 if i%2 else 0)
    # Anchored pulley and chain guide, a glimpse of the cold side of the hall.
    hub('iron',(sig*254,311,218),24,25,16,Y)
    hub('ring',(sig*254,298,218),18,7,16,Y)
    hub('char',(sig*254,294,218),12,8,14,Y)
    hub('cerulean',(sig*254,289,218),6,5,10,Y)
    beam('iron',(sig*252,311,220),(sig*336,489,132),8,13,8)
    for q in range(3):
        x=sig*(468+q*74)
        box('stone',x,429,298,80,220,640)
        box('ring',x-32*sig,304,300,10,35,610)
    beam('char',(sig*374,566,387),(sig*415,220,158),31,18,8)
    box('iron',sig*456,78,210,117,126,480)
    box('brick',sig*368,182,50,133,260,112)
    box('char',sig*336,182,104,96,278,35)
    for dx in range(-2,3):box('ember',sig*(352+dx*16),39,53,7,7,74)
    side('iron',sig*341,37,59,95,8,109,6)
    for row in range(6):
        side('ring',sig*339,31,38+11*row,65,5,4,1)
        bolt0=(sig*301,31,38+11*row)
        hub('ring',bolt0,2.8,8,6,Y)
    box('brick',sig*342,36,116,87,15,12)
    box('ring',sig*342,27,123,84,8,3)
    # Hot edge on the broken bridge.
    for j in range(14):
        p=(sig*(292+j*8),321-j*4,37)
        beam('char',p,(p[0]-14*sig,p[1]-12,rng.randrange(70,179)),10,5,5)
for r in (310,340):
    rim('iron',(0,591,115),r,19,20,34,1,(0,pi))
rim('cerulean',(0,601,115),326,4,14,34,1,(0,pi))
box('iron',0,790,47,1210,80,50)
for x in range(-620,681,72):
    box('iron',x,790,113,15,30,104)
    box('cerulean',x,770,129,7,11,21)
for z in (89,122):box('iron',0,785,z,1270,18,8)
bake('Sluice and foundry gates')

# A faint furnace bloom and a sparse field of ballistic embers.
t=167
s.frame_set(t+1);bpy.context.view_layer.update()
part('heat')
for i in range(265):
    x=rng.uniform(-625,590)
    d=rng.uniform(190,575)
    if abs(x)<90 and d<125:continue
    z=rng.uniform(0,350)
    p=(x,d,z)
    beam('gold' if i%7==0 else 'fire',p,(x+1,d,z+rng.uniform(1,6)),rng.uniform(.4,1.17),.08,4)
for sign in sides:
    spot(sign*353,372,110,91,1840000,(1,.095,.016))
    spot(sign*190,198,267,62,1290000,(.14,.55,1.))
    spot(sign*218,-128,54,32,113000,(1,.41,.081))
for n,source in enumerate(pose(1,t)[2][9:]):
    x=dot(Wall,source);d=-dot(Toward,source);z=source[2]
    spot(x,d,z+12,17,167000,(1,.28,.053))
    for i in range(41):
        u=rng.uniform(0,1)
        q=x+u*(rng.uniform(-34,32)+(n*2-1)*16)-u*u*27
        v=d+rng.uniform(-16,16)
        b=z+u*rng.uniform(40,112)
        beam('gold' if i%4==0 else 'fire',(q,v,b),(q-u*3,v,b+4.9-u*2.2),
               rng.uniform(.38,1.14),.07,4)
for i in range(31):
    side0=rng.choice(sides)
    x=rng.uniform(139,314)*side0;y=rng.uniform(-381,-176)
    z=rng.uniform(17,265)
    beam('ember' if i%4 else 'gold',(x,y,z),(x-2,y,z+rng.uniform(3,12)),rng.uniform(.29,.92),.12,5)
bake('Ballistic sparks')
s.world.color=(.048,.066,.151)
s.camera.data.type='PERSP';s.camera.data.lens=57
s.camera.data.clip_end=4200
s.camera.data.dof.use_dof=True
s.camera.data.dof.focus_distance=990
s.camera.data.dof.aperture_fstop=.125
aim(s.camera,point(-16,-1120,86),point(-16,0,129))
s.render.resolution_x=1600;s.render.resolution_y=900
s.render.resolution_percentage=45 if '--draft' in sys.argv else 100
s.render.film_transparent=False
s.cycles.samples=5 if '--draft' in sys.argv else 18
s.cycles.use_denoising=True
s.render.threads_mode='FIXED';s.render.threads=1;s.cycles.device='CPU'
s.cycles.max_bounces=3;s.cycles.sample_clamp_indirect=4
QA.mkdir(exist_ok=True)
s.render.filepath=str(QA/('KilnPlateDraft.png' if '--draft' in sys.argv else 'KilnPlate.png'))
bpy.ops.render.render(write_still=True)
