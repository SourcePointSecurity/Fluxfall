"""Animated production rig study. Run SignalMotionBake first to refresh the poses.
All transforms are sampled from game code. Distances are unscaled centimeters.
Run Blender with --background --factory-startup and --python-exit-code 4.
"""
from pathlib import Path
import sys,zlib
from math import radians
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import RivetGuard as guard
import RivetArms as arms
import PursuitForge as p
frames=195
def poses():
    db=here/'SignalMotion.z'
    if '--refresh-poses' in sys.argv:
        raw=(here.parent/'Saved/Release13/SignalMotion.csv').read_bytes().replace(b'\r\n',b'\n')
        db.write_bytes(zlib.compress(raw,9))
    baked={}
    for line in zlib.decompress(db.read_bytes()).splitlines():
        words=line.split()
        t,f,k=map(int,words[:3])
        baked[t,f,k]=tuple(map(float,words[3:]))
    assert len(baked)==len(arms.roles)*frames*13
    return baked
def studio():
    import bpy
    from mathutils import Vector
    guard.generate()
    arms.build()
    values=poses()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    scene.world=bpy.data.worlds.new('Checking bay')
    scene.world.color=(.022,.029,.072)
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=frames;scene.render.fps=60
    for title,frame in [('Advance',1),('Load',29),('Launch',38),('Apex',59),('Settle',80),
                         ('Telegraph',108),('Aim',145),('Release',147),('Step',169)]:
        scene.timeline_markers.new(title,frame=frame)
    image=bpy.data.images.load(str(here/'T_Galleria.tga'))
    image.colorspace_settings.name='Non-Color';image.alpha_mode='CHANNEL_PACKED'
    image.filepath='//T_Galleria.tga'
    mats={}
    def material(color,hot):
        if (color,hot) in mats:return mats[color,hot]
        def linear(x):
            s=x/255.
            return s/12.92 if s<=.04045 else ((s+.055)/1.055)**2.4
        col=tuple(map(linear,bytes.fromhex(color)))+(1.,)
        m=bpy.data.materials.new(('Charged ' if hot else 'Shell ')+color)
        mats[color,hot]=m;m.diffuse_color=col;m.use_nodes=True
        graph=m.node_tree;b=graph.nodes.get('Principled BSDF')
        b.inputs['Base Color'].default_value=col;b.inputs['Metallic'].default_value=.21
        b.inputs['Roughness'].default_value=.41
        if hot:
            b.inputs['Emission Color'].default_value=col;b.inputs['Emission Strength'].default_value=3.3
        else:
            t=graph.nodes.new('ShaderNodeTexImage');t.image=image;t.location=-716,184
            w=graph.nodes.new('ShaderNodeMath');w.operation='MULTIPLY_ADD';w.location=-425,232
            w.inputs[1].default_value=.74;w.inputs[2].default_value=.61
            graph.links.new(t.outputs['Alpha'],w.inputs[0])
            mix=graph.nodes.new('ShaderNodeVectorMath');mix.operation='SCALE';mix.location=-182,255
            mix.inputs[0].default_value=col[:3]
            graph.links.new(w.outputs[0],mix.inputs['Scale']);graph.links.new(mix.outputs[0],b.inputs['Base Color'])
            sep=graph.nodes.new('ShaderNodeSeparateColor');sep.location=-370,-60
            graph.links.new(t.outputs['Color'],sep.inputs[0]);graph.links.new(sep.outputs[2],b.inputs['Roughness'])
        return m
    def place(ob,t,k):
        for f in range(frames):
            x,y,z,pitch,yaw,roll,stretch=values[t,f,k]
            ob.location=x,y,z
            ob.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw))
            ob.scale=1,1,stretch
            for prop in ('location','rotation_euler','scale'):
                ob.keyframe_insert(data_path=prop,frame=f+1)
    def hand(t,k,i):
        if k==12:return arms.parts[arms.names[i]]
        if k==11 or k==10 and t in arms.pair:return arms.parts[arms.shape(t)]
        return None
    for i,t in enumerate(arms.roles):
        group=bpy.data.collections.new(f'{i+1:02d} / {arms.names[i]} / {arms.tools[i]}')
        scene.collection.children.link(group)
        mount=bpy.data.objects.new(group.name,None)
        group.objects.link(mount)
        mount.location=(0,266*(i%3-1)+(66 if i>8 else 0),326*(3-i//3)+85)
        mount.rotation_euler.z=radians(-52)
        mount['Role']=t;mount['Shooting']=t in arms.shoot;mount['Support']=t in arms.pair
        for k,j in enumerate((*p.PART,6)):
            weapon=hand(t,k,i)
            key,base,pal=guard.source[t,0,j]
            if weapon:
                model=weapon
                name=arms.tools[i] if k==12 else 'Piston'
            else:
                model=base+guard.kits.get((t,j),(None,[]))[1]
                name=key
            vertices=[];faces=[];ink=[]
            for _,m,points,polys in model:
                start=len(vertices);vertices.extend(points)
                if weapon:
                    dye=arms.colors[i] if m=='role' else arms.lamps[i] if m=='glow' else arms.palette[m]
                    mat=material(dye,m=='glow')
                else:mat=material(guard.tint(t,k,m,i%4,pal),m=='eye')
                for poly in polys:
                    for a in range(1,len(poly)-1):
                        faces.append((start+poly[0],start+poly[a],start+poly[a+1]))
                        ink.append(mat)
            mesh=bpy.data.meshes.new(name)
            mesh.from_pydata(vertices,[],faces);mesh.update()
            assert not mesh.validate(),name
            for material_ in dict.fromkeys(ink):mesh.materials.append(material_)
            uv=mesh.uv_layers.new(name='Wear').data
            mapMat={mat:id for id,mat in enumerate(mesh.materials)}
            for tri,mat in zip(mesh.polygons,ink):
                tri.material_index=mapMat[mat]
                n=tri.normal
                u=Vector((1,0,0) if abs(n.z)>.97 else (0,0,1)).cross(n).normalized()
                v=n.cross(u);s=1/32 if weapon else 2.65/150
                for loop in tri.loop_indices:
                    pt=mesh.vertices[mesh.loops[loop].vertex_index].co
                    uv[loop].uv=(pt.dot(u)*s,pt.dot(v)*s)
            ob=bpy.data.objects.new(f'{k:02d} {name}',mesh)
            ob.parent=mount;group.objects.link(ob);ob['Joint']=k
            place(ob,t,k)
        print('Ready',mount.name)
    center=Vector((0,0,632))
    bpy.ops.object.camera_add(location=(2160,0,729))
    cam=bpy.context.object;scene.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=1360;cam.data.clip_end=4420
    cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler()
    for src,col,power,span in [((1000,-810,1250),(.98,.98,1),22800000,1020),
                               ((-625,670,910),(.62,.89,1),13000000,760),
                               ((850,557,344),(1,.81,.64),16200000,1020)]:
        bpy.ops.object.light_add(type='AREA',location=src)
        ob=bpy.context.object;ob.data.color=col;ob.data.energy=power;ob.data.size=span
        ob.rotation_euler=(center-ob.location).to_track_quat('-Z','Y').to_euler()
    scene.render.engine='CYCLES';scene.cycles.samples=4;scene.cycles.use_denoising=True
    scene.render.resolution_x=1016;scene.render.resolution_y=1512;scene.render.resolution_percentage=100
    scene.frame_set(145)
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'SignalWorks.blend'),compress=True)
    if '--render' in sys.argv:
        for f,name in [(145,'Aim'),(59,'Apex')]:
            scene.frame_set(f)
            scene.render.filepath=str(here.parent/'Saved/Release13'/('SignalWorks'+name+'.png'))
            bpy.ops.render.render(write_still=True)
if __name__=='__main__':studio()
