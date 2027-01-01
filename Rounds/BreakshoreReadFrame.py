"""Measure the in-game threat marks in original ReadTrial PNGs.

python -B Rounds/BreakshoreReadFrame.py Saved/Verification/ReadCheck.log path/to/Screenshots
This check reads screenshots in place. It never repaints a source frame.
"""
from argparse import ArgumentParser
from collections import defaultdict
import math
from pathlib import Path
import re
from PIL import Image

def linear(v):
    v/=255.
    return v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4

LUT=[linear(i) for i in range(256)]
def luminance(rgb):
    r,g,b=rgb[:3]
    return .2126*LUT[r]+.7152*LUT[g]+.0722*LUT[b]

def percentile(data,p):
    return sorted(data)[round((len(data)-1)*p)]

def contrast(pixels,x,y,span):
    # Estimate the contrast inside the symbol, separately from its rim
    # and the three timer segments. All coordinates come from live UE.
    ink=[]
    backing=[]
    for v in range(math.ceil(y-span*.31),math.floor(y+span*.16)+1):
        for u in range(math.ceil(x-span*.405),math.floor(x+span*.405)+1):
            offset=abs(u-x)/span
            light=luminance(pixels[u,v])
            if offset<.292:ink.append(light)
            if .32<offset<.401 and abs(v-y)<.151*span:backing.append(light)
    assert len(ink)>=20 and len(backing)>=4,(len(ink),len(backing),x,y,span)
    return (percentile(ink,.93)+.05)/(percentile(backing,.5)+.05)

def borders(pixels,x,y,span):
    # A scope can hide half a cue yet leave a bright glyph in the other
    # half. Sample both unprinted shoulders separately, away from top
    # accents, lower segments, and chamfered corners. The backing is dark.
    for side in (-1,1):
        values=[luminance(pixels[round(x+side*u*span/100),round(y+span*v/100)])
                for u in range(35,42) for v in range(-21,24)]
        yield percentile(values,.77)

def quadrilateral(x,y,corners):
    # The study emits clockwise convex panels in -500..500 coordinates.
    p=list(zip(corners[::2],corners[1::2]))
    return all((c-a)*(y-b)-(d-b)*(x-a)<=1e-6 for (a,b),(c,d) in zip(p,p[1:]+p[:1]))

def reference():
    import json
    models=json.loads(Path(__file__).with_name('BreakshoreSignals.json').read_text(encoding='utf8'))['models']
    lattice=[(x,y) for x in range(-270,271,18) for y in range(-303,201,18)]
    shapes=[{(x,y) for x,y in lattice if any(quadrilateral(x,y,q) for color,z,*q in shape[0] if z)} for shape in models]
    return lattice,shapes

def identify(pixels,x,y,span,base):
    # A normalized correlation tests shape independent of hue and intensity.
    # Try a subpixel shift for the rasterizer. Exclude the corners and timer.
    lattice,shapes=base
    results=[0.]*6
    for shiftx in (-.55,0,.55):
        for shifty in (-.55,0,.55):
            levels={(u,v):math.sqrt(luminance(pixels[math.floor(x+shiftx+u*span*.001),math.floor(y+shifty+v*span*.001)])) for u,v in lattice}
            mean=sum(levels.values())/len(lattice)
            deviation=math.sqrt(sum((e-mean)**2 for e in levels.values()))
            if deviation<.00001:continue
            for k,pattern in enumerate(shapes):
                scale=math.sqrt(len(pattern)*(1-len(pattern)/len(lattice)))
                score=(sum(levels[a] for a in pattern)-mean*len(pattern))/(deviation*scale)
                results[k]=max(results[k],score)
    rank=sorted(range(len(shapes)),key=lambda i:results[i],reverse=True)
    return rank[0],results[rank[0]],results[rank[0]]-results[rank[1]]

def timer(pixels,x,y,span):
    for i in range(3):
        midpoint=x+(i-1)*span*.217
        samples=[luminance(pixels[u,v])
                 for u in range(int(midpoint-.06*span),int(midpoint+.06*span)+1)
                 for v in range(int(y+.32*span),int(y+.356*span)+1)]
        yield percentile(samples,.6)

def read(log):
    data=log.read_bytes()
    body=data.decode('utf-16' if data.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig',errors='replace')
    frames=defaultdict(list)
    impacts=defaultdict(list)
    for line in body.splitlines():
        if 'ReadTrial ink ' not in line and 'ReadTrial strip ' not in line:continue
        row=dict(re.findall(r'(\w+)=([.\w-]+)',line))
        slot=int(row['shot'])
        if 'sign' in row:
            frames[slot].append((int(row['sign']),int(row['phase']),*map(float,(row['x'],row['y'],row['span']))))
        else:
            impacts[slot].append((int(row['slot']),*map(float,(row['x'],row['y'],row['u'],row['v'],row['width']))))
    assert frames and 'ReadTrial complete PASS' in body,'Missing completed ReadTrial with -FluxShots'
    return frames,impacts

def fragment(pixels,x,y,u,v,width):
    # Explore the middle portion of the submitted silver or amber strip.
    # Both probes shift along its normal, halfway into the dark outline.
    dx,dy=u-x,v-y
    length=math.hypot(dx,dy)
    assert length>width*2 and width>=1.5,(length,width)
    nx,ny=-dy*width/length,dx*width/length
    def sample(t,d):
        return luminance(pixels[math.floor(x+t*dx+d*nx),math.floor(y+t*dy+d*ny)])
    steps=[.29+.50*i/13 for i in range(14)]
    core=percentile([sample(t,d) for t in steps for d in (-.12,0,.12)],.55)
    edge=percentile([sample(t,d) for t in steps for d in (-.84,.84)],.5)
    return (core+.05)/(edge+.05)

def check(log,shots):
    kinds=set()
    samples=[]
    edges=[]
    similarity=[]
    phases=set()
    glyphs=reference()
    max_cover=0.
    peak=0
    frames,impacts=read(log)
    for shot,rows in sorted(frames.items()):
        name=f'Read{shot:02}.png'
        assert 0<len(rows)<=4,(name,len(rows))
        peak=max(peak,len(rows))
        with Image.open(shots/name) as im:
            w,h=im.size
            assert im.mode in ('RGB','RGBA'),(name,im.mode)
            slots=[]
            cover=0.
            for kind,phase,a,b,f in rows:
                kinds.add(kind)
                x,y,span=a*w,b*h,f*w
                assert span>14 and span*.5<x<w-span*.5 and span*.5<y<h-span*.5,(name,x,y,span)
                assert math.hypot(x-w*.5,y-h*.5)>span*.65+w*.022,(name,'sights',x,y,span)
                for u,v,size in slots:
                    assert max(abs(u-x),abs(v-y))>=(span+size)*.5,(name,'intersection')
                slots.append((x,y,span))
                ratio=contrast(im.load(),x,y,span)
                assert ratio>=3.,(name,'low contrast',kind,round(ratio,2),x,y,span)
                strips=list(borders(im.load(),x,y,span))
                assert max(strips)<.065,(name,'obscured border',kind,strips,x,y,span)
                edges.extend(strips)
                code,score,margin=identify(im.load(),x,y,span,glyphs)
                assert code==kind and score>=.56 and margin>=.10,(name,'ambiguous symbol',kind,code,score,margin)
                similarity.append(score)
                levels=list(timer(im.load(),x,y,span))
                assert all(z>=.18 if k<phase else z<.11 for k,z in enumerate(levels)),(name,'wrong timer',kind,phase,levels)
                phases.add(phase)
                samples.append(ratio)
                cover+=span**2/(w*h)
            max_cover=max(max_cover,cover)
            assert cover<.014,(name,'excess area',cover)
    assert peak==4 and kinds==set(range(6)),(peak,kinds)
    assert phases=={1,2,3},phases
    assert set(frames)==set(range(9))|{9,11,13} and len(samples)==18
    assert set(impacts)=={10,12,14},sorted(impacts)
    strikes=[]
    for shot,rows in sorted(impacts.items()):
        name=f'Read{shot:02}.png'
        assert sorted(row[0] for row in rows)==list(range(6 if shot==12 else 4)),(name,rows)
        with Image.open(shots/name) as im:
            w,h=im.size
            for slot,x,y,u,v,width in rows:
                assert .03<min(x,y,u,v) and max(x,y,u,v)<.97,(name,'clipped strip',slot)
                ratio=fragment(im.load(),x*w,y*h,u*w,v*h,width*w)
                assert ratio>=3.,(name,'low strip contrast',slot,round(ratio,2),x,y,u,v,width)
                strikes.append(ratio)
    print(f'ReadTrial image PASS frames={len(frames)+len(impacts)} measured={len(samples)} signs={len(kinds)} '
          f'peak={peak} peakArea={max_cover:.3%} low={min(samples):.2f} median={percentile(samples,.5):.2f} '
          f'borders={len(edges)} maxBorderLuma={max(edges):.3f} '
          f'shapeMin={min(similarity):.3f} bars={len(similarity)*3} '
          f'impactStrips={len(strikes)} lowImpact={min(strikes):.2f}')

if __name__=='__main__':
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('screenshots',type=Path)
    args=parser.parse_args()
    check(args.log,args.screenshots)
