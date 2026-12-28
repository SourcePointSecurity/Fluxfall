"""Fluxfall Ã¢â‚¬Â¢ House of the Falling Star, mechanical valise. Artwork and game export."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import VaultSource as G
from VaultSource import *

def stair(m,rows,label):
    loft(label,m,[[(x,y,z) for x,y in octo(0,0,sx,sy,k)] for sx,sy,k,z in rows])
def lip(m,a,b,r,w,h,z,title):
    loft(title,m,[[(x,y,k) for x,y in octo(0,0,d,e,r0)] for d,e,r0,k in
       [(a,b,r,z),(a,b,r,z+h),(a-2*w,b-2*w,r-w*.5,z+h),(a-2*w,b-2*w,r-w*.5,z)]],True)
def horizon(m,x,y,z,r,d,n=10):
    hub(m,(x,y,z),r,d,n,Z,'Compass')
def cut(m,x,y,z,r,d,n=8,alpha=0):
    beam(m,(x,y,z),(x+d,y,z),r,n=n,twist=alpha,label='Lock')
def kite(m,x,y,z,w,h,d):
    plate(m,x,d,[(y-w,z),(y,z+h),(y+w,z),(y,z-h)],'Vitreous kite',.86)
def arrow(m,x,y,z,w,h,d):
    for s in sides:
        plate(m,x,d,[(y,z),(y+s*w,z+h),(y+s*w,z+h+1.35),(y,z+1.35)],'Feather')
def star(x,y,z,r):
    cut(ink,x,y,z,r,1.35,8,pi/8)
    cut(gold,x+1.35,y,z,r*.89,.6,8,pi/8)
    cut(amethyst,x+1.95,y,z,r*.75,.45,8,pi/8)
    kite(lamp,x+2.55,y,z+.8,.47*r,.38*r,.4)
    arrow(glint,x+2.55,y,z-.65*r,r*.43,r*.26,.44)
def gilded(x,y,z):
    for k,m in enumerate((ink,bronze,gold,glint)):
        cut(m,x+k*.26,y,z,1.38-k*.25,.33,6)
def base():
    part('case')
    stair(ink,[(48,68,6,.72),(56,76,8,4),(56,76,8,30)],'Armored keel')
    stair(amethyst,[(56.6,76.6,6,3.8),(57.9,77.9,6,8.2),(57.9,77.9,6,28.8)],'Bruised velvet')
    stair(grape,[(58.3,78.3,6,8),(58.3,78.3,6,25),(56,76,6,27.8)],'Enamel')
    lip(bronze,58.6,78.6,6.5,2.2,1.3,5.1,'Patina')
    lip(gold,59.1,79.1,7,1.85,.88,6.32,'Turned welt')
    lip(ink,60.8,80.7,6,4.2,4.75,28.3,'Compression seal')
    lip(gold,61.1,81,6.5,3.9,.86,30.4,'Locking rail')
    lip(lamp,59.9,79.4,6,3.6,1.15,32.97,'Violet seam')
    lip(grape,52,72,6,1.35,2.2,30,'Plush lining')
    horizon(gold,0,0,30,15,.9,16)
    horizon(ink,0,0,30.6,13.85,.92,16)
    rim(lamp,(0,0,31.5),10.3,2,1.15,16,2)
    for k in sides:
        crown(iron,0,k*24.2,30.3,36,13.5,1.1,2.4,'Transit plate')
        crown(bronze,0,k*24.2,31.08,26,9.8,.64,1.4,'Corrugated tray')
        for j in range(-3,4):
            crown(glint if j==0 else ink,j*3.43,k*24.15,31.6,1.94,7.7,.64,.43,'Keying')
    for s in sides:
        for t in sides:
            crown(iron,19.7*s,30*t,3.1,15.4,15.7,6.2,3,'Sabatons')
            beam(gold,(24.5*s,38.4*t,6.8),(28*s,33*t,28.4),1.82,1.33,n=6,label='Corner rail')
            side(ink,19*s,39.25*t,18,8,2,20,2,'Captured post')
            side(gold,19*s,40.47*t,18,4.3,1.2,18,1,'Clavicle')
            for z in (10.8,25.2):
                hub(glint,(19*s,41.27*t,z),1,.55,6,Y,'Rivet')
        side(ink,0,39*s,18.35,30,2,19.7,4,'Grasp socket')
        side(amethyst,0,40.15*s,18.35,26,1.1,16.5,3,'Grasp lining')
        for k in sides:
            hub(bronze,(11*k,41.25*s,21),3.2,4,8,Y,'Handle')
            hub(glint,(11*k,43.4*s,21),1.42,.72,6,Y,'Handle shoulder')
            beam(gold,(11*k,42.6*s,21),(8*k,42.6*s,15),1.22,n=6)
        beam(iron,(-9.4,42.6*s,15),(9.4,42.6*s,15),1.89,n=8)
        side(lamp,0,40.83*s,24,14,.59,1.8,.6,'Slot')
        G.basis=pi if s<0 else 0
        face(ink,29.3,0,18,1.8,59,19.65,4)
        for k in sides:
            plate(iron,30.7,.82,[(8*k,24),(16*k,9),(30*k,9),(30*k,25)],'Side skirting',.9)
            for u in range(3):
                v=13.7+4.6*u
                plate(gold if u==0 else violet,31.28,.52,[(v*k,22),((v+3)*k,22),((v+6.5)*k,15),((v+3.5)*k,15)],'Chevron')
        star(30.15,0,18.88,10)
        G.basis=0
        hub(iron,(-29,s*22,34),3.46,13,10,Y,'Hinge pin')
        hub(gold,(-29,s*22,34),3.6,9.3,10,Y,'Hinge collar')
        hub(glint,(-29,s*28.64,34),2.1,.7,6,Y,'Hinge cap')
        face(ink,31.15,s*23,20,3.5,12.35,13,1.7)
def lid():
    part('lid',anchor['lid'])
    stair(ink,[(55,74,6,34.55),(60,80.1,6,35.2),(60,80.1,6,41.3)],'Clamshell gasket')
    stair(grape,[(60.5,80.4,6,35.85),(60.5,80.4,6,41),(51,71,8,47.1)],'Cloisonne mantle')
    lip(gold,61,81,6.3,.95,1.5,35.56,'Lid rail')
    stair(violet,[(51.4,71.4,8,46.75),(48,68,8,48.3)],'Porcelain')
    lip(gold,48.4,68,8,1.62,.7,48.1,'Gilded crown')
    horizon(ink,0,0,48.6,21,.97,24)
    rim(gold,(0,0,49),20.6,1.37,.95,24,2)
    # Backlit inner compass. Top medallion folds away with the lid.
    horizon(iron,0,0,34.35,17.8,.65,16)
    rim(gold,(0,0,34),16.5,1.2,.75,16,2)
    for j in range(8):
        G.basis=j*tau/8
        crown(lamp,10.75,0,33.76,7.4,2.65,.62,.46,'Ray')
    G.basis=0
    for s in sides:
        for k in sides:
            face(iron,30.3*s,23*k,40.12,1.28,10,6,1.3)
            face(gold,31.1*s,23*k,40,1.15,6.9,3.78,.76)
            side(bronze,14*k,39.35*s,39.5,9,3.3,7.7,1.3)
            side(glint,14*k,41.18*s,39,4,1.1,4,.7)
            beam(gold,(26*s,35*k,39.5),(18*s,28*k,48.3),1.66,1.15,6,label='Corner clasp')
            crown(ink,14.65*s,23.4*k,48.56,9,12,.81,1.37,'Strapped end')
            for q in range(3):
                box(gold if q==1 else glint,14.65*s,(20+3*q)*k,49.1,6-q,1.16,.58,'Ribbon')
        crown(amethyst,0,26*s,48.5,19,10.5,1.12,2.2,'Porcelain')
        crown(gold,0,27*s,49.2,12.5,4.3,.95,1.5,'Catch')
        crown(lamp,0,27*s,49.78,8.8,1.88,.73,.66,'Lamp')
        beam(iron,(-29,s*4,34),(-29,s*15.2,34),3.42,n=10,label='Pivot')
        beam(bronze,(-29,s*5.1,34),(-29,s*12.2,34),3.58,n=10,label='Pivot cap')
        face(iron,30.31*s,0,39.36,1.26,25,4.6,.95)
        face(lamp,31.08*s,0,39.42,.76,18.8,1.7,.55)
        for i in range(5):
            box(glint,-7.9+4*i,24*s,34.27,2.1,6.9,.96,'Tally')
def clasp():
    part('clasp')
    hub(bronze,(1.4,0,0),3.27,11.2,10,Y,'Pivot')
    for s in sides:
        hub(glint,(1.4,s*5.7,0),2.28,.9,8,Y,'Pivot screw')
        hub(ink,(1.4,s*6.2,0),1.04,.37,6,Y,'Pivot center')
    side(gold,2.65,0,9.63,3.34,8.45,24.3,1,'Spring lever')
    face(ink,4.35,0,10,.95,6.8,19.1,1.6)
    face(bronze,5.02,0,10,.7,5,17.66,1)
    face(iron,5.5,0,10,.64,3.2,13,1.2)
    face(glint,5.9,0,16.7,.74,3.9,3.9,.89)
    face(mint,5.96,0,9.35,.64,1.81,6.5,.52)
    cut(iron,4.97,0,1.66,3.45,1.09,8)
    cut(glint,6.06,0,1.66,2.2,.68,6)
    cut(ink,6.74,0,1.66,1.07,.34,6)
def rose():
    part('rose')
    horizon(bronze,0,0,-2.04,8.7,4.7,10)
    horizon(amethyst,0,0,.53,18.8,1.21,20)
    rim(bronze,(0,0,1.42),18.9,1.85,1.35,20,2)
    for i in range(8):
        G.basis=i*pi/4
        m=gold if i%2 else glint
        r=14.9 if i%2 else 17.8
        loft('Wind rose',m,[[(a*s,b*s,z) for a,b in [(2,0),(8,-3.25),(r,0),(8,3.25)]] for s,z in [(1,1.08),(.94,1.96)]])
        G.basis+=pi/8
        crown(lamp,12,0,1.77,7.66,1.57,1.42,.56,'Compass tick')
    G.basis=0
    horizon(ink,0,0,2.04,8.8,1.59,12)
    rim(gold,(0,0,2.96),8.08,1.13,1.09,12,2)
    beam(lamp,(0,0,2.8),(0,0,5.2),6.84,3.5,n=8,label='Sapphire')
def seed():
    part('seed')
    beam(lamp,(0,0,-15),(0,0,2),.54,9,6,label='Heart')
    beam(lamp,(0,0,2),(0,0,13),9,.42,6,label='Crown')
    rim(gold,(0,0,2),11.2,1.37,2.34,12,2)
    for i in range(6):
        G.basis=i*tau/6
        beam(glint,(11,0,1),(6,0,-9),1.24,.4,n=4)
        beam(gold,(11,0,3),(6.8,0,11.65),1.2,.62,n=4)
    G.basis=0
    for s in sides:rim(gold,(0,0,0),18,1.22,1,11,0,(s*pi/2-.99,s*pi/2+.99))
def far():
    part('far')
    crown(ink,0,0,4.5,56,76,9,6,'Keel')
    crown(grape,0,0,18.1,58,78,24,5,'Chassis')
    crown(gold,0,0,6.47,59,79,1.9,6,'Sill')
    crown(iron,0,0,30.3,61,80,5.5,6,'Socket')
    crown(lamp,0,0,33.22,60,79.8,1.5,6,'Seam')
    stair(violet,[(60,80,6,34),(60,80,6,41),(48,68,8,48.3)],'Mantle')
    crown(gold,0,0,35.82,61,81,1.95,6,'Lid rail')
    horizon(bronze,0,0,49.6,19.6,3.25,12)
    horizon(mint,0,0,51.96,8.33,2.6,10)
    for k in sides:
        G.basis=pi if k<0 else 0
        face(ink,29.7,0,18.3,1.95,59,20)
        cut(gold,30.75,0,18.88,9.8,1.35,8,pi/8)
        cut(amethyst,32.1,0,18.88,7.99,.63,8,pi/8)
        kite(lamp,33.09,0,19.68,4.8,4,.81)
        G.basis=0
        face(gold,33.62,23*k,30.2,3.9,9.15,24.4)
        face(ink,35.9,23*k,30.5,1.5,5.78,17)
        side(ink,0,k*39.55,19.3,31,2,19.5)
        side(lamp,0,k*40.82,23.6,14,1.5,2.7)
        for j in sides:side(gold,18.7*j,k*39.84,18.3,4.3,1.7,18)
def build():
    models.clear()
    for make in (base,lid,clasp,rose,seed,far):make()
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for key,prims in models.items():
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(mat))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/('heirloom_'+key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))
if __name__=='__main__':build();write()
