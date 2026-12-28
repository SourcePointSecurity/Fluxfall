"""Key the three Blender scenes from the shared native paths."""
from Sculpt import *
import Mist,csv,zlib,io
from math import atan2
home=Path(__file__).resolve().parent

def folder(sc,name):
    group=bpy.data.collections.new(name)
    sc.collection.children.link(group);return group

def empty(g,name,parent=None):
    b=bpy.data.objects.new(name,None);g.objects.link(b)
    b.empty_display_type='PLAIN_AXES';b.empty_display_size=4.3
    b.rotation_mode='XYZ';b.parent=parent
    return b

def tide(rig,art,c):
    # A waterline and a receiving surface for the studio lights. In the
    # field the city's actual district and terraces occupy this foreground.
    label=art.name+'   /   waterline reference'
    finish=bpy.data.materials.new(label)
    if not finish.node_tree:finish.use_nodes=True
    n=finish.node_tree.nodes;l=finish.node_tree.links
    p=n.get('Principled BSDF');p.inputs['IOR'].default_value=1.333
    p.inputs['Roughness'].default_value=.278 if c!=3 else .223
    p.inputs['Base Color'].default_value=srgb(('','262338','244466','162E45')[c])+(1.,)
    coordinates=n.new('ShaderNodeTexCoord');coordinates.location=(-1100,63)
    tide=n.new('ShaderNodeVectorMath');tide.operation='MULTIPLY';tide.location=(-849,57)
    tide.inputs[1].default_value=(.072,.337,.08)
    ripples=n.new('ShaderNodeTexNoise');ripples.location=(-651,61)
    ripples.inputs['Scale'].default_value=.73
    ripples.inputs['Detail'].default_value=3.14
    ripples.inputs['Roughness'].default_value=.537
    ripples.inputs['Distortion'].default_value=.075
    normal=n.new('ShaderNodeBump');normal.location=(-343,10)
    normal.inputs['Distance'].default_value=1.7
    normal.inputs['Strength'].default_value=.44
    l.new(coordinates.outputs['Object'],tide.inputs[0])
    l.new(tide.outputs[0],ripples.inputs['Vector'])
    l.new(ripples.outputs[0],normal.inputs['Height'])
    l.new(normal.outputs[0],p.inputs['Normal'])
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata([(x,y,-1.7) for x,y in [(-2600,-2600),(2600,-2600),(2600,2600),(-2600,2600)]],[],[(0,1,2,3)])
    mesh.materials.append(finish);mesh.update()
    b=bpy.data.objects.new(label,mesh);rig.objects.link(b)
    b.hide_select=True

def studio(sc,c,art,rig):
    tide(rig,art,c)
    world=bpy.data.worlds.new(art.title+'   /   sky')
    if not world.node_tree:world.use_nodes=True
    sc.world=world
    graph=world.node_tree;n=graph.nodes;l=graph.links
    coord=n.new('ShaderNodeTexCoord');coord.location=(-1033,45)
    split=n.new('ShaderNodeSeparateXYZ');split.location=(-821,61)
    remap=n.new('ShaderNodeMapRange');remap.location=(-611,61)
    remap.inputs[1].default_value=.87;remap.inputs[2].default_value=-.08
    ramp=n.new('ShaderNodeValToRGB');ramp.location=(-341,75)
    l.new(coord.outputs['Generated'],split.inputs[0]);l.new(split.outputs['Z'],remap.inputs[0])
    l.new(remap.outputs[0],ramp.inputs[0])
    tones={1:['302441','814254','DD8D6C','FDC881'],2:['101E45','1E3972','527099','EABDA2'],
           3:['101833','234060','456D85','EEAF85']}[c]
    stops=ramp.color_ramp
    stops.elements[0].color=srgb(tones[0])+(1.,)
    stops.elements[1].color=srgb(tones[3])+(1.,)
    for f,h in zip([.36,.72],tones[1:3]):stops.elements.new(f).color=srgb(h)+(1.,)
    bg=n.get('Background');l.new(ramp.outputs[0],bg.inputs[0]);bg.inputs[1].default_value=1.12
    sc.render.engine='CYCLES';sc.cycles.device='CPU'
    sc.cycles.max_bounces=5;sc.cycles.use_denoising=True
    sc.cycles.transparent_max_bounces=16
    sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
    sc.view_settings.exposure=.09
    def sun(label,vector,angle,power,color):
        data=bpy.data.lights.new(art.name+'   /   '+label,'SUN')
        data.energy=power;data.angle=radians(angle);data.color=color
        b=bpy.data.objects.new(data.name,data);rig.objects.link(b)
        b.location=V(vector)*370
        b.rotation_euler=(-V(vector)).to_track_quat('-Z','Y').to_euler()
    # A broad key, a cooler bounce and the softer opposite horizon.
    sun('Key',(-.78,.57,.51) if c!=2 else (.91,.54,.56),3.91,4.1 if c!=3 else 3.64,
        (1.,.58,.36) if c==1 else (1.,.84,.65))
    sun('Overcast',(.47,-.82,.6),24.,1.29,(.54,.71,.97))
    sun('Back edge',(-.46,-.8,.28),7.,1.74,(.49,.82,1.))
    sun('Bounce',(.61,.42,-.57),51.,.85 if c!=2 else .59,(.74,.79,1.))

def orient(o,r):
    o.location=tuple(float(r[k]) for k in 'xyz')
    e=(-radians(float(r['roll'])),-radians(float(r['pitch'])),radians(float(r['yaw'])))
    if o.rotation_euler:
        q=list(e)
        while q[2]-o.rotation_euler.z>pi:q[2]-=tau
        while o.rotation_euler.z-q[2]>pi:q[2]+=tau
        e=tuple(q)
    o.rotation_euler=e

def shots(c):
    return {
        1:{'Approach':(122,0,0,1.66,54),'Street':(151,0,0,1.66,94),'Crossing':(308,-74,58,6.12,58),
           'Aerial':(241,20,-37,314,55),'Banks':(584,-81,26,8.5,31)},
        2:{'Approach':(41,0,0,1.66,47),'Street':(151,0,0,1.66,94),'Crossing':(574,81,12,4.9,48),
           'Aerial':(321,24,-9,286,58),'Banks':(620,-61,-10,14.,36)},
        3:{'Approach':(12,0,0,1.66,41),'Street':(151,0,0,1.66,94),'Crossing':(241,80,4,3.82,39),
           'Aerial':(68,12,-8,200,45),'Banks':(1030,-14,8,14.,31)}
    }[c]
def camera(sc,g,c,art,base,key,s):
    f,x,y,z,angle=s
    sc.frame_set(f);bpy.context.view_layer.update()
    target=base.matrix_world@V({1:(0,0,129),2:(0,0,143),3:(0,0,3.)}[c])
    cam=bpy.data.cameras.new(art.name+'   /   '+key+f'   /   frame {f}')
    cam.type='PERSP';cam.sensor_fit='HORIZONTAL';cam.angle=radians(angle)
    cam.clip_end=2600.;cam.clip_start=.2
    o=bpy.data.objects.new(cam.name,cam);g.objects.link(o)
    o.location=V((x,y,z));direction=target-o.location
    if key=='Street':
        direction.z=direction.xy.length*.28
    o.rotation_euler=direction.to_track_quat('-Z','Y').to_euler()
    sc.timeline_markers.new(key,frame=f)
    return o

def finish(args,out,scenes,curtains):
    samples=list(csv.DictReader(io.StringIO(zlib.decompress((home/'Motion.z').read_bytes()).decode('ascii'))))
    monitors={}
    for c,(sc,objects,art) in scenes.items():
        bpy.context.window.scene=sc
        sc.frame_start=1;sc.frame_end=1297;sc.render.fps=12
        sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=1.
        g=folder(sc,'02   Air   /   '+art.name)
        air=Mist.make(art,curtains[c],g)
        rig=folder(sc,'03   Motion   /   '+art.name)
        world=empty(rig,art.name+'   /   arena');world.scale.y=-1.
        origin=empty(rig,art.name+'   /   anchor',world)
        air.parent=origin
        for o in objects:o.parent=origin;o.rotation_mode='XYZ'
        stage=folder(sc,'04   Studio   /   '+art.name)
        studio(sc,c,art,stage)
        sc.render.threads_mode='FIXED';sc.render.threads=args.threads
        sc.cycles.samples=args.samples
        sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA'
        sc.render.resolution_percentage=100
        sc.render.resolution_x=args.size;sc.render.resolution_y=round(args.size*9/16)
        views=shots(c)
        frames=set(range(1,1298)) if args.mode=='final' else {views[k][0] for k in args.shots+['Approach']}
        for r in samples:
            if int(r['c'])!=c:continue
            f=int(r['frame']);i=int(r['j'])
            if f not in frames:continue
            obj=objects[i] if i>=0 else origin
            orient(obj,r)
            for a in ('location','rotation_euler'):obj.keyframe_insert(a,frame=f)
            if i<0:
                obj.scale=(float(r['extent']),)*3
                air.color=(float(r['t'])/108.,0.,0.,float(r['energy']))
                air.keyframe_insert('color',frame=f)
            if i==0:
                obj.color=tuple(float(r[k])/3. for k in ('r','g','b'))+(1.,)
                obj.keyframe_insert('color',frame=f)
        monitors[c]={key:camera(sc,stage,c,art,origin,key,s) for key,s in views.items() if s[0] in frames}
        sc.frame_set(views['Approach'][0]);sc.camera=monitors[c]['Approach']
        sc.render.filepath='//'+art.name+'.png'
    if args.mode=='final':
        bpy.context.window.scene=scenes[max(scenes)][0]
        notes=bpy.data.texts.new('Atlas   /   Start here')
        notes.write("""ATLAS    |    Three atmospheric studies for Fluxfall

Choose Hearthrift, Frostharp or Rainwright from the scene selector.
The camera list and timeline markers pair each lens with an intended frame.
Street uses a 94 degree lens at 1.66 m. Approach opens each scene.

01 Assembly contains only the native solids, with pivot-local meshes.
02 Air holds the curved stream beds, ribbons and exhaust. Their UV maps
are Across (position) and Design (channel and phase). Object colour carries
the clock and event power. Solid mode keeps the air in wire display.
Render a frame to see the complete lighting and atmospheric effects.
03 Motion owns a 108 second reference take sampled at 12 frames per second.
The anchor converts the native meter scale. The arena mirrors Y for Blender.
04 Studio contains cameras, key lights and the reference water plane.
These do not export to the game.

Build.py and the adjacent art modules regenerate this studio and export
the native assemblies. See README.md for details and QA views.
""")
        bpy.context.preferences.filepaths.save_version=0
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type!='VIEW_3D':continue
                v=area.spaces.active;v.overlay.show_overlays=False
                v.shading.color_type='MATERIAL';v.shading.show_cavity=True
                v.clip_start=.2;v.clip_end=3000.
                v.region_3d.view_distance=310;v.region_3d.view_perspective='CAMERA'
                v.region_3d.view_camera_zoom=11.
        bpy.ops.wm.save_as_mainfile(filepath=str(out/'Atlas.blend'),compress=True)
    for c,(sc,objects,art) in scenes.items():
        bpy.context.window.scene=sc
        for shot in args.shots:
            sc.frame_set(shots(c)[shot][0]);sc.camera=monitors[c][shot]
            sc.render.filepath=str(out/(art.name+shot+'.png'))
            bpy.ops.render.render(write_still=True,scene=sc.name)
