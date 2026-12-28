"""Flight line and projection proof. Needs Pillow. Angles and joints are the native trace."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from math import tan,floor,ceil
import zlib,sys
sys.dont_write_bytecode=True
from TandemWorks import *
ROLES=('Finch','Cradle')
INK=[(255,103,52),(56,226,195)]
DETAIL=['Split optical beak   /   articulated primary and secondary feathers','Counterrotating lift fans   /   two-stage tow claws and spindle']
def font(size):
    for face in ('bahnschrift.ttf','DejaVuSans.ttf','arial.ttf'):
        try:return ImageFont.truetype(face,size)
        except OSError:pass
    return ImageFont.load_default(size)
def photo(k,n):
    img=Image.open(HERE/('Tandem'+ROLES[k]+n+'.png')).convert('RGBA')
    a,b,c,d=img.getbbox()
    if min(a,b,img.width-c,img.height-d)<2:print('edge',k,n,a,b,c,d,img.size)
    return img.crop((a,b,c,d))
def card(w,h,img,k,fill):
    bg=Image.new('RGB',(w,h),(19,32,44))
    pen=ImageDraw.Draw(bg)
    for y in range(h):
        value=.25+.75*sin(pi*y/h)
        pen.line((0,y,w,y),fill=(int(18+value*9),int(29+value*13),int(41+value*21)))
    for i in range(0,w+1,50):
        step=13 if i%200==0 else 6
        pen.line((i,0,i,step),(63,83,105),1)
        pen.line((i,h-step,i,h),(63,83,105),1)
    img.thumbnail((round(w*fill),round(h*.93)),Image.Resampling.LANCZOS)
    bg.paste(img,((w-img.width)//2,(h-img.height)//2),img)
    return bg
def board():
    sheet=Image.new('RGB',(1680,1290),(11,18,29))
    pen=ImageDraw.Draw(sheet)
    pen.text((40,32),'FLUXFALL    /    TANDEM',(236,243,249),font=font(32))
    pen.text((1640,36),'EXPEDITION     +     AIR SUPPORT      /      01    02',(166,187,202),font=font(19),anchor='rt')
    for i,k in enumerate(ROLES):
        top=92+594*i
        pen.line((40,top,1640,top),fill=(59,82,104),width=1)
        pen.rectangle((40,top+16,46,top+54),INK[i])
        pen.text((62,top+17),k.upper(),INK[i],font=font(34))
        pen.text((238,top+24),DETAIL[i],(194,210,222),font=font(19))
        pen.text((1640,top+24),('01     /     SCOUT','02     /     ENGINEER')[i],INK[i],font=font(21),anchor='rt')
        y=top+72
        sheet.paste(card(862,486,photo(i,'Hero'),i,.94),(40,y))
        pen.text((42,y+491),'Tool extended',(137,164,187),font=font(15))
        for q,n in enumerate(('Flight','Top','Rear','Salute')):
            u=922+364*(q%2);v=y+256*(q//2)
            sheet.paste(card(354,230,photo(i,n),i,.92),(u,v))
            pen.text((u+2,v+233),('Cruise','Plan','Tail','Salute')[q],(137,164,187),font=font(15))
    sheet.save(HERE/'TandemSheet.png')
def rowdata(k,f):
    for row in zlib.decompress((HERE/'TandemTrace.z').read_bytes()).splitlines():
        s=list(map(float,row.split()))
        if s[:2]==[k,f]:return [s[j:j+7] for j in range(10,len(s),7)]
def mesh(k,f):
    joints=rowdata(k,f)
    def world(p,j):
        parent,x,y,z,u,v,w=joints[j]
        pos=add((x,y,z),spin(p,(u,v,w)))
        return world(pos,int(parent))if j else pos
    for j in range(len(NAMES[k])):
        for row in (OUT/(name(k,j)+'.tri')).read_text().splitlines():
            v=row.split();rgb=tuple(map(int,v[:3]))
            yield rgb, [world(tuple(map(float,v[q:q+3])),j)for q in (3,6,9)]
def view(tris,k,distance,yaw):
    focal=960/tan(radians(47))
    def xyz(p):
        x,y,z=spin(p,(0,yaw,0))
        d=distance-x
        return 40-focal*y/d,32-focal*z/d,d
    pixels={}
    for ink,tri in tris:
        (a,b,z),(x,y,w),(l,m,r)=[xyz(p)for p in tri]
        det=(x-a)*(m-b)-(l-a)*(y-b)
        if abs(det)<1e-8:continue
        for i in range(ceil(min(a,x,l)),floor(max(a,x,l))+1):
            for j in range(ceil(min(b,y,m)),floor(max(b,y,m))+1):
                u=((i-a)*(m-b)-(j-b)*(l-a))/det
                v=((j-b)*(x-a)-(i-a)*(y-b))/det
                if min(u,v,1-u-v)<-1e-7:continue
                d=z+(w-z)*u+(r-z)*v
                if (i,j)not in pixels or d<pixels[i,j][0]:pixels[i,j]=(d,ink)
    colors=Image.new('RGB',(80,64),(33,40,55))
    signal=0
    for xy,(_,c) in pixels.items():
        if c[0]==255:
            c=(108,251,244)if not k else (142,251,181)
            signal+=1
        colors.putpixel(xy,c)
    x,y=zip(*pixels)
    w=max(x)-min(x)+1
    print(ROLES[k],distance,yaw,'pixel width',w,'silhouette',len(pixels),'signal',signal)
    assert w>21 and len(pixels)>=100
    return colors
def coverage():
    pic=Image.new('RGB',(1320,1190),(11,18,29))
    d=ImageDraw.Draw(pic)
    d.text((26,19),'30 and 20 m studies     /     94 deg     /     1920 x 1080 pixels     /     4x preview',(221,232,245),font=font(20))
    for k in range(2):
        for i,f in enumerate((30,76)):
            items=list(mesh(k,f))
            y=62+279*(2*k+i)
            for j,(dist,angle) in enumerate([(3000,0),(3000,54),(3000,180),(2000,0)]):
                tiny=view(items,k,dist,angle)
                x=15+j*324
                pic.paste(tiny.resize((320,256),Image.Resampling.NEAREST),(x,y))
                d.text((x+1,y+258),ROLES[k]+('  /  Cruise'if not i else '  /  Deploy')+'     '+str(dist//100)+' m   '+str(angle)+' deg',INK[k],font=font(14))
    pic.save(HERE/'TandemRange.png')
if __name__=='__main__':
    if '--range'not in sys.argv:board()
    if '--board'not in sys.argv:coverage()
