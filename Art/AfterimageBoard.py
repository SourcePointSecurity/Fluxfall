
"""Small sRGB contact sheet of the actual rendered transparent exports."""
from PIL import Image
from pathlib import Path
d=Path(__file__).resolve().parent
p=d.parent/'Content/Portraits'
a=Image.new('RGB',(1400,400),'#182132')
for i,s in enumerate([p/'Echo.png',d/'EchoPursuit.png',d/'FerrisDischarge.png',p/'Ferris.png']):
    with Image.open(s)as o:
        assert o.size==(1008,1152)and o.mode=='RGBA'
        x,y,u,v=o.getchannel('A').getbbox()
        assert x>0 and y>0 and u<1008 and v<1152
        img=o.resize((350,400),Image.Resampling.LANCZOS)
        a.paste(img,(350*i,0),img)
a.save(d/'AfterimageBoard.png')

