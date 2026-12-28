"""Verify the Cartouche relief kit. Run in regular Python 3 from anywhere."""
from pathlib import Path
import math,re,hashlib,sys
models=Path(__file__).resolve().parents[1]/'Content/Models'
keys=('spire','bore','locks','nacre','dynamo','weaver')
def require(ok,path):
    if not ok:raise ValueError(path)
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def cross(a,b):return tuple(a[j]*b[k]-a[k]*b[j] for j,k in [(1,2),(2,0),(0,1)])
def read(k,part):
    path=models/('cartouche_'+keys[k]+'_'+part+'.tri')
    raw=path.read_bytes()
    require(len(raw)<1048576,path)
    faces=set();swatches=set();planes=[0]*4;minarea=1.e20
    shield=part=='shield'
    bounds=[[],[],[],[]]
    for ln in raw.decode('ascii').splitlines():
        v=ln.split()
        require(len(v)==12 and all(re.fullmatch(r'-?\d{1,4}(?:\.\d{1,3})?',a) for a in v),ln)
        rgb=tuple(map(int,v[:3]));require(max(rgb)<256 and min(rgb)>=0 and rgb[0]<255,ln)
        swatches.add(rgb)
        tri=[tuple(map(float,v[j:j+3]))for j in (3,6,9)]
        unique=tuple(sorted(tri));require(unique not in faces,ln);faces.add(unique)
        n=cross(sub(tri[2],tri[0]),sub(tri[1],tri[0]))
        area=math.hypot(*n)
        require(area>.01,ln);minarea=min(minarea,area*.5)
        x,y,z=tri[0]
        face=0 if abs(x)>abs(y) else 1
        if shield:face=0 if abs(x)>396 else 1
        side=face+(2 if (x,y)[face]<0 else 0)
        sign=-1 if side>=2 else 1
        require(n[face]*sign>=-1.e-5,('back face',ln,n))
        planes[side]+=1
        for p in tri:
            u,z=abs(p[1-face]),p[2]
            depth=p[face]*sign-((400,80)[face] if shield else 159 if k<3 else 191)
            bounds[side].append(depth)
            if shield and face==0:
                require(-.9<=depth<=4.8 and 48.95<=z<=121.05 and u<=68.01,ln)
                # 108 cm shortest surveyed body, lower ledge reaches 31, lid begins H-19.5.
                require(z*108/160>31 and (160-z)*108/160>19.5,ln)
            elif shield:
                require(-.5<=depth<=5.5 and u<262 and 57<=z<=87,ln)
                require(z*108/160>31 and (.6*160-z)*108/160>3,ln)
            else:
                require(-.8<=depth<=4.1 and u<=143 and 0<z<=(79 if k<3 else 45),ln)
    require(len(faces)<=(600 if shield else 384) and len(swatches)<=9 and min(planes)>50,path)
    require(planes[:2]==planes[2:] and all(min(d)<0<max(d)for d in bounds),path)
    print(path.stem,len(faces),'triangles',len(swatches),'swatches','min area',round(minarea,4),'sha256',hashlib.sha256(raw).hexdigest()[:16])
    return len(faces)
if __name__=='__main__':
    for k in range(6):
        n,m=[read(k,p)for p in ('shield','boot')]
        require(n*16+m*10<=12672,keys[k])
    print('Cartouche readback PASS')

