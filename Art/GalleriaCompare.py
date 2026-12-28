
"""Pair UE capture metadata. No UE launch. --board assembles Blender-generated studies."""
from pathlib import Path
import re,sys
HERE=Path(__file__).resolve().parent
def paired(src,old):
    text=Path(src).read_text(encoding='utf8',errors='replace')
    assert 'Galleria complete PASS classic='+str(int(old))+' views=15' in text
    seen={}
    for shot,descriptor,counts in re.findall(r'Galleria shot=(\w+) (plan=.*?roles=\d+,\d+,\d+,\d+) (sections=\d+ triangles=\d+)',text):
        if shot in seen:raise ValueError('Duplicate view '+shot)
        a,b=map(int,re.findall(r'\d+',counts))
        if old:assert not a and not b
        else:assert 0<a<=84 and 0<b<=100000
        seen[shot]=descriptor
    assert len(seen)==15,len(seen)
    return seen
def compare(art,legacy):
    a,b=paired(art,False),paired(legacy,True)
    for k,v in a.items():assert v==b[k],(k,v,b[k])
    print('PASS | matched 15 views by plan, wave, map/objective hash, RNG state, camera and role population')

def visibility(folder,labels):
    """Check that the artwork is visible in the rendered frame, not just registered."""
    from PIL import Image
    import numpy as np
    for suffix in sorted(labels):
        def pixels(prefix):
            with Image.open(folder/(prefix+suffix+'.png')) as f:
                assert f.size==(1280,720),suffix
                return np.asarray(f.convert('RGB'),dtype=np.int16)
        diff=abs(pixels('Galleria')-pixels('ClassicGalleria')).max(axis=2)
        # Stay clear of the bottom HUD and upper corners. Clock and Triage
        # previously had two decorative panels occupying the same wall.
        center=diff[154:480,345:915]
        near=int((center>52).sum())
        outer=int((diff[65:536,139:1141]>34).sum())
        if suffix in ('Clock','Triage','Sapling','Compressor'):
            assert near>=6500,(suffix,'interior display may be hidden',near)
        else:
            assert near>=1250,(suffix,'no visible relief in center',near)
        assert outer>=8000,(suffix,'too little change on the building',outer)
        print(suffix,near,outer)
    print('PASS | all 15 trade plates visible at the matched camera positions')

def board():
    from PIL import Image
    tile=Image.new('RGB',(1280,4*364),(19,29,37))
    for j,k in enumerate(['Zenith','Kiln','Haven','Arbour']):
        for i,side in enumerate(['Street','Room']):
            m=Image.open(HERE/('Galleria'+k+side+'.png'))
            assert m.size==(768,432)
            tile.paste(m.resize((636,358),Image.Resampling.LANCZOS),(2+i*640,3+j*364))
    tile.save(HERE/'GalleriaBoard.png')
if __name__=='__main__':
    if '--board' in sys.argv:board()
    elif '--pixels' in sys.argv:
        index=sys.argv.index('--pixels')
        compare(*sys.argv[1:index])
        visibility(Path(sys.argv[index+1]),paired(sys.argv[1],False))
    else:compare(*sys.argv[1:])

