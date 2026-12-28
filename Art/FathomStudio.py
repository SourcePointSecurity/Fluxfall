"""Run Blender -b --factory-startup -t 1 -P FathomStudio.py, reopen saved file with -- --check."""
import sys,bpy
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FathomPose import *
scene=bpy.context.scene
def make(name,prims,school,col):
    v=[];fs=[];labels={};ids=[];slots=[]
    for label,m,vs,faces in prims:
        start=len(v);v+=vs
        labels.setdefault(label,[]).extend(range(start,len(v)))
        if m not in slots:slots.append(m)
        for face in faces:
            fs.append([start+i for i in face]);ids.append(slots.index(m))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(v,[],fs)
    assert not mesh.validate()
    ob=bpy.data.objects.new(name,mesh)
    col.objects.link(ob)
    for m in slots:
        c=palette['glow' if m=='source' else m]
        tag=NAMES[school]+' '+m
        mat=bpy.data.materials.get(tag)
        if mat is None:
            mat=bpy.data.materials.new(tag)
            mat['srgb']=palette[m]
            mat.diffuse_color=tuple((u/255)**2.2 for u in bytes.fromhex(c))+(1,)
            mat.metallic=.7 if m in ('trim','edge') else .23
            mat.roughness=.31
        mesh.materials.append(mat)
    for poly,i in zip(mesh.polygons,ids):poly.material_index=i
    for tag,vs in labels.items():ob.vertex_groups.new(name=tag).add(vs,1.,'REPLACE')
    return ob
def offset(s,k):return (0,(1.5-s)*315,0 if k<2 else -260)
build()
if '--check' in sys.argv:
    for frame in (1,5,13,17,23,37,49,75,121,241):
        scene.frame_set(frame)
        for s in range(4):
            for k in range(4):
                name=key(s,k);ob=bpy.data.objects[name]
                assert sum(len(f.vertices)-2 for f in ob.data.polygons)==sum(1 for _ in tris(models[name]))
                state=samples()[s,k,1,min(frame-1,48) if k<2 else (frame-1)//2,94 if k<2 else 0]
                for v in list(ob.data.vertices)[::19]:
                    dist=math.dist(ob.matrix_world@v.co,add(move(tuple(v.co),state),offset(s,k)))
                    assert dist<.001,(frame,name,dist)
    print('Fathom 160 keyed pose checks passed')
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.fps=120;scene.frame_end=241
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    for s in range(4):
        tint(s)
        col=bpy.data.collections.new(TITLES[s]);scene.collection.children.link(col)
        make(NAMES[s]+' - size reference',glove(s),s,col).location=offset(s,0)
        for k in range(4):
            name=key(s,k);ob=make(name,models[name],s,col)
            for n in range(49 if k<2 else 121):
                _,p,r,h,_=samples()[s,k,1,n,94 if k<2 else 0]
                ob.location=add(p,offset(s,k));ob.scale=h
                ob.rotation_euler=tuple(map(radians,(-r[2],-r[0],r[1])))
                for channel in ('location','rotation_euler','scale'):
                    ob.keyframe_insert(data_path=channel,frame=1+n*(1 if k<2 else 2))
    scene.frame_set(17)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Fathom.blend'),compress=True)

