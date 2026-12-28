"""Portable asset and animation QA. Also run in a reopened Heirloom.blend."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Heirloom import *
from HeirloomPose import pose,ease
from collections import Counter
build()
vs={}
for key,prims in models.items():
    file=OUT/f'heirloom_{key}.tri'
    lines=file.read_text('ascii').splitlines()
    assert file.stat().st_size<1024**2 and 0<len(lines)<9300
    palette=set();unique=set();vs[key]=set()
    for (m,a,b,c),line in zip(tris(prims),lines,strict=True):
        vals=line.split()
        assert len(vals)==12 and all('e' not in v and len(v.partition('.')[2])<=3 for v in vals)
        colour=bytes(map(int,vals[:3])).hex();palette.add(colour)
        assert m==colour and (not m.startswith('ff') or m==lamp)
        p=tuple(map(float,vals[3:]))
        assert max(abs(j-k) for j,k in zip(a+b+c,p))<.000501
        a,b,c=p[:3],p[3:6],p[6:]
        vs[key].update((a,b,c))
        n=cross(sub(c,a),sub(b,a))
        assert dot(n,n)>1.e-9
        tri=tuple(sorted([a,b,c]))
        assert tri not in unique,(key,tri)
        unique.add(tri)
    assert len(palette)<=10 and (lamp in palette)==(key!='clasp')
    print(key,len(lines),'triangles',len(palette),'swatches')
def points(k,at,phi=0,ax=1,factor=1):
    return [add(at,mul(rot(p,ax,radians(phi)),factor)) for p in vs[k]]
fixed=points('case',(0,0,0))
assert min(p[2] for p in fixed)==0
assert min(p[2] for p in vs['far'])==0
def assembly(seq):
    l,r,p,y,z,j,s,spin,_,sc=seq
    pivot=anchor['lid']
    a=points('lid',pivot,-p)
    a+=[add(pivot,rot(q,1,-radians(p))) for q in points('rose',(29,0,15+z),y,2)]
    a+=points('clasp',(31,-23,21),-l)+points('clasp',(31,23,21),-r)
    if s>0:a+=points('seed',(7,0,j),spin,2,s)
    return [mul(v,sc) for v in fixed+a]
if 'bpy' in sys.modules:
    import bpy
    sc=bpy.context.scene
    for k,prims in models.items():
        ob=bpy.data.objects['heirloom_'+k]
        assert len(ob.data.vertices)==sum(len(p[2]) for p in prims)
        assert not ob.data.validate()
        ob.data.calc_loop_triangles()
        assert len(ob.data.loop_triangles)==sum(1 for _ in tris(prims))
    for f in range(1,97):
        sc.frame_set(f)
        seq=pose(ease(5,46,f),(f-48)/48)
        l,r,p,y,z,j,s,w,_,scale=seq
        obj=lambda k:bpy.data.objects['heirloom_'+k]
        assert abs(obj('clasp').rotation_euler.y+radians(l))<1.e-5
        assert abs(obj('clasp.R').rotation_euler.y+radians(r))<1.e-5
        assert abs(obj('lid').rotation_euler.y+radians(p))<1.e-5
        assert abs(obj('rose').rotation_euler.z-radians(y))<1.e-5
        assert abs(obj('rose').location.z-(15+z))<1.e-5
        assert abs(obj('seed').location.z-j)<1.e-5
        assert abs(obj('seed').scale.x-max(.001,s))<1.e-5
        assert abs(obj('seed').rotation_euler.z-radians(w))<1.e-5
        assert abs(obj('case').parent.scale.x-scale)<1.e-5
    print('PASS Blender scene 96 frames')
else:
    import os
    os.environ['OPENBLAS_NUM_THREADS']='1'
    import numpy as np
    import csv
    samples=HERE.parent/'Motion.csv'
    if samples.exists():
        err=0
        with samples.open() as f:
            for row in csv.reader(f):
                u,t,*actual=map(float,row)
                expected=pose(u,t)
                err=max(err,max(abs(a-b) for a,b in zip(actual,expected)))
        print('max host pose deviation',err);assert err<.00018
    # Signed separation of every seal vertex from the inner lid face in rotating lid coordinates.
    gap=1e9;peak=0
    for i in range(97):
        q=pose(1,i/100)
        if q[6]>.015:
            for v in points('seed',(7,0,q[5]),q[7],2,q[6]):
                local=rot(sub(v,anchor['lid']),1,radians(q[2]))
                gap=min(gap,-.55-local[2])
        v=np.asarray(assembly(q))
        assert v[:,2].min()>=-.001 and abs(v[:,:2]).max()<63.5
        peak=max(peak,v[:,2].max())
    assert gap>0 and peak*1.5<154
    print('lid gap',round(gap,2),'peak world height',round(peak*1.5,2))
    for dist in (1510,1840):
        worst=0
        for k in range(16):
            projected=[]
            for P in [assembly(pose(0,-1)),list(vs['far'])]:
                v=np.asarray(P)*1.5
                x,y,z=v.T
                t=tau*k/16
                u,vz=(x*cos(t)+y*sin(t),y*cos(t)-x*sin(t))
                focal=960./1.07236871
                px=vz*focal/(dist-u);py=(z-162)*focal/(dist-u)
                projected.append(np.array([px.min(),px.max(),py.min(),py.max()]))
            worst=max(worst,abs(projected[0]-projected[1]).max())
        print(dist,'cm, largest external silhouette bound shift @1920px',round(worst,2))
        assert worst<6
    print('PASS geometry, LOD and motion')
