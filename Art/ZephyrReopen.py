"""Reopen Art/Zephyr.blend in background mode to compare its meshes and rotor keys with the runtime exports."""
from pathlib import Path
from math import pi, isfinite
import bpy

scene=bpy.context.scene
families=('nacre','silk','vane')
targets=[obj for obj in scene.objects if obj.type=='MESH']
folder=Path(__file__).resolve().parents[1]/'Content'/'Models'
expected={file.stem for family in families for file in folder.glob(f'cis_{family}_*.tri')}
assert len(expected)==48 and {obj.name for obj in targets}==expected
assert scene.frame_start==1 and scene.frame_end==240 and scene.render.fps==30
assert abs(scene.unit_settings.scale_length-.01)<.00001
samples=0
for obj in targets:
    mesh=obj.data
    rows=(folder/(obj.name+'.tri')).read_text('ascii').splitlines()
    assert 0<len(rows)==len(mesh.polygons)<=9300
    palette=[]
    for mat in mesh.materials:
        rgb=tuple(round(255*max(0,c)**(1/2.2)) for c in mat.diffuse_color[:3])
        palette.append(rgb)
    for face,row in zip(mesh.polygons,rows):
        fields=row.split()
        assert tuple(map(int,fields[:3]))==palette[face.material_index],(obj.name,face.index)
        coords=[x for index in reversed(face.vertices) for x in mesh.vertices[index].co]
        assert len(coords)==9 and len(fields)==12
        assert all(isfinite(a) and abs(a-float(b))<.00056 for a,b in zip(coords,fields[3:])),(obj.name,face.index)
        samples+=1
for k,family in enumerate(families):
    rotor=scene.objects['cis_'+family+'_rotor']
    axis=0 if k==2 else 2
    heading=-1
    for frame in range(1,242):
        scene.frame_set(frame)
        angle=rotor.rotation_euler[axis]
        assert heading<angle and angle-heading<1.01,(family,frame,angle)
        if not (frame-1)%60:
            assert abs(angle-2*pi*(frame-1)/240)<.0001
        heading=angle
print('PASS reopened',len(targets),'meshes,',samples,'material and face matches, 3 complete animated rotor cycles')
