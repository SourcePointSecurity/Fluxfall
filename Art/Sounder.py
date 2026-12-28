"""Surveying telescope for Whitecap • tripod, compass and moving sight in cm."""
import sys, math
from math import tau,pi,sin,cos,radians
from pathlib import Path
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
main=here if (here/'Prismforge.py').is_file() else here.parents[3]/'Art'
sys.path.insert(0,str(main))
from Prismforge import start,box,beam,shape,triangles,library,add,line
paints={'brass':(221,144,60),'pearl':(214,215,186),'petrol':(49,86,94),'slate':(31,41,54),'lamp':(255,41,69),'orange':(209,78,32)}
def ray(r,y,h,t):
    return (r*cos(t)-y*sin(t),r*sin(t)+y*cos(t),h)
def disk(z,r,n=16,a=0):return [ray(r,0,z,a+tau*i/n) for i in range(n)]
def lathe(label,color,profile,n=16):
    shape(label,color,[disk(z,r,n,pi/n) for z,r in profile])
def turn(name,color,prof,n=16):
    shape(name,color,[[(x,r*cos(tau*k/n),r*sin(tau*k/n)) for k in range(n)] for x,r in prof])
def body():
    start('white_instrument')
    lathe('Tripod collar','petrol',[(40,10),(42,14),(48,14),(53,8)],12)
    lathe('Serial collar','brass',[(46,14.5),(49,14.5),(50.5,12)],12)
    lathe('Counterweight','slate',[(34,6),(37,8.8),(41,8.8)],10)
    lathe('Rack column','slate',[(50,8.5),(54,9),(58,8),(62,9),(67,9)],12)
    lathe('Scan indicator','lamp',[(55,9.6),(59,9.6)],12)
    lathe('Azimuth scale','pearl',[(62,11),(64.5,15.3),(68,15.3),(69,12)],24)
    lathe('Seal','slate',[(68.9,12.6),(70,12.6),(70.66,9.5)])
    lathe('Pan bearing','brass',[(70.1,8.1),(73.2,8.1)])
    for i in range(24):
        t=tau*i/24
        beam('Index mark','slate' if i%3 else 'orange',ray(14.92,0,65,t),ray(15.57,0,65.4 if i%3 else 67.7,t),.58,.48,5)
    for j in range(3):
        t=(j+.5)*tau/3
        p=lambda r,y,z:ray(r,y,z,t)
        beam('Outrigger','petrol',p(10,0,46),p(21,0,19),4.7,3.4,8)
        beam('Steel plunger','brass',p(18,0,25),p(26,0,4),2.5,2.1,8)
        beam('Foot','slate',p(26,0,0),p(26,0,4.5),5,3.7,9)
        beam('Leg cuff','orange',p(19.8,0,22),p(21.5,0,18),4.1,4.5,8)
        for k in [-1,1]:
            beam('Guide rail','pearl',p(12.8,k*3.62,44),p(20.4,k*3,25),.96,.66,6)
        beam('Luminous flag','lamp',p(16,0,42),p(21.7,0,28),1.37,1.09,6)
        beam('Flag bracket','brass',p(12,0,42),p(16,0,42),1.5,1.5,6)
        beam('Flag bracket','brass',p(17,0,28),p(21.7,0,28),1.5,1.5,6)
        beam('Socket','brass',p(12,-6,46),p(12,6,46),3,3,8)
        beam('Tensioner','slate',p(16,0,30),p(-1,0,39),1.19,1.16,6)
    return library['white_instrument']
def sight():
    # Origin at 73 cm. Every radial sweep is clear of the collar.
    start('white_theodolite')
    lathe('Turret','petrol',[(-.27,10),(.45,12.1),(3.2,12.1),(4.5,9)])
    lathe('Rim','orange',[(1,12.32),(2.2,12.32)])
    for j in [-1,1]:
        box('pearl',0,12.4*j,11,9,3.3,19,1.15,rot=(0,0,0),label='Yoke')
        beam('Pivot','brass',(0,11*j,18),(0,15.7*j,18),6,5.2,12)
        beam('Trunnion','slate',(0,15.5*j,18),(0,16.4*j,18),4.3,4.2,12)
        beam('Screw','lamp',(0,16.3*j,18),(0,16.8*j,18),2.34,2.34,8)
        box('orange',4.46,12.5*j,11,1,2.4,10,.19,label='Stitch')
    start('scope',lambda v:add(v,(0,0,18)))
    turn('Sight','petrol',[(-19,6.4),(-15,8.4),(-9,8.4),(-7,9.8),(7,9.8),(10,8.6),(18,9.1)],18)
    turn('Objective bell','brass',[(15,9.1),(18.1,10.6),(21.6,10.6),(22.4,9.2)],20)
    turn('Aperture','slate',[(21,8.3),(23.6,8.3),(24.31,7.45)],20)
    turn('Lens','lamp',[(24,6.69),(24.96,5.75),(25.67,3.5),(25.81,1.4)],20)
    turn('Ocular','slate',[(-24,5.1),(-22,6.1),(-18,5.6)],12)
    turn('Reticle','lamp',[(-24.74,3.2),(-24.4,4.1),(-23.6,4.1)],12)
    for j in [0,1]:
        x=-16+j*27
        turn('Collar','pearl',[(x,8.93),(x+.52,9.6),(x+2.61,9.6),(x+3,8.93)],16)
    for j in range(10):
        t=(j+.5)*tau/10
        beam('Focusing rib','slate',(-12.6,8.75*cos(t),8.75*sin(t)),(-9,8.45*cos(t),8.45*sin(t)),.92,.92,5)
    box('brass',0,0,11,12,6,4,1,label='Finder')
    beam('Weather vane','petrol',(0,0,12),(0,0,16.3),2.5,3,10)
    beam('Beacon','lamp',(0,0,16.1),(0,0,18),2.87,2.07,10)
    for j in [-1,1]:
        beam('Anemometer','brass',(0,0,15),(0,13*j,15),.58,.52,6)
        beam('Cup','orange',(-2*j,13*j,15),(2*j,13*j,15),2.14,1.22,8)
    return library['white_theodolite']+library['scope']
def write_parts(key,parts,at):
    rows=list(triangles(parts))
    lines=[' '.join(list(map(str,paints[c]))+['%.5f'%v for v in a+d+b]) for c,a,b,d in rows]
    assert len(set(lines))==len(rows) and len(rows)<4800
    file=here.parent/'Content'/'Models'/(key+'.tri')
    file.write_text('\n'.join(lines)+'\n')
    vertices=[p for _,a,b,c in rows for p in (a,b,c)]
    extent=max(math.hypot(*v[:2]) for v in vertices)
    top=max(v[2] for v in vertices)+at;low=min(v[2] for v in vertices)+at
    print(key,len(rows),'triangles',round(extent,3),'radius',low,top)
    assert extent<=32 and top<=109 and low>=0
    return vertices
def studio(base,head):
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.engine='CYCLES';s.cycles.samples=14
    s.render.resolution_x=1184;s.render.resolution_y=1250;s.render.resolution_percentage=100
    s.world=bpy.data.worlds.new('Lantern light');s.world.color=(.019,.044,.056)
    def pigment(key,ink):
        m=bpy.data.materials.new(key);m.use_nodes=True
        b=m.node_tree.nodes.get('Principled BSDF').inputs
        col=tuple((v/255.)**2.2 for v in ink)+(1,)
        b['Base Color'].default_value=col;b['Roughness'].default_value=.34;b['Metallic'].default_value=.6
        if key=='lamp':
            for f,c in [(1,(.021,.55,.91)),(98,(.025,.74,1)),(109,(1,.4,.014)),(141,(1,.45,.028)),(150,(.01,.08,.06)),(203,(.01,.08,.06))]:
                b['Emission Color'].default_value=(*c,1);b['Emission Color'].keyframe_insert(data_path='default_value',frame=f)
            b['Emission Strength'].default_value=4.
        m.diffuse_color=col
        return m
    mats={k:pigment(k,col) for k,col in paints.items()}
    for name,parts in [('Tripod',base),('Sight',head)]:
        hub=bpy.data.objects.new(name,None);s.collection.objects.link(hub)
        for title,k,vs,faces in parts:
            m=bpy.data.meshes.new(title);m.from_pydata(vs,[],faces);m.update()
            assert not m.validate(),title
            m.materials.append(mats[k])
            ob=bpy.data.objects.new(title,m);s.collection.objects.link(ob);ob.parent=hub
    hub.location.z=73
    for f,z in [(1,-117),(45,-88),(82,16),(101,37),(119,81),(144,245),(150,247),(203,247)]:
        hub.rotation_euler.z=radians(z);hub.keyframe_insert(data_path='rotation_euler',frame=f)
    for i,pt in enumerate([(-90,-81,135),(135,-103,88),(40,104,153)]):
        l=bpy.data.lights.new('Area',type='AREA');l.energy=[535000,367000,558000][i];l.size=71
        l.color=[(.47,.83,1),(1,.74,.51),(.74,1,.82)][i]
        ob=bpy.data.objects.new('Bank',l);s.collection.objects.link(ob);ob.location=pt
        ob.rotation_euler=(Vector((0,0,64))-ob.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.mesh.primitive_plane_add(size=4000,location=(0,0,-.07))
    bpy.context.active_object.data.materials.append(pigment('Basalt',(32,48,65)))
    s.frame_end=203;s.frame_set(82);s.render.fps=60
    bpy.ops.object.camera_add(location=(171,-137,149))
    cam=bpy.context.active_object
    cam.rotation_euler=(Vector((0,0,53))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=64;cam.data.clip_end=2400;s.camera=cam
    bpy.context.preferences.filepaths.save_version=0
    s.render.filepath='//Sounder.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'Sounder.blend'),compress=True)
    bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    base=body();head=sight()
    bodyverts=write_parts('white_instrument',base,0)
    sightverts=write_parts('white_theodolite',head,73)
    assert max(p[2] for p in bodyverts if math.hypot(*p[:2])>8.11)<71.
    assert min(p[2] for p in sightverts)>-.3
    if 'bpy' in sys.modules:studio(base,head)

