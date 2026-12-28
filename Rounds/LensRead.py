"""Measure the same projection before and after first-person depth treatment.
Run python Rounds/LensRead.py or pass the path to a folder of 12 captures.
"""
from pathlib import Path
from PIL import Image
import numpy as np
import sys

root=Path(sys.argv[1]) if len(sys.argv)>1 else Path('Previews')
def image(name,classic):
    p=root/('Depth'+('Old' if classic else '')+name+'.png')
    a=np.asarray(Image.open(p).convert('RGB'),dtype=np.float32)
    assert a.shape==(720,1280,3),p
    return a
for name in ('Open','Hip','Aim','Pair','Long','Reset'):
    before=image(name,True)
    after=image(name,False)
    if name in ['Open','Reset']:
        # Compare an area outside the body, the gun and moving enemies.
        d=np.abs(after[185:348,315:561]-before[185:348,315:561])
        print(f'{name:6}  scenery RGB mean absolute difference {d.mean():.3f} / 255')
        assert d.mean()<3.0
        continue
    # Flat, emissive green card. Include sight posts, exclude center aim,
    # lower HUD, button prompts and side chrome. Fixed rectangle in both.
    def pixels(a):
        reference=np.median(a[215:260,364:477],axis=(0,1))
        assert np.linalg.norm(reference-[70,130,86])<9.,reference
        mask=np.max(np.abs(a-reference),axis=2)>18
        mask[320:398,585:695]=False
        return mask[282:565,358:1016]
    b=pixels(before)
    a=pixels(after)
    print(f'{name:6}  exposed equipment pixels {b.sum():>6} to {a.sum():>6}    restored {np.sum(a & ~b):>6}    lost {np.sum(b & ~a):>6}')
    assert a.sum()>b.sum()+250 and np.sum(b & ~a) < .1*b.sum()

