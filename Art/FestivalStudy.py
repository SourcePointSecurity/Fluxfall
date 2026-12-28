"""Replay the exact native draw commands with bilinear texture sampling.
This does not simulate UE's monitor tone curve or output color management."""
from pathlib import Path
from PIL import Image
import numpy as np
from collections import defaultdict
import sys
here=Path(__file__).resolve().parent
qa=here.parent/'QA'
tex=(qa if '--draft' in sys.argv else here.parent/'Content/Portraits')/'Festival.png'
im=Image.open(tex)
assert im.mode=='RGBA' and im.size==(1024,1024)
a=np.asarray(im,np.float32)/255.
a[:,:,:3]**=2.2
commands=defaultdict(list)
for line in (qa/'FestivalCommands.log').read_text().splitlines():
    if line.startswith('PASS'):print(line)
    elif line.startswith('@'):key=tuple(map(float,line[1:].split(',')))
    else:commands[key].append(tuple(map(float,line.split(','))))
assert len(commands)==1386
def read(d,j,s,t):
    dark=[.013,.034,.056] if d==54 else [.006,.016,.027] if d==82 else [.002,.006,.014]
    out=np.zeros((d,d,3),np.float32)+np.array(dark,np.float32)
    assert (d,j,s,t) in commands
    for x,y,w,h,u,v,uw,vh,gain,alpha in commands[d,j,s,t]:
        x0=max(0,int(x+.5));y0=max(0,int(y+.5))
        x1=min(d,int(x+w+.5));y1=min(d,int(y+h+.5))
        U=u+(np.arange(x0,x1,dtype=np.float32)+.5-x)*(uw/w)-.5
        V=v+(np.arange(y0,y1,dtype=np.float32)+.5-y)*(vh/h)-.5
        col=np.floor(U).astype('i')
        row=np.floor(V).astype('i')
        vc=(V-row)[:,None,None];uc=(U-col)[None,:,None]
        p=a[row[:,None],col[None,:]]*(1-uc)+a[row[:,None],col[None,:]+1]*uc
        q=a[row[:,None]+1,col[None,:]]*(1-uc)+a[row[:,None]+1,col[None,:]+1]*uc
        src=p*(1-vc)+q*vc
        A=src[:,:,3:]*alpha
        dst=out[y0:y1,x0:x1]
        dst[:]=dst*(1-A)+src[:,:,:3]*A*gain
    return out
def display(q):return Image.fromarray(np.uint8(np.clip(q**(1/2.2)*255+.5,0,255)))
def light(q):return q@np.array([.2126,.7152,.0722],np.float32)
for d in [50,54,82,90,128,192]:
    rows=[]
    contrast=[]
    pop=[]
    for s in range(3):
        line=[]
        for j in range(7):
            q=read(d,j,s,-.2)
            assert np.max(abs(q-read(d,j,s,1.18)))<1e-6
            edge=max(np.max(q[[0,-1],:]),np.max(q[:,[0,-1]]))
            assert edge<(.06 if d==54 else .04),(s,j,edge)
            if s:
                diff=abs(light(read(d,j,s,1.17))-light(q))
                pop.append([np.mean(diff),np.percentile(diff,95)])
                left=light(q)[int(.82*d):int(.93*d),int(.27*d):int(.39*d)]
                right=light(q)[int(.82*d):int(.93*d),int(.61*d):int(.73*d)]
                assert left.mean()>.14 and (right.mean()>.10 if s==2 else right.mean()<.082),(d,j,s,left.mean(),right.mean())
            l=light(q)[round(.21*d):round(.63*d),round(.285*d):round(.715*d)]
            contrast.append((np.percentile(l,91)+.05)/(np.percentile(l,10)+.05))
            line.append(q)
        rows.append(np.hstack(line))
    print(d,'min P91:P10 contrast',np.round(np.min(np.array(contrast).reshape((3,7)),axis=1),2),'peak final frame mean and p95 absolute luminance delta',np.round(np.max(pop,axis=0),4))
    display(np.vstack(rows)).save(qa/f'Replay{d}.png')
for d in [82,90,192]:
    timeline=[]
    for j,s in [(0,1),(5,2),(6,2)]:
        timeline.append(np.hstack([read(d,j,s,t) for t in [0,.22,.34,.47,.57,.69,.8,1.18]]))
    display(np.vstack(timeline)).save(qa/f'FestivalMotion{d}.png')
print('PASS all stamp states, margins, occupancy and terminal frame parity')
