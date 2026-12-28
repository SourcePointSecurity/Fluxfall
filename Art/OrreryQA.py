"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Orrery as sg
from Orrery import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
def read(name):
    data=[]
    edges=Counter()
    faces=set()
    volume=0
    colors=set()
    for i,line in enumerate((OUT/(name+'.tri')).read_text().splitlines(),1):
        parts=line.split()
        assert len(parts)==12,(name,i)
        c=tuple(map(int,parts[:3]))
        assert bytes(c).hex() in sg.palette.values()
        colors.add(c)
        a,b,d=[tuple(map(float,parts[j:j+3])) for j in (3,9,6)]
        assert all(math.isfinite(n) for n in a+b+d)
        n=cross(sub(b,a),sub(d,a))
        assert dot(n,n)>1e-9,(name,i,n)
        face=tuple(sorted((a,b,d)))
        assert face not in faces,(name,i,face)
        faces.add(face)
        edges.update([(a,b),(b,d),(d,a)])
        volume+=dot(n,a)
        data.append((c,a,b,d))
    assert volume>0
    assert all(edges[a,b]==edges[b,a] for a,b in edges)
    print(name,len(data),'triangles',len(colors),'sections')
    return data
def facing_x(a,b,d,y,z):
    # Barycentric intersection on the YZ plane measured from the front.
    u,v=sub(b,a),sub(d,a)
    den=u[1]*v[2]-v[1]*u[2]
    if abs(den)<1e-9:return -1000
    s=((y-a[1])*v[2]-(z-a[2])*v[1])/den
    t=((z-a[2])*u[1]-(y-a[1])*u[2])/den
    return a[0]+s*u[0]+t*v[0] if s>=-1e-6 and t>=-1e-6 and s+t<=1.000001 else -1000

def scene_check(mesh):
    import bpy
    from mathutils import Euler,Vector
    s=bpy.context.scene
    assert s.render.threads==1 and s.frame_end==193
    root=bpy.data.objects['ORRERY']
    pivots=sorted(root.children,key=lambda p:p['slot'])
    assert len(pivots)==15
    for p in pivots:
        tris=mesh[p['file'][:-4]]
        colors=Counter()
        for ob in p.children:
            colors[tuple(ob.data.materials[0]['rgb'])]+=len(ob.data.polygons)
        assert colors==Counter(c for c,*_ in tris)
    for f in [1,12,30,50,58,66,79,86,93,118,131,135,157,161,179,193]:
        s.frame_set(f)
        for p,(name,pos,(pitch,yaw,roll)) in zip(pivots,sg.cycle((f-1)/24)):
            assert p['file']=='orrery_'+name+'.tri'
            assert (Vector(pos)-p.location).length<.001
            q=Euler((-radians(roll),-radians(pitch),radians(yaw))).to_quaternion()
            assert abs(q.dot(p.rotation_euler.to_quaternion()))>.99999
    print('Reopened all 15 pivots, 240 motion snapshots and all section counts.')

def physical(mesh):
    import os
    for k in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):os.environ[k]='1'
    import numpy as np
    models={name[7:]:np.array([tri for c,*tri in tri_list]) for name,tri_list in mesh.items()}
    def norm(v):return np.linalg.norm(v,axis=-1)
    def dp(a,b):return (a*b).sum(axis=-1)
    def clearance(tri):
        # Compute continuous triangle distance, including edge and face interiors.
        a,b,c=tri[:,0],tri[:,1],tri[:,2]
        n=np.cross(b-a,c-a)
        p=n*(dp(a,n)/dp(n,n))[:,None]
        inside=dp(np.cross(b-a,p-a),n)>=0
        inside&=dp(np.cross(c-b,p-b),n)>=0
        inside&=dp(np.cross(a-c,p-c),n)>=0
        best=norm(p[inside]).min(initial=999)
        for start,end in [(a,b),(b,c),(c,a)]:
            d=end-start
            q=np.clip(-dp(start,d)/dp(d,d),0,1)
            best=min(best,norm(start+d*q[:,None]).min())
        return best
    old=0
    for name in ('iris','horizon','orbit'):
        a=clearance(models[name])
        b=norm(models[name]).max()
        print(name,'shell radius',round(a,3),round(b,3))
        if old:assert a>old+.3
        else:inner=a
        old=b
    worst=0
    for pitch in [-25,-18,-8,0,9,18]:
        for yaw in (-16,0,16):
            for roll in (0,-4):
                for kick in (0,3):
                    mat=np.array([sg.move(v,(pitch,yaw,roll)) for v in (X,Y,Z)])
                    worst=max(worst,norm(models['eye']@mat-(kick,0,0)).max())
    assert worst<inner-.15
    print('Minimum iris clearance under tracking and recoil',round(inner-worst,3))
    low=np.full(3,999.)
    high=-low
    rays=0
    # The most forward non-eye vertex is an upper bound in the ray footprint.
    def sight(tri,origin,sy,sz):
        nonlocal rays
        p=tri-origin
        q=p[:,:,1]-sy*p[:,:,0];r=p[:,:,2]-sz*p[:,:,0]
        # Test 5 locations on the lens from this camera slope.
        for dy,dz in [(0,0),(-6,0),(6,0),(0,6),(0,-6)]:
            rays+=1
            test=(q.min(axis=1)<=dy)&(q.max(axis=1)>=dy)&(r.min(axis=1)<=dz)&(r.max(axis=1)>=dz)
            ar=q[test]-dy;br=r[test]-dz
            if not len(ar):continue
            v1=ar[:,1]-ar[:,0];v2=ar[:,2]-ar[:,0]
            w1=br[:,1]-br[:,0];w2=br[:,2]-br[:,0]
            den=v1*w2-v2*w1
            ok=np.abs(den)>1e-10
            den[~ok]=1
            x=(v2*br[:,0]-ar[:,0]*w2)/den
            y=(ar[:,0]*w1-v1*br[:,0])/den
            depth=p[test,:,0]
            hit=(1-x-y)*depth[:,0]+x*depth[:,1]+y*depth[:,2]
            assert not np.any(ok&(x>=0)&(y>=0)&(x+y<=1)&(hit>-11)),(f,sy,sz,dy,dz)
    for f in range(193):
        soles=[];front=[]
        for name,p,r in sg.cycle(f/24):
            mat=np.array([sg.move(v,r) for v in (X,Y,Z)])
            tris=models[name]@mat+p
            low=np.minimum(low,tris.min(axis=(0,1)))
            high=np.maximum(high,tris.max(axis=(0,1)))
            if name=='eye':
                pupil=np.array((32,0,0))@mat+p
            elif name=='thigh':knee=np.array((0,0,-37))@mat+p
            elif name=='shin':
                assert norm(knee-p)<1e-5
                ankle=np.array((0,0,-38))@mat+p
            elif name=='boot':
                assert norm(ankle-p)<1e-5
                soles.append(tris[:,:,2].min()+85)
            if name!='eye' and f%4==0:front.append(tris[tris[:,:,0].max(axis=1)>47])
        assert abs(min(soles))<.002,(f,soles)
        if front:
            tri=np.vstack(front)
            for sy in (-.50,0,.50):
                for sz in (-.6,-.24,0,.28):
                    sight(tri,pupil,sy,sz)
    print('193 stance frames and',rays,'unobstructed target rays')
    print('Relative extents',low.round(2),high.round(2))
if __name__=='__main__':
    order=['orrery_'+name for name,*_ in sg.cycle(0)]
    mesh={name:read(name) for name in sorted(set(order))}
    total=sum(len(mesh[k]) for k in order)
    sections=sum(len({c for c,*_ in mesh[k]}) for k in order)
    assert total<=17000 and sections<=80
    print(total,'assembled triangles,',sections,'sections')
    if 'bpy' in sys.modules:scene_check(mesh)
    else:physical(mesh)

