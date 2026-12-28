"""Two independent, playable miniature machines in Blender.
Set the Tally scene timeline to 1..301. The brighter ferrules follow actual
Tier 3, the carriage tilt tracks a simulated weapon and the ear and wing
hinges sample the portable brand meter through TallyMotion.csv.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector,Matrix,Euler
from TallyFigures import *
import csv
qa=ART.parent/'QA'
qa.mkdir(exist_ok=True,parents=True)
master=ART/'WeatherTally.blend'
clips={1:[],2:[]}
for k,f,r,a,w,h in csv.reader((ART/'TallyMotion.csv').open()):
    clips[int(k)].append((int(f)+1,float(r),float(a),float(w),float(h)))
role={1:'Kilnheart',2:'Stormwake'}
axis={1:(.052,.661,-1.236),2:(-.066,.48,-1.199)}
def ink3(code):
    return tuple(((k/255.+.055)/1.055)**2.4 if k>=11 else k/(255*12.92) for k in paint(code))+(1.,)
def material(code,k):
    hot=code.startswith('ff')
    label=role[k]+' '+code
    if label in bpy.data.materials:return bpy.data.materials[label]
    mat=bpy.data.materials.new(label)
    real=('ff8735'if k==1 else '5ee5ff')if hot else code
    mat.diffuse_color=ink3(real)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    links=mat.node_tree.links
    core=nodes['Principled BSDF']
    core.inputs['Base Color'].default_value=ink3(real)
    core.inputs['Metallic'].default_value=.88 if code==metal else .5 if code in (copper,storm) else .16
    core.inputs['Coat Weight'].default_value=.23
    core.inputs['Coat Roughness'].default_value=.245
    core.inputs['Roughness'].default_value=.32
    if hot:
        core.inputs['Emission Color'].default_value=ink3(real)
        core.inputs['Emission Strength'].default_value=2
        slot=core.inputs['Emission Strength']
        if code==signal:
            for frame,angle,heat,w,glow in clips[k][::2]:
                slot.default_value=glow*1.2
                slot.keyframe_insert('default_value',frame=frame)
    elif code!=ivory:
        co=nodes.new('ShaderNodeTexCoord');co.location=(-840,220)
        noise=nodes.new('ShaderNodeTexNoise');noise.location=(-604,210)
        noise.inputs['Scale'].default_value=55.
        noise.inputs['Detail'].default_value=2.5
        noise.inputs['Roughness'].default_value=.54
        shift=nodes.new('ShaderNodeMapRange');shift.location=(-348,260)
        shift.inputs['To Min'].default_value=.19 if code!=ink else .39
        shift.inputs['To Max'].default_value=.423 if code!=ink else .6
        bump=nodes.new('ShaderNodeBump');bump.location=(-317,-39)
        bump.inputs['Strength'].default_value=.12
        bump.inputs['Distance'].default_value=.004
        links.new(co.outputs['Object'],noise.inputs['Vector'])
        links.new(noise.outputs['Fac'],shift.inputs['Value'])
        links.new(noise.outputs['Fac'],bump.inputs['Height'])
        links.new(bump.outputs['Normal'],core.inputs['Normal'])
        links.new(shift.outputs[0],core.inputs['Roughness'])
    return mat
def link(parent,obj):
    parent.objects.link(obj)
    return obj
def axis_empty(c,name,parent=None,size=.17):
    obj=link(c,bpy.data.objects.new(name,None));obj.parent=parent
    obj.empty_display_size=size
    obj.empty_display_type='PLAIN_AXES'
    return obj
def stock(c,name,parent,k):
    obj=axis_empty(c,role[k]+' / '+name,parent)
    for label,code,verts,faces in models[name]:
        mesh=bpy.data.meshes.new(label)
        mesh.from_pydata(verts,(),faces)
        mesh.update()
        tile=link(c,bpy.data.objects.new(label,mesh))
        tile.parent=obj
        tile.data.materials.append(material(code,k))
        tile['sRGB']=code
        if len(verts)<=5:continue
        v=min(.0065,min((Vector(verts[a])-Vector(verts[b])).length for e in mesh.edges for a,b in [e.vertices])*.11)
        edge=tile.modifiers.new('Polish','BEVEL')
        edge.width=v;edge.segments=2;edge.limit_method='ANGLE';edge.angle_limit=radians(34)
        edge.harden_normals=True;edge.use_clamp_overlap=True
    return obj
def forge(scene,k):
    c=bpy.data.collections.new(role[k]+' / four hinges')
    scene.collection.children.link(c)
    base=axis_empty(c,role[k],size=.4)
    base.location=(0,-2.305 if k==1 else 2.305,1.586)
    base.rotation_euler=Euler((0,radians(-4),radians(14 if k==1 else -12)),'XYZ')
    arm=stock(c,'arm',base,k)
    arm.location=(-.437,0,0)
    # Fold the stem rearward for the product shot.
    arm.rotation_euler=Euler((0,0,radians(15 if k==1 else -34)),'XYZ')
    arm.scale=(2.52,1.,1.)
    stock(c,'hinge',base,k)
    key='kiln' if k==1 else 'storm'
    bob=stock(c,key,base,k)
    wings=[]
    x,y,z=axis[k]
    for side in sides:
        part=stock(c,key+('_l' if side<0 else '_r'),bob,k)
        part.location=(x,y*side,z)
        wings.append(part)
    animate=[base,bob,*wings]
    for q in animate:q.rotation_mode='XYZ'
    for frame,r,a,w,glow in clips[k]:
        base.rotation_euler.z=radians((14 if k==1 else -12)+16*sin(tau*(frame-1)/300))
        bob.rotation_euler.x=radians(-r)
        faceangle=3+13*a if k==1 else 7*a
        for wing,s in zip(wings,sides):
            wing.rotation_euler=Euler((radians(-s*w),0,radians(s*faceangle)),'XYZ')
        for q in animate:q.keyframe_insert('rotation_euler',frame=frame)
def card(scene,label,loc,power,width,tint,target=(0,0,.15)):
    data=bpy.data.lights.new(label,'AREA')
    obj=link(scene.collection,bpy.data.objects.new(label,data))
    obj.location=loc
    obj.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
    data.energy=power;data.color=tint;data.shape='DISK';data.size=width
def buildscene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=301;s.render.fps=60
    for k in [1,2]:forge(s,k)
    s.world=bpy.data.worlds.new('Night glass')
    s.world.use_nodes=True
    s.world.node_tree.nodes['Background'].inputs[0].default_value=(.017,.030,.058,1)
    s.world.node_tree.nodes['Background'].inputs[1].default_value=.56
    light=[('Large soft key',(4.1,-4.1,7.7),1040,5.6,(1,.76,.58)),
        ('Cold rim',(-3.5,4.38,3.43),1130,4.9,(.58,.81,1)),
        ('Bounce',(7.6,3.55,-.33),610,5.4,(.8,.89,1)),
        ('Warm toe',(1.54,-5.49,-3.16),215,2.9,(1,.36,.2)),
        ('Edge',(-3.4,-6.,4.),735,2.6,(1.,.84,.71))]
    for args in light:card(s,*args)
    c=bpy.data.cameras.new('Doublet')
    s.camera=link(s.collection,bpy.data.objects.new(c.name,c))
    s.camera.location=(20.,.08,1.13)
    s.camera.rotation_euler=(Vector((0,0,.135))-s.camera.location).to_track_quat('-Z','Y').to_euler()
    c.type='ORTHO';c.ortho_scale=10.38;c.clip_start=.01
    s.render.engine='CYCLES'
    s.cycles.device='CPU'
    s.render.threads_mode='FIXED';s.render.threads=1
    s.cycles.samples=16;s.cycles.use_denoising=True;s.cycles.max_bounces=4
    s.render.resolution_x=1600;s.render.resolution_y=864;s.render.resolution_percentage=100
    s.render.film_transparent=False
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.render.image_settings.file_format='PNG'
    for t,name in ((1,'Cold'),(37,'Kick'),(85,'Arc discharge'),(109,'Furnace lit'),(190,'Afterglow')):
        s.timeline_markers.new(name,frame=t)
    s.frame_set(101)
    bpy.ops.wm.save_as_mainfile(filepath=str(master),compress=True)
def validate(s):
    checked=0;err=0
    for k in [1,2]:
        name=role[k]+' / '+('kiln' if k==1 else 'storm')
        root=bpy.data.objects[name]
        for f,r,a,w,v in clips[k][::3]:
            s.frame_set(f)
            bb=Matrix.Rotation(radians(-r),4,'X')
            err=max(err,max(abs(e) for row in root.matrix_local-bb for e in row))
            for side in [-1,1]:
                pivot=bpy.data.objects[name+('_l'if side==-1 else '_r')]
                twist=Matrix.Rotation(radians(side*((3+13*a)if k==1 else 7*a)),4,'Z')@Matrix.Rotation(radians(-side*w),4,'X')
                x,y,z=axis[k]
                want=bb@Matrix.Translation((x,side*y,z))@twist
                err=max(err,max(abs(e)for row in root.matrix_local@pivot.matrix_local-want for e in row))
                checked+=1
    for k in [1,2]:
        for piece in ['arm','hinge']+(['kiln','kiln_l','kiln_r'] if k==1 else ['storm','storm_l','storm_r']):
            owner=bpy.data.objects[role[k]+' / '+piece]
            pieces=[obj for obj in owner.children if obj.type=='MESH']
            assert len(pieces)==len(models[piece])
            assert sum(len(m.data.vertices)for m in pieces)==sum(len(v)for _,_,v,f in models[piece])
    assert err<.00002
    print('PASS',checked,'articulated pairs, worst matrix error',err,'objects',len(s.objects))
if __name__=='__main__':
    build()
    if '--check'in sys.argv:validate(bpy.context.scene)
    else:
        if '--existing' not in sys.argv:buildscene()
        s=bpy.context.scene
        if '--render'in sys.argv or '--draft'in sys.argv:
            draft='--draft'in sys.argv
            s.render.resolution_percentage=55 if draft else 100
            s.cycles.samples=5 if draft else 20
            s.render.filepath=str(qa/('WeatherDraft.png' if draft else 'WeatherTally.png'))
            bpy.ops.render.render(write_still=True)
