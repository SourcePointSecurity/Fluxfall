"""Rivet mechanical inlays and reusable discharge assets. +X forward centimeters."""
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ROOT=next(p for p in HERE.parents if (p/'Content/Models/rifle_mag.tri').exists())
SRC=next(p for p in (HERE,ROOT/'Art') if(p/'AuroraForge.py').is_file())
sys.path.insert(0,str(SRC))
import AuroraForge as g
from AuroraForge import A,X,Y,Z,box,arc,beam,wire,tube,extrusion,polar,panel
OUT=HERE.parent/'Content/Models'
g.PALETTE.update(rivet=(255,53,92),polish=(228,174,91),spent=(165,45,28))
def part(n):g.start('rivet_'+n)
def case(name,r,l,form):
    part(name)
    n=10
    color='spent'if form==2 else 'polish'
    # Deep extractor groove, recessed cup at the base, open neck at the other end.
    b=-l*.5
    tube('brass',(b+.105,0,0),1.06*r,.21,0,n,'Extractor rim')
    tube('brass',(b+.25,0,0),.84*r,.16,0,n)
    tube('steel',(b-.03,0,0),.55*r,.094,0,8,'Primer')
    tube('void',(b-.082,0,0),.21*r,.032,0,6,'Firing pin mark')
    if form==2:
        tube('polish',(b+.65,0,0),r,.72,0,n)
        off=1.01
    else:off=.316
    throat=-b-1.1 if form==1 else -b-.42
    beam('Taper',color,(b+off,0,0),(throat,0,0),r,.96*r,n)
    if form==1:
        beam('Shoulder',color,(throat,0,0),(throat+.48,0,0),.96*r,.67*r,n)
        throat+=.48
        r*=.69
    tube('void',(throat+.018,0,0),r*.83,.062,0,n,'Bore')
    arc(color,((throat-b)*.5,0,0),r*.96,r*.76,-b-throat,n)
def ejects():
    case('short',.625,2.75,0)
    case('rifle',.72,4.86,1)
    case('hull',1.02,6.18,2)
    part('link')
    arc('steel',(0,0,0),.94,.71,1.91,9,0,22,310)
    box('gun',.12,-.83,.15,2.73,.45,1.13)
    box('steel',-.52,-1.35,.2,1.19,1.27,.71)
    part('vapor')
    # Port-space, extending outward along +Y. Narrow chamfered wisps.
    for j in range(4):
        a=90*j
        beam('Ion thread','rivet',polar(A,.41,a,.23,1),polar(A,.91,a+29,3.4+.64*j,1),.07,.19,5)
        beam('Ion thread','rivet',polar(A,.91,a+29,3.4+.64*j,1),polar(A,2.32,a+65,7.8+j,1),.19,.016,5)
    part('valve')
    arc('steel',(0,-.68,0),.91,.54,1.84,10,1)
    arc('steel',(0,.45,0),1.15,.85,.76,12,1,lip=.12)
    arc('rivet',(0,.83,0),.83,.56,.18,12,1)
    for j in range(3):
        arc('brass',(0,.92,0),1.37,1.04,.36,4,1,j*120,j*120+65)
# Centers, measured on exposed left-side castings. Pivot datum is in the track.
BEDS={
5:(1,-3.42,5.44),6:(1,-3.66,5.23),7:(2,-3.33,4.67),
8:(13.48,-5.18,4.44),9:(19.3,-4.16,4.45),10:(18.9,-7.78,4.12),
11:(3,-3.88,5.66),12:(19,-4.52,5.08)}
def bed(i):
    p=BEDS[i]
    part(str(i)+'_rail')
    x,y,z=p
    g.transform=lambda q:g.add(q,p)
    if i in (7,10):
        r=2.02 if i==7 else 2.67
        tube('gun',(0,.52,0),r,1.86,1,16)
        arc('brass',(x,y-.51,z),r+.15,r-.26,.52,18,1,lip=.085)
        tube('void',(0,-.49,0),r-.25,.21,1,16)
        tube('steel',(0,-.82,0),.42,1.13,1,10)
        part(str(i)+'_drive')
        tube('gun',A,r-.49,.37,1,14)
        arc('brass',(0,-.21,0),.68,.31,.2,12,1)
        for j in range(6):
            a=j*60
            q=polar(A,r-1.01,a,-.26,1)
            if i==7:
                tube('brass',q,.4,.24,1,8)
                tube('void',(q[0],-.43,q[2]),.23,.14,1,7)
            else:
                box('brass',*q,1.08,.34,.49,.07,rot=(a-17,0,0))
        tube('rivet',(r-1.01,-.45,0),.21,.14,1,7)
        return
    length=10.36 if i!=11 else 7.68
    h=2.16 if i not in (8,9) else 2.88
    panel('Track','gun',(0,.68,0),X,Z,length,h,2.34,.39)
    panel('Cavity','void',(0,-.48,0),X,Z,length-.72,h-.55,.37,.25)
    for j in range(5):
        box('rivet',length*.36-j*.69,-.709,0,.31,.11,h-.93,rot=(15,0,0))
    for s in [-1,1]:
        box('steel',0,-.59,s*(h*.5-.18),length-.51,.36,.29,.07)
        tube('brass',(s*(length*.5-.42),-.62,0),.35,.33,1,8)
        box('void',s*(length*.5-.42),-.795,0,.38,.079,.093,rot=(21,0,0))
    part(str(i)+'_drive')
    box('gun',0,.62,0,.96,.62 if i==8 else 1.49,.52,.07,label='Interlock')
    if i in (9,12):
        for j in range(4):
            dx=1.56*j-2.34
            box('steel',dx,0,.03,1.09,.72,h-.38,.13,rot=(13,0,0),label='Cooling vane')
            box('gun',dx,-.37,.07,.52,.134,h-1,rot=(13,0,0))
            box('rivet',dx,-.45,.09,.11,.06,h-1.32,rot=(13,0,0))
        box('gun',0,.32,0,6.54,.22,.57)
    else:
        w=3.21 if i!=11 else 2.54
        box('steel',0,.07,0,w,.67,h-.58,.15,label='Cam')
        panel('Grip','gun',(0,-.51,0),X,Z,w-.22,h-.76,.85,.21)
        for j in (-1,0,1):
            box('brass',j*.56,-.959,0,.31,.24,h-.99,.05,rot=(18,0,0))
        if i==5:
            beam('Charging spur','steel',A,(.21,-2.21,-.15),.42,.41,8)
            tube('gun',(.24,-2.07,-.17),.67,1.32,1,10)
            tube('brass',(.24,-2.77,-.17),.45,.18,1,10)
def create():
    g.library.clear()
    ejects()
    for i in range(5,13):bed(i)
    OUT.mkdir(exist_ok=True,parents=True)
    for name,parts in g.library.items():
        raw=''.join(g.serialized((g.PALETTE[m],a,b,c)for m,a,b,c in g.triangles(parts))).encode('ascii')
        (OUT/(name+'.tri')).write_bytes(raw)
        rows=list(g.deserialize(g.data(name,OUT)))
        print(name,len(rows),len({c for c,*tri in rows}))
        assert len(rows)<900 and all(g.dot(q,q)>1e-9 for _,a,b,c in rows for q in [g.cross(g.sub(b,a),g.sub(c,a))])
    print('Rivet Foundry PASS')
if __name__=='__main__':create()
