"""Optional Blender-only source and deployment consistency check."""
from pathlib import Path
from collections import Counter
import bpy,sys,math
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from StormGuardQA import pose,OUT
bpy.ops.wm.open_mainfile(filepath=str(here/'StormGuard.blend'))
scene=bpy.context.scene
for name in ('nimbus','carapace'):
    pivots=sorted(bpy.data.objects[name].children,key=lambda p:p['slot'])
    assert len(pivots)==6
    order=[pivots[k] for k in (4,5,0,1,2,3)]
    for pivot in order:
        rows=(OUT/pivot['file']).read_text().splitlines()
        def quant(v):return tuple(round(x,2) for x in v)
        expected=Counter()
        for line in rows:
            f=line.split()
            expected[(tuple(map(int,f[:3])),tuple(map(float,f[3:])))]+=1
        n=0
        for ob in pivot.children:
            mesh=ob.data
            rgb=tuple(mesh.materials[0]['rgb'])
            for poly in mesh.polygons:
                i,j,k=poly.vertices
                coords=tuple(q for index in (i,k,j) for q in mesh.vertices[index].co)
                target=tuple(round(q,3) for q in coords)
                if not expected[rgb,target]:
                    target=next(key[1] for key,count in expected.items() if count and key[0]==rgb and max(abs(a-b) for a,b in zip(key[1],coords))<.00055)
                expected[rgb,target]-=1
                n+=1
        assert not any(expected.values()),pivot.name
    for frame in range(1,98):
        scene.frame_set(frame)
        t=(frame-1)/96
        s=min(1,max(0,(.35-abs(t-.5))/.22))
        opening=s*s*(3-2*s)
        for p,(key,pos,axis,angle,sign,size) in zip(order,pose(name,t)):
            if name=='carapace' and key=='arm':angle=sign*math.radians(38)*opening
            if key=='core':size=1+.29*opening
            assert math.dist(p.location,pos)<.001 and math.dist(p.scale,(size,size*sign,size))<.001
            assert abs(p.rotation_euler[axis]-angle)<.001
    print('PASS',name,'97 poses and all triangle coordinates/colors')
