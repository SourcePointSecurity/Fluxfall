"""Read-only mesh, PCM and rig audit. Run in Python or Blender in background."""
from pathlib import Path
import sys
from math import isfinite,sqrt
from array import array

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Art'))
from Glasswing import KINDS,UNIQUE,LAYOUT,BONES,PARENTS,pose
from Zephyr import bpy,cross,sub,dot

def main():
    seen=set()
    counts={}
    for name in KINDS:
        for part in UNIQUE:
            stem=f'{name}_{part}'
            data=(root/'Content'/'Models'/(stem+'.tri')).read_bytes()
            assert len(data)<1024**2 and data not in seen,stem
            seen.add(data)
            lines=data.splitlines();colors=set()
            assert 0<len(lines)<=9300
            counts[stem]=len(lines)
            for raw in lines:
                fields=raw.split()
                assert len(fields)==12
                c=tuple(map(int,fields[:3]))
                assert all(0<=x<=255 for x in c)
                assert c[0]!=255 or c in ((255,53,92),(255,240,255))
                colors.add(c)
                assert all(len(v.partition(b'.')[2])<=3 for v in fields[3:])
                values=list(map(float,fields[3:]))
                assert all(isfinite(v) and abs(v)<1024 for v in values)
                u=cross(sub(values[3:6],values[:3]),sub(values[6:],values[:3]))
                assert dot(u,u)>1e-9,(stem,raw)
            assert len(colors)<=10
            if part in ('iris','blade','lace','horn'):assert (255,53,92) in colors
        triangles=sum(counts[name+'_'+part] for part in LAYOUT)
        assert 18000<=triangles<=24000
        print(name,triangles,'assembled triangles')
    assert len(seen)==18
    for idx in range(1444,1449):
        data=(root/'Content'/'Audio'/f'{idx}.pcm').read_bytes()
        assert data not in seen
        seen.add(data)
        values=array('h',data)
        if sys.byteorder=='big':values.byteswap()
        r=sqrt(sum(x*x for x in values)/len(values))/32768.
        assert len(values)/48000.<=1.3 and .04<r<.08 and max(map(abs,values))<19500
        assert values[0]==values[-1]==0
    print('Glasswing art PASS 18 distinct runtime meshes and 5 effects')
    if not bpy:return
    from mathutils import Matrix,Vector
    bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'Glasswing.blend'))
    s=bpy.context.scene
    for k,name in enumerate(KINDS):
        rig=bpy.data.objects[name.title()]
        pieces=sorted(rig.children,key=lambda m:m['socket_index'])
        assert len(pieces)==22 and len(rig.pose.bones)==22
        iris=[];span=[]
        for i,p in enumerate(pieces):
            bone=rig.pose.bones[BONES[i]]
            assert p.parent_type=='BONE' and p.parent_bone==bone.name
            assert p['role']==LAYOUT[i] and p['socket_index']==i
            assert len(p.data.polygons)==counts[name+'_'+LAYOUT[i]]
            if i:assert bone.parent.name==BONES[PARENTS[i]]
        for frame in range(1,182,2):
            s.frame_set(frame)
            rigInv=rig.matrix_world.inverted()
            goal=pose(k,frame)
            for i,p in enumerate(pieces):
                assert min(p.scale)>.05 and max(p.scale)<1.5
                target=goal[i][0]@Matrix.Diagonal((goal[i][1],1.,1.,1.))
                actual=rigInv@p.matrix_world
                error=max(abs(target[r][c]-actual[r][c]) for r in range(4) for c in range(4))
                assert error<.009,(frame,i,error)
            iris.append(pieces[1].matrix_world.translation.copy())
            span.append(((pieces[2].matrix_world@Vector((100,0,0)))-(pieces[3].matrix_world@Vector((100,0,0)))).length)
        assert min(span)<131 and max(span)>212
        assert (iris[0]-iris[-1]).length<.01 and max(p.z for p in iris)>192 and min(p.z for p in iris)<63
        print(name,'PASS 91 poses, aperture Z',round(min(p.z for p in iris),1),round(max(p.z for p in iris),1),
              'span',round(min(span),1),round(max(span),1))

if __name__=='__main__':main()
