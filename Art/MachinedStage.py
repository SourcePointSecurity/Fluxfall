"""Blender CPU project and animation replay."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MachinedQA import m,fit,g,HERE,mag
from RivetStage import scene,studio,add
from mathutils import Vector
import bpy
studio.COAT+=('clay','iris','cobalt','scarlet','honey')
studio.LAMP+=('red','torch','ice','petal')
FILE=HERE/'MachinedFrames.blend'
def reference(s,n):
    rows=list(m.read(n));colors=sorted({row[0]for row in rows})
    mesh=bpy.data.meshes.new(n)
    mesh.from_pydata([v for row in rows for v in row[1:]],[],[(3*j,3*j+1,3*j+2)for j in range(len(rows))])
    for c in colors:mesh.materials.append(studio.mat('Stock',c))
    mesh.polygons.foreach_set('material_index',[colors.index(row[0])for row in rows])
    mesh.update()
    return studio.create(s,n,mesh)
def produce():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    blank=bpy.context.scene;m.build()
    for i in m.DATA:
        gun=fit.NAMES[i]
        x,size={5:(33,77),6:(21,63),7:(14,37),8:(17,58),9:(33,77),12:(21,63)}[i]
        s=scene(str(i)+' '+gun,(x,0,-1.75 if i==7 else 0),size)
        s.camera.data.ortho_scale=size*1.45
        for n,p,r in m.placement(i):
            o=add(s,n) if n in g.library else reference(s,n)
            studio.anim(o,p,r)
            if n.endswith(('_dial','_drive')):
                for j,f,pos,ang in (m.trace() if n.endswith('_dial')else m.active()):
                    if j==i:studio.anim(o,pos,ang,frame=f+1)
            elif n.endswith('_mag'):
                for f in range(54,90):studio.anim(o,*mag((f-54)/34,i),frame=f+1)
        for f,title in [(1,'Home'),(10,'Release'),(40,'Second'),(56,'Reload'),(81,'Rack'),(90,'Seat')]:
            s.timeline_markers.new(title,frame=f)
        s.frame_set(1)
    bpy.data.scenes.remove(blank)
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(FILE))
    peak=0
    for i,f,p,r in m.trace():
        n=fit.NAMES[i];s=bpy.data.scenes[str(i)+' '+n]
        if bpy.context.window.scene!=s:bpy.context.window.scene=s
        s.frame_set(f+1)
        ob=s.objects[n+'_machined_dial']
        for a in [(0,0,0),(3,1,1)]:
            peak=max(peak,(ob.matrix_world@Vector(a)-Vector(g.add(p,g.spin(a,r)))).length)
    print('Machined animation readback',peak,flush=True);assert peak<.0001
    for s in bpy.data.scenes:
        bpy.context.window.scene=s;s.frame_set(16)
        for ob in s.objects:
            if ob.type=='MESH' and '_machined_'in ob.name:
                ob.data.calc_loop_triangles()
                assert len(ob.data.loop_triangles)==len(g.data(ob.name,m.OUT))
        if '--render'in sys.argv:
            s.render.filepath=str(HERE/('Machined'+s.name.split()[-1].title()+'.png'))
            bpy.ops.render.render(write_still=True,scene=s.name)
            if '--before' in sys.argv:
                for o in s.objects:
                    if '_machined_'in o.name:o.hide_render=True
                s.render.filepath=str(HERE/('Old'+s.name.split()[-1].title()+'.png'))
                bpy.ops.render.render(write_still=True,scene=s.name)
if __name__=='__main__':
    if '--existing' not in sys.argv:produce()
    verify()
