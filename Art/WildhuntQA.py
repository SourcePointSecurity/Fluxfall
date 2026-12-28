"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Wildhunt as sg
from Wildhunt import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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
def png(path,w,h,pixels):
    def chunk(id,data):return struct.pack('>I',len(data))+id+data+struct.pack('>I',zlib.crc32(id+data))
    raw=b''.join(b'\0'+pixels[i*w*3:(i+1)*w*3] for i in range(h))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,6))+chunk(b'IEND',b''))
def render():
    w,h=384,352
    wide=3*w
    image=bytearray(bytes((24,29,47))*wide*h*3)
    zbuf=[-999.]*(wide*h*3)
    for col,(t,look) in enumerate([(0,(1,0,.12)),(.28,(.7,1,.45)),(1,(1,0,.0))]):
        for row,name in enumerate(sg.NAMES):
            cam=unit(look);right=unit(cross(Z,cam));up=cross(cam,right)
            scale=(1.82,1.85,1.74)[row]
            center=(0,0,(86,45,162)[row])
            def proj(v):
                p=sub(v,center)
                return (col*w+w/2+dot(p,right)*scale,row*h+h/2-dot(p,up)*scale,dot(p,cam))
            for part,c,a,b,d in placed(name,t):
                norm=unit(cross(sub(b,a),sub(d,a)))
                if dot(norm,cam)<=0:continue
                light=.61+.4*max(0,dot(norm,unit((1,-.6,1.1))))+.2*max(0,dot(norm,unit((-.5,1,.4))))
                if c[0]>225 and c[1]<65 or c[2]>220 and c[1]>180 and c[0]<140:light=1.25
                rgb=bytes(min(255,int(k*light)) for k in c)
                tri=[proj(v) for v in (a,b,d)]
                lo,hi=min(v[1] for v in tri),max(v[1] for v in tri)
                for y in range(math.ceil(lo),math.ceil(hi)):
                    intersections=[]
                    for i in range(3):
                        x0,y0,z0=tri[i];x1,y1,z1=tri[(i+1)%3]
                        if min(y0,y1)<=y<max(y0,y1):
                            f=(y-y0)/(y1-y0)
                            intersections.append((x0+(x1-x0)*f,z0+(z1-z0)*f))
                    if len(intersections)!=2:continue
                    (x0,z0),(x1,z1)=sorted(intersections)
                    if x1-x0<1e-7:continue
                    dz=(z1-z0)/(x1-x0)
                    for x in range(math.ceil(x0),math.ceil(x1)):
                        k=y*wide+x
                        z=z0+(x-x0)*dz
                        if z>zbuf[k]:
                            zbuf[k]=z
                            image[k*3:k*3+3]=rgb
    png(HERE/'Wildhunt.png',wide,h*3,image)
def placed(name,t):
    for key,p,(pitch,yaw,roll) in sg.pose(name,t):
        def tr(v):
            v=rot(v,0,-radians(roll))
            v=rot(v,1,-radians(pitch))
            return add(p,rot(v,2,radians(yaw)))
        for c,a,b,d in geometry[name+'_'+key]:
            yield key,c,tr(a),tr(b),tr(d)
if __name__=='__main__':
    geometry={k:read(k) for k in sorted({n+'_'+p for n in sg.NAMES for p,*_ in sg.pose(n,0)})}
    if '--render' in sys.argv:render()
    for name in sg.NAMES:
        keys=[name+'_'+key for key,*_ in sg.pose(name,0)]
        total=sum(len(geometry[k]) for k in keys)
        groups=sum(len({c for c,*_ in geometry[k]}) for k in keys)
        print(name,total,groups)
        assert total<5000 and groups<=26
        for t in [0,.5,1]:
            placedmesh=list(placed(name,t))
            z=next(p[2] for key,p,*_ in sg.pose(name,t) if key=='core')
            for y,dz in [(0,0),(-3,0),(3,0),(0,-3),(0,3)]:
                hit=max((facing_x(a,b,d,y,z+dz),key) for key,c,a,b,d in placedmesh)
                assert hit[1]=='core',(name,t,y,dz,hit)
            coords=[v for key,c,*tri in placedmesh for v in tri]
            print(t,[(round(min(a),1),round(max(a),1)) for a in zip(*coords)])
        for i in range(97):
            poses=list(sg.cycle(name,i/24))
            assert len(poses)==len(keys)
            feet=[]
            for p,pos,(pitch,yaw,roll) in poses:
                if p!='leg':continue
                feet.append(min(rot(v,1,-radians(pitch))[2]+pos[2] for c,*tri in geometry[name+'_leg'] for v in tri))
            if feet:assert abs(min(feet))<.01,(name,i,feet)
