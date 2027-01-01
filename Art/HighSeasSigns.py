"""Reduced front-face triangles for the animated practice-room wall signs."""
import re,sys
from HighSeas import SRC,BOOK
from HighSeasForge import drafts
from shapely import constrained_delaunay_triangles
from shapely.geometry import Polygon

def sign(layers):
    def faces(obj):
        if isinstance(obj,Polygon):
            if not obj.is_empty: yield obj
        else:
            for o in getattr(obj,'geoms',()):yield from faces(o)
    mask=Polygon()
    for c,path,width in reversed(layers):
        surface=Polygon(path).buffer(0).simplify(1.15)
        exposed=surface.difference(mask)
        mask=mask.union(surface.buffer(width,quad_segs=1))
        for part in faces(exposed):
            for t in constrained_delaunay_triangles(part.simplify(.9)).geoms:
                if t.area<3.8:continue
                a,b,d=list(t.exterior.coords)[:3]
                if any(q<0 or q>128 for point in (a,b,d) for q in point):
                    raise ValueError((a,b,d))
                yield [c]+[round(x) for vertex in (a,b,d) for x in vertex]

def check(write=False):
    old=(SRC/'VocationBanner.inl').read_text()
    origin=int(re.search(r'Engraving\[\]=\{[0-9,]+,([0-9]+)',old)[1])
    assert origin==4678
    faces=[]
    offsets=[]
    for (_,name,_,layers,_),c in zip(drafts(),BOOK):
        assert name==c.name
        tris=list(sign(layers))
        assert 12<len(tris)<300
        origin+=len(tris)
        offsets.append(origin)
        faces.append(' // '+name)
        faces.extend(' {'+','.join(map(str,v))+'},' for v in tris)
    files={'Banner':'\n'.join(faces)+'\n','Cuts':' '+','.join(map(str,offsets))+'\n'}
    for tag,body in files.items():
        dest=SRC/f'VocationSeas{tag}.inl'
        if write:dest.write_text(body,encoding='ascii',newline='\n')
        assert dest.read_text()==body,tag
    assert len(offsets)==24
    print('High Seas signs PASS',len(offsets),'signs',origin-4678,'triangles')
if __name__=='__main__':check('--verify' not in sys.argv)
