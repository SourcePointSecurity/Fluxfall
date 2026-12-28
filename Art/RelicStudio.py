"""Fourteen boss trophies. Authored hard surfaces rendered orthographically with soft glows."""
import sys
sys.dont_write_bytecode=True
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Carillon import *
import Carillon as c
names=['Aegis coil','Storm engine','Phase drive','Echo chamber','Phoenix cell','Blood capacitor','Furnace heart','Wing clasp','Last hammer','Glass pupil','Twin corona','Shell shard','Star wheel','Final chime']
inks=['52ecff','83e1ff','cc63ff','3dfabf','ff9346','ff375b','ff691f','f3fabc','fbb12d','52eced','ff6caa','aff657','78a8ff','ffcd62']
shells=['106b89','155f93','7231b0','176355','bc4018','91213f','b02f0e','cc9b5e','942e18','1f7f85','842c51','53842e','394194','884e19']
def tint(i):
    palette.update(note=inks[i],sun='fff4d3',jade=shells[i])
    if i==13:palette.update(note='ffe289')
def stone(x,y,z,r,n=10):
    lens('ink',(x,y,z),r*1.26,.9*r,n)
    rim('gold',(x+r*.21,y,z),r*1.21,r*.25,r*.45,n)
    lens('note',(x+r*.36,y,z),r,.89*r,n)
    lens('sun',(x+r*.75,y,z),r*.42,.35*r,n)
def rays(k,r,w,h,x=0,m='gold',a0=0):
    for j in range(k):
        a=j*tau/k+a0
        radial(m,x,r,a,0,7,w,h)
def wings(count,x,y,z,span,dh,skin):
    for s in sides:
        for i in range(count):
            a=y-i*1.5;b=z-i*dh
            h=span-i*4
            plate(skin[i%len(skin)],x+i*1.4,7,[(s*a,b-8),(s*a,b+5),(s*(a+h),b+20),(s*(a+h-6),b+6)],'Feather',.81)
            beam('gold',(x+i*1.4+3,s*(a+1),b+3),(x+i*1.4+3,s*(a+h-1),b+19),1.5,.48,6)
def trophy(i):
    part(names[i]);tint(i)
    if i==0:
        plate('night',0,19,[(-31,30),(0,40),(31,30),(27,-14),(0,-42),(-27,-14)],shrink=.82)
        for s in sides:
            path=[(10,0,33),(10,s*28,26),(10,s*24,-11),(10,0,-35)]
            pipe('gold',path,4.2,8)
            pipe('jade',[(12,y*.77,z*.77) for _,y,z in path],3.1,8)
        for j in range(7):
            a=tau*j/7
            radial('stone',16,18,a,0,10,13,11)
        rim('note',(21,0,0),19,4,4,30)
        stone(20,0,0,10)
    if i==1:
        rim('stone',(0,0,0),37,7,12,24)
        rim('note',(7,0,0),32,3,5,24)
        for j in range(3):
            a=j*tau/3
            def blade(m,x,l):
                plate(m,x,7,[(y*cos(a)-z*sin(a),z*cos(a)+y*sin(a)) for y,z in l],shrink=.88)
            blade('jade',9,[(0,0),(4,24),(31,35),(46,20),(31,12)])
            blade('gold',14,[(1,8),(11,23),(39,28),(30,20)])
            blade('note',18,[(0,6),(12,18),(32,22),(19,13)])
        stone(16,0,0,14)
    if i==2:
        for j in range(3):
            a=tau*j/3+pi*.5
            x=2+4*j
            rim('night',(x,0,0),39,9,10,9,0,(a-.91,a+.91))
            rim('gold',(x+5,0,0),38,3,5,9,0,(a-.91,a+.91))
            rim('note',(x,0,0),29,4,7,9,0,(a-.91,a+.91))
            radial('jade',x,34,a,0,15,24,12)
            radial('sun',x+9,34,a,0,4,13,3)
        diamond('jade',1,0,0,33,22,21)
        diamond('stone',12,0,0,25,17,8)
        diamond('note',18,0,0,21,12,8)
        diamond('sun',23,0,0,12,3,4)
    if i==3:
        oculus('night',(0,0,0),[(-24,13),(-17,27),(-4,31),(11,37)],20)
        for x,r in [(-19,22),(-8,30),(4,36),(13,39)]:
            rim('gold',(x,0,0),r,7,7,24)
            rim('jade',(x-2,0,0),r+1,7,3,24)
        for j in range(3):
            rim('note',(13+j*.6,0,0),29-7*j,3,4,24)
        stone(15,0,0,7)
        for s in sides:
            pipe('jade',[(0,18*s,-12),(1,42*s,-15),(1,44*s,17),(3,25*s,28)],4,8)
    if i==4:
        wings(3,0,15,20,26,12,['gold','jade','bronze'])
        diamond('bronze',3,0,0,46,23,15)
        diamond('note',11,0,0,37,19,8)
        diamond('jade',15,0,-4,25,15,7)
        stone(18,0,0,10)
        for s in sides:beam('gold',(8,0,-37),(8,17*s,-19),3.2,1,6)
    if i==5:
        column('jade',[(-32,5),(-13,22),(3,25),(26,14),(36,7)],16)
        for s in sides:
            pipe('gold',[(2,0,-37),(2,s*32,-6),(2,s*31,22),(2,s*16,40)],4,8)
            pipe('stone',[(6,0,-31),(6,s*25,-5),(6,s*21,23),(6,s*10,35)],3,8)
            diamond('note',8,s*16,38,8,6,7)
        for z,r in [(-27,16),(19,20),(28,16)]:hub('gold',(0,0,z),r,6,12,Z)
        diamond('night',23,0,0,28,15,9)
        diamond('note',27,0,0,21,11,7)
        diamond('sun',31,0,0,11,4,3)
    if i==6:
        hub('night',(0,0,0),37,28,8)
        rim('bronze',(9,0,0),41,11,22,8)
        rim('note',(19,0,0),32,9,8,8)
        rays(8,36,14,10,18,'stone',pi/8)
        hub('jade',(22,0,0),22,8,8)
        for j in range(-2,3):
            face('note',27,j*7,0,6,4.6,38-6*abs(j),1.2)
    if i==7:
        wings(4,0,8,17,41,11,['pearl','stone','pearl','gold'])
        rim('gold',(0,0,12),24,4,5,32)
        diamond('bronze',6,0,0,39,16,10)
        diamond('jade',11,0,0,34,14,7)
        stone(15,0,1,11)
    if i==8:
        pipe('night',[(0,-21,-42),(0,18,28)],7,10)
        for k in range(6):
            beam('gold',(0,-21+k*5,-42+9*k),(0,-19+k*5,-38+9*k),8,n=8)
        for s in sides:
            a=(0,9,14);b=(0,9+31*s,14-17*s)
            beam('stone',a,b,16,n=8)
            beam('bronze',add(b,(0,-8*s,4*s)),b,20,19,8)
            beam('note',add(b,(0,-13*s,7*s)),add(b,(0,-9*s,5*s)),18,18,8)
        stone(15,9,14,10)
    if i==9:
        for s in sides:
            pipe('gold',[(0,-46,0),(0,-22,20*s),(0,0,27*s),(0,22,20*s),(0,46,0)],5,8)
            beam('jade',(0,0,19*s),(0,0,39*s),8,1,7)
        stone(1,0,0,20,24)
        diamond('ink',18,0,0,16,6,5)
        lens('sun',(21,-4,6),3,4,8)
    if i==10:
        for k,s in enumerate(sides):
            p=(9*s,13*s,5*s)
            rim('gold',p,27,7,9,24)
            rim('note' if k else 'sun',add(p,(4,0,0)),24,5,6,24)
            for j in range(7):
                a=(j-3)*.5+k*pi+pi
                beam('jade',add(p,polar_x(24,a)),add(p,polar_x(38,a+.18)),5,1,6)
        stone(1,-14,-5,11)
        lens('night',(18,13,5),14,17,20)
    if i==11:
        for j in range(4):
            z=24-j*15
            for s in sides:
                w=38-j*5
                plate(['night','jade'][j%2],j*5,14,[(0,z+14),(w*s,z+1),((w-4)*s,z-16),(0,z-9)],shrink=.82)
                beam('gold',(j*5+7,0,z+11),(j*5+7,s*w,z+1),3,1.5,6)
        diamond('bronze',18,0,0,41,12,9)
        diamond('note',24,0,0,31,7,7)
    if i==12:
        for r,m in [(37,'gold'),(30,'jade'),(24,'gold')]:
            rim(m,(0,0,0),r,4,8,24)
        rays(12,33,12,3,4,'stone')
        rays(4,27,39,8,9,'gold')
        rays(4,24,30,7,8,'jade',pi/4)
        for j in range(4):radial('note',13,33,tau*j/4,0,3,14,4)
        stone(13,0,0,14)
    if i==13:
        crownwork()
        items=models['carillon_bell']
        models[names[i]]=[(l,m,[add((0,0,49),v) for v in vs],fs) for l,m,vs,fs in items]
def polar_x(r,a):return (0,r*cos(a),r*sin(a))
def icons():
    from PIL import Image
    from CarillonStudy import render
    POR.mkdir(exist_ok=True,parents=True)
    out=Image.new('RGB',(980,384),'#132437')
    for i in range(14):
        trophy(i)
        cam=(1,-.36,.25) if i!=13 else (1,-.6,-.31)
        icon=render(names[i],look=cam,N=808,index=i).resize((512,512),Image.Resampling.LANCZOS)
        r=icon.getchannel('A')
        import numpy as np
        y,x=np.ogrid[:512,:512]
        edge=np.clip(np.minimum(np.minimum(x,511-x),np.minimum(y,511-y))/24.,0,1)
        alpha=np.uint8(np.asarray(r)*edge*edge*(3-2*edge))
        icon.putalpha(Image.fromarray(alpha))
        assert not np.any(alpha[[0,-1],:]) and not np.any(alpha[:,[0,-1]])
        assert r.getextrema()==(0,255)
        assert all(v>8 for v in r.point(lambda x: 255 if x>120 else 0).getbbox()[:2])
        icon.save(POR/f'Relic{i+1}.png')
        for side,dy in [(140,0),(50,140)]:
            tile=icon.resize((side,side),Image.Resampling.LANCZOS)
            out.paste(tile,((i%7)*140+(140-side)//2,i//7*192+dy),tile)
    out.save(HERE/'RelicStudy.png')
if __name__=='__main__':icons()
