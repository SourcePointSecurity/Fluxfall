"""Offline surface, clearance and mechanical checks. Run in Blender's Python."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Airworks import *
from collections import Counter
import numpy as np
from mathutils.bvhtree import BVHTree
from mathutils import Matrix
def tree(q,eps=.0):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),np.arange(len(q)*3).reshape(-1,3).tolist(),all_triangles=True,epsilon=eps)
def sheet(name):
    a=np.fromstring((OUT/('airworks_'+name+'.tri')).read_text(),float,sep=' ').reshape(-1,12)
    q=a[:,3:].reshape(-1,3,3)
    assert np.isfinite(a).all()
    b=np.array([(paint(m)+tuple(j for v in (x,y,z)for j in v))for m,x,y,z in faces(models[name])])
    assert np.max(abs(a-b))<.00051
    assert set(np.unique(a[:,:3],axis=0)[:,0])<=set(range(256))
    n=np.cross(q[:,2]-q[:,0],q[:,1]-q[:,0]);area=np.linalg.norm(n,axis=1)
    assert area.min()>1.e-4
    if name.endswith('_rotor'):
        assert q[:,:,0].min()>=-1.71 and q[:,:,0].max()<=3.21
        assert np.linalg.norm(q[:,:,1:],axis=2).max()<=57.01
    else:
        assert q[:,:,0].min()>=0 and q[:,:,0].max()<=15.51
        assert abs(q[:,:,2]).max()<85
        assert q[:,:,1].min()>=-151 and q[:,:,1].max()<=(416 if name.endswith('_trunk')else 155)
    return q
def attachment(src):
    tags=[];boxes=[];trees=[];good=set()
    for name in src:
        for j,partA in enumerate(models[name]):
            label,m,v,f=partA
            q=np.array([o[1:]for o in tris([partA])])
            n=len(q)
            adj=Counter((tuple(x[a]),tuple(x[(a+1)%3]))for x in q for a in range(3))
            assert all(adj[(b,a)]==k==1 for (a,b),k in adj.items())
            tags.append((j,label))
            boxes.append((q.min((0,1)),q.max((0,1))))
            trees.append(tree(q,.012))
    good={0}
    links=[]
    for a,t in enumerate(trees):
        for b in range(a):
            if (boxes[a][0]>boxes[b][1]+.02).any()or(boxes[b][0]>boxes[a][1]+.02).any():continue
            if t.overlap(trees[b]):links.append((a,b))
    while True:
        k=len(good)
        for a,b in links:
            if a in good or b in good:good.update([a,b])
        if len(good)==k:break
    return [item for i,item in enumerate(tags)if i not in good]
def run():
    build()
    count=0
    for k in families:
        a=sheet(k);b=sheet(k+'_rotor');c=sheet(k+'_trunk')
        still=tree(np.concatenate([a,c]),.035)
        crosses=0
        for j in range(144):
            pose=b@np.array(Matrix.Rotation(tau*j/144,3,'X')).T+np.array([5.37,-66,0])
            if still.overlap(tree(pose,.035)):crosses+=1
        missing=attachment([k,k+'_trunk'])
        gaps=attachment([k+'_rotor'])
        print(k,len(a),len(b),len(c),'disjoint body',missing,'rotor',gaps,'contacts',crosses)
        count+=len(missing)+len(gaps)+crosses
    if '--strict'in sys.argv:assert count==0,count
if __name__=='__main__':run()
