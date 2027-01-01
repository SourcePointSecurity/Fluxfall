"""Far Shore. Ten new mechanical companions in cm, +X forward, +Y right.

Run python -B Art/ShorePets.py --write to export the game meshes and the
C++ mount table. The Blender scene and the runtime read this same rig.
Only this series is written. The IDs and art for partners 1-10 stay intact.
"""
from pathlib import Path
import sys, math, json, argparse, os
from math import pi,tau,sin,cos,sqrt
from collections import Counter
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT/'Art'))
sys.dont_write_bytecode=True
import DenFigures as d
from DenFigures import X,Y,Z,add,mul,sub
LABELS="Nacre Ora Skip Rasp Chit Flit Pogo Coil Burr Silt".split()
# A small ceramic palette, a second enamel, and a separate LED response per pet.
# Very light colors on the top panels. A dark underside helps read the gait.
SPECS={
 11:('tortoise','0d4053 158676 6fd7ad fde6a3 f6c33f 78ffe8',22,20,14,10,4,15,11),
 12:('jellyfish','392654 8e3e9c da71c3 f9d8eb 83e9fc ffa3ed',0,15,16,12,0,0,0),
 13:('otter','522f2d 985536 e79655 ffe3b3 4cdac9 a7ffc8',23,21,10,10,4,14,10),
 14:('hammerhead','1d325a 23649e 49b5cf e3efff fd9864 72fff8',0,21,10,9,0,0,0),
 15:('fiddler crab','672334 d6413b fc904b fee196 91e3c3 fff5ac',17,13,19,9,6,13,26),
 16:('kingfisher','222953 164a98 3cb9e7 e9faff f58527 89eeff',0,15,9,10,0,0,0),
 17:('mantis shrimp','16313d 106466 87bf46 eded81 fd706c 78f9ec',22,16,10,10,6,11,16),
 18:('nautilus','553143 99404a f3a85e fef1c8 78e0dd 6bfbe9',0,16,11,17,0,0,0),
 19:('iguana','28383e 468a50 a0c65b faedb8 f87535 f7bb52',18,18,11,9,4,12,16),
 20:('ribbon eel','281e46 4b3096 7773df ddd9ff f9c762 91ffff',0,13,7,7,0,0,0),
}
def name(id):return LABELS[id-11].lower()
def palette(id):
    base={k:('fe'+v[2:] if v.startswith('ff') else v)
        for k,v in zip(('slate','hull','glaze','bone','accent','glow'),SPECS[id][1].split())}
    return dict(base,carbon='0a1525',joint='1a2b40',steel='637d8d',polish='c8dce1',
                brass='ba773d',trim='feb668',cue='ff355c',star='fff0ff')
def blob(m,p,r,s=0.83,n=14,k=6):
    d.bead(m,p,r,s,d.lod(n,7),d.lod(k,3),'Enamel')
def rod(m,a,b,r,t=None,n=10):
    d.beam(m,a,b,r,r if t is None else t,d.lod(n,6),'Piston')
def ring(m,p,r,w,depth,plane=0,n=20):
    d.rim(m,p,r,w,depth,d.lod(n,9),plane)
def pivot(p,r,axis=1):
    V=(X,Y,Z)[axis]
    d.hub('joint',p,r,r*.66,d.lod(14,7),V)
    for s in [-1,1]:
        at=add(p,mul(V,r*.35*s))
        ring('trim',at,r*.86,r*.19,r*.21,axis,14)
        d.hub('steel',at,r*.51,r*.32,d.lod(12,6),V)
        if not d.low:
            d.hub('carbon',add(at,mul(V,r*.17*s)),r*.25,r*.09,6,V)
def rivets(x,y,z,r=.38):
    if d.low:return
    for s in [-1,1]:
        d.hub('polish',(x,y*s,z),r,r*.6,8,Z)
        d.hub('carbon',(x,y*s,z+.31*r),r*.46,r*.18,5,Z)
def fin(m,a,b,r,p,q,cross,face='accent'):
    # Chord-shaped feather, three sections with a narrow rounded tip.
    D=d.unit(sub(b,a));U=d.unit(d.cross(D,cross));V=d.cross(D,U)
    def curve(f,w,l):
        return [add(add(a,mul(sub(b,a),f)),add(mul(U,w*cos(tau*i/N)),mul(V,l*sin(tau*i/N)))) for i in range(N)]
    N=d.lod(9,5)
    d.loft('Foil',m,[curve(0,r*.50,p*.68),curve(.29,r,p),curve(.83,q,p*.56),curve(1,q*.38,p*.31)])
    if face:
        rod(face,add(a,mul(V,p*.74)),add(b,mul(V,p*.13)),.68,.19)
def keel(x,y,z,r):
    pivot((x,y,z),r,1)
    for s in (-1,1):
        rod('steel',(x,y+s*.47*r,z),(x+r*1.4,y+s*.54*r,z+.3),.23*r,.13*r)
class Sculpt:
    def __init__(self,i,low=False):
        self.id=i
        self.bones=[]
        self.low=low
        d.low=low
        self.style,_,self.z,self.x,self.y,self.h,self.legs,self.dx,self.dy=SPECS[i]
        self.hull()
        self.face()
        self.crown()
        self.legs_and_feet()
        self.appendages()
        assert len(self.bones)<=40
    def piece(self,key,kind,at,parent=-1,ix=0):
        k='shore_'+name(self.id)+'_'+key+('_lo' if self.low else '')
        d.part(k)
        self.bones.append((k,kind,at,parent,ix))
        return len(self.bones)-1
    def hull(self):
        i,x,y,h=self.id,self.x,self.y,self.h
        self.piece('hull','Hull',(0,0,self.z))
        blob('slate',(0,0,0),(x,y,h),.77,20,8)
        blob('bone',(2,0,-.36*h),(.85*x,.93*y,.74*h),.87,18,6)
        blob('hull',(0,0,1.6),(x*1.025,y*1.018,h*.96),.81,22,8)
        for side in (-1,1):
            blob('glaze',(0,side*y*.65,2.1),(.86*x,y*.45,.75*h),.82,14,6)
            pivot((0,side*y*1.055,1.6),.35*h)
            if not d.low:
                for k in range(3):
                    at=(-x*.35+k*2.35,side*y*1.072,h*.21)
                    rod('steel',at,add(at,(.77,0,h*.28)),.65)
        # Guidance unit is always visible on both sides, for the low-detail cue too.
        blob('joint',(0,0,h+.6),(7,4.2,2.1))
        blob('cue',(1,0,h+1.4),(4.9,2.8,1.8))
        rivets(4,3,h+1.8)
        if i==11:
            blob('slate',(-1,0,6),(21.65,16,11.65),.93,22,9)
            for b in range(11):
                a=tau*b/11
                blob('glaze' if b%2 else 'hull',(-1+17.3*cos(a),13.4*sin(a),9),
                    (6.4,5.52,7.1),.69,12,5)
            blob('bone',(-1,0,13),(14,11,6.7),.79,14,5)
            for b in range(8):
                a=tau*b/8
                p=(-1+9.*cos(a),7.*sin(a),17.5)
                d.hub('slate',p,3.94,1.43,6,Z)
                d.hub('glaze' if b%2 else 'hull',add(p,(0,0,.7)),3.49,1.35,6,Z)
                if not d.low:d.hub('trim',add(p,(0,0,1.43)),.55,.43,6,Z)
            ring('trim',(-1,0,19.69),6,.85,1.3,2)
            blob('cue',(-1,0,19.6),(4.6,4.6,1.9))
        elif i==12:
            blob('slate',(0,0,-3),(18,18,4),.9,22,6)
            ring('cue',(0,0,-3.7),18.4,1.2,.95,2,28)
            blob('hull',(0,0,3.45),(18.2,18.2,13.3),.95,26,10)
            for b in range(10):
                a=tau*b/10
                p=(15.4*cos(a),15.4*sin(a),2)
                blob('glaze' if b%2 else 'bone',p,(4.7,4.7,7.6),.97,10,5)
            for v in range(8):
                a=tau*v/8
                rod('bone',(6.*cos(a),6.*sin(a),16.1),(15.8*cos(a),15.8*sin(a),11.17),.74,.45)
                if not self.low:
                    blob('star',(15.55*cos(a),15.55*sin(a),11.4),(.89,.89,.8),.79,7,3)
            blob('cue',(0,0,15.5),(6,6,2.1))
        elif i==18:
            for s in (-1,1):
                blob('glaze',(-4,s*3,3),(19,10,19),.97,22,8)
                last=None
                for b in range(17):
                    t=tau*1.45*b/16
                    r=15.3-12.5*b/16
                    p=(-4+cos(t)*r,s*(4+9.6*sqrt(1-(r/19)**2)),3+sin(t)*r)
                    if last:rod('trim' if b<11 else 'cue',last,p,1.3,1.25)
                    last=p
                d.hub('cue',(-4,s*13.6,3),2,2,12,Y)
        elif i in (13,16):
            blob('bone',(x*.72,0,-h*.32),(7.3,8.7,8.1))
            for side in (-1,1):
                blob('accent',(9,6*side,2),(6,4,3.8),.97,11)
        elif i in (14,17,19,20):
            for b in range(1 if i==14 else 5):
                p=(-3. if i==14 else -x*.64+b*x*.29,0,h*.92)
                rise=(16 if i==14 else 8 if i==19 else 4)*(1.-b*.105)
                fin('accent' if i!=14 else 'hull',p,add(p,(-4,0,rise)),x*(.31 if i==14 else .17),1.12,.97,Y,'bone')
        if i not in (11,12,18):
            # Shoulder vents, scale borders and countersunk hex screws.
            for side in (-1,1):
                u=side*self.y
                for k in range(3):
                    f=(k-1)*2.98-1.5
                    rod('slate',(f,u*.812,h*.665),(f+1.7,u*.605,h*.942),.82,.87)
                    if not d.low:rod('trim',(f,u*.842,h*.694),(f+1.7,u*.625,h*.966),.29)
                for t in [-1,1]:
                    xp=t*(self.x*.585)
                    d.hub('trim',(xp,u*1.025,3.),1.21,.95,10,Y)
                    d.hub('joint',(xp,u*1.025,3.),.69,1.19,6,Y)
            ring('trim',(0,0,h+1.89),3.8,.73,1.41,2)
    def face(self):
        i=self.id
        joint=(self.x*.92,0,4 if i in (13,16) else .5)
        if i==12:joint=(10,0,-2.7)
        if i==18:joint=(13,0,-6)
        self.head=self.piece('head','Head',joint,0)
        # Recessed ocular housing with two independently shuttered eyes.
        span={11:7.8,12:8.0,13:9.2,14:17,15:10,16:7.8,17:6,18:9,19:7.4,20:6.9}[i]
        h=5.2 if i in (14,15,17,20) else 7
        blob('slate',(3,0,0),(8,span,h),.78)
        blob('bone',(4.9,0,-h*.47),(7.2,span*.86,h*.63),.74)
        blob('glaze',(3,0,h*.46),(8.2,span+.41,h*.75),.8,16)
        blob('carbon',(8,0,.45),(4.3,span*.95,h*.62),.7,16)
        if i==13:
            for s in [-1,1]:
                blob('bone',(11,s*2.45,-1.76),(3.7,3.2,2.67))
                if not d.low:
                    for t in range(3):
                        rod('polish',(13,s*4,-1-t*.5),(13-t,s*(10+t),1-t*2),.18,.07,6)
            blob('joint',(13,0,-.35),(1.86,1.94,1.3))
        elif i==16:
            fin('accent',(9,0,0),(26,0,-2),2.7,1.65,.9,Z,'trim')
            rod('carbon',(10,0,-1.2),(25,0,-2.25),.87,.31)
        elif i in (11,17,18):
            rod('trim',(8,0,-2),(13,0,-2),2.6,1.1)
            ring('cue',(12.6,0,-2),1.5,.46,.85)
        elif i in (14,19,20):
            for s in [-1,1]:
                for t in range(4):
                    y=s*(.92+t*1.49)
                    rod('polish',(10.55,y,-1.5),(11.5,y,-3.35-.41*(t%2)),.64,.125,7)
        else:
            rod('accent',(11,-1.75,-2.6),(11,1.75,-2.6),.57)
        rivets(5,1.5,1.14*h)
        # Machine both sockets on the skull before creating either mobile
        # part. With a single pass the second bezel followed the first eye.
        sockets=[]
        for s in [-1,1]:
            suffix='r' if s>0 else 'l'
            stalk=i in (15,17)
            a=(8.94 if i!=14 else 6.5,s*(span*(.58 if i!=14 else .89)),9.8 if stalk else 1.45)
            if stalk:rod('steel',(5,s*span*.53,2.3),a,1.48,1.07)
            blob('joint',a,(3.68,3.34,3.54),.93)
            ring('trim',add(a,(2.56,0,0)),2.73,.59,.95,0)
            sockets.append((s,suffix,a))
        for s,suffix,a in sockets:
            self.piece('eye_'+suffix,'Eye',add(a,(2.79,0,0)),self.head,s)
            blob('carbon',(0,0,0),(1.35,2.48,2.58),.95)
            blob('cue',(.8,.02*s,.2),(1,1.86,1.84),.91,14,5)
            blob('star',(1.55,-.36,.83),(.39,.59,.54),.95,9,4)
        self.piece('jaw','Jaw',(4.1,0,-h*.69),self.head)
        blob('slate',(2,0,0),(5.76,span*.71,h*.41))
        rod('trim',(6,-span*.4,-.46),(6,span*.4,-.46),.7)
        if i!=16:blob('bone',(6.3,0,-.2),(2,span*.50,1.18))
    def crown(self):
        i=self.id
        for s in (-1,1):
            self.piece('crest_'+('l' if s<0 else 'r'),'Crest',(0,s*(5 if i!=14 else 10),4.2),self.head,s)
            if i in (11,13):
                blob('hull',(-1,s*1.4,1.73),(2.45,3.08,3.75),.98)
                ring('trim',(.77,s*1.48,1.87),2.61,.67,.8)
                blob('accent',(1.1,s*1.46,1.87),(1.27,1.81,2.38))
            elif i in (14,19,16):
                for n in range(3):
                    fin(('accent','bone','hull')[n],(0,0,n*.92),(-6-n*2,s*(2.4+n),1.55+n*2.8),
                        2.32,1.04,.63,Y if i!=14 else Z,'trim' if n==2 else None)
            else:
                tip=(-6 if i not in(15,17) else 6,5*s,8.5 if i!=12 else 5.65)
                rod('trim',(0,0,0),tip,.91,.35)
                blob('glaze',tip,(1.96,1.99,2.24))
                blob('cue',add(tip,(1,0,.35)),(1.6,1.4,1.69))
    def legs_and_feet(self):
        i=self.id
        for n in range(self.legs):
            radius={11:3.55,13:2.55,15:2.18,17:1.97,19:2.26}[i]
            R=radius
            # Runtime solves two links to the planted sole on the actual slope.
            # Vertices use ten cm links for direct length compensation.
            for seg in range(2):
                self.piece(('arm' if not seg else 'shin')+str(n),'Arm' if not seg else 'Shin',(0,0,0),-1,n)
                pivot((0,0,0),R)
                rod('joint',(0,0,0),(10,0,0),R*.69,R*.56)
                rod('glaze' if not seg else 'hull',(1.8,0,0),(6.8,0,0),R*1.17,R*.91)
                ring('trim',(6.61,0,0),R*.96,R*.28,.75)
                if not d.low:
                    for s in [-1,1]:
                        rod('polish',(3,s*R*.91,.2),(8.35,s*R*.62,.2),.41)
            self.piece('sole'+str(n),'Sole',(0,0,0),-1,n)
            if i in (15,17):
                rod('bone',(0,0,1),(3.8,0,-2.58),2.15,.53)
                rod('glaze',(-.76,0,.5),(1.32,0,-.93),2.75,1.65)
            else:
                blob('joint',(1.61,0,-1),(R*1.84,R*1.27,1.68))
                blob('glaze',(.65,0,.37),(R*1.4,R*1.21,1.96))
                for t in [-1,0,1]:
                    rod('bone',(R*.95,t*R*.68,-.52),(R*2.22,t*R*.71,-1.87),1.03,.42)
            pivot((0,0,1.23),R*.76)
    def appendages(self):
        i=self.id
        if i in (11,13,14,16,17,19,20):
            parent=0
            length={11:1,13:4,14:4,16:2,17:4,19:5,20:8}[i]
            for j in range(length):
                radius=(5.4 if i!=14 else 6.8)*(1-.73*j/length)
                L=6.2 if i!=16 else 7.8
                at=(-self.x*.87,0,-1) if j==0 else (-L,0,0)
                parent=self.piece('tail'+str(j),'Tail',at,parent,j)
                rod('joint',(0,0,0),(-L,0,0),radius*.87,radius*.69)
                rod('glaze' if j%2 else 'hull',(-.67,0,0),(-L+.7,0,0),radius,radius*.91)
                ring('trim' if j%2==0 else 'bone',(-1,0,0),radius*1.03,.48,.72)
                if i in (19,20):
                    fin('accent',(-2.,0,radius*.81),(-6.,0,radius+4.7),2.4,1,.65,Y,'bone')
                if j==length-1:
                    if i in (16,17,20,14):
                        for s in [-1,1]:
                            end=(-11,0,11*s) if i==14 else (-14,7*s,1.63)
                            fin('accent' if i!=14 else 'glaze',(-2,0,0),end,4.13,1.2,1.2,Y if i==14 else Z,'bone')
                    else:blob('bone',(-L,0,0),(2.46,radius*.93,radius*.93))
        if i in (12,18):
            for j in range(8):
                theta=tau*j/8
                parent=0
                for k in range(3):
                    at=(cos(theta)*12,sin(theta)*12,-6) if i==12 else (10+4*cos(theta),8*sin(theta),-8+cos(theta)*4)
                    if k:at=(0,0,-7.1)
                    parent=self.piece('cord%d_%d'%(j,k),'Cord',at,parent,j*3+k)
                    r=(1.93-.41*k)
                    rod('glaze' if j%2==0 else 'hull',(0,0,0),(0,0,-7.12),r,r-.33)
                    ring('trim',(0,0,-.82),r+.25,.5,.59,2,12)
                    if k==2:blob('cue' if j%2 else 'bone',(0,0,-7.2),(1.33,1.33,2.1))
            return
        for side in (-1,1):
            suffix='l' if side<0 else 'r'
            if i in (15,17):
                scale=1.28 if i==15 and side==1 else .97
                p=self.piece('palm_'+suffix,'Palm',(8,side*10,.5),0,side)
                pivot((0,0,0),4)
                pt=(11,side*11,4)
                rod('steel',(0,0,0),pt,2.3)
                blob('hull',(8,side*8,2.6),(6.4,5.8,5.2))
                pivot(pt,3.5)
                for b in (-1,1):
                    self.piece('claw_'+suffix+str(int(b>0)),'Claw',pt,p,side*(2 if b==1 else 1))
                    blob('glaze' if b>0 else 'accent',(4.1,0,b*2.86),(7*scale,4.9,4.04))
                    if i==15:
                        rod('bone',(6.4,0,b*3.65),(15.8*scale,0,b*1.16),2.6,.49)
                    else:
                        rod('trim',(6,0,b*3.65),(9.8,0,b*2.1),3.12,2.56)
                        blob('bone',(9.9,0,b*2),(3,4,3.4))
            elif i in (14,16,20):
                parent=self.piece('wing_'+suffix,'Wing',(1,side*self.y*.78,1.2),0,side)
                pivot((0,0,0),2.68,0)
                for b in range(4 if i==16 else 2):
                    fin('glaze' if b%2 else 'hull',(5-b*3.,0,-b*.47),
                        (-b*5+1,(22-b*1.5 if i!=20 else 13-b*1.5)*side,1.-b*.58),4.21,1.27,1.45,Z,'bone')
                if i==16:
                    self.piece('plume_'+suffix,'Plume',(0,side*17,0),parent,side)
                    for n in range(5):
                        fin('hull' if n%2 else 'glaze',(3-n*2.7,0,0),
                            (-n*5,(18.-n)*side,-n*.51),2.8,.74,.85,Z,'accent' if n in (0,4) else 'bone')
            else:
                self.piece('pannier_'+suffix,'Rail',(-6,side*self.y,4),0,side)
                blob('slate',(1,0,0),(8,3.3,3.8),.71)
                rod('brass',(2,0,0),(10,0,0),2.2)
                ring('trim',(9.8,0,0),2.4,.8,.81)
                d.hub('cue',(10.2,0,0),1.59,.53,10,X)
                if i==11:
                    fin('hull',(-1,0,1),(-5,side*6,12),5.3,1.45,1,Y,'accent')
    def badge(self):
        d.part('bond_'+name(self.id))
        ring('brass',(0,0,0),16,2.31,1.63,0,32)
        ring('star',(1,0,0),14.1,1.06,.85,0,32)
        total=self.id-8
        for k in range(total):
            a=(k+.5)*tau/total
            v=(0,cos(a),sin(a))
            rod('glaze',mul(v,2.),mul(v,13.),2.55,1.21)
            blob('accent',mul(v,11.47),(1.7,2.2,2.2))
        blob('trim',(0,0,0),(2.9,6,6))
        blob('star',(2.45,0,0),(1.5,4,4))

def encode(i,key,source):
    sw={k:' '.join(map(str,bytes.fromhex(rgb))) for k,rgb in palette(i).items()}
    def f(value):return f'{value:.3f}'.rstrip('0').rstrip('.') if abs(value)>=.0005 else '0'
    raw=''.join(sw[k]+' '+' '.join(map(f,a+c+b))+'\n' for k,a,c,b in d.tris(source)).encode('ascii')
    assert 1<=raw.count(b'\n')<=9300 and len(raw)<1048576,(key,raw.count(b'\n'),len(raw))
    return raw

def validate(source,key,raw):
    import numpy as np
    q=np.fromstring(raw.decode('ascii'),dtype=np.float64,sep=' ').reshape(-1,12)
    assert np.isfinite(q).all() and abs(q[:,3:]).max()<=160 and (q[:,:3]<=255).all(),key
    coords=q[:,3:].reshape(-1,3,3)
    n=np.cross(coords[:,2]-coords[:,0],coords[:,1]-coords[:,0])
    areas=(n*n).sum(axis=1)
    assert areas.min()>1.e-10,(key,areas.min())
    cursor=0
    for label,mat,vertices,faces in source:
        counts=Counter((f[k-1],f[k]) for f in faces for k in range(len(f)))
        assert all(c==1 and counts[y,x]==1 for (x,y),c in counts.items()),(key,label,mat)
        stop=cursor+sum(len(f)-2 for f in faces)
        assert (n[cursor:stop]*coords[cursor:stop,0]).sum()>1e-7,(key,label,mat,'volume')
        cursor=stop
    assert cursor==len(q)
def emit(write=False):
    h=['// Generated by Art/ShorePets.py. Link lengths are centimetres.']
    offsets=[];registry=[]
    total=0;count=0;byte_count=0
    for i in SPECS:
        d.models.clear()
        master=Sculpt(i);master.badge()
        low=Sculpt(i,True)
        assert len(master.bones)==len(low.bones)
        rows=[]
        for ix,(key,kind,at,parent,value) in enumerate(master.bones):
            assert parent<ix and low.bones[ix][0]==key+'_lo'
            lamp=any(e[1]=='cue' for e in d.models[key])
            assert lamp==any(e[1]=='cue' for e in d.models[key+'_lo']),key
            if kind=='Eye':
                assert max(abs(t) for e in d.models[key] for v in e[2] for t in v)<3.25,key
            rows.append('    {"%s",EPart::%s,{%s},%d,%d,%s},'%(key,kind,','.join(f'{f:.5f}' for f in at),parent,value,str(lamp).lower()))
        h+=['static constexpr FBone Parts%d[]={'%i]+rows+['};']
        _,_,z,x,y,ht,legs,dx,dy=SPECS[i]
        light=','.join(map(str,bytes.fromhex(SPECS[i][1].split()[-1])))
        registry.append('    {Parts%d,%d,%d,%d,%d,%d,%d,%d,{%s}},'%(i,len(master.bones),z,x,y,legs,dx,dy,light))
        a=b=0
        for key,source in d.models.items():
            raw=encode(i,key,source)
            validate(source,key,raw)
            ct=raw.count(b'\n')
            if key.endswith('_lo'):b+=ct
            elif not key.startswith('bond_'):a+=ct
            total+=ct
            byte_count+=len(raw);count+=1
            path=ROOT/'Content/Models'/(key+'.tri')
            if write:
                if not path.exists() or raw!=path.read_bytes():path.write_bytes(raw)
            else:assert path.is_file() and path.read_bytes()==raw,path
        assert b<a*.76 and b>0,(i,a,b)
        print(i,LABELS[i-11],len(master.bones),'joints,',a,'close and',b,'far')
    h+=['static constexpr FShape Forms[]={']+registry+['};','']
    out=ROOT/'Source/Flux/ShorePetShapes.inl'
    raw='\n'.join(h).encode('ascii')
    if write:out.write_bytes(raw)
    else:assert out.read_bytes()==raw
    print('ShorePets PASS rigs=10 meshes=%d triangles=%d bytes=%d'%(count,total,byte_count))
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--write',action='store_true')
    emit(p.parse_args().write)
