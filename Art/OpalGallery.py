"""Offline plates from the Blender CPU renders and native warning coordinates."""
from pathlib import Path
import sys,math
from PIL import Image,ImageDraw,ImageFont
HERE=Path(__file__).resolve().parent
ACTORS=('Choirmother','Coralline','Bellfin')
COLORS=('#5ae4bd','#ff905f','#ac9bff')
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
        pen.text((x+36,114),('THE FLOODED THEATRE','CLAW DANCER','SONAR TENDER')[j],fill=accent,font=font(23))
        for k,f in enumerate([290,332]):
            pic=Image.open(HERE/f'Opal{n}{f}.png').convert('RGBA')
            pic=pic.resize((654,654),Image.Resampling.LANCZOS)
            y=154+698*k
            pen.rectangle((x+16,y,x+684,y+678),fill=('#1e2a37'if k==0 else '#19212f'))
            sheet.paste(pic,(x+23,y),pic)
            pen.text((x+23,y+642),('GOLD   /   INTERRUPT','WHITE   /   EXPOSED' if not j else 'IDLE   /   RECOVERY')[k],fill=('#ffd97f' if k==0 else '#80ffed'),font=font(19))
    sheet.save(HERE/'OpalLineup.jpg',quality=96,subsampling=0)
    sheet.resize((1050,776),Image.Resampling.LANCZOS).save(HERE/'OpalProof.jpg',quality=90)
def warnings():
    ink=['#ffad52','#72fff4','#fa686f','#b383ff']
    sheet=Image.new('RGB',(1800,1488),'#111621')
    pen=ImageDraw.Draw(sheet)
    pen.text((40,30),'FLOODED THEATRE     /     TELEGRAPH FOOTPRINTS',fill='#f6f5e7',font=font(35))
    pen.text((40,90),'White dots mark locked positions. Pulses strike in succession from left to right. Last panel shows a cut on the return.',fill='#b1bbd3',font=font(21))
    for j,n in enumerate(['FIRST','RETURN','FINALE','RETURN   /   CUT']):
        pen.text((40+j*445,153),n,fill='#f7f5e7',font=font(23))
    for i,n in enumerate(('RIPTIDE','DUET','REFRAIN')):
        for j in range(4):
            x=40+j*445;y=196+i*425
            pen.rectangle((x,y,x+393,y+397),fill='#202d3c')
            pen.text((x+7,y+6),n.upper(),fill=COLORS[i],font=font(18))
            for h in range(5):
                pen.line((x+46+h*75,y+35,x+46+h*75,y+380),fill='#2a3745',width=1)
                pen.line((x+16,y+55+h*75,x+380,y+55+h*75),fill='#2a3745',width=1)
            def at(a,b):return (x+196+.173*b,y+205+.173*a)
            for row in (HERE/'OpalWarnings.txt').read_text().splitlines():
                k,m,b,x0,y0,z0,x1,y1,z1,hue,width=map(float,row.split())
                if i!=k or m!=(0,1,2,1)[j] or b!=(j==3):continue
                pen.line((*at(x0,y0),*at(x1,y1)),fill=ink[int(hue)],width=1 if width<=3 else 3)
            cx,cy=at(0,0)
            pen.ellipse((cx-7,cy-7,cx+7,cy+7),fill='#ffffff',outline='#111621',width=2)
    sheet.save(HERE/'OpalWarnings.png')
if __name__=='__main__':
    if '--warnings'in sys.argv:warnings()
    else:lightbox()
