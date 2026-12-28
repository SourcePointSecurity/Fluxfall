"""Interference check between independent mechanisms on actual emitted faces."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SummitPose import *
from mathutils.bvhtree import BVHTree
from collections import Counter

pairs=[
    [(4,5),(1,4),(1,5),(2,4),(3,5),(4,6),(5,7),(9,12),(11,14),(11,23),(14,24),(2,21),(3,22),(8,4),(8,5)],
    [(4,5),(1,4),(1,5),(3,5),(4,6),(5,7),(9,10),(11,12),(10,15),(12,16),(13,19),(14,20),(8,13),(8,14),(21,10),(22,12)],
    [(4,5),(1,4),(1,5),(2,4),(3,5),(4,6),(5,7),(8,2),(8,3),(2,9),(3,12),(1,27),(1,28),(6,7)]
]
def check(i):
    hit=Counter()
    for f in [0,24,36,65,72,74,77,83,90,167,190,198,232,262,291,307,312,314,322,340,359]:
        data={};geo=list(posed(i,f))
        def tree(k):
            if k not in data:
                v=geo[k][2].reshape((-1,3))
                data[k]=BVHTree.FromPolygons(v.tolist(),[(j,j+1,j+2)for j in range(0,len(v),3)],all_triangles=True)
            return data[k]
        for k,j in pairs[i]:
            if tree(k).overlap(tree(j)):hit[k,j]+=1
    print(CAST[i],len(pairs[i])*21,'paired sweep tests',hit)
    if '--strict'in sys.argv:assert not hit
if __name__=='__main__':
    for i in range(3):check(i)
