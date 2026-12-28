"""Lay out transparent Cycles proofs into two labeled art reference sheets.
Run after rendering the six cameras listed in Afterstorm.md. Requires Pillow.
The display typeface is supplied by the OS and isn't bundled.
"""
from pathlib import Path
import sys,os
from PIL import Image,ImageDraw,ImageFont
HERE=Path(__file__).resolve().parent
stage='--qa'in sys.argv
source=HERE.parent.parent/'QA/Gallery' if stage else HERE/'AfterstormGallery'
if stage:assert HERE.parent.name=='Runtime'and HERE.parent.parent.name=='Arsenal'
titles=['Mainspring','Turnstile','Crosstie','Palisade']
captions=['Rack drive     /     Lateral spring','Index chamber     /     Fan and focus','Pulse rail     /     Three contacts','Rotary bore     /     Fan and column']
colors=['#FF774B','#FFBA66','#61D3C9','#D1A6FF']
rows=[['Quarter','Rear','Muzzle'],['Hip','Aim','Load']]
columns=[['QUARTER PROFILE','REAR INSTRUMENT','BARREL ASSEMBLY'],['SHOULDER','SIGHT PICTURE','MAGAZINE EXCHANGE']]
def font(size):
    for path in [Path(os.getenv('WINDIR','/'))/'Fonts/bahnschrift.ttf','DejaVuSans.ttf']:
        try:return ImageFont.truetype(str(path),size)
        except OSError:continue
    return ImageFont.load_default()
def sheet(t):
    w,h,p,g=696,392,42,12
    width,height=2*p+3*w+2*g,4*(h+56)+164
    board=Image.new('RGB',(width,height),'#0C151F')
    pen=ImageDraw.Draw(board)
    def text(x,y,v,n,c='#F4F4F4'):
        pen.text((x,y),v,font=font(n),fill=c)
    text(p,32,'FLUXFALL     /     AFTERSTORM',34)
    text(width-499,39,['01     /     RECEIVER STUDIES','02     /     HAND AND SIGHT STUDIES'][t],22,'#CAD6DF')
    for j,title in enumerate(columns[t]):
        x=p+j*(w+g)
        pen.rectangle((x,89,x+w-1,90),'#35485A')
        text(x,104,title,20,'#8FA8BC')
    for i,name in enumerate(titles):
        y=177+i*(h+56)
        color=colors[i]
        for j,view in enumerate(rows[t]):
            x=p+j*(w+g)
            pen.rectangle((x,y,x+w-1,y+h-1),'#182736')
            f=source/(name.lower()+view+'.png')
            img=Image.open(f).convert('RGBA')
            assert img.size==(1152,648),f
            left,low,right,high=img.getbbox()
            if view=='Quarter':
                assert min(left,low,1152-right,648-high)>10,(name,img.getbbox())
            if view=='Aim':
                assert img.getpixel((576,324))[-1]<32,(name,'blocked lens')
            a=img.resize((w,h),Image.Resampling.LANCZOS)
            board.paste(a,(x,y),a)
        pen.rectangle((p,y-32,p+4,y-9),color)
        text(p+15,y-34,str(i+53)+'     '+name.upper(),24,color)
        text(p+w+g,y-32,captions[i],21,'#DCE2E8')
        text(width-226,y-32,str(448+8*i)+'   -   '+str(455+8*i),21,'#ADC2D4')
    path=HERE/('Afterstorm'+['Receivers','Field'][t]+'.jpg')
    board.save(path,quality=93,subsampling=0,optimize=True)
    print(path.name,width,height,path.stat().st_size)
if __name__=='__main__':
    for n in range(2):sheet(n)
