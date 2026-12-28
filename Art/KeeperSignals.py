"""The Last Signal. Three floating receiver silhouettes, face along minus X."""
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ROOT=next(p for p in HERE.parents if (p/'Content/Models/rifle_mag.tri').exists())
SRC=next(p for p in (HERE,ROOT/'Saved/Aurora/Foundry/Art',ROOT/'Art') if (p/'AuroraForge.py').is_file())
sys.path.insert(0,str(SRC))
import AuroraForge as g
from AuroraForge import box,arc,tube,beam,line,polar,extrusion,A
OUT=HERE.parent/'Content/Models'
NAMES=['bell','needle','wings']
g.PALETTE.update(signal=(255,53,92),honey=(242,174,69),amethyst=(137,93,222),pearl=(235,206,255),bronze=(159,82,32))
def socket(x,metal):
    # High-contrast field. All signal meshes use exactly one runtime-swappable color.
    tube('black',(x+1.3,0,0),8.25,3.6,0,16,'Socket')
    arc(metal,(x-.2,0,0),8.19,6.57,1.14,16,lip=.26)
    arc('signal',(x-.66,0,0),6.06,5.42,.62,16)
    beam('Lens','signal',(x-.57,0,0),(x-2.35,0,0),4.83,3.96,16)
    tube('black',(x-2.4,0,0),2.21,.32,0,10)
    tube('signal',(x-2.74,0,0),1.17,.47,0,9)
def bell():
    g.start('signal_bell')
    # Cast-metal skirt, split along the vertical mold line. Oval in plan.
    def tiers(name,m,levels):
        g.shape(name,m,[[polar((0,0,z),r,j*22.5,0,2)for j in range(16)]for z,r in levels])
    g.transform=lambda p:(.35*p[0],p[1],p[2])
    tiers('Body','bronze',[(-18,22),(-10,17),(9,14.5),(15,12.7),(19,8),(20,6)])
    tiers('Crown','honey',[(11,14.46),(15.5,13.38),(19.52,8.87),(20.47,5.75)])
    tiers('Belt','brass',[(-14,20.8),(-12,20.5),(-9.8,17.89)])
    tiers('Rim','honey',[(-21.31,23.1),(-20.42,24.72),(-17.72,25.1),(-14.06,20.16)])
    tiers('Lip','black',[(-16.8,24.1),(-15.7,22.85)])
    tiers('Reed band','black',[(8,15.41),(10.13,15.21)])
    tiers('Ferrule','honey',[(6.73,15.51),(8.03,15.61)])
    g.transform=lambda p:p
    tube('brass',(0,0,-22.57),2,4.85,2,8)
    beam('Clapper','honey',(0,0,-30),(0,0,-26.98),3.19,6.27,10)
    beam('Clapper','honey',(0,0,-26.98),(0,0,-23.8),6.27,3.26,10)
    arc('honey',(0,0,25.12),7.1,3.73,3.86,14,lip=.56)
    box('black',0,0,20.51,5.31,11.27,3.27,.62)
    for s in [-1,1]:
        for j in range(2):
            y=(10.11+3.6*j)*s
            top=9.06-j*4.77
            tube('brass',(-4.74,y,(top-13.42)/2),1.39,top+13.42,2,8,'Organ pipe')
            beam('Bell mouth','honey',(-4.74,y,top-1.5),(-4.74,y,top+.86),1.32,1.94,8)
            tube('black',(-4.74,y,top+.88),1.29,.19,2,8)
            box('ivory',-6.08,y,top-6.04,.68,.97,6.01)
        for j in range(3):
            box('ivory',-7.35,s*(2.04+4.16*j),-18.87,1.04,2.74,1.43)
    socket(-7.33,'honey')
def needle():
    g.start('signal_needle')
    arc('jade',A,27.21,22.12,3.86,28,lip=.73)
    arc('brass',(-1.75,0,0),27.69,25.89,1.62,28)
    arc('glaze',(-1.94,0,0),23.99,21.97,1.55,28)
    for j in range(16):
        a=j*22.5
        if j%4==0:
            box('brass',*polar(A,27.6,a),4.45,6.21,6.9,.86,rot=(0,0,-a))
            box('black',*polar(A,27.61,a,-2.26),.61,6.07,2.86,rot=(0,0,-a))
            box('ivory',*polar(A,27.28,a,-2.6),.42,4.2,1.31,rot=(0,0,-a))
        else:
            box('ivory',*polar(A,24.89,a,-2.33),.7,2.66,1.14,rot=(0,0,-a))
    for s in [1,-1]:
        g.transform=lambda p:g.spin(p,(0,0,-58 if s==1 else 122))
        extrusion('brass',[(.52,0),(5.44,-7.83),(33.36,0),(5.44,7.83)],-3.22,3.12,0,.88,'Magnetic lance')
        extrusion('glaze' if s>0 else 'jade',[(3,0),(6.21,-6.14),(30.22,0),(6.21,6.14)],-4.93,.66,0,.92)
        extrusion('ivory' if s>0 else 'black',[(5.92,0),(7.22,5.37),(28.9,0)],-5.34,.31,0)
        if s>0:extrusion('ivory',[(23,2.05),(23,-2.05),(31.54,0)],-5.56,.55,0)
        else:
            for j in range(2):box('brass',-5.65,12.11+3.61*j,0,.78,1.57,8.38-1.3*j)
    g.transform=lambda p:p
    socket(-6.59,'brass')
def wings():
    g.start('signal_wings')
    for s in (-1,1):
        def leaf(tag,m,profile,x,d):
            extrusion(m,[(s*y,z) for y,z in profile],x,d,0,.96,tag)
        leaf('Mirror spar','black',[(0,3),(8,11),(16,10),(15,-8),(7,-14),(0,-3)],1,5)
        leaf('Upper reflector','amethyst',[(5,4),(9,14),(23,23),(28,16),(24,6),(13,0)],0,4.65)
        leaf('Upper bevel','brass',[(7,6),(10,13),(22,21.65),(26.84,16),(22.85,6.84),(12,1.78)],-2.53,1.18)
        leaf('Silvered mirror','pearl',[(9,6),(12,13),(21,19.1),(24.96,15.4),(21.7,8.5),(13,3.91)],-3.15,.95)
        leaf('Lower reflector','amethyst',[(6,-7),(12,-4),(29,2),(28,-6),(12,-17)],.65,4.32)
        leaf('Lower bevel','pearl',[(8,-7.22),(26.65,-.52),(26.21,-5.24),(12,-14.6)],-1.77,1.14)
        leaf('Streamers','brass',[(4,-5),(9,-10),(13,-24),(8,-22),(2,-13)],1.6,3.13)
        leaf('Feathers','amethyst',[(5,-9),(8,-12),(11.2,-22),(7,-19)],-.4,1.64)
        for j in range(3):
            line('amethyst',(-3.77,s*(12+j*1.93),7.36+j*3.14),(-3.77,s*(19.21+j*1.91),11.81+j*2.81),.61,6)
        tube('brass',(-3,9*s,-1.52),2.72,4.33,0,10)
        tube('black',(-5.32,9*s,-1.52),1.77,.58,0,8)
        line('brass',(0,s*1.85,5.4),(0,s*4.96,17.31),.84,6)
        tube('pearl',(0,s*4.96,17.31),1.58,2.43,0,8)
    socket(-6.31,'brass')
def build():
    OUT.mkdir(exist_ok=True,parents=True)
    for f in (bell,needle,wings):
        f()
        n='signal_'+f.__name__
        raw=''.join(g.serialized((g.PALETTE[m],a,b,c)for m,a,b,c in g.triangles(g.library[n]))).encode('ascii')
        rows=list(g.deserialize(raw.splitlines()))
        colors={c for c,*_ in rows}
        radius=max(math.sqrt(g.dot(p,p))for c,*vs in rows for p in vs)
        print(n,len(rows),len(colors),round(radius,3),g.bounds(rows),flush=True)
        assert len(colors)<=6 and radius<=35 and len(rows)<=2200
        assert [c for c in colors if c[0]==255]==[g.PALETTE['signal']]
        assert min(g.dot(t,t)for c,a,b,d in rows for t in [g.cross(g.sub(b,a),g.sub(d,a))])>1e-6
        assert max(p[0]for c,*vs in rows if c[0]==255 for p in vs)<0
        (OUT/(n+'.tri')).write_bytes(raw)
        assert b''.join(row+b'\n'for row in g.data(n,OUT))==raw
if __name__=='__main__':build()
