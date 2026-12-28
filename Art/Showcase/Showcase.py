"""Fluxfall campaign release art. CPU Cycles actor and set plates."""
import bpy,sys,math
from pathlib import Path
from mathutils import Vector,Matrix,Euler
HERE=Path(__file__).resolve().parent
ROOT=next(p for p in HERE.parents if (p/'Content/Models/echo_head.tri').exists())
draft='--draft' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
s=bpy.context.scene
def put(ob):s.collection.objects.link(ob);return ob
def aim(ob,p,c):
    ob.location=p;ob.rotation_euler=(Vector(c)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def material(color):
    n='Ink '+str(color)
    if n in bpy.data.materials:return bpy.data.materials[n]
    m=bpy.data.materials.new(n);m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    rgb=tuple((v/255)**2.2 for v in color)+(1,)
    bs.inputs['Base Color'].default_value=rgb
    bs.inputs['Metallic'].default_value=.48;bs.inputs['Roughness'].default_value=.35
    if color[0]==255 or (color[2]>216 and color[1]>182 and color[0]<145):
        bs.inputs['Emission Color'].default_value=(.3,.98,1,1)
        bs.inputs['Emission Strength'].default_value=3
    return m
def tri(name,T):
    p=next(q/(name+'.tri') for q in (ROOT/'Content/Models',ROOT/'Saved/Brassline/Foundry/Content/Models',ROOT/'Saved/Argent/Studio/Content/Models',ROOT/'Saved/Cistern/Mills/Content/Models')if (q/(name+'.tri')).exists())
    V=[];F=[];C=[];sw=[]
    for row in p.read_text().splitlines():
        t=row.split();c=tuple(map(int,t[:3]));v=tuple(map(float,t[3:]))
        if c not in sw:sw.append(c)
        C.append(sw.index(c));j=len(V)
        V.extend([v[:3],v[3:6],v[6:]])
        F.append((j,j+2,j+1))
    m=bpy.data.meshes.new(name);m.from_pydata(V,[],F)
    for col in sw:m.materials.append(material(col))
    m.polygons.foreach_set('material_index',C)
    obj=put(bpy.data.objects.new(name,m));obj.matrix_world=T
    return obj
def setup(name,width,height,pos,center,lens):
    global s
    s=bpy.data.scenes.new(name);bpy.context.window.scene=s
    s.world=bpy.data.worlds.new('Blue hour');s.world.color=(.088,.155,.26)
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=3 if draft else 9
    s.cycles.use_denoising=True;s.cycles.max_bounces=2
    s.render.resolution_percentage=100
    s.render.resolution_x=width//4 if draft else width;s.render.resolution_y=height//4 if draft else height
    s.render.image_settings.color_mode='RGBA';s.render.film_transparent=True
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    data=bpy.data.cameras.new(name);data.lens=lens;data.clip_end=50000
    s.camera=put(bpy.data.objects.new(name,data));aim(s.camera,pos,center)
    s.render.filepath=str(HERE/(name+('Draft' if draft else '')+'.png'))
def light(n,pos,c,power,color,size):
    l=bpy.data.lights.new(n,'AREA');l.energy=power;l.color=color;l.size=size;l.shape='DISK'
    o=put(bpy.data.objects.new(n,l));aim(o,pos,c)
def courier():
    with bpy.data.libraries.load(str(ROOT/'Art/Afterimage.blend')) as (src,dst):
        dst.scenes=['Echo | Pursuit']
    old=dst.scenes[0];bpy.context.window.scene=old;old.frame_set(1)
    items=[(o['source'][:-4],o.matrix_world.copy(),o.data)for o in old.objects if o.type=='MESH' and 'source'in o]
    c=(36,3,107)
    setup('Courier',1984,1984,(215,276,121),c,53)
    for name,T,data in items:
        if name in ('echo_upper_l','echo_lower_l','echo_hand_l'):
            shoulder=next(t.translation for n,t,d in items if n=='echo_upper_l')
            if name!='echo_upper_l':
                elbow=next(t.translation for n,t,d in items if n=='echo_lower_l')
                T=Matrix.Translation(elbow)@Matrix.Rotation(2.70,4,'Y')@Matrix.Translation(-elbow)@T
            T=Matrix.Translation(shoulder)@Matrix.Rotation(2.54,4,'Z')@Matrix.Translation(-shoulder)@T
            if name=='echo_hand_l':print('palm',T.translation)
        if name=='echo_device':
            T=Matrix.Translation((72,-45,146))@Matrix.Rotation(.81,4,'Z')@Matrix.Scale(1.37,4)
        if name=='echo_head':T=Matrix.Translation(T.translation)@Matrix.Rotation(.55,4,'Z')@Matrix.Translation(-T.translation)@T
        if name in ('echo_hand_r','echo_lower_r'):
            elbow=next(t.translation for n,t,d in items if n=='echo_lower_r')
            T=Matrix.Translation(elbow)@Matrix.Rotation(.61,4,'Y')@Matrix.Translation(-elbow)@T
        if name=='echo_hand_r':
            base=Matrix.Translation(T.translation)@Euler((-.2,.48,.25)).to_matrix().to_4x4()@Matrix.Scale(1.28,4)
            tri('bobbin_preview',base@Matrix.Translation((6,-4,9)))
            tri('argent_g_hand_right',base)
            tri('argent_g_hand_trigger',base@Matrix.Translation((7,-.55,3.2)))
            tri('argent_g_distal',base@Matrix.Translation((10.02,-3.09,5.94)))
            print(name,T.translation);continue
        ob=put(bpy.data.objects.new(name,data));ob.matrix_world=T
    light('Hard sun',(118,-185,318),c,1480000,(1,.46,.105),86)
    light('Silver',(272,153,235),c,730000,(.89,.94,1),138)
    light('Rim',(-173,60,182),c,978000,(.06,.85,1),59)
    light('Flare',(139,108,18),c,99000,(.09,.55,1),81)
    bpy.data.scenes.remove(old)
    return s
def port():
    setup('Canal',2740,1640,(3044,271,386),(0,0,530),39)
    for i in range(-3,4):
        tri('cis_reservoir_facade',Matrix.Translation((-510,i*625,0)))
    for i,y in enumerate((-1340,-743,-141,691,1231)):
        p=(-142*(i%2),y,-135+157*(i%3))
        T=Matrix.Translation(p)@Matrix.Rotation(.59*i,4,'Z')@Matrix.Scale((.78,1.14,.91,1.28,.91)[i],4)
        body='cis_clock_' if i in (0,2) else 'cis_reservoir_'
        tri(body+'base',T)
        tri(body+'rotor',T@Matrix.Translation((0,0,470)))
    light('Twilight',(1200,-1111,1870),(0,0,410),41000000,(.24,.68,.93),489)
    light('Copper',(-880,1123,1672),(0,0,510),114000000,(1,.38,.11),271)
    return s
a=courier();b=port()
bpy.context.window.scene=a
if not draft:bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Showcase.blend'),compress=True)
for sc in (a,b):
    if '--test' in sys.argv:continue
    if '--actor' not in sys.argv or sc==a:bpy.ops.render.render(write_still=True,scene=sc.name)
