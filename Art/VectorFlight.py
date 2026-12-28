"""Extra Vector visuals. No engine required. Writes only to this staging directory."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
BASE=Path(__file__).resolve().parent
sys.path.insert(0,str(BASE.parent/'Models'))
from Vector import *
from HighlineReview import Sheet,write_png
TARGET=BASE/'Models'
TARGET.mkdir(exist_ok=True)
def save(name,primitives):
    out=list(serialized((PALETTE[m],a,b,d) for m,a,b,d in triangles(primitives)))
    (TARGET/(name+'.tri')).write_bytes(''.join(out).encode('ascii'))
    print(name,len(out))
def author():
    # The bolt and the sliding crosshead reproduce exactly the existing Recurve action.
    library.clear()
    recurve()
    boltmesh=[]
    carriage=[]
    for label,m,vs,polys in library['recurve_action']:
        if min(v[0] for v in vs)>13.65:
            boltmesh.append((label,m,[sub(v,(40,0,2.5)) for v in vs],polys))
        else:carriage.append((label,m,vs,polys))
    save('recurve_bolt',boltmesh)
    save('recurve_carrier',carriage)
    # Local +X span 32. The two ends stay seated at the rail and cam tangencies.
    start('recurve_string')
    tube('graph',(16,0,0),.158,32,0,6)
    tube('lime',(16,.047,.094),.104,31.98,0,5)
    for x in [1.43,27.64]:
        tube('graph',(x,0,0),.33,1.9,0,7)
        for dx in (-.46,.46):tube('lime',(x+dx,0,0),.36,.29,0,7)
    save('recurve_string',library['recurve_string'])
    # A visible, low-poly projectile made of the same concentric laminations as the launcher.
    start('skipper_disc')
    tube('graph',(0,0,0),10.29,1.67,2,18)
    tube('ice',(0,0,0),10.8,.73,2,18)
    for s in sides:
        tube('cobalt',(0,0,s*.91),8.67,.47,2,14)
        tube('coral',(0,0,s*1.21),3.62,.46,2,10)
        tube('ice',(0,0,s*1.48),2.17,.31,2,8)
        for j in range(4):
            a=j*90
            beam('Vane','ice',polar((0,0,1.14*s),4,a,axis=2),polar((0,0,1.16*s),7.64,a+31,axis=2),.41,.28,4)
    save('skipper_disc',library['skipper_disc'])
def read(name):return list(deserialize(data(name,TARGET)))
def verify():
    boltmesh=read('recurve_bolt')
    original=read('recurve_carrier')+[(c,*(add(v,(40,0,2.5)) for v in tri)) for c,*tri in boltmesh]
    assert Counter(s.strip() for s in serialized(original))==Counter(b.decode() for b in data('recurve_action',DEST))
    assert max(v[0] for _,*t in boltmesh for v in t)==26
    assert abs(max(math.hypot(x,y) for _,*t in read('skipper_disc') for x,y,z in t)-10.8)<.001
    for name in ('recurve_bolt','recurve_carrier','skipper_disc','recurve_string'):
        vol=0;edges=Counter();seen=set()
        for c,a,b,d in read(name):
            n=cross(sub(b,a),sub(d,a))
            assert dot(n,n)>1e-8
            vol+=dot(n,a)
            face=tuple(sorted([a,b,d]))
            assert face not in seen
            seen.add(face)
            edges.update([(a,b),(b,d),(d,a)])
        assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items())
    print('Split exactly recomposes the original action and all meshes are closed.')
def preview():
    sheet=Sheet(2,2,515,267)
    sheet.view(0,read('recurve_bolt'),(.36,1,-.39),scale=9.3)
    sheet.view(1,read('skipper_disc'),(-.26,1,-.83),scale=15)
    sheet.view(2,read('recurve_bolt'),(-1,.4,-.3),origin=(19,0,0),scale=23)
    sheet.view(3,read('skipper_disc'),(.58,1,.17),scale=20)
    write_png(BASE/'VectorFlight.png',sheet.width,sheet.height,sheet.pixels)
if __name__=='__main__':
    author()
    verify()
    preview()
