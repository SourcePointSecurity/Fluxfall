"""Verify the Vega operator preview in both native LaunchGate briefing captures.

python -B Art/HangarFraming.py --group Shore29 --challenge

The HUD is centered on a 1280 by 720 canvas. Locate its roster, frame corners,
selector and nameplate first. Measure the actual figure independently of the
camera code, using its warm armor, illuminated trim and blue platform crest.
The checks read PNGs only. Challenges alter point samples in memory.
"""
import argparse
from collections import Counter
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import re

import numpy as np
from PIL import Image

VISUALS=Path(__file__).resolve().parents[1]/'Saved/Verification/Visuals'
SIZES=((1280,720),(1600,900),(1920,1080),(1600,1200),(1680,720))
MODES={'Outlands':(228,246,149),'Lifeline':(255,162,189)}

# In model space, the crown is y=124 and the platform medallion is y=488.
# Region, color, left, right, top, bottom, minimum area, width, height and
# local highlight contrast. Foot plates and shin lamps are separate tests.
LANDMARKS=(
    ('antennae',  'gold', -46,46,117,139,   8,50, 2,5),
    ('visor',     'gold', -36,36,151,169, 150,20, 6,6),
    ('shoulderL', 'warm',-108,-34,188,247,870,30,33,3),
    ('shoulderR', 'warm',  37,96,188,247, 760,30,33,3),
    ('chest',     'gold', -24,35,205,247,  80,18,13,5),
    ('belt',      'gold', -21,33,292,318,  32, 5, 5,5),
    ('hips',      'warm', -53,58,317,369,1200,69,30,3),
    ('shinL',     'gold', -46,-2,402,442,  22, 2,10,5),
    ('shinR',     'gold',   7,48,402,442,  22, 2,10,5),
    ('bootL',     'warm', -56,-2,448,473, 290,21,12,3),
    ('bootR',     'warm',   5,58,448,473, 260,21,12,3),
    ('platform',  'blue', -12,48,475,505,  27, 8, 5,3),
)


def require(ok,message):
    if not ok:raise ValueError(message)


def light(rgb):
    v=rgb.astype('float64')/255.
    return np.where(v<=.04045,v/12.92,((v+.055)/1.055)**2.4)@np.array([.2126,.7152,.0722])


def samples(rgb,mode):
    """Return viewport scale, backdrop luminance and samples of HUD x, y and contrast."""
    h,w=rgb.shape[:2]
    require(mode in MODES and (w,h) in SIZES and rgb.shape==(h,w,3),'unexpected mode or viewport')
    u=min(w/1280,h/720)
    left,top=(w-1280*u)/2,(h-720*u)/2
    x=lambda n:round(left+n*u)
    y=lambda n:round(top+n*u)
    def crop(a,b,c,d):return rgb[y(b):y(d),x(a):x(c)]
    def anchor(name,box,tint,area):
        hit=np.abs(crop(*box).astype('int16')-tint).max(axis=2)<17
        require(hit.sum()>=area*u*u,'missing HUD reference '+name)

    # FlightDeck::Draw places the first selected cell, right-angle brackets,
    # Next arrow and operator name above and below the unobstructed bay.
    anchor('mode '+mode,(42,168,184,198),MODES[mode],85)
    for box in ((1198,103,1223,127),(1198,485,1223,510)):
        anchor('frame corner',box,(184,209,229),38)
    amber=(255,190,88)
    anchor('selected crew 01',(587,51,612,75),amber,185)
    anchor('next arrow',(1195,287,1240,330),amber,75)
    anchor('Vega nameplate',(581,538,665,572),amber,340)

    # Exclude the animated power reel and pet card. Neither is evidence
    # of a visible character. Compare against both sides of the dark bay.
    floor=np.concatenate([crop(788,117,808,511),crop(1150,117,1170,511)],axis=1)
    bg=float(np.percentile(light(floor),99))
    bay=crop(780,94,1188,534)
    r,g,b=np.moveaxis(bay.astype('int16'),2,0)
    def points(mask):
        j,i=np.nonzero(mask)
        return np.column_stack(((x(780)+i+.5-left)/u,(y(94)+j+.5-top)/u,
                                (light(bay[mask])+.05)/(bg+.05)))
    return u,bg,dict(warm=points((r>=110)&(g>=32)&(r>g*1.1)&(b<r*.74)&(g>b*1.1)),
                     gold=points((r>=218)&(g>=198)&(b<=200)&(r>b+37)),
                     blue=points((b>=145)&(b>r+75)&(g>=122)&(g>r+48)))


def framing(row):
    """Enforce absolute clearance before inspecting model-relative details."""
    x,top,right,bottom=row['bounds']
    cx=row['centerX']
    base=row['platformY']
    problems=[]
    if top<108:problems.append('helmet touches crew list')
    if bottom>512 or base>507:problems.append('stand crowds nameplate')
    if x<821 or right>1145:problems.append('figure crowds preview controls')
    if abs(cx-960)>20:problems.append('off center')
    if not 185<=right-x<=254 or not 338<=base-top<=390 or not 470<=base<=507:
        problems.append('wrong figure size or height')
    require(not problems,', '.join(problems)+f' (center {cx}, bounds {row["bounds"]}, stand {base})')


def locate(u,clouds):
    warm=clouds['warm']
    base=clouds['blue']
    base=base[base[:,1]>405]
    require(len(warm)>2000*u*u,'missing crew armor')
    require(len(base)>12*u*u,'missing blue stand medallion')
    cx=float(warm[:,0].mean())
    top=float(warm[:,1].min())
    bottom=float(base[:,1].mean())
    row=dict(bounds=[round(float(v),2) for v in (warm[:,0].min(),top,warm[:,0].max(),warm[:,1].max())],
             centerX=round(cx,2),platformY=round(bottom,2))
    framing(row)
    # Both launch poses have a slightly different arm angle. Allow that
    # movement while keeping measured helmet-to-platform scale and position.
    k=(bottom-top)/364.
    contrast={}
    centers={}
    for name,color,l,r,t,b,area,width,height,limit in LANDMARKS:
        xx,yy,ratio=clouds[color].T
        inside=(xx>=cx+2+l*k)&(xx<cx+2+r*k)&(yy>=top+(t-124)*k)&(yy<top+(b-124)*k)
        px,py=xx[inside],yy[inside]
        require(len(px)>=area*(u*k)**2 and np.ptp(px)>=width*k and np.ptp(py)>=height*k,
                'missing or cropped '+name)
        # The 90th percentile measures the highlight against the brighter
        # backdrop, without relying on a single bright pixel or a dark seam.
        value=float(np.percentile(ratio[inside],90))
        require(value>=limit,'low contrast '+name)
        contrast[name]=round(value,3)
        centers[name]=(round(float(px.mean()),2),round(float(py.mean()),2))
    row.update(visorY=centers['visor'][1],leftBootY=centers['bootL'][1],
               rightBootY=centers['bootR'][1],bootSpacing=round(centers['bootR'][0]-centers['bootL'][0],2),
               highlights=contrast)
    check(row)
    return row


def check(row):
    framing(row)
    left,right=row['leftBootY'],row['rightBootY']
    floor=row['platformY']
    x,top,right_edge,bottom=row['bounds']
    require(x<row['centerX']<right_edge and 19<=row['visorY']-top<=51 and
            max(left,right)<bottom and abs(bottom-floor)<=12,'inconsistent character bounds')
    require(140<=row['visorY']<=180 and 302<=floor-row['visorY']<=356,'visor placement')
    require(abs(left-right)<12 and 34<=row['bootSpacing']<=61 and
            all(17<=floor-y<=42 for y in (left,right)),'boots are not both on the stand')
    limits={spec[0]:spec[-1] for spec in LANDMARKS}
    require(row['highlights'].keys()==limits.keys() and
            all(bound<=row['highlights'][key]<=21 for key,bound in limits.items()),'invalid landmark contrast')


def exercise(u,clouds):
    """Remove one landmark at a time and challenge framing on the samples only."""
    def reject(name,points):
        try:locate(u,points)
        except ValueError:return
        raise AssertionError('false pass for '+name)
    for name,x0,x1,y0,y1 in (
        ('cropped helmet',780,1188,94,181),('hidden torso',918,1010,195,284),
        ('missing left boot',870,960,445,475),('missing right boot',960,1050,445,475),
        ('missing stand',780,1188,476,534)):
        reject(name,{c:p[(p[:,0]<x0)|(p[:,0]>=x1)|(p[:,1]<y0)|(p[:,1]>=y1)] for c,p in clouds.items()})
    reject('dark armor',{**clouds,'warm':clouds['warm']*[1,1,.1]})
    reject('lateral shift',{c:p+[-60,0,0] for c,p in clouds.items()})
    pivot=np.array([960.,306.,0.])
    for factor in (.78,1.28):
        reject('scale '+str(factor),{c:(p-pivot)*[factor,factor,1]+pivot for c,p in clouds.items()})


def measure(path,mode,size,challenge=False):
    """Read one unmodified screenshot and return a JSON-compatible receipt."""
    path=Path(path)
    require(path.resolve()==path and path.is_file() and not path.is_symlink(),'bad preview path')
    payload=path.read_bytes()
    with Image.open(BytesIO(payload)) as im:
        require(im.size==size and im.format=='PNG' and im.mode in ('RGB','RGBA'),'bad preview format')
        rgb=np.asarray(im)[:,:,:3]
        u,bg,points=samples(rgb,mode)
        row=locate(u,points)
        require(bg<.055,'preview obscures the side gutters')
        if challenge:
            exercise(u,points)
            try:samples(rgb,'Lifeline' if mode=='Outlands' else 'Outlands')
            except ValueError:pass
            else:raise AssertionError('false pass for reversed mode')
    return dict(width=size[0],height=size[1],mode=mode,sha256=sha256(payload).hexdigest(),**row)


def review(rows,sizes,frames=None):
    """Verify the full size matrix and optionally match the released 1080p stills."""
    require(Counter(sizes)==Counter(SIZES),'wrong launch sizes')
    found=Counter((row['width'],row['height'],row['mode']) for row in rows)
    expected=Counter((w,h,mode) for w,h in SIZES for mode in MODES)
    require(expected==found and len({r['sha256'] for r in rows})==len(rows),'missing or duplicate preview')
    for row in rows:
        check(row)
        require(re.fullmatch('[0-9a-f]{64}',row['sha256']),'invalid preview digest')
        if frames is not None and (row['width'],row['height'])==(1920,1080):
            require(row['sha256']==frames[row['mode']+'Brief130.png']['sha256'],'preview image mismatch')
    return dict(views=len(rows),landmarks=len(rows)*len(LANDMARKS),
                minHighlightContrast=min(min(row['highlights'].values()) for row in rows),
                maxOffset=round(max(abs(row['centerX']-960) for row in rows),2))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--group',required=True)
    parser.add_argument('--challenge',action='store_true')
    args=parser.parse_args()
    require(re.fullmatch('[A-Za-z0-9_-]{1,25}',args.group),'invalid capture group')
    rows=[]
    for w,h in SIZES:
        directory=VISUALS/f'{args.group}_{w}x{h}'/'LaunchGateCheck/Saved/Screenshots'
        for mode in MODES:
            try:
                item=measure(directory/f'Launch{mode}.png',mode,(w,h),args.challenge)
            except (ValueError,OSError) as exc:
                print(f'FAIL {mode} {w}x{h}',exc)
                continue
            rows.append(item)
            print(f'PASS {mode} {w}x{h}',*(f'{key}={item[key]}' for key in
                    ('centerX','visorY','leftBootY','rightBootY','platformY')))
    if len(rows)!=len(SIZES)*len(MODES):
        raise SystemExit(f'Hangar framing FAIL {len(rows)} of {len(SIZES)*len(MODES)} captures passed')
    print('Hangar framing PASS',review(rows,SIZES))


if __name__=='__main__':main()
