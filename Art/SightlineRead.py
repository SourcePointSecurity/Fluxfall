"""Forward visibility test, centered pixel crop for a 94-degree horizontal FOV on 1920x1080."""
from SightlinePose import *
from PIL import Image,ImageDraw,ImageFont
import math
def glimpse(t,n,f,distance=2000):
    k=3;W=202*k;H=154*k
    pix=bytearray(bytes((64,76,91))*(W*H))
    tint(t)
    raw=legacy(t) if n<0 else assembled(t,n,f)
    scale=SCALE[t]
    lens=960*k/math.tan(math.radians(47))
    depth=[-1.]*(W*H)
    eye=[False]*(W*H)
    def project(v):
        x,y,z=v
        inv=1/(distance-x*scale)
        return W/2-y*scale*lens*inv,H/2-(z*scale+85*scale-102)*lens*inv,inv
    front=unit((.75,-.45,.56))
    for m,a,c,b in tris(raw):
        normal=unit(cross(sub(b,a),sub(c,a)))
        if dot(normal,sub((distance/scale,0,102/scale-85),a))<=0:continue
        ring=(project(a),project(b),project(c))
        gain=.54+.64*max(0,dot(normal,front)) if m!='eye' else 1.54
        color=bytes(min(255,int(v*gain)) for v in bytes.fromhex(palette[m]))
        lit=m=='eye' and min(a[2],b[2],c[2])>54 and abs(a[1])<20
        ymin=max(0,math.ceil(min(t[1] for t in ring)))
        ymax=min(H,math.ceil(max(t[1] for t in ring)))
        for y in range(ymin,ymax):
            pts=[]
            for j,(x0,y0,z0) in enumerate(ring):
                x1,y1,z1=ring[(j+1)%3]
                if y0<=y<y1 or y1<=y<y0:
                    p=(y-y0)/(y1-y0)
                    pts.append((x0+(x1-x0)*p,z0+(z1-z0)*p))
            if len(pts)!=2:continue
            (x0,z0),(x1,z1)=sorted(pts)
            if x1-x0<.00001:continue
            for x in range(max(0,math.ceil(x0)),min(W,math.ceil(x1))):
                z=z0+(z1-z0)*(x-x0)/(x1-x0)
                idx=y*W+x
                if z<=depth[idx]:continue
                depth[idx]=z
                pix[idx*3:idx*3+3]=color
                eye[idx]=lit
    im=Image.frombytes('RGB',(W,H),bytes(pix)).resize((W//k,H//k),Image.Resampling.LANCZOS)
    return im,sum(eye)/(k*k)
def main():
    build()
    im=Image.new('RGB',(1578,783),'#111b2b')
    g=ImageDraw.Draw(im)
    def label(x,y,s,size=19,c='#c5d7ea'):
        try:font=ImageFont.truetype('bahnschrift.ttf',size)
        except OSError:font=ImageFont.load_default()
        g.text((x,y),s,fill=c,font=font)
    label(36,22,'SIGHTLINE    /    20 METER READ',32,'#ecf4ff')
    label(903,34,'1920 x 1080     /     94 DEG HFOV     /     1:1 CENTER CROPS',19)
    for u,text in enumerate(('ORIGINAL','CLOSE','MEDIUM','FAR','FAR   /   LOAD','FAR   /   STRIKE')):
        label(227+u*221,107,text,17)
    for t,name in enumerate(NAMES):
        y=151+t*199
        label(37,y+47,'0'+str(t+1),19,'#'+ROLE[t][0])
        label(37,y+75,name.upper(),22,'#ffffff')
        for col,(n,f) in enumerate([(-1,1),(0,1),(1,1),(2,1),(2,107),(2,111)]):
            shot,area=glimpse(t,n,f)
            print(name,n,f,'optic px',round(area,1))
            if n>=0:assert area>=14
            im.paste(shot,(226+col*221,y))
    im.save(HERE/'SightlineRead.png')
if __name__=='__main__':main()
