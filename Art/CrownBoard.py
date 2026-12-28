"""Review gallery made only from the local Cycles cameras."""
from PIL import Image
from pathlib import Path
here=Path(__file__).resolve().parent
sheet=Image.new('RGB',(1380,790),(19,26,47))
for i in range(5):
    w,h=(690,468)if i<2 else (460,322)
    x,y=(i*w,0) if i<2 else ((i-2)*w,468)
    im=Image.open(here/('CrownStudy%d.png'%i))
    l,t,u,v=im.getchannel('A').point(lambda a:255 if a>=127 else 0).getbbox()
    print(i,l,t,u,v)
    assert min(l,t,im.width-u,im.height-v)>0
    im=im.crop((l,t,u,v));im.thumbnail((w-22,h-26),Image.Resampling.LANCZOS)
    sheet.paste(im,(x+(w-im.width)//2,y+(h-im.height)//2),im)
sheet.save(here/'CrownBoard.png')

