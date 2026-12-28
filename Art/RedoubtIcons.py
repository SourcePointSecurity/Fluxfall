"""Validate untouched Cycles RGBA output and make a contact sheet. Requires Pillow."""
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
folder=here.parent/'Content'/'Portraits'
sheet=Image.new('RGB',(3*340,2*340),(18,28,41))
for i,key in enumerate(('Turret','Snare','Decoy','Generator','Chest','Console')):
    path=folder/('Watch'+key+'.png')
    with Image.open(path) as img:
        assert img.size==(512,512) and img.mode=='RGBA',key
        img.load()
        alpha=img.getchannel('A')
        a,b,c,d=alpha.getbbox()
        size=max(c-a,d-b)
        assert 400<=size<=422 and min(a,b,512-c,512-d)>39,(key,size,a,b,c,d)
        assert abs(a+c-512)<6 and abs(b+d-512)<6,(key,a,b,c,d)
        hist=alpha.histogram()
        assert hist[0]>90000 and hist[255]>20000
        print(key,'bounds',a,b,c,d,'foreground',round(100*size/512,1),'%')
        # The contact sheet is for artists only. The six runtime PNGs are not edited.
        thumb=img.resize((340,340),Image.Resampling.LANCZOS)
        sheet.paste(thumb,(340*(i%3),340*(i//3)),thumb)
sheet.save(here/'RedoubtProof.jpg',quality=96,subsampling=0)
