"""Check camera framing, aim and image coverage of the ten final Blender renders."""
from PIL import Image
from pathlib import Path
import numpy as np
base=Path(__file__).resolve().parent
def check():
    for weapon in ('Duet','Hailstone'):
        for shot in ('Bench','Detail','Hip','Aim','Load'):
            path=base/f'Glass{weapon}{shot}.png'
            image=Image.open(path)
            w,h=image.size
            assert image.mode=='RGBA' and (w,h)==(1088,612),(path,image.size)
            mask=np.asarray(image.getchannel('A'))>127
            y,x=np.nonzero(mask)
            amount=len(y)/mask.size
            if shot=='Bench':
                margin=min(y.min(),x.min(),h-y.max()-1,w-x.max()-1)
                assert margin>18,(weapon,shot,margin)
            if shot in ['Aim','Hip']:
                # Test the precise center. These studies have no artificial reticle.
                assert not mask[h//2,w//2]
                assert .02<=amount<.35,(weapon,shot,amount)
            if shot!='Detail':assert .02<amount<.56
            print(weapon,shot,f'{100*amount:.1f}% opaque coverage')
if __name__=='__main__':check()

