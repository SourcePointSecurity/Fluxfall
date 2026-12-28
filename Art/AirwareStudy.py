"""Orthographic and perspective studies of the actual tessellated FFluxPen triangles.
No gameplay, Niagara or Unreal assets are loaded by the proof renderer."""
from pathlib import Path
import math
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageFont
ROOT=Path(__file__).resolve().parent.parent
qa=ROOT/'QA'
frames={}
for ln in (qa/'AirwareShots.csv').read_text().splitlines():
    if ln.startswith('@'):
        spec,mode,t=ln[1:].split(',')
        field=frames[(int(spec),int(mode),float(t))]=[]
    else:
        v=ln.split(',')
        field.append((int(v[0]),np.array(v[1:],float).reshape(6,3)))
indices=[(0,1,2),(3,5,4)]
for i in range(3):
    j=(i+1)%3
    indices.extend([(i,i+3,j),(j,i+3,j+3)])
def font(px):
    for f in ('C:/Windows/Fonts/segoeuib.ttf','DejaVuSans-Bold.ttf'):
        try:return ImageFont.truetype(f,px)
        except OSError:pass
    return ImageFont.load_default()
def fieldshot(s,m,t,bright=False,save=False):
    w,h=(1280,720) if m==0 else (650,500)
    up=2
    xa=np.linspace(-1,1,w)
    ya=np.linspace(0,1,h)
    light=np.exp(-((xa[None,:]+.13)**2*2.8+(ya[:,None]-.38)**2*10.))
    light+=np.maximum(0.,ya[:,None]-.58)*-.95
    base=(90,109,136) if bright else (15,24,44)
    accent=(106,93,66) if bright else (24,45,64)
    img=np.clip(np.array(base)+light[:,:,None]*np.array(accent),0,255)
    ground=Image.fromarray(np.uint8(img))
    draw=ImageDraw.Draw(ground)
    for x in range(-300,w+300,93):
        draw.line((w*.5+.18*(x-w*.5),h*.61,x,h),(119,125,133) if bright else (25,42,65))
    for n in range(5):
        draw.line((0,h*(.60+n*n*.024),w,h*(.60+n*n*.024)),(119,125,133) if bright else (28,43,64))
    if m==0:
        for dx in (-1,1):
            draw.line((w/2+dx*5,h/2,w/2+dx*11,h/2),(173,190,202),2)
            draw.line((w/2,h/2+dx*5,w/2,h/2+dx*11),(173,190,202),2)
    canvas=Image.new('RGB',(w*up,h*up))
    ink=ImageDraw.Draw(canvas)
    colors=[(255,143,61),(76,220,255),(255,0,0),(192,106,255),(96,246,165)]
    for color,p in frames[(s,m,t)]:
        if m==0:
            d=p[:,0];f=.5*w/math.tan(math.radians(47))
            x=w/2+p[:,1]*f/d
            y=h/2-(p[:,2]-164)*f/d
        else:
            x=w*.5+(p[:,1]*.679+p[:,0]*.734)*2.2
            y=h*(.394 if m==1 else .554)+(.734*p[:,1]-.679*p[:,0])*(1.39 if m==1 else 1.62)-1.63*p[:,2]
        for tri in indices:
            ink.polygon([(float(up*x[k]),float(up*y[k])) for k in tri],colors[color])
    core=canvas.resize((w,h),Image.Resampling.LANCZOS)
    aura=core.filter(ImageFilter.GaussianBlur(2.7))
    halo=core.filter(ImageFilter.GaussianBlur(8))
    effect=np.asarray(core)*1.08+np.asarray(aura)*.81+np.asarray(halo)*.45
    coverage=np.max(np.asarray(core),axis=2)>50
    area=np.count_nonzero(coverage)/coverage.size
    if not m:
        assert not coverage[:,w//4:3*w//4].any()
        assert .00008<area<.009
    result=np.asarray(ground)*(1.-.87*np.asarray(core).max(axis=2)[:,:,None]/255.)+effect
    out=Image.fromarray(np.uint8(np.clip(result,0,255)))
    if save:out.save(qa/f'Airware{s}_{m}.png')
    return out,area
def board():
    width=1264; height=1040
    board=Image.new('RGB',(width,height),(8,15,26));pen=ImageDraw.Draw(board)
    pen.text((28,16),'WINDSTEP     /     AIRWARE',font=font(22),fill='#e8efff')
    pen.text((29,53),'FIRST PERSON      110 ms',font=font(14),fill='#acc3e0')
    pen.text((552,53),'FREE AIR      150 ms',font=font(14),fill='#acc3e0')
    pen.text((900,53),'TOUCHDOWN      150 ms',font=font(14),fill='#acc3e0')
    for s,(name,k) in enumerate(zip(['01     SIDEJET','02     AIR BRAKE','03     LIFT'],['#ffc677','#90ffcb','#deb5ff'])):
        y=77+s*308
        for m,(x,w) in enumerate([(28,512),(552,336),(900,336)]):
            a,q=fieldshot(s,m,.11 if m==0 else .15,save=True)
            board.paste(a.resize((w,258),Image.Resampling.LANCZOS),(x,y))
        pen.text((28,y+267),name,font=font(17),fill=k)
    pen.text((28,1008),'Native ribbon geometry   /   Illustrative bloom and lighting   /   Niagara and gun omitted',font=font(14),fill='#8facce')
    board.save(qa/'AirwareStudy.jpg',quality=94)
    for s in range(3):
        vals=[]
        for t in [.07,.11,.15,.22,.30]:
            a,q=fieldshot(s,0,t)
            vals.append(q)
        print('Class',s,'camera projected coverage',np.round(np.array(vals)*100,3),'%')
    for s in range(3):
        a,q=fieldshot(s,0,.11,bright=True)
        a.save(qa/f'Bright{s}.jpg',quality=94)
board()
