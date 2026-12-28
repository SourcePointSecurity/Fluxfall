from pathlib import Path
from PIL import Image
folder=Path(__file__).resolve().parent
for kind,size in [('hero',(334,396)),('gate',(368,271))]:
    w,h=size
    canvas=Image.new('RGB',(4*w,h),(29,36,54))
    for i in range(4):
        f=folder/('Skyvault_'+kind+str(i)+'.png')
        if not f.is_file():break
        art=Image.open(f).convert('RGBA')
        print(f.name,art.getbbox(),art.size)
        art.thumbnail((w-10,h-10),Image.Resampling.LANCZOS)
        canvas.paste(art,(i*w+(w-art.width)//2,(h-art.height)//2),art)
    else:canvas.save(folder/('Skyvault'+kind.title()+'.png'))

