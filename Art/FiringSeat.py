"""Measure the five moving fittings directly against each receiver.

python -B Art/FiringSeat.py --export     # write FiringSeats.inl
python -B Art/FiringSeat.py              # regenerate and audit in memory
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import numpy as np
import WorkshopSeat as w
import TrinketSeat as charm
import FiringHardware as hardware
target=w.SOURCE/'FiringSeats.inl'
# Pivot height is receiver-local, never camera-relative. Keep the sling on the
# heel and move the low throw pivot outboard of the sight line.
home=((4.3,.24),(-6.0,.91),(-1.,2.67),(13.61,3.18),(5.24,4.59))
def swept():
    result=[]
    for s in range(5):
        p=np.array([p for t in range(1,9) for _,_,pts,_ in hardware.library[hardware.name(s,t)] for p in pts])
        # Unreal pitch takes +X toward +Z. The workshop's right-handed
        # rotation about +Y takes +X toward -Z. Use the same sign as the
        # Blender animation and include the buffer's full compression.
        samples=[]
        start,end=[(-7,0),(-8.,8.),(0,0),(0,0),(0,24)][s]
        for u in np.linspace(0,1,17):
            q=p*[1-.16*u,1,1] if s==2 else p
            samples.append(q@w.axes(-start-u*(end-start)).T)
        a=np.concatenate(samples,axis=0)
        assert p[:,1].min() < -.7 and p[:,1].max()>=.21
        result.append((a[:,0].min()-.085,a[:,0].max()+.085,a[:,2].min()-.085,a[:,2].max()+.085))
    return result

def hit(frame,x,z):
    # A negative-Y ray as seen by a right-handed operator. Reject seams
    # and grazing triangles rather than mounting hardware on a ghost edge.
    q=w.section(frame,x)
    if len(q)%2 or not len(q):return None
    return charm.flank(q,z)
def region(x,z,k,bounds):
    return (x+k*bounds[0],x+k*bounds[1],z+k*bounds[2],z+k*bounds[3])
def overlaps(a,b):
    return max(0,min(a[1],b[1])-max(a[0],b[0]))*max(0,min(a[3],b[3])-max(a[2],b[2]))
def project(i,bounds,slots,eyes,brands,prisms):
    compact=i in w.LIGHT
    row=i if i<39 else i+5 if i<57 else i+1 if i<61 else (58,59,60,61,58,60)[i-61] if i<67 else w.ATELIER_PORTS[i-67]+5
    body,model=charm.profile(i)
    laser=slots[19]
    extra=(eyes[0]-1.55,eyes[0]+1.55,eyes[2]-5.1,eyes[2]+.63)
    installed=[(a-1.6,a+1.6,c-1.15,c+.5) for a,c in zip(brands[::4],brands[2::4])]
    prism=(prisms[4]-3.1,prisms[4]+3.1,prisms[6]-1.8,prisms[6]+1.8)
    torch=(laser-2.5,laser+11,slots[21]-1.93,slots[21]+1.93)
    checks=[]
    chosen=[None]*5;shapes=[]
    footprint=.77 if compact else 1
    # One shared strip of lateral ray casts per model. Split long shells at
    # sub-centimeter increments so a narrow pistol collar is still reachable.
    for x in np.arange(-11.843,19.87,.653):
        strip=w.section(body,x)
        if not len(strip) or len(strip)%2:continue
        for z in np.arange(-.73,5.82,.521):
            y=charm.flank(strip,z)
            if y is not None and -7.42<y<-.82:
                checks.append((x,y,z))
    for s in (0,1,2,4,3):
        u,v=home[s]
        if compact and s==3:u=10.31
        rough=[]
        for x,y,z in checks:
            if s==1 and x>1:continue
            if s==3 and x<5:continue
            if s==4 and z<2:continue
            if s==0 and z>2.9:continue
            d=((x-u)*.77)**2+((z-v)*1.32)**2
            for size in (footprint,footprint*.88,footprint*.76):
                a=region(x,z,size,bounds[s])
                if a[3]>7.73 or a[0]<slots[16]+.56:continue
                if any(overlaps(a,b)>.00001 for b in shapes):continue
                risk=overlaps(a,extra)*4.7+overlaps(a,torch)*8.3+overlaps(a,prism)*1.76
                risk+=max(overlaps(a,b) for b in installed)*2.82
                merit=d+28*(footprint-size)+.22*abs(3.1+y)+risk
                rough.append((merit,x,y,z,size,a))
        assert rough,(i,s,w.N[i],len(checks),shapes)
        best=None
        for score,x,y,z,size,a in sorted(rough)[:20]:
            # Prefer flush, unobstructed portions over a hand guard seam,
            # structural recess, moving button or projecting grip.
            nearby=model[(model[:,0]>a[0])&(model[:,0]<a[1])&(model[:,2]>a[2])&(model[:,2]<a[3]),1]
            rim=min(y,nearby.min()) if len(nearby) else y
            obscured=max(0,y-rim-.18)
            cost=score+obscured**2*6.5
            if best is None or cost<best[0]:best=(cost,x,y,z,size,a,rim)
        _,x,y,z,size,a,rim=best
        # The centerline of every mounting pin must enter the actual
        # receiver. A raised jacket may shift it outward by <= .105 cm.
        anchor=min(y-.058*size,max(y-.105*size,rim))
        chosen[s]=(x,anchor,z,size)
        shapes.append(a)
    for s,(x,y,z,k) in enumerate(chosen):
        flank=hit(body,round(x,4),round(z,4))
        assert flank is not None and 0<flank-y<.14*k,(i,s,y,flank,k)
    # Audit the values read by UE after decimal serialization.
    emitted=[]
    for s,(x,y,z,k) in enumerate(chosen):
        shape=region(round(x,4),round(z,4),round(k,4),bounds[s])
        assert shape[3]<7.73 and not any(overlaps(shape,b)>.00001 for b in emitted),(i,s,shape)
        emitted.append(shape)
    return chosen

def solve():
    hardware.make()
    bounds=swept()
    output=['// Art/FiringSeat.py | Trigger, sling, buffer, sensor and lever. Pivot in cm and uniform scale.']
    mounts,eyes,brands,prisms=map(charm.rows,('WorkshopSeats.inl','TrinketSeats.inl','TallySeats.inl','PrismSeats.inl'))
    for i,name in enumerate(w.N):
        row=i if i<39 else i+5 if i<57 else i+1 if i<61 else (58,59,60,61,58,60)[i-61] if i<67 else w.ATELIER_PORTS[i-67]+5
        values=project(i,bounds,mounts[i],eyes[i],brands[row],prisms[row])
        line='{{'+','.join('{%.4f,%.4f,%.4f,%.4f}'%p for p in values)+'}}'
        output.append(' '+line+', // %d %s'%(i,name))
    text='\n'.join(output)+'\n'
    if '--export' in sys.argv:target.write_bytes(text.encode('ascii'))
    assert text==target.read_text()
    print('PASS',len(w.N),'models x 5 fitted stations, 5360 parts and 17-sample movement sweeps')
if __name__=='__main__':solve()
