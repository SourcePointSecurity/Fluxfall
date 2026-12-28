"""Compose transparent Cycles render passes with original vector title and seasonal light."""
from pathlib import Path
import math,random,sys,os
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageOps
here=Path(__file__).resolve().parent
draft='--draft'in sys.argv
def read(n):return Image.open(here/(n+('Draft'if draft else '')+'.png')).convert('RGBA')
hero=read('Courier');port=read('Canal')
def resize(im,w):
    return im.resize((int(w),int(im.height*w/im.width)),Image.Resampling.LANCZOS)
def logo(dest,x,y,w):
    # Deck's descending split pennant, custom outlined geometric lettering.
    ivory=(243,248,251)
    AQUA=(95,247,230)
    amber=(255,188,83)
    z=w/738
    layer=Image.new('RGBA',(738*5,94*5))
    d=ImageDraw.Draw(layer)
    def poly(points,c=ivory):
        d.polygon([(round(a*5),round(b*5))for a,b in points],fill=c)
    for j in range(3):
        a=23-8*j;b=6+29*j
        poly([(a,b),(108-27*j,b),(104-27*j,b+14),(a+10,b+14),(a+6,b+30),(a-8,b+30)],amber if j==2 else AQUA)
    glyph={
    'F':[(0,84),(0,4),(61,4),(61,19),(17,19),(17,39),(52,39),(52,54),(17,54),(17,84)],
    'L':[(0,4),(17,4),(17,69),(57,69),(57,84),(0,84)],
    'U':[(0,4),(17,4),(17,62),(25,70),(42,70),(50,62),(50,4),(67,4),(67,69),(52,84),(15,84),(0,69)],
    'X':[(0,4),(20,4),(36,30),(52,4),(72,4),(46,43),(73,84),(53,84),(36,57),(19,84),(-1,84),(26,43)],
    'A':[(0,84),(27,4),(48,4),(75,84),(56,84),(51,67),(24,67),(19,84)]}
    i=126
    for c in 'FLUXFALL':
        pts=glyph[c]
        poly([(i+a,b)for a,b in pts])
        if c=='A':poly([(i+28,53),(i+37,23),(i+47,53)],(0,0,0,0))
        i+=max(a for a,b in pts)+12
    glyphs=resize(layer,w)
    dest.paste(glyphs,(int(x),int(y)),glyphs)
    if not draft:layer.save(here/'Brand.png')
def graded(im,black,white):
    t=ImageOps.colorize(im.convert('L'),black,white);t.putalpha(im.getchannel('A'));return t
def make(box):
    W,H=(1600,2200)if box else(2560,1080)
    if draft:W//=2;H//=2
    k=W/(1600 if box else 2560)
    # Coordinates in 496-pixel draft actor units.
    f=(3.52 if box else 3.11)*k
    x,y=(W*.536-f*254,H*.308-f*155)if box else(W*.717-f*254,H*.276-f*155)
    def at(a,b):return (round(x+f*a),round(y+f*b))
    cx,cy=at(258,181)
    rng=random.Random(51)
    im=Image.new('RGB',(W,H))
    u=np.arange(W,dtype='f')
    for j in range(0,H,80):
        v=np.arange(j,min(H,j+80),dtype='f')[:,None]
        r=np.hypot(u-cx,v-cy)/(f*182)
        a=np.clip(1-r*.56,0,1)**1.5
        b=np.clip((v/H-.15)/.62,0,1)
        sky=np.clip(np.array([5,15,32])+a[:,:,None]*np.array([39,182,195])+b[:,:,None]*np.array([19,58,54]),0,255)
        im.paste(Image.fromarray(sky.astype('uint8')),(0,j))
    def ring(a,b,r,col,w=0,t=0,e=360):
        px,py=at(a,b);q=r*f
        box=(px-q,py-q,px+q,py+q)
        brush=ImageDraw.Draw(im,'RGBA')
        if w:brush.arc(box,t,e,col,max(1,int(w*f)))
        else:brush.ellipse(box,col)
    ring(258,181,153,(245,168,76,153),.58)
    ring(258,181,144,(204,247,231,155),1.3,-45,215)
    ring(258,181,126,(255,179,73))
    # Punched atmospheric horizon lines.
    d=ImageDraw.Draw(im,'RGBA')
    for j in range(64):
        t=j/64*math.tau
        r=150 if j%4 else 144
        d.line([at(258+q*math.cos(t),181+q*math.sin(t))for q in (r,156)],(255,236,186,185),max(1,int(f*.61)))
    for j in range(125):
        px=rng.randrange(W);py=rng.randrange(H)
        l=rng.uniform(4,65)*f
        d.line([(px,py),(px+l,py-.33*l)],(163,248,222,rng.randrange(13,58)),max(1,round(f*rng.uniform(.05,.63))))
    def place(p,x,y):im.paste(p,(round(x),round(y)),p)
    for j in range(3):
        backdrop=resize(graded(port,('#296879','#123947','#071628')[j],('#6fb6b3','#28959e','#258590')[j]),W*(.77+.27*j))
        y0=(.485+.134*j if box else .365+.146*j)*H
        for n in (-1,0,1):
            place(backdrop,(n-.16+.19*j)*backdrop.width,y0)
        if j<2:
            # Subtle haze at the skyline separates the three depth planes.
            hz=ImageDraw.Draw(im,'RGBA')
            yy0=y0+backdrop.height*.32
            for hrow in range(max(0,int(yy0)),H):
                val=round(48*min(1,(hrow-yy0)/(.113*H)))
                hz.line([(0,hrow),(W,hrow)],(50,137,156,max(0,val)))
    # Hold a dark quiet area for the campaign title.
    shade=Image.new('L',im.size);d=ImageDraw.Draw(shade)
    for j in range(H if box else W):
        a=max(0,1-j/(H*.28 if box else W*.66));opacity=int(240*(a**(.8 if box else .53)))
        if box:d.line([(0,j),(W,j)],opacity)
        else:d.line([(j,0),(j,H)],opacity)
    im.paste((4,13,28),(0,0,W,H),shade)
    # Echo time afterimage in angular broken bands.
    m=resize(hero,496*f)
    for j in (2,1):
        ghost=graded(m,'#023544','#63eee2')
        alpha=ghost.getchannel('A').point(lambda p:p*(.19/j))
        da=ImageDraw.Draw(alpha)
        for t in range(10):
            p=rng.randrange(alpha.height)
            da.rectangle((0,p,alpha.width,p+rng.uniform(1,19)*f),0)
        ghost.putalpha(alpha)
        place(ghost,x+f*(37*j),y-f*(6*j))
    for r in (32,39,44):ring(128.3,162.56,r,(96,255,247,205),.52,r*31%360,r*31%360+242)
    ring(128.3,162.56,31,(129,254,250),.81)
    place(m,x,y)
    # Warm optics, cold dial. Short elliptical highlights follow the two sources.
    from PIL import ImageChops
    glow=Image.new('RGB',im.size)
    painter=ImageDraw.Draw(glow)
    for px,py,tint,r in [(128.3,162.56,(59,247,227),26),(230.5,167.35,(248,93,20),6)]:
        q,t=at(px,py)
        painter.ellipse((q-r*f,t-r*f,q+r*f,t+r*f),tuple(int(j*.39)for j in tint))
    im=ImageChops.screen(im,glow.filter(ImageFilter.GaussianBlur(11*f)))
    for px,py,tint,r in [(128.3,162.56,(166,255,251),27),(230.5,167.35,(255,154,72),12)]:
        q,t=at(px,py)
        d=ImageDraw.Draw(im,'RGBA')
        for j in range(25):
            l=(j+1)*f*r/19
            d.line([(q-l,t),(q+l,t)],(*tint,14),max(1,round(.57*f)))
        d.ellipse((q-1.31*f,t-1.31*f,q+1.31*f,t+1.31*f),fill=(252,255,234,248))

    d=ImageDraw.Draw(im,'RGBA')
    for j in range(130):
        xx=rng.randrange(W);yy=rng.randrange(H)
        if (box and yy<H*.16)or (not box and xx<W*.46):continue
        if math.dist((xx,yy),(cx,cy))<78*f:continue
        l=rng.uniform(.6,4.1)*f
        d.polygon([(xx,yy),(xx+l,yy-.51*l),(xx+l*.28,yy+.16*l)],(255,194,80,rng.randrange(99,249)))
    if box:
        for j in range(int(H*.17)):
            d.line([(0,H-1-j),(W,H-1-j)],(4,15,28,int(234*(1-j/(H*.17)))))
    dst='Cover' if box else 'Banner'
    if draft:dst+='Draft'
    im.save(here/(dst+'Clean.png'))
    if box:logo(im,W*.071,H*.049,W*.873)
    else:logo(im,W*.053,H*.405,W*.432)
    im.save(here/(dst+'.png'))
def mark():
    # Descending three-bar pennant, redrawn at each size for sharp small icons.
    def stamp(n):
        zoom=4
        dark=(6,18,32)
        surf=Image.new('RGB',(n*zoom,n*zoom),dark)
        brush=ImageDraw.Draw(surf)
        z=zoom*n/128
        for j in range(3):
            x=42-8*j;y=21+28*j
            brush.polygon([(int(a*z+.5),int(b*z+.5)) for a,b in
                [(x,y),(110-22*j,y),(106-22*j,y+16),(x+11,y+16),(x+7,y+29),(x-8,y+29)]],
                (255,188,83)if j==2 else (95,247,230))
        return surf.resize((n,n),Image.Resampling.LANCZOS)
    stamp(1024).save(here/'Pennant.png')
    sizes=[16,24,32,48,64,128,256]
    stamp(256).save(here/'Pennant.ico',sizes=[(n,n)for n in sizes],append_images=[stamp(n) for n in sizes[:-1]])
    stamp(64).save(here/'Pennant64.png')
if __name__=='__main__':
    mark()
    if '--mark' not in sys.argv:
        for b in (False,True):make(b)
