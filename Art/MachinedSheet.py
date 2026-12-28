"""Arrange transparent Cycles plates into a shared color study."""
from pathlib import Path
from PIL import Image, ImageDraw
here=Path(__file__).resolve().parent
sheet=Image.new('RGB',(1440,3*403),'#191f2e')
for i,n in enumerate(('Sniper','Ak','Revolver','Scatter','Coil','Pulse')):
    pic=Image.open(here/f'Machined{n}.png').convert('RGBA')
    x,y=(i%2)*720,(i//2)*403
    ImageDraw.Draw(sheet).rectangle((x+3,y+3,x+717,y+400),fill='#293445'if i%2==0 else '#223243')
    sheet.paste(pic,(x,y-20),pic)
sheet.save(here/'MachinedStudy.jpg',quality=94)
sheet.resize((900,756),Image.Resampling.LANCZOS).save(here/'MachinedSmall.jpg',quality=91)
if (here/'OldAk.png').exists():
    pair=Image.new('RGB',(1440,2418),'#111821')
    for i,n in enumerate(('Sniper','Ak','Revolver','Scatter','Coil','Pulse')):
        for j,ver in enumerate(('Old','Machined')):
            x,y=j*720,i*403
            ImageDraw.Draw(pair).rectangle((x+2,y+2,x+718,y+401),fill='#273445')
            pic=Image.open(here/(ver+n+'.png')).convert('RGBA')
            pair.paste(pic,(x,y-17),pic)
    pair.save(here/'MachinedCompare.jpg',quality=94)
