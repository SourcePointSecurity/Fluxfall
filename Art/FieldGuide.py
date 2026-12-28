from pathlib import Path
from PIL import Image
d=Path(__file__).resolve().parent
sheet=Image.new('RGB',(1152,576),'#18222e')
for i,t in enumerate([0,1,2,3,4,7,8,9,10,15,16,17,18,19,20,27,28,29]):
    p=d.parent/f'Content/Portraits/Battalion{t}.png'
    a=Image.open(p)
    assert a.mode=='RGBA' and a.size==(576,576)
    x,y,w,h=a.getbbox()
    assert min(x,y,576-w,576-h)>1,(t,x,y,w,h)
    b=a.resize((192,192),Image.Resampling.LANCZOS)
    sheet.paste(b,(i%6*192,i//6*192),b)
sheet.save(d/'FieldGuide.png')
