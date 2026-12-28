"""Non-exported lighting and cameras for the four 60-frame sweep studies."""
from Whitecap import *
import bpy
from mathutils import Vector
def aim(ob,p,q):
    ob.location=p;ob.rotation_euler=(Vector(q)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def make():
    s=bpy.data.scenes.new('Whitecap | Cold front')
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=240;s.render.fps=24
    s.render.engine='CYCLES';s.cycles.samples=5;s.cycles.use_denoising=True;s.cycles.max_bounces=3
    s.render.resolution_x=720;s.render.resolution_y=480;s.render.resolution_percentage=100
    s.render.threads_mode='FIXED';s.render.threads=2
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGB'
    s.render.filepath='//WhitecapFront'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.world=bpy.data.worlds.new('Polar sky')
    if not s.world.node_tree:s.world.use_nodes=True
    tree=s.world.node_tree;t=tree.nodes
    a=t.new('ShaderNodeTexCoord');b=t.new('ShaderNodeSeparateXYZ');c=t.new('ShaderNodeMapRange');d=t.new('ShaderNodeValToRGB')
    b.location=(-970,0);a.location=(-1200,0);c.location=(-740,0);d.location=(-450,0)
    c.inputs[1].default_value=-.6;c.inputs[2].default_value=.08
    d.color_ramp.elements[0].color=(.012,.026,.072,1);d.color_ramp.elements[1].color=(.54,.83,1,1)
    tree.links.new(a.outputs['Normal'],b.inputs[0]);tree.links.new(b.outputs['Z'],c.inputs[0]);tree.links.new(c.outputs[0],d.inputs[0]);tree.links.new(d.outputs[0],t.get('Background').inputs[0])
    def new(name,data):
        o=bpy.data.objects.new(name,data);s.collection.objects.link(o);return o
    def cylinder(x,z,r,h,mat):
        m=bpy.data.meshes.new('Soundstage')
        vs=[(r*cos(tau*j/24),r*sin(tau*j/24),v) for v in (z-h,z) for j in range(24)]
        fs=[tuple(range(24,48))]+[(j,(j+1)%24,(j+1)%24+24,j+24) for j in range(24)]
        m.from_pydata(vs,[],fs);m.update();m.materials.append(mat)
        a=new('Plinth',m);a.location.y=x
    for i,name in enumerate(names):
        y=i*5900
        def mat(tag):return bpy.data.materials[titles[i]+' / '+tag.title()]
        cylinder(y,-.2,406,65,mat('deep'));cylinder(y,-35,413,8,mat('lit'));cylinder(y,-64,460,71,mat('paint'))
        cylinder(y,-134,2260,60,mat('glint'))
        for q in ('base','rotor'):
            ob=new(name+q,bpy.data.meshes[filename(i,q)]);ob.location=(0,y,0 if q=='base' else 470)
            if q=='rotor':
                for f in range(1,241):
                    u=min(1,max(0,(f-60*i-1)/59))
                    ob.rotation_euler.z=(-1.87,.2,-.41,.35)[i]+u*1.9+u*u*.97
                    ob.keyframe_insert(data_path='rotation_euler',index=2,frame=f)
        for side in sides:
            ob=new(name+' | gallery',bpy.data.meshes[filename(i,'facade')])
            ob.location=(-724,y+820*side,-133);ob.rotation_euler.z=-side*.43
            ob=new(name+' | marker',bpy.data.meshes[filename(i,'console')])
            ob.location=(282,y+387*side,-133)
        for p,rgb,energy,size in [((733,-616,954),(1,.73,.47),15700000,550),((-711,585,1022),(.26,.61,1),25700000,372),((260,736,219),(.41,.78,1),6510000,357)]:
            l=bpy.data.lights.new('Key','AREA');l.energy=energy;l.color=rgb;l.shape='DISK';l.size=size
            aim(new('Softbox',l),add(p,(0,y,0)),(0,y,374))
        cam=new(titles[i],bpy.data.cameras.new(titles[i]))
        cam.data.clip_end=17500;cam.data.lens=34
        for j in range(60):
            u=j/59;a=-.59+u*.89;dist=1950-u*172
            aim(cam,(cos(a)*dist,y+sin(a)*dist,73+113*u),(0,y,396+30*u))
            for prop in ('location','rotation_euler'):cam.keyframe_insert(data_path=prop,frame=1+60*i+j)
        s.timeline_markers.new(titles[i],frame=1+60*i).camera=cam
        if not i:s.camera=cam
    s.frame_set(1)
def render():
    s=bpy.data.scenes['Whitecap | Cold front']
    bpy.context.window.scene=s
    for i in range(4):
        s.frame_set(14+60*i)
        s.render.filepath=str(HERE/('Whitecap'+str(i)+'.png'))
        bpy.ops.render.render(write_still=True,scene=s.name)

