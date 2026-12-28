"""Editable animated working fleet, four isolated scenes on native placement tracks.
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/ParallaxStudio.py -- --render
"""
import sys,math,bpy
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ParallaxPose import *
from mathutils import Vector

MASTER=HERE/'ParallaxStudio.blend'
def paint(c,m):
    mat=bpy.data.materials.new(CLIMATES[c]+' / '+m)
    mat.use_nodes=True
    shader=mat.node_tree.nodes.get('Principled BSDF')
    rgb=tuple((v/255)**2.2 for v in bytes.fromhex(palette(c)[m]))
    mat.diffuse_color=rgb+(1.,)
    shader.inputs['Base Color'].default_value=mat.diffuse_color
    shader.inputs['Roughness'].default_value=.35 if m in ('trim','glass','mid') else .55
    shader.inputs['Metallic'].default_value=.68 if m in ('trim','iron') else .17
    if m in ('lamp','glass','hot'):
        shader.inputs['Emission Color'].default_value=(LAMP[c] if m=='lamp' else rgb)+(1.,)
        shader.inputs['Emission Strength'].default_value=dict(lamp=4.3,glass=.4,hot=.65)[m]
    return mat
def locate(scene,name,ob,at,to):
    obj=bpy.data.objects.new(name,ob)
    scene.collection.objects.link(obj)
    obj.location=at;obj.rotation_euler=(Vector(to)-Vector(at)).to_track_quat('-Z','Y').to_euler()
    return obj
def scene_setup(c):
    name=CLIMATES[c]
    scene=bpy.context.scene if c==0 else bpy.data.scenes.new(name)
    scene.name=name
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU';scene.cycles.samples=8;scene.cycles.use_denoising=True
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.unit_settings.scale_length=.1
    scene.unit_settings.system='METRIC'
    scene.frame_start=1;scene.frame_end=481;scene.render.fps=12
    scene.render.resolution_x=1060;scene.render.resolution_y=540;scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGB'
    scene.world=bpy.data.worlds.new(name+' • daylight')
    scene.world.use_nodes=True
    bg=scene.world.node_tree.nodes['Background']
    bg.inputs['Color'].default_value=((.19,.36,.59),(.49,.21,.13),(.24,.39,.59),(.16,.095,.28))[c]+(1,)
    bg.inputs['Strength'].default_value=.65
    mats={m:paint(c,m)for m in SWATCH}
    for i in range(5):
        joint=key(c,i)
        folder=bpy.data.collections.new(joint)
        scene.collection.children.link(folder)
        root=bpy.data.objects.new(joint,None)
        root.empty_display_size=22.
        root['Scene part']=i
        root['Native units']='decimetres'
        folder.objects.link(root)
        for title,m,v,fs in models[joint]:
            mesh=bpy.data.meshes.new(name+' / '+title)
            mesh.from_pydata(v,[],fs)
            assert not mesh.validate()
            mesh.materials.append(mats[m])
            obj=bpy.data.objects.new(mesh.name,mesh)
            obj.parent=root
            folder.objects.link(obj)
        for t in range(481):
            j=data()[c,0,0,round(t/12.,6)][i]
            root.location=j[:3]
            root.rotation_euler=tuple(map(radians,(-j[4],-j[5],j[3])))
            for prop in ('location','rotation_euler'):root.keyframe_insert(data_path=prop,frame=t+1)
    scene.frame_set(1)
    j=data()[c,0,0,0][0]
    center,r=matrix(j)
    def point(v):return center+np.array(v)@r
    for title,v,hue,intensity,width in [
        ('Key',(400,-380,490),(1,.83,.63),7800000,375),
        ('Ice',(100,480,45),(.52,.77,1.),3200000,320),
        ('Rim',(-310,60,240),(1,.68,.44),5800000,260),
        ('Lift',(300,30,-275),(.43,.66,1.),920000,350)]:
        light=bpy.data.lights.new(title,'AREA')
        light.energy=intensity;light.color=hue;light.shape='DISK';light.size=width
        locate(scene,name+' / '+title,light,point(v),center)
    cam=bpy.data.cameras.new('Study / '+name)
    cam.lens=[42,37,36,44][c];cam.clip_end=4200.
    cam.display_size=30
    scene.camera=locate(scene,name+' / inspection',cam,point([(1020,-420,160),(900,-220,50),(804,262,-45),(1000,250,96)][c]),point([(0,-20,48),(0,23,24),(0,0,-10),(0,0,10)][c]))
    game=bpy.data.cameras.new('FOV 94 / '+name)
    game.lens=game.sensor_width*.5/math.tan(radians(47))
    game.clip_end=6000
    locate(scene,name+' / forward horizontal FOV',game,(0,0,16.6),(10,0,16.6))
    return scene
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(MASTER))
    for c,name in enumerate(CLIMATES):
        scene=bpy.data.scenes[name]
        if bpy.context.window:bpy.context.window.scene=scene
        members=[scene.objects[key(c,i)] for i in range(5)]
        for frame in range(1,482):
            scene.frame_set(frame)
            joints=data()[c,0,0,round((frame-1)/12.,6)]
            cam=scene.camera
            cs=cam.matrix_world.inverted()
            fx=cam.data.lens/cam.data.sensor_width
            fy=fx*scene.render.resolution_x/scene.render.resolution_y
            for i,ob in enumerate(members):
                a,r=matrix(joints[i])
                assert np.max(abs(a-np.array(ob.location)))<.00032,(c,i,frame,a,list(ob.location))
                assert np.max(abs(r.T-np.array(ob.rotation_euler.to_matrix())))<.00001,(c,i,frame)
                if frame%20==1 and i<4:
                    m=np.array(cs@ob.matrix_world)
                    flat=read(c,i)[0].reshape(-1,3)
                    pts=flat@m[:3,:3].T+m[:3,3]
                    half=np.max(np.abs(pts[:,:2]/pts[:,2:])*[fx,fy],axis=0)
                    assert half.max()<.495,(name,frame,i,half)
        scene.frame_set(1)
        print(name,'2405 rigid keys checked')
def main():
    if '--verify' in sys.argv:
        verify();return
    if '--rerender' in sys.argv:bpy.ops.wm.open_mainfile(filepath=str(MASTER))
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        build()
        for c in range(4):scene_setup(c)
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type=='VIEW_3D':
                    area.spaces.active.clip_end=6000
                    area.spaces.active.region_3d.view_perspective='CAMERA'
                    area.spaces.active.shading.color_type='MATERIAL'
        bpy.ops.wm.save_as_mainfile(filepath=str(MASTER),compress=True)
    if '--render' in sys.argv:
        for name in CLIMATES:
            scene=bpy.data.scenes[name]
            scene.render.filepath=str(HERE/('Parallax'+name+'.png'))
            bpy.ops.render.render(write_still=True,scene=name)
if __name__=='__main__':main()
