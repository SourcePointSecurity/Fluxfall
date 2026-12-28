from UndertowStories import *
from UndertowStudy import render,Image,ImageDraw,text
def review():
    build_stories()
    n=len(models)
    im=Image.new('RGB',(1660,552*((n+1)//2)),(10,17,28))
    d=ImageDraw.Draw(im)
    for i,name in enumerate(models):
        x=i%2*830+9;y=i//2*552+8
        d.rectangle((x,y,x+812,y+534),fill=(19,31,46))
        text(d,x+31,y+22,'%02d     /     %s'%(i+44,districts[i].upper()),26,'#'+glows[i//2])
        N=892
        a=render(name,i//2,(1,-.135,.105),N=N,index=i)
        bb=a.getchannel('A').point(lambda q:255 if q>88 else 0).getbbox()
        w,h=bb[2]-bb[0],bb[3]-bb[1]
        f=min(744/w,424/h)
        a=a.resize((round(f*N),round(f*N)),Image.Resampling.LANCZOS)
        left=round(x+406-f*(bb[2]+bb[0])/2)
        top=round(y+295-f*(bb[3]+bb[1])/2)
        crop=(max(0,x-left),max(0,y-top),min(a.width,x+812-left),min(a.height,y+534-top))
        a=a.crop(crop)
        im.paste(a,(left+crop[0],top+crop[1]),a)
    im.save(HERE/'UndertowStories.png')
    if '--small' in sys.argv:im.resize((996,331*((n+1)//2))).save(HERE/'small.png')
if __name__=='__main__':review()
