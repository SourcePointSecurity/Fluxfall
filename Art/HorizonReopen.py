"""Run with Blender 5.3 background on Horizon.blend to check the round trip."""
import sys
from pathlib import Path
import bpy
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Horizon import *
build()
count=0
worst=0
for i,k in enumerate(themes):
    h=715+73*((0,1,0,2)[i])
    for p in pieces:
        name=index(i,p)
        mesh=bpy.data.objects[name].data
        assert len(mesh.vertices)==sum(len(part[2])for part in models[name])
        lines=(OUT/(name+'.tri')).read_text().splitlines()
        for side in (-1,1):
            o=bpy.data.objects[name+(' A' if side<0 else ' B')]
            m=o.data
            assert len(m.polygons)==len(lines)
            for j,line in enumerate(lines):
                row=line.split()
                for a in range(3):
                    x,y,z=map(float,row[3+3*a:6+3*a])
                    pt=(x,side*y,z+(h-715)*min(1,max(0,(z-154.)/430.)) if p=='gate' else z)
                    worst=max(worst,max(abs(m.vertices[j*3+a].co[b]-pt[b]) for b in range(3)))
                face=(3*j,3*j+2,3*j+1)
                poly=m.polygons[j]
                assert tuple(poly.vertices)==(face if side>0 else face[::-1])
                mat=m.materials[poly.material_index].name
                assert mat.startswith(k+' ')
                assert color(i,mat[len(k)+1:])==bytes(map(int,row[:3])).hex()
                count+=1
assert worst<1e-4
print('PASS reopened %d faces incl mirrors, maximum vertex error %.8f cm'%(count,worst),flush=True)
if '--fit' in sys.argv:
    S=bpy.context.scene
    S.camera.location=(-150,80,165)
    S.camera.rotation_euler=(Vector((-650,673,110))-S.camera.location).to_track_quat('-Z','Y').to_euler()
    S.camera.data.angle=radians(51)
    S.cycles.device='CPU'
    S.cycles.samples=6
    S.render.filepath='//HorizonFit.png'
    bpy.ops.render.render(write_still=True)

