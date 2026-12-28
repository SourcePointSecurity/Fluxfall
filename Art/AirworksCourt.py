"""Unreal stock and sightlines, reconstructed from exported triangles in Blender.
Run AirworksProbe.cmd first. This is a CPU study, not an engine screenshot.
"""
import sys,csv,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AirworksStudio import *
from mathutils.bvhtree import BVHTree
from bpy_extras.object_utils import world_to_camera_view

def xyz(p):
    return Vector((p[0],-p[1],p[2]))
def rake(row,center):
    p,y,r=row
    return Matrix.Translation(xyz(center))@Matrix.Rotation(-y,4,'Z')@Matrix.Rotation(-p,4,'Y')@Matrix.Rotation(r,4,'X')
def factory(w,h):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    world=s.world=bpy.data.worlds.new('Cold reflected light')
    world.use_nodes=True
    world.node_tree.nodes['Background'].inputs[0].default_value=(.215,.33,.62,1)
    world.node_tree.nodes['Background'].inputs[1].default_value=1.05
    s.render.engine='CYCLES';s.cycles.device='CPU'
    s.render.threads_mode='FIXED';s.render.threads=1
    s.cycles.samples=4 if '--draft'in sys.argv else 12
    s.cycles.use_denoising=True;s.cycles.max_bounces=3
    s.render.resolution_x=w;s.render.resolution_y=h;s.render.resolution_percentage=100
    s.render.film_transparent=False;s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.render.image_settings.file_format='PNG'
    c=bpy.data.cameras.new('Fixed witness')
    s.camera=link(s.collection,bpy.data.objects.new(c.name,c))
    c.sensor_fit='HORIZONTAL';c.angle=radians(94.)
    c.clip_start=1.;c.clip_end=18000
    return s
def room(scene,style):
    # Parse only the current geometry. C++ observer 'WallField' uses real
    # wall, trim, sill, canopy and room fixtures from the project's generators.
    palette=['1b2839','3e5970','8098a5','87a8b8','ddd2b8','c16b30','344757','5c3932','435544','6f8e62','ffa458','ffb757','525e77','94bebb','af7950','ffceb0']
    for q in csv.reader((qa/'AirworksStock.csv').open()):
        shell,variant,paint,x,y,z,w,h,d,p,a,r=map(float,q)
        if (shell,variant)!=(3,style):continue
        if not(w>0 and h>0 and d>0):continue
        code=int(paint)&15
        if int(paint)&32:bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=.5,depth=1.)
        else:bpy.ops.mesh.primitive_cube_add(size=1.)
        obj=bpy.context.object
        obj.name='Stock%02d'%code
        obj.matrix_world=rake((p,a,r),(x,y,z))@Matrix.Diagonal(Vector((w,h,d,1.)))
        obj.data.materials.append(material(palette[code],0))
    for pos,target,energy,size,color in [
        ((-1240,0,570),(-1420,100,80),7800000,550,(.4,.69,1)),
        ((0,0,566),(700,0,190),24000000,1100,(.47,.67,1.)),
        ((1210,-720,466),(1700,-855,220),4200000,660,(1.,.62,.41)),
        ((1180,720,481),(1700,825,210),5900000,670,(.56,.79,1.)),
        ((1360,12,152),(1700,8,318),2300000,542,(.66,.58,.41))]:
        b=bpy.data.lights.new('Reflected wash','AREA');b.size=size;b.energy=energy;b.color=color
        o=link(scene.collection,bpy.data.objects.new('Reflected wash',b))
        o.location=xyz(pos);aim(o,xyz(target))
    # Light the door with deep contrast to keep its edge visible.
    for sx in (-1,1):
        bpy.ops.mesh.primitive_cube_add(size=1.,location=(sx*3350,0,300))
        obj=bpy.context.object;obj.scale=(2,2800,1720)
        obj.data.materials.append(material('ffedca',0))
def actor(s,k,name,matrix):
    data=[]
    labels=[]
    # The game .tri and ATLAS use the UE CxB order. Y reflection restores
    # the Blender winding. No extra studio bevels on this version.
    with (OUT/('airworks_'+name+'.tri')).open()as f:
        for line in f:
            rhs=line.split()
            labels.append(bytes(map(int,rhs[:3])).hex())
            for j in range(3,12,3):data.append(xyz([float(x) for x in rhs[j:j+3]]))
    mat=bpy.data.meshes.new(name)
    mat.from_pydata(data,[],[(i,i+1,i+2)for i in range(0,len(data),3)])
    mat.update()
    lut={p:i for i,p in enumerate(sorted(set(labels)))}
    for p in lut:mat.materials.append(material(p,k))
    for f,p in zip(mat.polygons,labels):f.material_index=lut[p]
    o=link(s.collection,bpy.data.objects.new(name,mat))
    o.matrix_world=matrix
    return o
def mount(s,style):
    nodes=[]
    hubs=[]
    for q in csv.reader((qa/'AirworksPlacements.csv').open()):
        shell,variant,ordinal,seat,bank,x,y,z,nx,ny,size,depth,wide=map(float,q)
        if (shell,variant,ordinal)!=(3,style,0) or seat in(1,3):continue
        i=int(bank)
        T=rake((0,math.atan2(ny,nx),0),(x,y,z))@Matrix.Diagonal(Vector((depth,size,size,1.)))
        name=families[i]
        if x>0:
            hubs.append((int(seat),T@xyz((9.,-66.,0)),T@xyz((12.,83.,17))))
        nodes.append(actor(s,i,name,T))
        if wide:nodes.append(actor(s,i,name+'_trunk',T))
        K=T@Matrix.Translation(xyz((5.37,-66.,0)))@Matrix.Rotation(radians(-34.*i-11.*seat-43.),4,'X')
        nodes.append(actor(s,i,name+'_rotor',K))
    return nodes,hubs
def fixture(s):
    # A single source approximates the local, cropped gauge wash once the
    # eye is in range. Unitless values are for the CPU proof, not the game.
    b=bpy.data.lights.new('Copper witness lamp','SPOT')
    b.spot_size=radians(72.);b.spot_blend=.57;b.energy=23400
    b.color=(1.,.48,.16);b.shadow_soft_size=12.
    b.use_custom_distance=True;b.cutoff_distance=133.
    o=link(s.collection,bpy.data.objects.new('Copper witness lamp',b))
    o.location=xyz((1582.,1152.,329.8))
    aim(o,xyz((1696.,1152.,294.46)))
def render(s,label,camera,target,preview=True):
    s.camera.location=xyz(camera);aim(s.camera,xyz(target));bpy.context.view_layer.update()
    if preview and '--check' not in sys.argv:
        s.render.filepath=str(qa/(label+'.png'))
        bpy.ops.render.render(write_still=True)
def verify(s,nodes,hubs):
    # Use the exact unscaled Copper framing. Cast a ray to each remote
    # spindle centre and to each instrument cluster independently.
    assert len(hubs)==2
    dep=bpy.context.evaluated_depsgraph_get()
    points={}
    for seat,fan,dial in hubs:
        coords=[]
        for mark in (fan,dial):
            q=world_to_camera_view(s,s.camera,mark)
            x,y=q.x*s.render.resolution_x,(1.-q.y)*s.render.resolution_y
            assert .03<q.x<.97 and .2<q.y<.8
            q0=s.camera.location.copy();ray=(mark-q0).normalized()
            ok,hit,_,_,obj,_=s.ray_cast(dep,q0,ray,distance=(mark-q0).length+14.)
            assert ok and obj in nodes,(seat,ok,obj)
            coords.append([round(x,2),round(y,2)])
        points[seat]=coords
    print('PASS projected centres',points)
    (qa/'AirworksProjection.json').write_text(json.dumps(points,indent=2))
if __name__=='__main__':
    s=factory(960 if '--draft'in sys.argv else 1440,540 if '--draft'in sys.argv else 810)
    room(s,5)
    render(s,'AirworksCourt0',(-1390,0,166),(0,284,218))
    nodes,hubs=mount(s,5)
    render(s,'AirworksCourt1',(-1390,0,166),(0,284,218));verify(s,nodes,hubs)
    fixture(s)
    render(s,'AirworksCourt2',(1030,1060,166),(1680,1070,285))
