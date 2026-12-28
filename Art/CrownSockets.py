"""Blender BVH contact checks against actual shipped Lens meshes."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CrownFit import *
from mathutils.bvhtree import BVHTree
def tree(bits):
    v=[];t=[]
    for c,a,b,d in bits:
        j=len(v);v.extend([a,b,d]);t.append((j,j+1,j+2))
    return BVHTree.FromPolygons(v,t,all_triangles=True)
for s in [4,5]:
    atom=rows('focus'+str(1+s));item=tree(atom)
    assert tree(L.props('sleeve_left')).overlap(item)
    for j in range(3):
        assert tree(L.readpart(L.key(j,'sleeve_left'))).overlap(item)
        for step in range(121):
            dial=tree(L.world(L.readpart(L.key(j,'meter')),L.METER,(0,step-60,0)))
            assert not dial.overlap(item)
        pose='cast' if s==4 else 'cup'
        p,r=L.cast_wrist(pose)
        g=tree(L.world(L.readpart(L.key(j,'hand_'+pose)),p,r))
        for frame in range(8,37):
            for n,x,a,k in palmposes(s,frame):
                obj=tree(L.world(rows(n),x,a,k))
                assert not g.overlap(obj),(j,frame,n)
        for j0 in range(3):
            for ads in (0,.33,.67,1):
                transforms=list(L.rig(j0,ads=ads,suit=j))
                cuff=next(x for x in transforms if x[0].endswith('sleeve_left'))
                focus=tree(L.world(atom,*cuff[2:]))
                gun=transforms[0]
                fr=L.read(L.RIGS[j0]+'_frame')
                assert not focus.overlap(tree(L.world(fr,gun[2],gun[3]))),(j,j0,ads)
    print('Focus',s+1,'mounted on 4 sleeves, 363 dial angles, gesture and aim clear')

