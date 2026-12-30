"""Periodic PBR fields used for the robot armor and woven cloaks.
RGBA is tangent slope XY, burnished value and microsurface height.
"""
from pathlib import Path
import struct,hashlib,sys
import numpy as np
from scipy.ndimage import gaussian_filter
base=Path(__file__).resolve().parent
tau=2*np.pi
def wave(t):return np.cos(t*tau)
def bump(t):return np.maximum(0,1.-np.abs(t-np.floor(t+.5))*2)
def grain(k,sigma):
    r=np.random.default_rng(417047+int(17*sigma))
    a=r.standard_normal((k,k),np.float32)
    if sigma>0:a=gaussian_filter(a,sigma,mode='wrap')
    return a.clip(-2*a.std(),2*a.std())/max(.00001,a.std())
def panel(n,woven):
    y=(np.arange(n,dtype=np.float32)[:,None]+.5)/n
    x=y.T
    low=grain(n,7.8 if woven else 12.3)
    med=grain(n,2.3)
    fine=grain(n,.0)
    if woven:
        # Alternating warp and weft, undercut loops, silk with a raised
        # brocade lattice over the same continuous, tileable surface.
        warp=x*153+.095*wave(11*y)+.03*med
        weft=y*202+.063*wave(5*x)+.02*med
        pass1=.5+.5*wave(x*51-y*101)
        silk=.5+.5*wave(warp)*pass1+.5*wave(weft)*(1.-pass1)
        a=x*7.+y*6.
        b=x*7.-y*6.
        outline=np.maximum(bump(a)**18,bump(b)**18)
        stitch=(bump(a*2)**14)*(bump(b*2)**14)
        ridge=np.maximum(bump(a+.08)**38,bump(b+.08)**38)
        feather=wave(x*14)*wave(y*12)
        tone=(.605+.17*silk+.125*outline+.08*ridge+.032*med+.019*fine+.014*low+.033*feather)
        relief=.26+.31*silk+.124*outline+.064*ridge-.105*stitch+.029*med+.02*fine+.036*feather
        depth=1.24
    else:
        # Broad rolling marks under machined panels, two raised edging
        # courses and a broken graphite groove. Hairlines run at six angles.
        scratch=np.zeros((n,n),np.float32)
        for a,b,l,h in [(8,1,13, .93),(-5,2,27,.35),(3,8,37,.22),(-2,9,47,.48),(2,1,61,.53),(6,-5,17,.36)]:
            track=(x*a+y*b)*l+.073*wave(7*x-y)+.025*med
            life=np.clip((wave((x*b-y*a)*h)+low-1.18)*1.25,0,1)
            scratch+=bump(track)**8*life*.43
        p=10*x+.18*bump(y*4)
        q=7*y-.084*bump(x*10)
        cut=np.maximum(bump(p)**65,bump(q)**86)
        rail=np.maximum(bump(p-.021)**136,bump(q+.015)**138)
        mark=(bump(p+.037)**162)*(wave(104*y)>.03)
        brush=wave(x*34+y*711+.31*low+.18*med)
        tone=.736+.032*low+.023*med+.021*fine+.017*brush-.22*cut+.081*rail+.21*scratch+.062*mark
        relief=.49+.027*low+.018*med+.012*fine+.017*brush-.181*cut+.071*rail-.32*scratch-.09*mark
        depth=1.66
    def slope(j):return .5+.5*depth*(np.roll(relief,1,axis=j)-np.roll(relief,-1,axis=j))
    pixels=np.empty((n,n,4),np.uint8)
    for c,data in enumerate((tone,slope(0),slope(1),relief)):
        pixels[:,:,c]=np.rint(np.clip(data,.003,.997)*255)
    return pixels
def bake(stem,n,woven):
    data=panel(n,woven)
    assert all(2<v<47 for v in data.std(axis=(0,1)))
    # Uncompressed 32-bit linear channels in BGRA order, left upper origin.
    raw=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,n,n,32,40)+data.tobytes()
    path=base/(stem+'.tga')
    if '--verify' in sys.argv:assert path.read_bytes()==raw
    else:path.write_bytes(raw)
    print(stem,n,len(raw),hashlib.sha256(raw).hexdigest()[:12],data.std(axis=(0,1)).round(2))
if __name__=='__main__':
    bake('T_Filament',2048,True)
    bake('T_Coinsmith',4096,False)
