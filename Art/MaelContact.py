from PIL import Image
from pathlib import Path
root=Path(__file__).resolve().parent
page=Image.new('RGB',(996,928),'#112132')
for i,tag in enumerate(('Kraken78','Hydra78','Kraken157','Hydra225')):
    pic=Image.open(root/('Mael'+tag+'.png'))
    assert pic.mode=='RGBA'
    x,y,u,v=pic.getbbox()
    print(tag,pic.size,(x,y,u,v))
    assert min(x,y,pic.width-u,pic.height-v)>2
    pic.thumbnail((498,464),Image.Resampling.LANCZOS)
    page.paste(pic,(i%2*498+(498-pic.width)//2,i//2*464+(464-pic.height)//2),pic)
page.save(root/'MaelContact.png')
