"""Rebuild the four weapons from shipped triangles, check pivots and sightlines."""
import sys
from pathlib import Path
from collections import Counter
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import bpy
from mathutils import Matrix,Vector
from mathutils.bvhtree import BVHTree
from math import radians,pi
names=('bullpup','breach','ion','harpoon')
travel=(4,6,5,8)
catalog=here.parent/'Content'/'Models'

def triangles(name):
    for line in (catalog/(name+'.tri')).read_text(encoding='ascii').splitlines():
        tokens=line.split()
        yield tuple(map(int,tokens[:3])),tuple(tuple(map(float,tokens[j:j+3])) for j in (9,6,3))

def check_sources():
    bpy.ops.wm.open_mainfile(filepath=str(here/'Breakline.blend'))
    scene=bpy.context.scene
    for name,stroke in zip(names,travel):
        root=bpy.data.objects[name]
        action=bpy.data.objects[name+'_action']
        mag=bpy.data.objects[name+'_mag']
        hands=bpy.data.objects[name+'_hands']
        assert root['stroke_cm']==stroke
        for f in range(1,50):
            scene.frame_set(f)
            assert -stroke<=action.location.x<=0
            assert -23<=mag.location.z<=0
            assert hands.location.length<.001
            if f==6:assert -action.location.x==stroke
            if f==30:assert mag.location.z==-23
            if f in (1,49):assert mag.location.length==action.location.length==0
        body=[o for o in root.children if o.type=='MESH']
        groups={'':body+list(hands.children),'_mag':mag.children,'_action':action.children}
        for suffix,group in groups.items():
            source=Counter()
            for ob in group:
                ob.data.calc_loop_triangles()
                for tri in ob.data.loop_triangles:
                    for i in tri.vertices:
                        v=ob.matrix_local@ob.data.vertices[i].co
                        source[(tuple(ob.data.materials[0]['rgb']),tuple(round(e,3) for e in v))]+=1
            assets=Counter((rgb,p) for rgb,face in triangles(name+suffix) for p in face)
            assert source==assets,(name,suffix,'Pivot or surface changed')
    print('Source components, pivots and 49 sampled frames per rig match.')

check_sources()
from expansion import frame,paint,scene
shades={}
mesh_cache={}
def read(name):
    if name in mesh_cache:return mesh_cache[name]
    vs=[];fs=[];ids=[];palette={}
    for rgb,face in triangles(name):
        if rgb not in shades:shades[rgb]=paint(bytes(rgb).hex(),bytes(rgb).hex())
        ids.append(palette.setdefault(rgb,len(palette)))
        k=len(vs);vs.extend(face);fs.append((k,k+1,k+2))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(vs,[],fs)
    for rgb in palette:mesh.materials.append(shades[rgb])
    mesh.polygons.foreach_set('material_index',ids)
    assert not mesh.validate(),name
    mesh_cache[name]=mesh
    return mesh

def aim(name,stroke=0):
    mesh=read(name)
    verts=[v.co.copy() for v in mesh.vertices]
    faces=[tuple(f.vertices) for f in mesh.polygons]
    tree=BVHTree.FromPolygons(verts,faces,all_triangles=True)
    for start in ((0,.0),(-.13,0),(.13,0),(0,.13),(0,-.13)):
        y,z=start
        assert tree.ray_cast(Vector((-38+stroke,y,11+z)),Vector((1,0,0)))[0] is None,(name,start,'blocked reticle')
for i,name in enumerate(names):
    for suffix in ('','_mag','_action','_preview'):aim(name+suffix)
    aim(name+'_action',travel[i])
for badge in ('vega','moss','lux','flint','nyx','sol','rook','iris'):aim(badge)
print('Clear center and guard-band rays for four weapons and eight badges.')
# Reconstruct at the game's rest location and sight height. Mirror local Y
# because Blender looks down +X with -Y to screen right.
instances={}
previous=('vortex','breaker','needle','cyclone')
for i,name in enumerate(names+previous):
    objects=[]
    for part in [name,name+'_action',name+'_mag',('rook','iris','lux','vega')[i%4]]:
        ob=bpy.data.objects.new(part,read(part))
        scene.collection.objects.link(ob)
        ob.scale.y=-1
        ob.location=(38,-16,-16)
        ob.rotation_euler.z=radians(4)
        ob.hide_render=i!=0
        ob.hide_set(i!=0)
        objects.append(ob)
    instances[name]=objects

def camera():
    cam=bpy.data.objects.new('Breakline profile',bpy.data.cameras.new('Inspection'))
    scene.collection.objects.link(cam)
    scene.camera=cam
    cam.location=(0,0,0)
    cam.data.clip_start=1;cam.data.clip_end=300
    cam.data.type='PERSP';cam.data.lens=27
    scene.render.engine='BLENDER_WORKBENCH'
    shade=scene.display.shading
    shade.light='STUDIO';shade.color_type='MATERIAL'
    shade.show_cavity=True;shade.cavity_type='BOTH'
    shade.show_specular_highlight=True;shade.background_type='WORLD'
    scene.world=bpy.data.worlds.new('Steel')
    scene.world.color=(.043,.056,.082)
    scene.view_settings.view_transform='Standard'
    scene.view_settings.exposure=.93
    scene.render.resolution_x=1040;scene.render.resolution_y=660
    scene.render.resolution_percentage=100
    bpy.context.preferences.filepaths.save_version=0
    return cam

cam=camera()
for i,(name,items) in enumerate(instances.items()):
    for ob in items:ob.hide_render=False;ob.hide_set(False)
    for ads in (False,True):
        for ob in items:
            ob.location=(38,0,-11) if ads else (38,-16,-16)
            ob.rotation_euler.z=0 if ads else radians(4)
        if name=='needle':
            for ob in items:ob.location.z=-18 if ads else -20
        cam.rotation_euler=Vector((1,0,-.116) if ads else (1,-.24,-.225)).to_track_quat('-Z','Y').to_euler()
        cam.data.lens=39 if ads else 24
        scene.render.filepath=str(here/('Breakline-'+name+('-aim' if ads else '-view')+'.png'))
        if i==0 and not ads:
            for area in bpy.context.screen.areas:
                if area.type=='VIEW_3D':
                    area.spaces.active.region_3d.view_perspective='CAMERA'
                    area.spaces.active.overlay.show_overlays=False
                    area.spaces.active.shading.color_type='MATERIAL'
            bpy.ops.wm.save_as_mainfile(filepath=str(here/'BreaklineReview.blend'))
        bpy.ops.render.render(write_still=True)
    for ob in items:ob.hide_render=True;ob.hide_set(True)

# Arrange the camera renders at half resolution in two columns. First four
# on the right, prior four on the left, one corresponding pair per row.
import numpy as np
for mode in ('aim','view'):
    w,h=520,330
    sheet=np.zeros((h*4+12,w*2+4,4),dtype=np.float32)
    sheet[:,:,3]=1
    for i,key in enumerate(previous+names):
        im=bpy.data.images.load(str(here/('Breakline-'+key+'-'+mode+'.png')),check_existing=False)
        im.scale(w,h)
        data=np.empty(w*h*4,dtype=np.float32)
        im.pixels.foreach_get(data)
        x=(w+4)*(i//4)
        y=(h+4)*(3-i%4)
        sheet[y:y+h,x:x+w]=data.reshape((h,w,4))
        bpy.data.images.remove(im)
    combined=bpy.data.images.new('Comparison',width=sheet.shape[1],height=sheet.shape[0],alpha=False,float_buffer=True)
    combined.pixels.foreach_set(sheet.ravel())
    combined.file_format='PNG'
    combined.filepath_raw=str(here/('Breakline-'+mode+'-comparison.png'))
    combined.save()
