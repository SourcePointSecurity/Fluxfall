
"""Verify game-export text and read the signal design at combat distance."""
from BeaconPose import *
from collections import Counter
def read():
    build()
    budget=0;slots=0
    for k,objs in models.items():
        by_edge=Counter();cols=Counter();seen=set();total=0.
        lines=(OUT/(k+'.tri')).read_text().splitlines()
        assert len(lines)==sum(1 for row in tris(objs))
        for line,(paint,*expected) in zip(lines,tris(objs)):
            vals=line.split();rgb=bytes(map(int,vals[:3])).hex()
            assert rgb==palette[paint]and len(vals)==12
            assert (rgb[:2]=='ff')==(paint=='pulse' and k in ('beacon_hull','beacon_lens'))
            cols[rgb]+=1
            row=[tuple(map(float,vals[j:j+3]))for j in (3,6,9)]
            assert max(abs(u-v)for x,y in zip(expected,row)for u,v in zip(x,y))<=.00005001
            a,c,b=row
            key=tuple(sorted(row));assert key not in seen,(k,key)
            seen.add(key)
            d=cross(sub(b,a),sub(c,a))
            assert dot(d,d)>1e-10
            total+=dot(a,d)
            by_edge.update(((a,b),(b,c),(c,a)))
        assert all(by_edge[b,a]==v for (a,b),v in by_edge.items())and total>0 and len(cols)<=8
        copies=1 if k=='beacon_hull'else 2
        budget+=copies*len(lines);slots+=copies*len(cols)
    print('Assembled',budget,'triangles,',slots,'color sections')
    assert budget<=20000
def visual():
    root=next(p for p in HERE.parents if (p/'Art/HighlineReview.py').exists())
    sys.path.insert(0,str(root/'Art'))
    from HighlineReview import Sheet,write_png
    h=Sheet(3,2,512,288)
    for j,theta in enumerate([0,35]):
        for k,d in enumerate((220,400,850)):
            p=polar(d,radians(theta),83)
            def source():
                for m,a,c,b in tris(complete((.06,.445,.615)[k])):
                    raw=palette[m] if m!='pulse'else ('78e9ff','ffab34','fffdbd')[k]
                    yield tuple(bytes.fromhex(raw)),a,b,c
            h.view(3*j+k,source(),sub((0,0,108),p),94,p)
    write_png(HERE/'BeaconRange.png',h.width,h.height,h.pixels)
if __name__=='__main__':
    read();visual()

