"""Filigree | audit alpha, preview game-scale silhouettes, compare turnarounds."""
from pathlib import Path
import sys
from PIL import Image, ImageStat
ROOT=Path(__file__).resolve().parent.parent
QA=ROOT/'QA'
QA.mkdir(exist_ok=True)
draft='--proof'in sys.argv
spin='--spin'in sys.argv
little='--small'in sys.argv
n=77 if little else 189 if not spin else 126
sz=172 if spin else 230 if draft else 740
cols=6 if not spin else 12
rows=4 if not spin else 8
sheet=Image.new('RGB',(cols*n,rows*n),'#09132b')
source=QA if spin or draft else ROOT/'Content/Portraits'
for i in range(24):
    for j,v in enumerate([-20,52,131,203] if spin else [None]):
        tag=f'Spin{i}_{v}' if spin else f'Proof{i}' if draft else f'Inlay{i}'
        path=source/(tag+'.png')
        if draft and not path.exists():continue
        im=Image.open(path)
        assert im.format=='PNG' and im.size==(sz,sz)and im.mode=='RGBA'
        a=im.getchannel('A')
        lo=a.getbbox()
        assert lo and a.getextrema()==(0,255)
        x0,y0,x1,y1=lo
        d=min(x0,y0,sz-x1,sz-y1)
        area=ImageStat.Stat(a).mean[0]/255.
        lum=ImageStat.Stat(im.convert('L'),a)
        print(tag,'border',d,'coverage',round(area,3),'L',round(lum.mean[0],1),round(lum.stddev[0],1))
        assert d>=sz*.043,(tag,d)
        if not spin:assert .13<area<.84 and lum.stddev[0]>31
        if spin:
            row=i//3;col=4*(i%3)+j
        else:col,row=divmod(i,4)
        im=im.resize((n-4,n-4),Image.Resampling.LANCZOS)
        sheet.paste(im,(col*n+2,row*n+2),im)
sheet.save(QA/('Views.png' if spin else 'Small.png' if little else 'Draft.png' if draft else 'Inventory.png'))
