"""Portable reimport, visibility and contact checks for Highline support."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FieldKite import *
from HighlineCheck import Solid,Sheet
def model(name,p=(0,0,0),r=(0,0,0)):
    for c,*tri in deserialize(data(name,DEST)):
        yield c,*(add(p,spin(q,r)) for q in tri)
def kite(pitch):
    yield from model('kite_body')
    for i in range(3):
        p,yaw=hinge(i)
        yield from model('kite_arm',p,(pitch,yaw,0))
def present():
    sheet=Sheet(2,2,540,394)
    sheet.view(0,kite(24),(-1,.64,-.36),origin=(0,0,4),scale=5.3)
    sheet.view(1,kite(-12),(-1,-.49,.64),origin=(0,0,-1),scale=5.3)
    for i,key in enumerate(['tern','briar']):
        sheet.view(i+2,model(key),(1,.25,-.22),origin=(-7,-4.1,3),scale=53)
    from HighlineReview import write_png
    write_png(BASE/'FieldKite.png',sheet.width,sheet.height,sheet.pixels)
def verify():
    for name in [h+'_pin' for h in old]+['tern','briar','kite_body','kite_arm']:
        tris=list(model(name))
        assert tris
        faces=set();volume=0
        for c,a,b,d in tris:
            n=cross(sub(b,a),sub(d,a))
            assert all(math.isfinite(i) for i in a+b+d) and dot(n,n)>1e-10
            volume+=dot(a,n)
            face=tuple(sorted([a,b,d]))
            if not name.endswith('_pin'):assert face not in faces,name
            faces.add(face)
        assert volume>0
        if name.endswith('_pin'):
            assert set(data(name,DEST))<=set(data(name[:-4]))
            assert all(v[2]>0 for _,*tri in tris for v in tri)
        if name in ['tern','briar']:assert len(tris)<400
    for angle in [-12,0,12,24]:
        tri=list(kite(angle))
        assert len(tri)<4200
        radius=max(math.hypot(y,x) for _,*q in tri for x,y,z in q)
        assert radius<39
        print('Field Kite',angle,len(tri),'radius',round(radius,2),bounds(tri))
    for badge in ['tern','briar']:
        badge_tri=list(model(badge))
        bz=bounds(badge_tri)[2]
        assert bz[1]<6 and bz[0]>.6
        pins={v for _,*tri in badge_tri for v in tri}
        for i,n in enumerate(NAMES):
            anchor=Solid(list(deserialize(data(n+'_frame',HANDS))))
            # Check actual signed volume at the mounting tongue and central optical rays.
            probe=[(-6.4,y,3.02) for y in [-.8,-1,-1.34,-1.9,-2.2,-2.57,-3,-3.5,-4]]
            hits=sum(anchor.depth(q)<0 for q in list(pins)+probe)
            assert hits,(badge,n,'missing mount')
            wp_height=18 if i in [5,9,13,20] else 11
            # Shear into ADS space so X rays represent the line from the eye to face center.
            def shear(v):
                x,y,z=v
                return x,y+5.72*(x+38)/29.61,z-(3.13-wp_height)*(x+38)/29.61
            frontdata=list(deserialize(data(n+'_frame',HANDS)))+list(deserialize(data(n+'_action')))
            occluder=Solid([(c,shear(a),shear(b),shear(d)) for c,a,b,d in frontdata if min(a[0],b[0],d[0])<-8.35])
            assert not any(-38<x<-8.35 for x,d in occluder.crossings(0,wp_height)),(n,badge)
            assert all(max(v[2] for v in pins)<z for z in ([17,18] if i in [5,9,13,20] else [10,11]))
        print(badge,'clear ADS on 26 weapons')
if __name__=='__main__':
    verify()
    if '--render' in sys.argv:present()



