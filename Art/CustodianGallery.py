"""Offline plates from the Blender CPU renders and native warning coordinates."""
from pathlib import Path
import sys,math
from PIL import Image,ImageDraw,ImageFont
HERE=Path(__file__).resolve().parent
ACTORS=('Ridgehook','The Gnomon','Raincut')
COLORS=('#5ae4bd','#e695ff','#ff9062')
def font(sz):
    for n in ('arialbd.ttf','DejaVuSans-Bold.ttf'):
        try:return ImageFont.truetype(n,sz)
        except OSError:pass
    return ImageFont.load_default()
def lightbox():
    sheet=Image.new('RGB',(2100,1552),'#111621')
    pen=ImageDraw.Draw(sheet)
    for j,n in enumerate(ACTORS):
        x=700*j
        accent=COLORS[j]
        pen.rectangle((x+16,19,x+684,26),fill=accent)
        pen.text((x+36,56),n.upper(),font=font(44),fill='#f7f5e7')
        pen.text((x+36,114),('BELLWEATHER RISE','OCHRE FALLS','NEON NIGHT MARKET')[j],fill=accent,font=font(23))
        for k,f in enumerate([290,331]):
            pic=Image.open(HERE/('Custodian'+n.replace(' ','')+str(f)+'.png')).convert('RGBA')
            pic=pic.resize((654,654),Image.Resampling.LANCZOS)
            y=154+698*k
            pen.rectangle((x+16,y,x+684,y+678),fill=('#1e2a37'if k==0 else '#19212f'))
            sheet.paste(pic,(x+23,y),pic)
            pen.text((x+23,y+642),('GOLD   /   INTERRUPT','WHITE   /   EXPOSED')[k],fill=('#ffd97f' if k==0 else '#80ffed'),font=font(19))
    sheet.save(HERE/'CustodianLineup.jpg',quality=96,subsampling=0)
    sheet.resize((1050,776),Image.Resampling.LANCZOS).save(HERE/'CustodianProof.jpg',quality=90)

def warnings():
    lines=[list(map(float,row.split())) for row in (HERE.parent/'QA/CustodianWarnings.txt').read_text().splitlines()]
    assert set((row[0],row[1]) for row in lines)==set((float(i),float(j))for i in range(3) for j in range(5))
    sheet=Image.new('RGB',(1900,1340),'#111621');pen=ImageDraw.Draw(sheet)
    pen.text((42,28),'PASSAGES    /    FLOOR CUES',fill='#f2f3f8',font=font(42))
    pen.text((42,86),'Looking down from above. Each white dot marks the locked position. The attack comes from the top of the panel.',fill='#b0c8e4',font=font(22))
    ink=['#ffd472','#72ecff','#ff5456','#ca83f9','#86ffc3']
    for j,title in enumerate(('SINGLE','PAIRED','MAJOR ACTIVE','ONE CUT','HEROIC REPLY')):
        x=40+j*368
        pen.text((x+6,146),title,fill='#c4d5f2',font=font(21))
        for i,name in enumerate(('CABLE   /   DIVE','DIAL   /   ECLIPSE','DRAW   /   CROSS')):
            y=190+i*380
            pen.rectangle((x,y,x+345,y+358),fill='#202d3c')
            for n in range(7):
                pen.line((x+22+n*50,y+39,x+22+n*50,y+341),fill='#2a3745')
                pen.line((x+22,y+39+n*50,x+322,y+39+n*50),fill='#2a3745')
            pen.text((x+12,y+9),name,fill=COLORS[i],font=font(15))
            scale=.128 if i==1 else .157 if i!=0 or j not in (2,3) else .126
            def at(a,b):return (x+172+scale*b,y+(218 if i==1 else 240 if scale<.14 else 190)+scale*a)
            for zone,view,a,b,z,c,d,h,t,w in lines:
                if zone!=i or view!=j:continue
                pen.line((*at(a,b),*at(c,d)),fill=ink[int(t)],width=1 if w<=3 else 2 if w<6 else 4)
            u,v=at(0,0)
            pen.ellipse((u-6,v-6,u+6,v+6),fill='#ffffff',outline='#111621',width=2)
    sheet.save(HERE/'CustodianWarnings.png')
if __name__=='__main__':
    if '--warnings'in sys.argv:warnings()
    else:lightbox()
