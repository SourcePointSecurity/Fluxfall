"""Portable geometry, contacts, finish masks, shot-line and camera field checks."""
from ArgentFit import *
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np
def mat(r):return np.array([spin(p,r) for p in (X,Y,Z)])
@lru_cache(None)
def verts(k):
    return np.unique(np.asarray([p for _,*tri in readpart(k) for p in tri]),axis=0)
def check_exports():
    assert len(library)==66
    for n,parts in library.items():
        i=SUITS.index(n.split('_')[1]);inks=swatch(i)
        rows=readpart(n);expected=list(triangles(parts))
        assert len(expected)==len(rows)
        edges=Counter();seen=set();vol=0
        for (c,a,b,d),(m,*tri) in zip(rows,expected):
            assert c==inks[m] and max(abs(q-r) for p,z in zip([a,b,d],tri) for q,r in zip(p,z))<=.000051
            direction=cross(sub(b,a),sub(d,a));assert dot(direction,direction)>1e-12,(n,m)
            vol+=dot(direction,a)
            k=tuple(sorted((a,b,d)))
            assert k not in seen,(n,k)
            seen.add(k);edges.update(((a,b),(b,d),(d,a)))
            assert (c[0]>225 and c[1]<65 or c[2]>220 and c[1]>180 and c[0]<140)==(m=='light'),(n,m,c)
        assert vol>0 and all(edges[b,a]==v for (a,b),v in edges.items()),n
    for i in range(3):
        for pose in ('cradle','point'):
            names=['distal','shuttle','hand_right','hand_trigger','sleeve_left','sleeve_right','meter','hand_'+pose]+(['hand_point_index','point_flex'] if pose=='point' else [])
            rows=[readpart(key(i,n)) for n in names]
            print(STYLES[i],pose,sum(map(len,rows)),'tris',sum(len(set(c for c,*_ in r)) for r in rows),'sections')
def aperture():
    from IronReticle import inside
    @lru_cache(None)
    def geo(n):
        p=np.array([v for _,*t in readpart(n) for v in t])
        a,idx=np.unique(p,return_inverse=True,axis=0)
        return a,idx.reshape(-1,3)
    for i in range(3):
        checks=0;low=100
        for style in range(3):
            for f in range(101):
                t=f/100
                graph={'Root':(np.eye(3),np.zeros(3))}
                for n,parent,p,r,s in rig(i,suit=style,t=t,charge=t,focus=1+f%4):
                    if n!='Gun' and not (n.startswith('argent_') or n.startswith('focus')):continue
                    base,pos=graph[parent]
                    m=mat(r)*np.array(s).reshape((-1,1));a=np.array(p)@base+pos
                    graph[n]=(m@base,a)
                    if n=='Gun':continue
                    pts,idx=geo(n)
                    q=pts@graph[n][0]+a
                    inside((i,style,n,t),q,idx)
                    low=min(low,50*math.sqrt(float(((q[:,1]**2+q[:,2]**2)/q[:,0]**2).min())))
                    checks+=1
        print('Reload clearance',i,round(low,3),checks,flush=True)
def contact():
    for i in range(3):
        mag=read(RIGS[i]+'_mag')
        for kick in (0,1):
            rows=list(assembled(i,kick,pump=kick,turn=kick))
            G=Solid(rows)
            ax=lambda v:(v[2],v[0],v[1])
            V=Solid([(m,ax(a),ax(b),ax(c)) for m,a,b,c in rows])
            M=Solid([(m,ax(a),ax(b),ax(c)) for m,a,b,c in mag])
            k,p,r=grip(i,0,kick,kick)
            t,q=LOADS[i]
            for s in range(3):
                u=verts(key(s,'hand_'+k))@mat(r)+p
                a=G.ratio(verts(key(s,'hand_right'))+RIGHT)
                finger=np.concatenate((verts(key(s,'hand_trigger')),verts(key(s,'distal'))@mat((0,-5*kick,0))+(3.02,-2.54,2.74)))
                b=G.ratio(finger@mat((0,-10*kick,0))+add(RIGHT,TRIGGER))
                c=G.ratio(u) if i==2 else V.ratio([ax(v) for v in u])
                d=M.ratio([ax(v) for v in verts(key(s,'hand_'+t))+q])
                print(i,s,kick,a,b,c,d)
                assert all(j[0]<4 and j[1] for j in (a,b,c,d))
    # A single reflection of the complete Duet hand preserves its signed boundary.
    rows=list(deserialize(data('duet_preview',SRC)))
    gun=Solid(list(world(rows,A,s=(1,-1,1))))
    for s in range(3):
        a=gun.ratio((verts(key(s,'hand_right'))+RIGHT)*(1,-1,1))
        print('Mirrored Duet',s,a);assert a[0]<3 and a[1]
def spell():
    for k in ('cast','cup','point'):
        p,r=cast_wrist(k); minimum=100
        for i in range(3):
            for f in range(21):
                a=f/20
                v=verts(key(i,'hand_'+k+'_index'))@mat((2*a,12*a,0))+INDEX
                q=np.concatenate((verts(key(i,'hand_'+k)),v,verts(key(i,k+'_flex'))@mat((0,7*a,0))+(7,.55,.23)))@mat(r)+p
                minimum=min(minimum,50*math.sqrt(float(((q[:,1]**2+q[:,2]**2)/q[:,0]**2).min())))
        print('Spell',k,minimum)
        assert minimum>3
if __name__=='__main__':
    build();check_exports();contact();spell();aperture()
