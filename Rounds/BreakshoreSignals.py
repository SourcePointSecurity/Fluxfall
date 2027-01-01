"""Test the projected landing and line salvo on the shipping map and nav code.

Run python -B Rounds/BreakshoreSignals.py for the MSVC sweep. Use --log with
a SignalsCheck editor replay to verify that real contacts exercised both tactics.
Use --frames with the matching Screenshots folder to check the unmodified PNGs.
Only the editor replay includes physics, actors, rendering and input.
"""
import argparse
from pathlib import Path
import re
from BreakshoreCrossing import geometry, need, parse_fields, run_study

HERE=Path(__file__).resolve().parent

def run():
    scope,adapter,assembly=geometry()
    study=(HERE/'BreakshoreSignalsStudy.cpp').read_text(encoding='utf8')
    need(study.count('// ASSEMBLE MAP')==1,'assembly hook')
    campaign=scope['campaign']
    picker=campaign[campaign.index(' inline int32 NextBoss'):campaign.index(' inline int32 Biome')]
    source=adapter+'\nnamespace FluxRun{\n'+picker+'\n}\n'+study.replace('// ASSEMBLE MAP',assembly)
    run_study(scope['root'],source,'BreakshoreSignals','signals',[])

def review(path):
    records=[]
    success=False
    for line in path.read_text(encoding='utf8',errors='replace').splitlines():
        if 'SignalsTrial ' not in line:
            continue
        body=line.split('SignalsTrial ',1)[1].strip()
        need('FAIL' not in body and not success,body)
        if body.startswith('result '):
            rec=parse_fields(body)
            m,k=divmod(len(records),5)
            need(rec['mode']==m and rec['case']==k and m<3,body)
            need(rec['host']==(17 if k<3 else 18),body)
            need(rec['plan']==(420,198,354)[m] and rec['support']==int(m>0 and k>=3),body)
            need(rec['occupied']==int(k==1) and rec['critical']==int(k in [2,4]),body)
            need(rec['zones']==[2,0,0,3,1][k] and rec['bolts']==int(k==0),body)
            need(rec['blink']==int(k==0) and rec['stun']==int(k in [1,2]),body)
            need(0<rec['triangles']<=1200 and rec['draws']==1 and rec['live']==0,body)
            need(rec['tell']==(1.72 if k<3 else 1.32) and .05<rec['age']<=rec['tell']+.04,body)
            if k in [0,3,4]:
                need(rec['age']+.002>=rec['tell'],body)
            else:
                need(rec['age']<rec['tell'],body)
            need(rec['safe']==1 and rec['writes']==0,body)
            records.append(rec)
        if body.startswith('complete PASS'):
            need(len(records)==15,body)
            need(re.search(r'^complete PASS modes=3 tactics=2 blinks=3 occupied=3 interrupted=3 lines=3 cuts=3 writes=0\b',body),body)
            counts=parse_fields(body)
            need(counts['casts']==len(records) and counts['guards']==60 and counts['support']==4,body)
            need(counts['peakTriangles']==max(r['triangles'] for r in records),body)
            need(counts['tests']>0 and 0<counts['elapsed']<90,body)
            success=True
    need(success,'missing completion')
    print(f'Signals replay PASS {len(records)} casts, {sum(r["zones"] for r in records)} impacts, '
          f'{sum(r["bolts"] for r in records)} bolts, {max(r["triangles"] for r in records)} triangles peak, '
          'one draw per mark, no lingering markers or save writes.')


def caption(img, cue):
    """Locate the fixed-width enemy label by its diminishing time bar."""
    from BreakshoreReadFrame import luminance,percentile
    pixels=img.load()
    k=img.width/1280.
    ice=cue=='Echo'
    need(720*img.width==1280*img.height and k>=1,'expected original 16:9 capture')
    expected=round(k*(95.5 if ice else 46.5))
    def match(rgb):
        r,g,b=rgb[:3]
        if ice:
            return r<161 and g>210 and b>190 and g-r>65 and b-r>61
        return r>213 and 140<g<215 and b<155 and r-g>32 and g-b>42
    left=round(k*(640-63))
    options=[]
    for y in range(round(80*k),round(430*k)):
        if not match(pixels[left+expected//3,y]):
            continue
        count=sum(match(pixels[x,y]) for x in range(left,left+expected))
        if count<.91*expected:
            continue
        if sum(match(pixels[x,y]) for x in range(left+expected+round(4*k),left+expected+round(10*k)))>2*k:
            continue
        options.append(y)
    need(len(options)>=round(1.4*k),f'{cue} missing or covered timer')
    y=options[0]
    # The generic gold exclamation point used to occupy six pixels
    # at the right end of this bar. A caption already supplies the cue.
    extra=sum(1 for v in range(y-round(2*k),y+round(3*k))
        for u in range(round(k*683),round(k*690))
        for r,g,b in [pixels[u,v][:3]] if r>215 and 143<g<216 and g-b>44 and r-g>30)
    need(extra<5*k*k,f'{cue} duplicate generic exclamation on timer')
    ink=[]
    under=[]
    for v in range(y-round(16*k),y-round(2*k)):
        for u in range(left,left+round(126*k)):
            px=pixels[u,v]
            under.append(luminance(px))
            if match(px):
                ink.append((u,v,luminance(px)))
    need(len(ink)>106*k*k,f'{cue} missing caption')
    span=(max(x for x,_,c in ink)-min(x for x,_,c in ink)+1)/k
    need(60<span<=126,f'{cue} incomplete label {span}')
    background=percentile(under,.25)
    contrast=(percentile([a[2] for a in ink],.62)+.05)/(background+.05)
    need(contrast>4.5 and background<.125,f'{cue} poor type contrast {contrast}')
    return contrast,span


def projected_mark(img,xy,angle,pitch,pad=False):
    """Project the real world strokes into a 94-degree, first-person view.

    Sample the original pixels in place. The dark edge and positive stroke
    samples are paired in world coordinates. No crop, resize or repaint.
    """
    import math
    from BreakshoreReadFrame import luminance
    pixels=img.load()
    lens=(img.width/2)/math.tan(math.radians(47))
    ct=math.cos(math.radians(pitch))
    st=math.sin(math.radians(pitch))
    def pixel(x,y):
        x+=xy[0]
        y+=xy[1]
        z=19+1.6-88-7-68
        depth=x*ct+z*st
        if depth<1:
            return None
        u=round(img.width/2+lens*y/depth)
        v=round(img.height/2-lens*(z*ct-x*st)/depth)
        if 0<=u<img.width and 0<=v<img.height:
            return pixels[u,v]
    def ink(r,g,b,*etc):
        if pad:
            return g>135 and b>130 and min(g,b)-r>=16
        return r>165 and r-g>28 and g-b>46 and b<124 and r-b>100
    arcs=24 if pad else 20
    radius=162 if pad else 215
    total=color=dark=0
    samples=[]
    for i in range(arcs):
        for a in (.19,.36,.51):
            phase=math.tau*(i+a)/arcs+angle
            dx,dy=math.cos(phase),math.sin(phase)
            for inner in (4,7,9):
                p=pixel(dx*(radius-inner),dy*(radius-inner))
                q=pixel(dx*(radius+2),dy*(radius+2))
                if not p or not q:
                    continue
                total+=1
                samples.append(p[:3])
                color+=int(ink(*p))
                dark+=int(luminance(q)<.12)
    return color/max(1,total),dark/max(1,total),samples

def image_checks(folder):
    from PIL import Image
    contrasts=[]
    for mode in range(3):
        def frame(cue):
            file=folder/f'Signals{mode}{cue}.png'
            image=Image.open(file)
            need(image.format=='PNG' and image.mode in ('RGB','RGBA'),f'{file} expected original PNG')
            return image
        def change(before,after):
            need(len(before)==len(after) and len(before)>90,'incomplete projected arc')
            return sum(max(abs(i-j) for i,j in zip(x,y))>36 for x,y in zip(before,after))/len(before)
        with frame('Echo') as img:
            dimensions=img.size
            value,width=caption(img,'Echo')
            contrasts.append(value)
            pad=projected_mark(img,(380,-272),0.,-11.,True)
            need(pad[0]>.68 and pad[1]>.12 and len(pad[2])>94,'missing left-side landing and border')
        with frame('Blink') as img:
            need(img.size==dimensions,'wrong frame size')
            try:
                caption(img,'Echo')
            except ValueError as issue:
                need(str(issue)=='Echo missing or covered timer','unexpected caption residue')
            else:
                raise ValueError('time bar still present after release')
        arcs=[]
        widths=[]
        for name in ('Line','Cut'):
            with frame(name) as img:
                need(img.size==dimensions,'wrong frame size')
                value,width=caption(img,name)
                contrasts.append(value)
                widths.append(width)
                # The player backs away for 34 steps of a fixed 60 Hz
                # capture, then faces an outer arc and the middle cross.
                offset=590.*34/60
                arcs.append([projected_mark(img,(offset+x,0.),0.,-11.) for x in (506.,0.)])
        need(widths[0]>widths[1]+3,'fuse and disarm labels should be distinct')
        (far,near),(cleared,held)=arcs
        need(far[0]>.55 and near[0]>.40 and held[0]>.40,'missing intact amber rings')
        need(cleared[0]<.16,'visible outer ring after cut')
        gone=change(far[2],cleared[2])
        same=1.-change(near[2],held[2])
        need(gone>.64 and same>.86,'outer ring should disappear without moving the middle')
        print(f'Signals {mode} pad={pad[0]:.1%} outer change={gone:.1%} center retained={same:.1%}')
    print(f'Signals frames PASS originals=12 labels={len(contrasts)} minContrast={min(contrasts):.2f}')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--log',type=Path,help='analyze an existing SignalsCheck.log without compiling')
    parser.add_argument('--frames',type=Path,help='check the 12 original fixed-step camera frames')
    args=parser.parse_args()
    if args.log:
        review(args.log)
    if args.frames:
        image_checks(args.frames)
    if not args.log and not args.frames:
        run()
