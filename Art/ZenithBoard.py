"""Contact sheet and CPU coverage counts for one reference camera."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from math import tan,floor,ceil
import zlib,sys
sys.dont_write_bytecode=True
from ZenithInsignia import *
FONT=ImageFont.load_default(size=16)
def contact():
    sheet=Image.new('RGB',(828,3*426),(16,26,49));pen=ImageDraw.Draw(sheet)
    for i,(p,label) in enumerate(zip(('Ward','Breach','Spent'),('PROTECTED   /   close, critical, spell','EXPOSED   /   3.6-second opening','CRACKED   /   asymmetric rest'))):
        q=Image.open(HERE/('Zenith'+p+'.png')).convert('RGB').resize((828,388),Image.Resampling.LANCZOS)
        sheet.paste(q,(0,426*i+38))
        pen.text((19,426*i+10),label,(212,237,255),font=FONT)
    sheet.save(HERE/'ZenithStages.png')
SOURCE=next(q/'Content/Models' for q in HERE.parents if (q/'Content/Models/batt_monk_near_head.tri').is_file())
PREFIX=['sight_bulwark','batt_harvester','batt_monk']
NAMES='thigh thigh upper upper torso'.split()
SCALE=[1.22,.98,1.07]
def read(n,k):
    for row in ((OUT if n.startswith('zenith_')else SOURCE)/(n+'.tri')).read_text().splitlines():
        v=row.split()
        yield tuple(map(int,v[:3])),[tuple(map(float,v[q:q+3]))for q in (3,6,9)]
def shift(q,t):
    return add(t[:3],spin((q[0],q[1],q[2]*t[6]),t[3:6]))
def view(k,f,h):
    s=SCALE[k]
    focal=960/tan(radians(47))
    def xyz(p):
        x,y,z=p
        d=3000-s*x
        return 72-y*s*focal/d,82+(166-(85+z)*s)*focal/d,d
    pixels={}
    def tri(ink,key,pts):
        (a,b,z),(x,y,w),(l,m,r)=pts
        det=(x-a)*(m-b)-(l-a)*(y-b)
        if abs(det)<1e-8:return
        for i in range(ceil(min(a,x,l)),floor(max(a,x,l))+1):
            for j in range(ceil(min(b,y,m)),floor(max(b,y,m))+1):
                u=((i-a)*(m-b)-(j-b)*(l-a))/det
                v=((j-b)*(x-a)-(i-a)*(y-b))/det
                if min(u,v,1-u-v)<-1e-7:continue
                d=z+(w-z)*u+(r-z)*v
                if (i,j)not in pixels or d<pixels[i,j][0]:pixels[i,j]=(d,key,ink)
    for j,n in enumerate(NAMES):
        t=h[13+j*7:20+j*7]
        for c,pts in read(PREFIX[k]+'_far_'+n,k):
            tri(c,0,[xyz(shift(p,t))for p in pts])
    for j in range(3):
        if j:
            x,y,z,r=h[5+4*(j-1):9+4*(j-1)]
            t=(x,y,z,0,0,r,1)
        for c,pts in read(name(k,j),k):
            glow=c[0]==255
            if glow:c=tuple(bytes.fromhex([LIGHT[k],'f3ffdb','96412e'][int(h[3])]))
            tri(c,1+int(glow),[xyz(shift(shift(p,t)if j else p,h[41:48]))for p in pts])
    colors=Image.new('RGB',(144,144),(23,34,47))
    for xy,(_,key,c) in pixels.items():colors.putpixel(xy,c)
    visible=sum(key>0 for _,key,_ in pixels.values())
    cues=sum(key==2 for _,key,_ in pixels.values())
    print(FAMILIES[k],f,'harness pixels',visible,'explicit cue pixels',cues)
    assert visible>=200 and cues>=20
    return colors
def sheet():
    img=Image.new('RGB',(894,980),(15,19,30))
    pen=ImageDraw.Draw(img)
    pen.text((14,14),'30 m    /    FAR RIG     /     94 deg horizontal field of view     /     1920 x 1080     /     2x pixel study',font=FONT)
    poses={}
    for row in zlib.decompress((HERE/'ZenithTrace.z').read_bytes()).splitlines():
        h=list(map(float,row.split()))
        if h[1]==2:poses[int(h[0]),int(h[2])]=h
    for i,f in enumerate([7,73,150]):
        y=48+i*309
        for k in range(3):
            v=view(k,f,poses[k,f])
            img.paste(v.resize((288,288),Image.Resampling.NEAREST),(7+296*k,y))
        pen.text((10,y+288),('PROTECTED','EXPOSED','CRACKED')[i],font=FONT)
    img.save(HERE/'ZenithRead.png')
if __name__=='__main__':
    sheet()
    if '--study' not in sys.argv:contact()
