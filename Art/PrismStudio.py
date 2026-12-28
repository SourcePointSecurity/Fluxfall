"""Eight editable optics and side couplers. Blender 5.3.1."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
from Prismforge import *
import PrismContact
FILE=HERE/'Prismforge.blend'
VIEWS=[(-1,-.73,.337),(-1,-.744,.47),(-1,-.513,.433),(-1,-.635,.348),(-.74,-1,.475),(-.38,-1,.411),(-.155,-1,.294),(-.41,-1,.322)]
def paint(i,k):
    name=NAMES[i-1]+'.'+k
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    mat['export_rgb']=tuple(bytes.fromhex(colors(i)[k]))
    rgb=bytes.fromhex(colors(i,True)[k])
    tint=tuple(v/3294.6 if v<=10 else ((v/255+.055)/1.055)**2.4 for v in rgb)+(1,)
    mat.diffuse_color=tint
    mat.metallic=.76 if k in ('trim','steel') else .28 if k=='coat' else .46
    mat.roughness=.23 if k in ['trim','coat'] else .4
    shader=mat.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=tint
    shader.inputs['Metallic'].default_value=mat.metallic
    shader.inputs['Roughness'].default_value=mat.roughness
    if k=='light':
        shader.inputs['Emission Color'].default_value=tint
        shader.inputs['Emission Strength'].default_value=2.72
    if k=='coat':shader.inputs['Coat Weight'].default_value=.43
    return mat
def new(scene,n,data):
    o=bpy.data.objects.new(n,data)
    scene.collection.objects.link(o)
    return o
def model(scene,i):
    name=asset(i)
    mesh=bpy.data.meshes.new(name)
    allv=[];faces=[];ids=[];groups=defaultdict(list)
    tags=sorted({m for _,m,*_ in library[name]})
    for label,m,v,polys in library[name]:
        start=len(allv);allv.extend(v)
        groups[label].extend(range(start,len(allv)))
        for f in polys:
            faces.append(tuple(start+x for x in f))
            ids.append(tags.index(m))
    mesh.from_pydata(allv,[],faces)
    assert not mesh.validate(verbose=True)
    for k in tags:mesh.materials.append(paint(i,k))
    mesh.polygons.foreach_set('material_index',ids)
    mesh.update()
    o=new(scene,name,mesh)
    for k,ix in groups.items():o.vertex_groups.new(name=k).add(ix,1,'REPLACE')
    o['name']=NAMES[i-1]
    o['contact']=(0,0,-2.9) if i<=4 else (0,0,0)
    o['signal']=LAMPS[i-1]
    return o
def compose(scene,i):
    scene.name=f'{i:02d}  '+NAMES[i-1]
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.render.threads_mode='FIXED';scene.render.threads=2
    scene.render.engine='CYCLES'
    scene.cycles.samples=9;scene.cycles.use_denoising=True;scene.cycles.device='CPU'
    scene.render.film_transparent=True
    scene.render.resolution_x=512;scene.render.resolution_y=512;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Sky')
    scene.world.use_nodes=True;scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.62,.76,1,1)
    body=model(scene,i)
    aim=Vector(VIEWS[i-1]).normalized()
    cam=bpy.data.cameras.new('Display');cam.type='ORTHO'
    o=new(scene,'Display',cam)
    orient=(-aim).to_track_quat('-Z','Y')
    bounds=list(zip(*(orient.inverted()@v.co for v in body.data.vertices)))
    mid=orient@Vector([(min(q)+max(q))*.5 for q in bounds])
    cam.ortho_scale=max(max(q)-min(q) for q in bounds[:2])*1.114
    cam.clip_start=.1;cam.clip_end=367
    o.location=mid+aim*31;o.rotation_euler=orient.to_euler()
    scene.camera=o
    for name,p,power,w,c in [
        ('Key',(-7,-8,12),1990,11,(1,.886,.72)),
        ('Horizon',(4,8,5),2860,6,(.47,.724,1)),
        ('Rim',(7,-5,-6),1350,5,(1,.54,.22)),
        ('Fill',(-9,1,-5),857,8,(.43,.67,1))]:
        light=bpy.data.lights.new(name,'AREA')
        light.shape='DISK';light.energy=power;light.color=c;light.size=w
        lamp=new(scene,name,light)
        lamp.location=p
        lamp.rotation_euler=(mid-Vector(p)).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath='//../Content/Portraits/Prism'+str(i)+'.png'
def produce():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    for i in range(1,9):
        compose(bpy.context.scene if i==1 else bpy.data.scenes.new('Sight'),i)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
def check():
    bpy.ops.wm.open_mainfile(filepath=str(FILE))
    assert len(bpy.data.scenes)==8
    total=0
    for i in range(1,9):
        k=asset(i)
        mesh=bpy.data.objects[k].data
        rows=(OUT/(k+'.tri')).read_bytes().splitlines()
        j=0
        for face in mesh.polygons:
            ids=face.vertices
            for a in range(1,len(ids)-1):
                row=rows[j].split();j+=1
                assert tuple(map(int,row[:3]))==tuple(mesh.materials[face.material_index]['export_rgb'])
                for idx,start in zip((ids[0],ids[a],ids[a+1]),(3,9,6)):
                    assert math.dist(mesh.vertices[idx].co,tuple(map(float,row[start:start+3])))<.000012
        assert j==len(rows)
        total+=j
    print('Verified',total,'triangles')
if __name__=='__main__':
    PrismContact.check(True)
    if '--check' not in sys.argv:export();produce()
    check()
    if '--icons' in sys.argv:
        ICONS.mkdir(parents=True,exist_ok=True)
        for scene in bpy.data.scenes:
            bpy.context.window.scene=scene
            bpy.ops.render.render(scene=scene.name,write_still=True)

