"""Verify card margins and pack the two character portraits and action studies."""
from pathlib import Path
from PIL import Image
ART=Path(__file__).resolve().parent
POR=ART.parent/'Content/Portraits'
if __name__=='__main__':
    size=448,512
    out=Image.new('RGB',(size[0]*2,size[1]*2))
    for k,path in enumerate((POR/'Rill.png',POR/'Orris.png',ART/'RillPursuit.png',ART/'OrrisDischarge.png')):
        src=Image.open(path)
        assert src.mode=='RGBA' and src.size==(1008,1152)
        box=src.getchannel('A').getbbox()
        assert box[0]>8 and box[1]>8 and box[2]<1000 and box[3]<1144,(path,box)
        print(path.name,src.size,box)
        dest=Image.new('RGB',size)
        col=([68,31,49] if not k%2 else [41,35,68])
        for j in range(size[1]):
            a=(j/size[1])
            dest.paste(tuple(round(13+v*(1-a))for v in col),(0,j,size[0],j+1))
        icon=src.resize(size,Image.Resampling.LANCZOS)
        dest.paste(icon,(0,0),icon)
        out.paste(dest,(k%2*size[0],k//2*size[1]))
    out.save(ART/'FireflyGallery.png')
