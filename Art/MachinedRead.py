"""Serialized art integrity check. Run after MachinedFrames.py and both pose traces."""
import sys
sys.dont_write_bytecode=True
from MachinedFrames import *
import numpy as np
def inspect():
    build()
    assert len(list(trace()))==540
    total=0
    for i in DATA:
        name=fit.NAMES[i]
        port=vent(i)[0]
        end=fit.geom(name+'_frame')[:,:,0].max()
        palette=0;count=0
        key=name+'_machined_preview'
        assembled=b''
        for n,p,r in placement(i):
            assembled+=''.join(g.serialized(transform(n,p,r))).encode('ascii')
            if not '_machined_'in n:continue
            mesh=np.array([row[1:]for row in transform(n,p,r)])
            assert fit.edges(mesh,port[0],port[2]) is None
            assert mesh[:,:,0].max()<=end
            rows=''.join(g.serialized((g.PALETTE[m],a,b,c)for m,a,b,c in g.triangles(g.library[n]))).encode('ascii')
            assert rows==(OUT/(n+'.tri')).read_bytes()
            colors={row[0]for row in read(n)}
            lights=[c for c in colors if (c[0]>225 and c[1]<65)or(c[2]>220 and c[1]>180 and c[0]<140)]
            assert lights==[g.PALETTE[DATA[i][1]]]
            palette+=len(colors);count+=len(mesh)
        assert palette<=12 and count<=10100
        assert assembled==(OUT/(key+'.tri')).read_bytes()
        for suffix in ('jacket','dial','preview'):
            raw=list(read(name+'_machined_'+suffix))
            v=np.array([row[1:]for row in raw]);a,b,c=v.transpose((1,0,2))
            assert len(v)<=17000 and np.isfinite(v).all() and np.abs(v).max()<92
            assert np.linalg.norm(np.cross(b-a,c-a),axis=1).min()>.0001
            total+=len(raw)
        print(name,count,'extra faces in',palette,'sections, preview',len(raw),'faces, exit clear to',end)
    print('Exact match',total,'faces across all eighteen meshes')
if __name__=='__main__':inspect()
