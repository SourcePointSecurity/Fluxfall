"""Project conservative fitting bounds into the 1280 by 720 HUD.
Runs on standard Python. Includes all sets, the 60 head fits, every
mounted part, both hands, full spin, full tilt and widescreen layouts.
"""
from math import cos,sin,tan,radians,atan2
from pathlib import Path
from itertools import product
import re,zlib,sys
root=Path(__file__).resolve().parents[1]
art=root/'Content/Models'
src=(root/'Source/Flux/FieldSuit.cpp').read_text()
height=float(re.search(r'const double FullHeight=Trophy\?[\d.]+:([\d.]+);',src).group(1))
if len(sys.argv)>1:height=float(sys.argv[1])
def rows(tag):
    return [list(map(float,x.split(','))) for x in re.findall(r'\{([^{}]+)\}',src.split(tag+'[]={',1)[1].split('};',1)[0])]
ratios=rows('Ratios')
def read_points(name):
    points=set()
    for row in (art/(name+'.tri')).read_bytes().splitlines():
        p=tuple(map(float,row.split()[3:]))
        points.update((p[:3],p[3:6],p[6:]))
    return points
def read_box(name):return cloud(read_points(name))
def cloud(b):return list(product(*[(min(col),max(col)) for col in zip(*b)]))
parts=['hips','spine','chest','neck','head','upper','fore','palm','upper','fore','palm','thigh','calf','foot','thigh','calf','foot']
body={}
helm=[]
names=re.search(r'\bName\(int H\).*?\bN\[\]\s*=\s*\{([^}]*)\}',(root/'Source/Flux/Hero.h').read_text(encoding='utf-8'),re.S)
pilots=[p.lower() for p in re.findall(r'TEXT\("([A-Z]+)"\)',names[1])]
assert len(pilots)==len(ratios)==60
for j,name in enumerate(parts):
    if j==4:
        for i,g in enumerate(pilots):
            x,y,z=ratios[i]
            helm.extend((a*x,b*y,c*z) for a,b,c in read_points(('deck_' if i<12 else '')+g+'_head'))
        body[j]=[]
    else:
        body[j]=[(x,-y if j in (5,6,7,11,12,13) else y,z) for x,y,z in read_box('suit_'+name)]
for j in (17,18):body[j]=[]
for i in range(10):
    for k in (0,1):
        body[19+2*i+k]=[(x*1.08,y*1.08,z*1.10) for x,y,z in read_box('suit_tip' if k else 'suit_digit')]
for i in range(len(pilots)):
    for dx in (3.20,6.41):body[2].extend((x+dx,y,z) for x,y,z in read_box(f'suit_pilot_{i:02d}'))
mounts=[4,4,3,8,1,2,9,10,0,14,15,16,17,18]
pairs={3:5,6:6,7:7,9:11,10:12,11:13}
for slot,j in enumerate(mounts):
    for cut in range(20):
        key=f'suit_gear_{256+4*slot+cut-16 if cut>=16 else 128*(cut//8)+8*slot+cut%8:03d}'
        if j==4:
            helm.extend(read_points(key));continue
        p=read_box(key)
        body[j].extend(p)
        if slot in pairs:body[pairs[slot]].extend((x,-y,z) for x,y,z in p)
        if slot==13:body[j].extend((x-7,y,z) for x,y,z in p)
rings=cloud([xyz for i in range(40) for xyz in read_box(f'suit_gear_{312+i-32 if i>=32 else 112+(i//16)*128+i%16:03d}')])
for d in range(10):
    angle=radians((54 if d<5 else -54) if d%5==0 else 0)
    scale=1.08 if d%5==0 else .88 if d%5==4 else 1.
    for x,y,z in rings:
        y=y if d>=5 else -y
        body[19+d*2].append(((x*cos(angle)-y*sin(angle))*scale,(x*sin(angle)+y*cos(angle))*scale,z*scale))
for j in body:
    if j!=4:body[j]=cloud(body[j])
# Separate the bill, ear pieces and top crest into two-centimetre slices.
# A single box around all 60 heads would combine the longest visor and
# tallest crest in one fictitious corner when checking the caption.
bins={}
for p in helm:bins.setdefault(p[2]//2,[]).append(p)
body[4]=[p for block in bins.values() for p in cloud(block)]
stage=read_box('suit_stage')
poses={}
for line in zlib.decompress((root/'Art/FieldSuitCycle.z').read_bytes()).decode().splitlines():
    kind,k,n,*v=line.split()
    if kind=='pose':poses[int(k),int(n)]=list(map(float,v))
def to_world(p,q):
    x,y,z=p
    a,b,c,w,i,j,k=q
    u,v,t=j*z-k*y,k*x-i*z,i*y-j*x
    return a+x+2*(w*u+j*t-k*v),b+y+2*(w*v+k*u-i*t),c+z+2*(w*t+i*v-j*u)
high=left=flag=1.e9
low=right=deck=-1.e9
checks=0
for frame in range(1,241,24):
    points=[to_world(p,poses[frame,j]) for j,b in body.items() for p in b]
    for aspect in (1.333333,1.777778,2.333333):
        step=50.*tan(radians(28))/max(1280.,720*aspect)
        # Reference units include the spin controls directly below both soles.
        scale=height*step/191.
        for turn,pitch in product(range(-180,180,15),(-27,-12,0,12,27)):
            yaw=atan2(76.*step,-25.)+radians(turn)
            cy,sy=cos(yaw),sin(yaw)
            cp,sp=cos(radians(pitch)),sin(radians(pitch))
            for mesh in (points,stage):
                for x,y,z in mesh:
                    z-=91
                    f=x*cp-z*sp
                    depth=25.+(f*cy-y*sy)*scale
                    assert 10.<depth<41.
                    px=640.+(-76.*step+(f*sy+y*cy)*scale)*25./(step*depth)
                    py=360.-(12.*step+(x*sp+z*cp)*scale)*25./(step*depth)
                    if mesh is stage:
                        if py>deck:deck=py
                    else:
                        if px<543 and py<flag:flag=py
                        if px<left:left=px
                        if px>right:right=px
                        if py<high:high=py
                        if py>low:low=py
                    checks+=1
print(f'FieldSuitFrame pilots={len(pilots)} gear=320 samples={checks} target={height:.0f} operator=({left:.1f},{high:.1f})..({right:.1f},{low:.1f}) stage_base={deck:.1f} flag={flag:.1f}')
assert left>330 and right<796 and high>88 and low<568 and deck<605 and flag>115

