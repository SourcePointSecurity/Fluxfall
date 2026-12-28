"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import StormGuard as sg
from StormGuard import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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
    assert any((r>225 and g<65) or (b>220 and g>180 and r<140) for r,g,b in colors)
    print(name,len(data),'triangles',len(colors),'sections')
    return data
def pose(chassis,t):
    yield 'body',(0,0,0),0,0,1,1
    yield 'core',(30,0,45),0,-t*tau,1,1+.29*t
    if chassis=='carapace':
        for s in sides:
            yield 'leg',(0,s*42,-31),1,t*tau,s,1
            yield 'arm',(-44,s*24,31),2,s*radians(38)*t,s,1
    else:
        for i in range(3):yield 'leg',(0,0,45),0,i*tau/3-t*tau,1,1
        yield 'arm',(0,0,45),0,t*tau,1,1
def placed(chassis,t):
    for name,p,axis,angle,sign,size in pose(chassis,t):
        def tr(v):return add(p,rot((v[0]*size,v[1]*size*sign,v[2]*size),axis,angle))
        for c,a,b,d in geometry[chassis+'_'+name]:
            if sign<0:b,d=d,b
            yield name,c,tr(a),tr(b),tr(d)
def facing_x(a,b,d,y,z):
    # Barycentric intersection on the YZ plane measured from the front.
    u,v=sub(b,a),sub(d,a)
    den=u[1]*v[2]-v[1]*u[2]
    if abs(den)<1e-9:return -1000
    s=((y-a[1])*v[2]-(z-a[2])*v[1])/den
    t=((z-a[2])*u[1]-(y-a[1])*u[2])/den
    return a[0]+s*u[0]+t*v[0] if s>=-1e-6 and t>=-1e-6 and s+t<=1.000001 else -1000
def verify(chassis):
    total=sections=0
    for name,*_ in pose(chassis,0):
        tris=geometry[chassis+'_'+name]
        total+=len(tris)
        sections+=len({c for c,*_ in tris})
    print(chassis,'assembled',total,sections)
    assert total<=14000 and sections<=40
    if chassis=='carapace':
        wheel=geometry[chassis+'_leg']
        r=max(math.hypot(v[0],v[2]) for c,*tri in wheel for v in tri)
        assert abs(r-54)<.001
        feet=[min(rot(v,1,k*tau/48)[2] for c,*tri in wheel for v in tri) for k in range(48)]
        assert max(abs(z+54) for z in feet)<.4
    else:
        vane=geometry[chassis+'_leg']
        assert max(math.hypot(y,z) for c,*tri in vane for x,y,z in tri)<135
        assert max(abs(math.atan2(z,y)) for c,*tri in vane for x,y,z in tri)<pi/3
        ring=geometry[chassis+'_arm']
        assert max(x for c,*tri in ring for x,y,z in tri)<min(x for c,*tri in vane for x,y,z in tri)
    for t in [0,.25,.5,.75,1]:
        low=[999]*3;high=[-999]*3
        closest={p:(-1000,None) for p in [(0,45),(7,45),(-7,45),(0,52),(0,38)]}
        for name,c,a,b,d in placed(chassis,t):
            for i in range(3):
                low[i]=min(low[i],a[i],b[i],d[i]);high[i]=max(high[i],a[i],b[i],d[i])
            if max(a[0],b[0],d[0])<25:continue
            for p,(hit,obj) in closest.items():
                depth=facing_x(a,b,d,*p)
                if depth>hit:closest[p]=(depth,name)
        print(round(t,2),[round(v,1) for v in low],[round(v,1) for v in high],''.join(o[0] for _,o in closest.values()))
        if chassis=='carapace':
            assert low[2]>=-85.001
            if t==0:assert all(o=='arm' for x,o in closest.values()),closest
        if chassis=='nimbus' or t>=.75:assert all(o=='core' for x,o in closest.values()),closest
        if t>=.75:
            # Project into a sheared YZ plane along oblique camera rays through the true core.
            # A ray at any test angle should reach the core before any piece of armor.
            for a,b in [(.36,0),(-.36,0),(0,-.36),(0,.36)]:
                hit=(-1000,'')
                def shear(v):
                    x,y,z=v
                    return x,y-a*(x-30),z-b*(x-30)
                for obj,c,u,v,w in placed(chassis,t):
                    if max(u[0],v[0],w[0])<25:continue
                    hit=max(hit,(facing_x(shear(u),shear(v),shear(w),0,45),obj))
                assert hit[1]=='core',(chassis,t,a,b,hit)
    if chassis=='nimbus':
        # The full inner ring is continuous, the 3 projecting prongs have intentional gaps.
        ring=geometry[chassis+'_arm']
        for i in range(96):
            y,z=67*math.cos(tau*i/96),67*math.sin(tau*i/96)
            assert any(facing_x(a,b,d,y,z)>-60 for c,a,b,d in ring),(i,y,z)

def png(path,w,h,pixels):
    def chunk(id,data):return struct.pack('>I',len(data))+id+data+struct.pack('>I',zlib.crc32(id+data))
    raw=b''.join(b'\0'+pixels[i*w*3:(i+1)*w*3] for i in range(h))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,6))+chunk(b'IEND',b''))
def render():
    w,h=500,480
    wide=3*w
    image=bytearray(bytes((24,29,47))*wide*h*2)
    zbuf=[-999.]*(wide*h*2)
    for col,(t,look) in enumerate([(0,(1,0,.13)),(.28,(1,.85,.45)),(1,(1,0,.07))]):
        for row,name in enumerate(('carapace','nimbus')):
            cam=unit(look);right=unit(cross(Z,cam));up=cross(cam,right)
            scale=1.96 if row==0 else 1.65
            center=(0,0,16 if row==0 else 39)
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
    png(HERE/'StormGuard.png',wide,h*2,image)
if __name__=='__main__':
    geometry={n+'_'+p:read(n+'_'+p) for n in ['carapace','nimbus'] for p in ['body','core','arm','leg']}
    if '--render' in sys.argv:render()
    verify('carapace')
    verify('nimbus')

