"""Validate local output and show the middle 2.45:1 crop at menu scale. Requires Pillow."""
from pathlib import Path
import sys
from PIL import Image,ImageStat
base=Path(__file__).resolve().parent.parent
draft='--proof' in sys.argv
ids=(1,3,4,7,8,9)
canvas=Image.new('RGB',(1000,628),'#0e1525')
for i,n in enumerate(ids):
    f=base/(f'Draft{n}.png' if draft else f'Content/Portraits/Departure{n}.png')
    img=Image.open(f)
    assert img.format=='PNG' and img.mode=='RGB'
    w,h=img.size
    assert (w,h)==((480,192) if draft else (960,384))
    w2=2*int(h*2.45/2)
    lo=(w-w2)//2
    crop=img.crop((lo,0,lo+w2,h))
    tile=crop.resize((470,192),Image.Resampling.LANCZOS)
    canvas.paste(tile,(20+i%2*490,13+i//2*206))
    stat=ImageStat.Stat(tile.convert('L'))
    assert stat.stddev[0]>35 and stat.mean[0]>36
    print(f.name,w,h,'screen Y mean, deviation',round(stat.mean[0],1),round(stat.stddev[0],1),'crop per edge',lo)
canvas.save(base/('Proof.png' if draft else 'Departures.png'))
