"""Read back the exact game rows from disk without invoking the exporter."""
import sys
sys.dont_write_bytecode=True
from Triptych import *
total=0
for k in range(6):
    make(k)
    count=0
    sections=0
    for part in ('base','dial'):
        n=name(k,part)
        path=OUT/(n+'.tri')
        total+=path.stat().st_size
        rows=[l.split()for l in path.read_text().splitlines()]
        authored=list(triangles(library[n]))
        assert len(rows)==len(authored)
        for (c,a,b,d),r in zip(authored,rows):
            assert len(r)==12 and tuple(map(int,r[:3]))==palette(k)[c]
            assert max(abs(u-v)for u,v in zip(a+d+b,map(float,r[3:])))<.000501
        count+=len(rows)
        sections+=len(set(tuple(r[:3])for r in rows))
    assert count<=1900 and sections<=12
    print(k,count,'triangles,',sections,'material sections')
print('PASS all 12 references, colors, winding and 3-decimal precision,',total,'bytes')
