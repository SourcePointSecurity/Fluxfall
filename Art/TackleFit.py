"""Blender read-only mesh overlap checks for the melee view.
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TackleFit.py
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import TackleForge as tf
from TackleMotion import swing,sleeve
from mathutils.bvhtree import BVHTree
import numpy as np

def bvh(pieces):
    pts=[]
    faces=[]
    for _,_,vs,fs in pieces:
        off=len(pts)
        pts.extend(vs)
        faces.extend([tuple(v+off for v in f) for f in fs])
    return BVHTree.FromPolygons(pts,faces,epsilon=.00005)

def joined(name):
    pieces=tf.library[name]
    boxes=np.array([[np.min(vs,axis=0),np.max(vs,axis=0)] for _,_,vs,_ in pieces])
    trees=[bvh([p]) for p in pieces]
    parent=list(range(len(pieces)))
    def root(i):
        while parent[i]!=i:
            parent[i]=parent[parent[i]]
            i=parent[i]
        return i
    for i,(a,b) in enumerate(boxes):
        for j in np.nonzero(np.all(boxes[:i,0]<b,axis=1)&np.all(boxes[:i,1]>a,axis=1))[0]:
            if root(i)!=root(j) and trees[i].overlap(trees[j]):
                parent[root(i)]=root(j)
    groups={}
    for i in range(len(pieces)):
        groups.setdefault(root(i),[]).append(i)
    loose=sorted(groups.values(),key=len,reverse=True)[1:]
    for ids in loose:
        i=ids[0]
        print(name,'loose',len(ids),i,pieces[i][:2],boxes[i].mean(axis=0).round(3))
    return not loose

def main():
    tf.hands()
    tf.assemble(range(36))
    disconnected=[]
    contacts=0
    joints=0
    # The ball and the inner cuff are shared across all finish designs.
    # Move the ball into cuff space before testing triangle contacts.
    joint=next(p for p in tf.library['tackle_fist'] if p[0]=='Gimbal')
    socket=tf.library['tackle_cuff'][0]
    for k in range(1,4):
        assert joint in tf.library[tf.gauntlet(k,False)]
        assert socket==tf.library[tf.gauntlet(k,True)][0]
    cuff_tree=bvh([socket])
    for cuff in (False,True):
        for k in range(4):
            name=tf.gauntlet(k,cuff)
            if not joined(name):disconnected.append(name)
    for i in range(36):
        if not joined(tf.identifier(i)):disconnected.append(tf.identifier(i))
        hilt=bvh(tf.library[tf.identifier(i)])
        for k in range(4):
            glove=bvh(tf.library[tf.gauntlet(k,False)])
            assert hilt.overlap(glove),(i,k)
            contacts+=1
        for combo in range(3):
            heavy=combo==2
            t=np.array([.24,.58 if heavy else .42,.735])
            R,g=swing(i,t,combo,heavy,impact=True)
            arm,w=sleeve(R,g)
            world=R@np.array(joint[2]).T+(g-w)[:,:,None]
            for frame,local in enumerate(np.linalg.solve(arm,world)):
                ball=bvh([(joint[0],joint[1],local.T.tolist(),joint[3])])
                assert ball.overlap(cuff_tree),(i,combo,frame)
                joints+=1
    assert not disconnected,disconnected
    print('PASS all 36 melee models and eight gloves/cuffs connected. Weapon-grip contacts',contacts,'wrist contacts',joints)
if __name__=='__main__':main()
