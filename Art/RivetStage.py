"""CPU-only Blender authoring project and real-time attachment fit studies."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import RivetSurvey as test
from RivetSurvey import art,fit,HERE
import bpy
from mathutils import Vector
import AuroraStage as studio
g=art.g
FILE=HERE/'RivetFoundry.blend'
def scene(name,focus,size):
    s=bpy.data.scenes.new(name)
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=90;s.render.fps=60
    s.render.engine='CYCLES';s.render.threads_mode='FIXED';s.render.threads=1
    s.cycles.samples=7;s.cycles.use_denoising=True;s.cycles.device='CPU';s.cycles.max_bounces=3
    s.render.film_transparent=True
    s.render.resolution_x=720;s.render.resolution_y=438;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.view_settings.exposure=.46
    s.world=bpy.data.worlds.new(name+' sky');s.world.use_nodes=True
    s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.34,.46,.67,1)
    t=Vector(focus);bpy.context.window.scene=s
    for pos,power,swatch,label in [
        ((-2,-3,3),5,(1,.94,.84),'Key'),((2,1.3,1.9),3,(.54,.76,1),'Poised rim'),
        ((1,-1.9,-1.2),1.1,(1,.57,.27),'Copper bounce')]:
        studio.light(s,t+Vector(pos)*size,t,power*size*size,size*1.8,swatch,label)
    s.camera=studio.camera(s,name+' original',t+Vector((-1.31,-2.2,.76))*size,t,35)
    s.camera.data.type='ORTHO';s.camera.data.ortho_scale=size*1.47
    return s
def add(s,n):return studio.model(s,s.collection,n,None)
def produce():
    art.create()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    blank=bpy.context.scene
    for i in range(5,13):
        gun=fit.NAMES[i]
        s=scene(str(i)+' '+gun,art.BEDS[i],11 if i!=10 else 13)
        frame=gun+'_frame'
        ref=bpy.data.meshes.new(frame)
        raw=list(g.deserialize(fit.locate(frame).read_bytes().splitlines()))
        rgb=sorted({row[0]for row in raw})
        ref.from_pydata([v for row in raw for v in row[1:]],[],[(3*j,3*j+1,3*j+2)for j in range(len(raw))])
        for c in rgb:ref.materials.append(studio.mat('Stock',c))
        ref.polygons.foreach_set('material_index',[rgb.index(row[0]) for row in raw])
        ref.update()
        studio.create(s,frame,ref)
        add(s,'rivet_%d_rail'%i)
        drive=add(s,'rivet_%d_drive'%i)
        for j,f,data in test.records():
            if j==i:studio.anim(drive,tuple(data[:3]),(data[3],0,0),frame=f+1)
        for f,title in [(1,'Home'),(9,'Release'),(43,'Second'),(56,'Reload'),(81,'Rack'),(90,'Seat')]:
            s.timeline_markers.new(title,frame=f)
        s.frame_set(1)
    s=scene('Cases',(0,0,0),12.6)
    for n,p,r in [('short',(-3.56,0,1.98),(5,-14,0)),('rifle',(.23,0,2.1),(19,-12,0)),
                  ('link',(4.61,0,2.19),(25,11,0)),('hull',(-2.18,0,-1.54),(18,-12,0)),
                  ('valve',(3.01,0,-2.22),(0,-22,0)),('vapor',(2.7,1,-2.01),(0,-22,-14))]:
        m=add(s,'rivet_'+n)
        studio.anim(m,p,r,.52 if n=='vapor' else 1)
    mat=studio.materials[g.PALETTE['rivet']]
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Emission Color'].default_value=(.15,.72,1,1)
    bs.inputs['Emission Strength'].default_value=2.14
    bpy.data.scenes.remove(blank)
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(FILE))
    peak=0
    for i,f,data in test.records():
        s=bpy.data.scenes[str(i)+' '+fit.NAMES[i]]
        if bpy.context.window.scene!=s:bpy.context.window.scene=s
        s.frame_set(f+1)
        ob=s.objects['rivet_%d_drive'%i]
        for p in [(0,0,0),(3,1,1)]:
            q=g.add(data[:3],g.spin(p,(data[3],0,0)))
            peak=max(peak,(ob.matrix_world@Vector(p)-Vector(q)).length)
    print('Rivet animation readback',peak,flush=True);assert peak<.0001
    for s in bpy.data.scenes:
        bpy.context.window.scene=s;s.frame_set(17)
        for ob in s.objects:
            if ob.type=='MESH' and 'part'in ob:
                ob.data.calc_loop_triangles()
                assert len(ob.data.loop_triangles)==len(g.data(ob['part'],art.OUT))
        if '--render'in sys.argv or ('--cases' in sys.argv and s.name=='Cases'):
            s.render.filepath=str(HERE/('Rivet'+s.name.split()[-1].title()+'.png'))
            bpy.ops.render.render(write_still=True,scene=s.name)
if __name__=='__main__':
    if '--existing' not in sys.argv:produce()
    verify()
