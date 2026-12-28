"""An iris of folded metal fronds for the Brambleheart arena. Centimetres."""
from pathlib import Path
import sys,math
from math import sin,cos,pi,tau
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
shared=here if (here/'Prismforge.py').exists() else here.parents[2]/'Prismforge'/'Runtime'/'Art'
sys.path.insert(0,str(shared))
from Prismforge import start,shape,beam,library,triangles
paint={'rhizome':(42,60,59),'leaf':(63,136,113),'stem':(191,115,67),'core':(255,222,154)}
def ring(z,r,n=8,phase=0):
    return [(r*cos(phase+tau*i/n),r*sin(phase+tau*i/n),z) for i in range(n)]
def polar(d,y,z,t):return (cos(t)*d-sin(t)*y,sin(t)*d+cos(t)*y,z)
def blade(t,row,i):
    def section(x,q,z,w,h):
        return [polar(x,q-y,z+u,t) for y,u in [(w,0),(0,h),(-w,0),(0,-h)]]
    if row==0:
        seq=[(4,0,3.2,2.42,2.2),(17,-2,12.1,6.8,4.1),(30,3,8.7,3.2,2.01),(36,6,16.2,.71,.55)]
    else:
        seq=[(4,0,4,2,1.9),(13,3,14,5.4,4.4),(17,6,29,4,2.73),(25,4,33,1.02,.78)]
    shape('Enamel blade '+str(row*6+i),'leaf' if row or i%2 else 'rhizome',[section(*v) for v in seq])
    ridge=[polar(x,q,z+.71*h,t) for x,q,z,w,h in seq]
    for j in range(3):
        beam('Brass rib','stem',ridge[j],ridge[j+1],1.37-j*.38,1.02-j*.36,4 if j==2 else 5)
    if row==0:
        beam('Cut cap','core',polar(30,3,10,t),polar(35,5.5,15.51,t),1.035,.47,5)
def design():
    start('rootwake_font')
    shape('Spring plate','rhizome',[ring(0,16),ring(2,18),ring(5,13),ring(8,8)])
    shape('Pressure vessel','stem',[ring(4,10),ring(11,11),ring(16,6),ring(24,6),ring(25,9),ring(29,9)])
    shape('Glass lens','core',[ring(12,9,6),ring(19,7.3,6),ring(22,7.3,6),ring(27,5.5,6)])
    shape('Pollen crown','core',[ring(28,5.4,6),ring(31,7.6,6),ring(40,4.8,6),ring(43,.92,6)])
    for i in range(6):
        blade(pi*i/3,0,i)
        blade(pi*(i+.5)/3,1,i)
    return library['rootwake_font']
def generate():
    parts=design()
    out=here.parent/'Content'/'Models'/'rootwake_font.tri'
    rows=list(triangles(parts))
    lines=[' '.join(list(map(str,paint[m]))+['%.5f'%v for v in a+c+b]) for m,a,b,c in rows]
    assert len(set(lines))==len(lines) and len(lines)<=1240,len(lines)
    assert max(math.hypot(p[0],p[1]) for m,a,b,c in rows for p in [a,b,c])<=39.
    assert min(p[2] for m,a,b,c in rows for p in [a,b,c])>=0.
    out.write_text('\n'.join(lines)+'\n')
    print('Root fountain',len(parts),'solids',len(lines),'triangles')
    if 'bpy' in sys.modules:studio(parts)
def studio(parts):
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.engine='CYCLES';s.cycles.samples=12;s.render.resolution_x=1320;s.render.resolution_y=856
    s.world=bpy.data.worlds.new('Inside the bud');s.world.color=(.012,.018,.029)
    def metal(k,rgb):
        m=bpy.data.materials.new(k);m.use_nodes=True
        b=m.node_tree.nodes.get('Principled BSDF').inputs
        col=tuple((x/255.)**2.2 for x in rgb)+(1,)
        b['Base Color'].default_value=col;b['Roughness'].default_value=.31;b['Metallic'].default_value=.62
        if k=='core':
            b['Emission Color'].default_value=(.05,.91,1,1);b['Emission Strength'].default_value=4.
        m.diffuse_color=col
        return m
    mats={k:metal(k,c) for k,c in paint.items()}
    obj=bpy.data.objects.new('Raincatcher',None);s.collection.objects.link(obj)
    for label,k,vs,faces in parts:
        m=bpy.data.meshes.new(label);m.from_pydata(vs,[],faces);m.update()
        assert not m.validate(),label
        m.materials.append(mats[k]);g=bpy.data.objects.new(label,m);s.collection.objects.link(g);g.parent=obj
    for f,h,q,z in [(1,.04,.08,0),(22,.66,.8,.21),(35,1,1,.29),(59,.99,1,.31),(66,1.24,1.11,.42),(82,1.10,1,.46),(96,1,1,.48),(134,.03,.06,.61)]:
        obj.scale=(q,q,h);obj.rotation_euler.z=z
        obj.keyframe_insert(data_path='rotation_euler',frame=f);obj.keyframe_insert(data_path='scale',frame=f)
    for i,pt in enumerate([(-62,-43,72),(57,-32,51),(21,42,78)]):
        lamp=bpy.data.lights.new('Area',type='AREA')
        lamp.energy=[172000,105000,234000][i];lamp.size=46;lamp.color=[(.52,.76,1),(1,.67,.38),(.4,.85,.97)][i]
        l=bpy.data.objects.new('Skylight',lamp);s.collection.objects.link(l);l.location=pt
        l.rotation_euler=(Vector((0,0,12))-l.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.mesh.primitive_plane_add(size=1000,location=(0,0,-.07))
    bpy.context.active_object.data.materials.append(metal('Loam',(24,32,43)))
    s.frame_end=134;s.frame_set(42);s.render.fps=60
    bpy.ops.object.camera_add(location=(93,-123,103))
    c=bpy.context.active_object
    c.rotation_euler=(Vector((0,0,17))-c.location).to_track_quat('-Z','Y').to_euler()
    c.data.lens=64;c.data.clip_end=1310;s.camera=c
    bpy.context.preferences.filepaths.save_version=0
    s.render.filepath='//Raincatcher.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'Raincatcher.blend'),compress=True)
    bpy.ops.render.render(write_still=True)
if __name__=='__main__':generate()

