"""Blender 5.3 | three pocket printing dies for the Expedition weapon workshop.
Run in background with --factory-startup --python Art/Coinage.py -- [output root].
One slow CPU worker. No fonts, external textures, add-ons or persistent app state.
"""
import bpy, math, sys
from math import radians as rad, sin, cos, tau, pi
from mathutils import Vector
from pathlib import Path

argv=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
root=Path(argv[0]).resolve() if argv else Path(__file__).resolve().parent.parent
art=root/'Art'; images=root/'Content/Portraits'; models=root/'Content/Models'
for folder in [art,images,models]:folder.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=10 if 'proof' in argv else 48
scene.cycles.max_bounces=5
scene.cycles.use_denoising=True
scene.cycles.device='CPU'
scene.render.threads_mode='FIXED'
scene.render.threads=1
scene.render.resolution_x=scene.render.resolution_y=512
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
scene.render.image_settings.color_depth='8'
scene.render.film_transparent=True
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=-.28
world=bpy.data.worlds.new('Blue steel studio')
scene.world=world
if not world.node_tree:world.use_nodes=True
bg=world.node_tree.nodes.get('Background')
bg.inputs[0].default_value=(.45,.59,.91,1)
bg.inputs[1].default_value=.43

def linear(code):
    c=[v/255. for v in bytes.fromhex(code)]
    return tuple(v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in c)+(1.,)

def finish(title,code,metal,rough,glow=0,bump=0):
    m=bpy.data.materials.new(title)
    m.diffuse_color=linear(code)
    m['FluxColour']=code
    if not m.node_tree:m.use_nodes=True
    t=m.node_tree
    shader=t.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=linear(code)
    shader.inputs['Metallic'].default_value=metal
    shader.inputs['Roughness'].default_value=rough
    if glow>0:
        shader.inputs['Emission Color'].default_value=linear(code)
        shader.inputs['Emission Strength'].default_value=glow
    if metal<.35:
        shader.inputs['Coat Weight'].default_value=.35
        shader.inputs['Coat Roughness'].default_value=.18
    if bump>0:
        tex=t.nodes.new('ShaderNodeTexCoord');tex.location=(-840,-90)
        grain=t.nodes.new('ShaderNodeTexNoise');grain.location=(-640,-90)
        grain.inputs['Scale'].default_value=58
        grain.inputs['Detail'].default_value=3
        grain.inputs['Roughness'].default_value=.68
        t.links.new(tex.outputs['Object'],grain.inputs['Vector'])
        n=t.nodes.new('ShaderNodeBump');n.location=(-314,-90)
        n.inputs['Distance'].default_value=.008
        n.inputs['Strength'].default_value=bump
        t.links.new(grain.outputs['Fac'],n.inputs['Height'])
        t.links.new(n.outputs['Normal'],shader.inputs['Normal'])
    return m

base=finish('Pressed brass','bc712e',.82,.34,bump=.58)
shine=finish('High polish on bevel','ffd981',.78,.24,bump=.32)
warm=finish('Yellow brass','e9a550',.82,.31,bump=.38)
shadow=finish('Oxide in the recess','392835',.5,.37,bump=.39)
plate=finish('Blued steel','132336',.56,.4,bump=.66)
line=finish('Tool engraving','3c536c',.56,.37,bump=.62)
ivory=finish('Pale gold','ffe3a6',.51,.25,.17)
names=['Reline','Catch','Passage']
pigment=[finish(n+' glass',c,.18,.25,.42) for n,c in zip(names,['ff8209','17bcfe','c84dff'])]
edge=[finish(n+' light',c,.12,.21,.64) for n,c in zip(names,['ffe887','adf8ff','ffdcfb'])]
ink=[finish(n+' dark',c,.31,.34) for n,c in zip(names,['782801','17477d','60196f'])]

def uv(r,a):return r*cos(a),r*sin(a)
def place(x,y,a=0):
    def p(u,v):return x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a)
    return p

def solid(name,points,z,h,mat,bevel=.012,light=None,label=True):
    # Closed polygon with a real back face, outward winding, and bright edge.
    n=len(points)
    if sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(points,points[1:]+points[:1]))<0:points=points[::-1]
    verts=[(x,y,w) for w in [z,z+h] for x,y in points]
    faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]
    faces+=[(i,(i+1)%n,n+(i+1)%n,i+n) for i in range(n)]
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces);mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    obj['Game']=label
    col.objects.link(obj)
    mesh.materials.append(mat)
    if bevel:
        mod=obj.modifiers.new('Edge polish','BEVEL')
        mod.width=bevel;mod.segments=3 if bevel>.008 else 2
        mod.harden_normals=True
        if light is not None:
            mesh.materials.append(light);mod.material=1
        smooth=obj.modifiers.new('Keep faces flat','WEIGHTED_NORMAL')
        smooth.keep_sharp=True
    return obj

def disc(name,x,y,r,n,ang,z,h,mat,bevel=.01,light=None,label=True):
    return solid(name,[place(x,y)(*uv(r,ang+tau*i/n)) for i in range(n)],z,h,mat,bevel,light,label)

def band(name,r,space,from_angle,to_angle,z,h,mat,bevel=.004,n=18,label=True):
    path=[from_angle+(to_angle-from_angle)*i/n for i in range(n+1)]
    return solid(name,[uv(r,a) for a in path]+[uv(r-space,a) for a in reversed(path)],z,h,mat,bevel,label=label)

def dash(name,r,ang,l,w,z,h,mat,bevel=.004,label=True):
    f=place(*uv(r,ang),ang)
    return solid(name,[f(a*l*.5,b*w*.5) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],z,h,mat,bevel,label=label)

def star(name,x,y,r,angle,z,h,mat,shade,points=4,tight=.31):
    f=place(x,y,angle)
    return solid(name,[f(*uv(r*(1 if not i%2 else tight),i*pi/points)) for i in range(2*points)],z,h,mat,.016 if r>.15 else .007,shade)

def rim(index):
    disc('Cut flan',0,0,1,24,pi/24,-.134,.156,base,.037,warm)
    disc('Outer collar',0,0,.963,48,0,.012,.057,warm,.019,shine)
    disc('Enamel rim',0,0,.906,48,0,.057,.027,shadow,.009)
    disc('Inner bezel',0,0,.829,48,0,.077,.033,shine,.012,ivory)
    disc('Inkwell',0,0,.784,48,0,.102,.031,plate,.013,base)
    for i in range(24):
        a=tau*i/24
        if i%6==0:
            # Four cardinal square jewels set in warm brass.
            x,y=uv(.870,a)
            disc('Gem mount',x,y,.067,4,a,.083,.044,shine,.012,ivory)
            disc('Compass stone',x,y,.044,4,a,.122,.023,pigment[index],.009,edge[index])
        else:
            dash('Register tooth',.868,a,.053,.026,.079,.023,warm,.007,label=(i%3==0))
            for j in [-1,1]:dash('Fine marks',.868,a+j*.076,.032,.012,.079,.013,base,.003,False)
    for i in range(4):
        a=i*pi/2
        band('Inset fillet',.737,.012,a+.054,a+pi/2-.054,.131,.006,line,.002,16,False)
        band('Pigment arc',.748,.025,a+.45,a+1.12,.132,.011,pigment[index],.004,9,False)
        for j in range(3):
            dash('Graver',.694,a+pi/4+(j-1)*.053,.045,.013,.131,.011,shine,.003,False)
    for i in range(12):
        ang=(i+.5)*tau/12
        dash('Strike edge',.979,ang,.022,.156,-.054,.076,shadow,.006,False)

def reline():
    # Negative channel cleaves a brilliant four pointed star.
    f=place(-.194,-.105,-.17)
    for points in [
     [(-.103,.371),(-.047,.454),(-.074,.053),(.027,.036),(-.106,-.294),(-.131,-.147),(-.46,-.027),(-.27,.052),(-.155,.105)],
     [(.042,.567),(.16,.198),(.404,.059),(.182,-.075),(.023,-.476),(.105,.098),(-.002,.105)]]:
        solid('Broken star', [f(*p) for p in points],.141,.092,pigment[0],.019,shine)
    solid('Banked throw',[(.075,-.29),(.406,-.086),(.228,.163),(.342,.139),(.596,-.079),
        (.535,-.179),(.195,-.311)],.141,.087,ivory,.014,shine)
    star('Echo star',.206,.363,.26,rad(12),.141,.113,pigment[0],shine)
    star('Echo glint',.206,.363,.101,rad(12),.251,.014,edge[0],ivory)


def catch():
    p=place(-.038,-.018,-.25)
    pts=[p(*uv(.613,rad(169+191*i/36))) for i in range(37)]
    pts+=[p(.524*cos(rad(360-180*i/36)),.068+.383*sin(rad(360-180*i/36))) for i in range(37)]
    solid('Hand of the tide',pts,.141,.095,pigment[1],.017,shine)
    pts=[p(*uv(.548,rad(225+104*i/19))) for i in range(20)]
    pts+=[p(*uv(.482,rad(329-104*i/19))) for i in range(20)]
    solid('Bright curve',pts,.234,.021,edge[1],.009,ivory)
    f=place(.036,.113,-.44)
    pts=[(-.226,.20),(-.094,.13),(-.094,.47),(.094,.47),(.094,.13),(.226,.20),(0,-.313)]
    solid('Dart', [f(*q) for q in pts],.155,.11,ivory,.014,shine)
    solid('Sky channel',[f(*q) for q in [(-.047,.388),(.048,.388),(0,-.16)]],.26,.024,pigment[1],.006,edge[1])
    star('Frost',-.293,.288,.14,.06,.143,.067,edge[1],shine,4,.34)

def passage():
    # A pair of raised boot soles with tread, stepping across an oval gate.
    e=place(.0,-.032,-.41)
    for a,b in [(.197,2.98),(3.34,6.132)]:
        ring=[]
        for rx,ry,u,v in [(.636,.431,a,b),(.546,.342,b,a)]:
            ring+=[e(rx*cos(u+(v-u)*i/30),ry*sin(u+(v-u)*i/30)) for i in range(31)]
        solid('Transit portal',ring,.139,.065,warm,.016,ivory)
    def boot(x,y,ang,flip):
        q=place(x,y,ang)
        def pad(name,p,z,h,material,outer,size=.014):
            solid(name,[q(flip*a,b) for a,b in p],z,h,material,size,outer)
        pad('Heel',[(-.119,-.107),(.087,-.116),(.092,-.207),(.04,-.267),(-.053,-.267),(-.118,-.223)],.205,.072,pigment[2],edge[2])
        pad('Sole',[(-.136,-.062),(.081,-.06),(.15,.144),(.124,.246),(.056,.297),(-.065,.297),(-.144,.219)],.205,.073,pigment[2],edge[2])
        for j in range(2):
            d=j*.105
            pad('Grip',[(-.102,.017+d),(-.009,-.006+d),(.075,.035+d),(.085,.085+d),(-.009,.039+d),(-.102,.068+d)],.277,.01,edge[2],ivory,.003)
    boot(-.219,-.262,-.006,1);boot(.182,.101,-.19,-1)
    star('Travel spark',-.18,.379,.246,.07,.163,.147,ivory,shine)
    star('Lilac eye',-.18,.379,.103,.07,.307,.022,edge[2],pigment[2])

def lamp(title,at,watts,tint,width,height):
    data=bpy.data.lights.new(title,'AREA')
    data.shape='RECTANGLE';data.size=width;data.size_y=height
    data.energy=watts;data.color=tint
    ob=bpy.data.objects.new(title,data)
    scene.collection.objects.link(ob);ob.location=at
    ob.rotation_euler=(-Vector(at)).to_track_quat('-Z','Y').to_euler()
lamp('North',(-1.65,2.41,3),144,(1,.86,.68),2.14,4.7)
lamp('Kicker',(2.73,.72,1.35),131,(.55,.78,1),.93,2.55)
lamp('Low gold',(-.62,-3,1),112,(.98,.62,.35),3.75,.74)
cam=bpy.data.cameras.new('Bench')
camera=bpy.data.objects.new('Bench',cam)
scene.collection.objects.link(camera)
camera.location=(0,0,4);cam.type='ORTHO';cam.ortho_scale=2.085
scene.camera=camera
dies=[]
for i,figure in enumerate((reline,catch,passage)):
    col=bpy.data.collections.new(names[i])
    scene.collection.children.link(col)
    rim(i);figure();dies.append(col)

def export_die(c,index):
    # The model axes are +X raised face, Y across, Z up. Runtime diameter 7cm.
    # Export the low-poly cages with the glyph relief and four compass studs.
    rows=[]
    for ob in c.objects:
        if not ob['Game']:continue
        mesh=ob.data;mesh.calc_loop_triangles()
        rgb=bytes.fromhex(mesh.materials[0]['FluxColour'])
        for t in mesh.loop_triangles:
            if t.area<1.0e-7:raise ValueError((ob.name,t.area))
            data=[]
            # The raised face becomes +X by cyclic axis permutation.
            # Keep outward Blender normals and reverse once for UE.
            for n in reversed(t.vertices):
                x,y,z=mesh.vertices[n].co
                data.extend((z*3.5,x*3.5,y*3.5))
            rows.append(' '.join(map(str,rgb))+' '+' '.join(f'{v:.5f}' for v in data))
    file=models/f'printing_die_{index}.tri'
    file.write_bytes(('\n'.join(rows)+'\n').encode('ascii'))
    print('Mesh',file.name,len(rows),flush=True)

for i,c in enumerate(dies):
    export_die(c,i+1)
    for j,d in enumerate(dies):d.hide_render=i!=j
    scene.render.filepath=str(images/f'Pattern{i+1}.png')
    if 'geometry' not in argv:bpy.ops.render.render(write_still=True)
for i,c in enumerate(dies):
    c.hide_render=i!=0;c.hide_viewport=i!=0
if 'geometry' not in argv:bpy.ops.wm.save_as_mainfile(filepath=str(art/'Coinage.blend'))
