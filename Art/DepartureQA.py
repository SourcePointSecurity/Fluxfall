"""Validate the six text rows in native Lifeline and Outlands operator briefings.

Read-only, no OCR. DeploymentBriefTests verifies the actual strings and state.
This probe looks for blank, clipped, crowded or low-contrast runs of type in the
letterboxed 1280 by 720 canvas. The two mode accents are deliberately distinct.
"""
from hashlib import sha256
from collections import Counter
import numpy as np
from PIL import Image
from WardenCueQA import light

TEXT=(248,252,255)
SOFT=(184,209,229)
ACCENTS={'Outlands':(228,246,149),'Lifeline':(255,162,189)}
ROWS=(
    # FlightDeck caps the slot status at x=323. The Modes shortcut starts at x=339.
    ('save',140,166,338,135,SOFT),
    ('mode',169,199,330,60,None),
    ('heading',216,262,533,128,TEXT),
    ('location',263,294,533,78,SOFT),
    ('goal',295,321,533,95,None),
    ('hint',322,348,533,117,TEXT),
)


def require(ok,why):
    if not ok:
        raise ValueError(why)


def inspect(rgb,mode):
    h,w=rgb.shape[:2]
    u=min(w/1280,h/720)
    left=(w-1280*u)/2
    top=(h-720*u)/2
    x=lambda n:round(left+n*u)
    y=lambda n:round(top+n*u)
    require(u>=1 and mode in ACCENTS and rgb.shape==(h,w,3),'bad mode or viewport')
    out=[]
    prev=0
    for name,a,b,right,span,color in ROWS:
        label=f'{mode} {name} {w}x{h}'
        section=rgb[y(a):y(b),x(30):x(right)]
        ground=np.concatenate((section[:,:x(43)-x(30)],section[:,-(x(9)-x(0)):]),axis=1)
        require(int(ground.max())<=70,label+' entered the gutter')
        bright=np.abs(section.astype('int16')-np.array(color or ACCENTS[mode])).max(axis=2)<13
        yy,xx=np.nonzero(bright)
        require(len(xx)>=span*u*u*.88 and np.ptp(xx)>=u*span,label+' missing text or wrong tint')
        require(0<yy.min() and yy.max()+1<len(section) and np.ptp(yy)>=7*u,
                label+' compressed or touches its vertical edge')
        require(x(47)<=x(30)+xx.min()<=x(58),label+' changed its left edge')
        require(y(a)+yy.min()-prev>=u*4,label+' crowded rows')
        prev=y(a)+yy.max()
        contrast=(float(np.percentile(light(section[bright]),5))+.05)/(float(np.percentile(light(ground),99))+.05)
        require(contrast>=5.5,label+' low contrast')
        out.append(round(contrast,3))
    return min(out)


def measure(path,mode,size,challenge=False):
    require(path.resolve()==path and path.is_file() and not path.is_symlink(),'bad briefing path')
    with Image.open(path) as im:
        require(im.size==size and im.format=='PNG','bad briefing format')
        rgb=np.asarray(im)[:,:,:3]
        result=inspect(rgb,mode)
        if challenge:
            # A valid title for the wrong mode and an incomplete screen must
            # never be silently counted. No frame is modified or re-encoded.
            swapped='Outlands' if mode=='Lifeline' else 'Lifeline'
            for image,key in ((rgb,swapped),(rgb[:size[1]//2],mode)):
                try:inspect(image,key)
                except ValueError:continue
                raise AssertionError('false pass for mismatched operator selection')
    return dict(width=size[0],height=size[1],mode=mode,rows=len(ROWS),
                minContrast=result,sha256=sha256(path.read_bytes()).hexdigest())


def review(rows,sizes,frames):
    expected=Counter((w,h,mode) for w,h in sizes for mode in ACCENTS)
    found=Counter((r['width'],r['height'],r['mode']) for r in rows)
    require(found==expected and len({r['sha256'] for r in rows})==len(rows),'missing or duplicate mode brief')
    for r in rows:
        require(r['rows']==len(ROWS) and 5.5<=r['minContrast']<=21,'invalid briefing legibility')
        if (r['width'],r['height'])==(1920,1080):
            require(r['sha256']==frames[r['mode']+'Brief130.png']['sha256'],'briefing image mismatch')
    return dict(views=len(rows),rows=len(ROWS)*len(rows),worstContrast=min(x['minContrast'] for x in rows))
