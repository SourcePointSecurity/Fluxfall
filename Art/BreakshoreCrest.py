"""Generate six pairs of close-range crest fittings from authored centimetre profiles.

The right side is baked once, the left is mirrored in the renderer. The bright
notches belong to the existing eye and stay attached to its material. Nothing
here supplies collision, targeting, movement or damage data.
"""
from __future__ import annotations

import argparse
import math
from pathlib import Path
import sys

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
DEST=ROOT/'Source'/'Flux'/'BreakshoreCrestData.inl'
ROLES=(
    ('Vanguard',0,'pursuit_ram', 'e74c1c', 'fca63f'),
    ('Lancer',1,'sight_lancer', '8651dd', 'bf9ffe'),
    ('Bulwark',2,'sight_bulwark', 'e08a20', 'ffc449'),
    ('Wisp',3,'slip_wisp', '117d9c', '55cede'),
    ('Hornet',8,'slip_hornet', 'e37214', 'ffd45b'),
    ('Wasp',20,'slip_wasp', '80a924', 'ccec68'),
)
STEEL,SEAL,CHALK,PAINT,RIM,SILVER,LAMP=range(7)
def enamel(i): return ('415575','121930','f9e7c3',*ROLES[i][3:],'94acbb','ff20a0')
def add(a,b): return tuple(i+j for i,j in zip(a,b))
def sub(a,b): return tuple(i-j for i,j in zip(a,b))
def mul(a,s): return tuple(i*s for i in a)
def dot(a,b): return sum(i*j for i,j in zip(a,b))
def cross(a,b):
    x,y,z=a; u,v,w=b
    return (y*w-z*v,z*u-x*w,x*v-y*u)
def unit(a): return mul(a,1/math.sqrt(dot(a,a)))
def centre(points): return tuple(sum(v)/len(v) for v in zip(*points))

class Crest:
    """Closed faceted plates and tapered shafts. UE uses clockwise winding."""
    def __init__(self):
        self.vertices=[];self.faces=[];self.table={}
    def corner(self,p):
        key=tuple(int(round(v*100)) for v in p)
        if key not in self.table:
            self.table[key]=len(self.vertices)
            self.vertices.append(key)
        return self.table[key]
    def tri(self,tone,a,b,c,o):
        # Face order is fixed in the export, including the winding at the cap.
        if dot(cross(sub(c,a),sub(b,a)),sub(a,o))<0:b,c=c,b
        self.faces.append((self.corner(a),self.corner(b),self.corner(c),tone))
    def hull(self,tone,a,b):
        o=centre(a+b)
        for i in range(1,len(a)-1):
            self.tri(tone,a[0],a[i],a[i+1],o)
            self.tri(tone,b[0],b[i],b[i+1],o)
        for i in range(len(a)):
            j=(i+1)%len(a)
            self.tri(tone,a[i],a[j],b[j],o);self.tri(tone,b[j],b[i],a[i],o)
    def rod(self,col,a,b,r,q=None,n=7):
        d=unit(sub(b,a));v=unit(cross(d,(1,0,0) if abs(d[0])<.7 else (0,0,1)));u=cross(v,d)
        rays=[add(mul(v,math.cos(i*math.tau/n)),mul(u,math.sin(i*math.tau/n))) for i in range(n)]
        self.hull(col,[add(a,mul(w,r)) for w in rays],[add(b,mul(w,r if q is None else q)) for w in rays])
    def flank(self,col,y,k,points):
        # Convex section, an X/Z outline extruded across the gimbal.
        self.hull(col,[(x,y,z) for x,z in points],[(x,y+k,z) for x,z in points])
    def visor(self,col,x,k,points):
        self.hull(col,[(x,y,z) for y,z in points],[(x+k,y,z) for y,z in points])
    def pin(self,loc,diam=2.1):
        self.rod(SEAL,loc,add(loc,(0,1.1,0)),diam,n=6)
        self.rod(SILVER,add(loc,(0,1.1,0)),add(loc,(0,1.6,0)),diam*.63,n=6)
    def hub(self):
        self.rod(SEAL,(0,-6,0),(0,6,0),6.5,7.2,10)
        self.rod(STEEL,(0,5.8,0),(0,9,0),6.7,6.2,10)
        self.rod(RIM,(0,8.9,0),(0,9.7,0),4.7,4.3,8)
        self.rod(SEAL,(0,9.65,0),(0,10,0),3.4,3.2,8)
        self.rod(CHALK,(0,10,0),(0,10.4,0),1.7,n=6)
    def verify(self):
        assert len(self.faces)<480 and len(self.vertices)<650
        assert len(self.faces)>230
        counts=[0]*7
        for a,b,c,tone in self.faces:
            counts[tone]+=1
            p,q,r=[self.vertices[k] for k in (a,b,c)]
            assert 0<=tone<=LAMP and all(abs(x)<6000 for point in (p,q,r) for x in point)
            assert any(cross(sub(q,p),sub(r,p)))
            if tone==LAMP:
                assert all(0<u<2600 and 250<=v<=1600 and 250<=w<=2300 for u,v,w in (p,q,r))
        assert min(counts)>0 and counts[LAMP]<=24,counts

def fitting(i):
    b=Crest(); b.hub()
    if i==0:
        # Segmented ram. The final bright tooth leans forward at contact.
        centres=[(0,0,1),(-6,5,13),(-4,11,23),(6,15,31),(17,17,34),(25,17,32)]
        for j,tone in enumerate((STEEL,PAINT,PAINT,RIM,CHALK)):
            p,q=centres[j:j+2];r=7.3-j*1.1
            b.rod(tone,p,q,r,.42 if j==4 else r-1,n=8)
            if j>0:b.rod(SEAL,p,add(p,mul(sub(q,p),.12)),r+.5,r+.15,n=8)
        b.flank(PAINT,2,3,[(-12,-7),(2,-7),(12,0),(1,4),(-12,-3)])
        b.pin((-7,5,-4),1.5)
        b.visor(LAMP,19.4,.6,[(4,17),(6,20),(12.1,20),(10,17)])
    elif i==1:
        # A split charging fork on two brass runners.
        b.flank(SEAL,1,6,[(-8,3),(3,-3),(10,3),(6,13),(-9,19)])
        for j in range(2):
            x=-8+11*j;h=32+8*j
            b.rod(SILVER,(x,5,7),(x+1,6,h),2.3,1.8)
            b.flank(PAINT,2,7,[(x-3,13),(x+4,9),(x+5,h-3),(x-2,h+4)])
            b.flank(RIM,9,.9,[(x-2,14),(x+2,12),(x+3,h-4),(x-1,h)])
            b.rod(CHALK,(x+1,5,h-3),(x+2,5,h+5),1.7,.85)
        b.rod(STEEL,(-5,3,8),(9,3,8),1.8)
        b.pin((-5,7,9),2.4)
        b.visor(LAMP,19.4,1,[(6.3,5),(11,8),(12,14),(9,12)])
    elif i==2:
        # A slatted cheek shield, backed by an exposed hydraulic piston.
        b.rod(SEAL,(-4,6,-8),(-4,6,10),4)
        b.rod(SILVER,(-4,6,8),(-4,6,21),2.5)
        b.rod(RIM,(-4,6,17),(-4,6,23),3.8,3.1)
        b.visor(STEEL,7,6,[(-3,-10),(9,-12),(13,-6),(13,15),(7,20),(-3,15)])
        b.visor(PAINT,12,3,[(-4,-9),(6,-10),(10,-6),(10,13),(4,17),(-4,14)])
        for z in (-5,1,7):
            b.visor(SEAL,15,1,[(-1,z),(7,z-1),(7,z+2),(-1,z+3)])
            b.visor(CHALK,16,.6,[(0,z+.5),(6,z),(6,z+1),(0,z+2)])
        b.visor(LAMP,19.9,1,[(6,15),(14,15),(14,18),(7,18)])
    elif i==3:
        # A long rudder and a shorter trailing tab, both swept outward.
        b.flank(PAINT,2,5,[(-12,-4),(5,-2),(-2,10),(-17,14)])
        b.visor(STEEL,-8,5,[(2,5),(24,8),(30,16),(9,15)])
        b.visor(PAINT,-4,4,[(9,12),(28,14),(34,28),(12,20)])
        b.visor(RIM,0,1,[(15,15),(28,19),(31,24),(16,19)])
        b.visor(SILVER,-5,6,[(10,8),(30,7),(40,14),(31,15)])
        b.rod(CHALK,(-3,30,16),(-3,34,27),1.4,1.2)
        b.pin((-8,7,4));b.pin((-4,7,6),1.5)
        b.visor(LAMP,19.4,1,[(6,17),(13,20),(12,16),(8,14)])
    elif i==4:
        # Six indexed cups on a zone emitter. One ivory cam marks its phase.
        b.rod(SEAL,(0,1,0),(0,7,0),12.8,13.5,12)
        for k in range(6):
            a=(k+.5)*math.tau/6
            p=(10.5*math.cos(a),6.5,10.5*math.sin(a))
            b.rod(CHALK if k==0 else PAINT,p,add(p,(0,4,0)),4.2,3.8,6)
            b.rod(STEEL,add(p,(0,4,0)),add(p,(0,4.8,0)),2.1,n=5)
        b.flank(RIM,2,5,[(-3,11),(-14,7),(-19,24),(-15,26)])
        b.flank(SILVER,3,3,[(-15,24),(-19,22),(-21,32)])
        b.visor(LAMP,23.7,.8,[(4,5),(10,6),(11,9),(6,8)])
    else:
        # Bright parallel bars over hooked triple-shot prongs.
        b.flank(STEEL,2,6,[(-10,-5),(0,-9),(18,-7),(21,3),(1,7)])
        b.flank(PAINT,4,5,[(5,4),(16,-7),(28,-6),(31,0),(21,6)])
        b.flank(RIM,9,.8,[(8,3),(14,-2),(28,-3),(28,-1),(20,3)])
        b.rod(SEAL,(27,6,-4),(33,7,-11),4.1,3.4)
        b.rod(CHALK,(33,7,-11),(39,10,-24),3.7,.65)
        for x in (-10,-5,0):
            b.rod(SILVER,(x,3,3),(x-6,5,14),1.9,1.3)
        b.pin((18,9,0));b.pin((23,9,-1))
        b.visor(LAMP,21.8,1,[(5,7),(10,6),(13,10),(10,10)])
    b.verify()
    return b

def native():
    rows=['// Rebuild with python -B Art/BreakshoreCrest.py --write. All positions are 0.01 cm.']
    for i,(label,_,_,_,_) in enumerate(ROLES):
        body=fitting(i)
        for kind,data in (('Point',body.vertices),('Face',body.faces)):
            rows.append(f'static constexpr F{kind} {label}{kind}s[]={{')
            for j in range(0,len(data),6):
                rows.append('    '+''.join('{'+','.join(map(str,line))+'},' for line in data[j:j+6]))
            rows.append('};')
    rows.append('static constexpr FKit Kits[]={')
    for i,(label,*_) in enumerate(ROLES):
        rows.append('    {'+f'{label}Points,{label}Faces,UE_ARRAY_COUNT({label}Faces),'+
                    '{'+','.join('0x'+s for s in enamel(i))+'}},')
    rows.append('};')
    return ('\n'.join(rows)+'\n').encode('ascii')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--write',action='store_true')
    args=p.parse_args()
    raw=native()
    if args.write:DEST.write_bytes(raw)
    assert DEST.read_bytes()==raw
    print('BreakshoreCrest PASS',len(raw),'bytes. Six mirrored pairs (triangles each)')
    for i,(label,*_) in enumerate(ROLES):
        print(label,2*len(fitting(i).faces))
