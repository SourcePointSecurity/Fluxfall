
"""CPU portrait studies from triangle files and actual motion keys."""
import bpy,sys,zlib,math
from pathlib import Path
from mathutils import Euler,Vector
from functools import lru_cache
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=next(d for d in ART.parents if (d/'Content/Models/charger_body.tri').exists())
sys.path.insert(0,str(ROOT/'Art'))
import Wildhunt
POR=ART.parent/'Content/Portraits'
POR.mkdir(parents=True,exist_ok=True)
roles={0:'vanguard',1:'lancer',2:'bulwark',3:'wisp',4:'reaper',7:'sentinel',8:'hornet',9:'harvester',10:'mender',15:'bastion',16:'scorpion',17:'specter',18:'sapper',19:'monk',20:'wasp',27:'prism',28:'weevil',29:'sentry'}
slots=('thigh','thigh','upper','upper','torso','head','shin','shin','foot','foot','hand','hand')
@lru_cache(None)
def clips(f):
    txt=next(d/f for d in [ART,ROOT/'Art']if (d/f).exists())
    return [list(map(float,s.split()))for s in zlib.decompress(txt.read_bytes()).splitlines()]
def pose(t):
    name=roles[t]
    if t in (27,28,29):
        for k,p,r in Wildhunt.pose(name,.68,.58,.34):yield name+'_'+k,p,r,1
    elif t==17:
        yield name+'_body',(0,0,0),(0,0,0),1
        yield name+'_core',(30,0,45),(0,0,21),1
        for s in [-1,1]:
            yield name+'_leg',(0,17*s,0),(-14,0,-6*s),1
            yield name+'_arm',(0,36*s,53),(36+8*s,11*s,-s*13),1
    else:
        kind='Sightline' if t<3 else 'Slipstream'if t in (3,4,8,20)else 'Battalion'
        prefix=dict(Sightline='sight',Slipstream='slip',Battalion='batt')[kind]
        f=99 if t!=2 else 87
        for typ,n,j,k,x,y,z,p,a,b,h,_ in clips(kind+'Samples.z'):
            if typ==t and n==0 and j==f:yield f'{prefix}_{name}_near_{slots[int(k)]}',(x,y,z),(p,a,b),h
def rig(t):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.world=bpy.data.worlds.new('Overcast');scene.world.color=(.18,.22,.29)
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.max_bounces=3
    scene.cycles.use_denoising=True;scene.cycles.samples=6;scene.cycles.seed=173
    scene.render.film_transparent=True;scene.render.resolution_x=scene.render.resolution_y=576
    scene.render.image_settings.color_mode='RGBA';scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    @lru_cache(None)
    def finish(col):
        m=bpy.data.materials.new(bytes(col).hex());m.use_nodes=True
        bs=m.node_tree.nodes['Principled BSDF']
        rgb=tuple((v/255)**2.2 for v in col)+(1,)
        bs.inputs['Base Color'].default_value=rgb
        bs.inputs['Metallic'].default_value=.47;bs.inputs['Roughness'].default_value=.33
        bs.inputs['Coat Weight'].default_value=.34
        r,g,b=col
        if (r>225 and g<65)or(b>220 and g>180 and r<140)or(col in ((255,152,11),(255,173,32))):
            bs.inputs['Emission Color'].default_value=rgb;bs.inputs['Emission Strength'].default_value=2.84
        else:
            bevel=m.node_tree.nodes.new('ShaderNodeBevel');bevel.samples=2
            bevel.inputs['Radius'].default_value=.39
            m.node_tree.links.new(bevel.outputs['Normal'],bs.inputs['Normal'])
        return m
    xyz=[]
    for name,(x,y,z),(pitch,yaw,roll),h in pose(t):
        mat=Euler(tuple(math.radians(a)for a in (-roll,-pitch,yaw))).to_matrix()
        path=next(d/'Content/Models'/(name+'.tri')for d in (ART.parent,ROOT)if(d/'Content/Models'/(name+'.tri')).exists())
        vert={};faces=[];indices=[];colors=[]
        for row in path.read_bytes().splitlines():
            vals=row.split();c=tuple(map(int,vals[:3]));v=list(map(float,vals[3:]))
            if c not in colors:colors.append(c)
            indices.append(colors.index(c))
            faces.append(tuple(vert.setdefault(tuple(v[i:i+3]),len(vert))for i in (0,6,3)))
        g=bpy.data.meshes.new(name)
        pts=[Vector((x,y,z))+mat@Vector((a,b,c*h)) for a,b,c in vert]
        xyz.extend(pts);g.from_pydata(pts,[],faces)
        for c in colors:g.materials.append(finish(c))
        g.polygons.foreach_set('material_index',indices);g.update()
        ob=bpy.data.objects.new(name,g);scene.collection.objects.link(ob)
    cam=bpy.data.cameras.new('Portrait');ob=bpy.data.objects.new('Portrait',cam)
    scene.collection.objects.link(ob);scene.camera=ob;cam.type='ORTHO';cam.clip_end=3000
    d=Vector((1,-.48 if t!=27 else .42,.15 if t not in (3,8,20,28)else .48)).normalized()
    q=(-d).to_track_quat('-Z','Y')
    proj=[q.inverted()@v for v in xyz]
    bounds=[(min(u),max(u))for u in zip(*proj)]
    target=q@Vector(tuple(.5*(a+b)for a,b in bounds))
    ob.location=target+d*500;ob.rotation_euler=q.to_euler()
    cam.ortho_scale=max(b-a for a,b in bounds[:2])*1.08
    for name,pos,power,col,size in [
        ('Key',(157,-135,213),1290000,(1,.9,.74),136),
        ('Bounce',(186,181,27),748000,(.45,.7,1),171),
        ('Copper',(-120,-142,56),745000,(1,.41,.18),57),
        ('Rim',(-172,84,171),1291000,(.2,.69,1),91)]:
        l=bpy.data.lights.new(name,'AREA');l.energy=power;l.color=col;l.size=size
        o=bpy.data.objects.new(name,l);scene.collection.objects.link(o)
        o.location=target+Vector(pos);o.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(POR/f'Battalion{t}.png')
    bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    for t in map(int,sys.argv[sys.argv.index('--')+1:]):rig(t)

