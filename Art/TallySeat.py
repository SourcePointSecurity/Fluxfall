"""Survey the weapon's port shoulder and size a retractable cylindrical post per loadout.
The table is authored offline. No game state, camera randomisation or physics involved.
"""
from pathlib import Path
from math import *
import re,sys,os
import numpy as np
from functools import lru_cache
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
BASE=next(p for p in ART.parents if(p/'Flux.uproject').exists())
OUT=ROOT/'Content/Models'
REF=BASE/'Content/Models'
SRC=BASE/'Source/Flux'
LOCAL=ROOT/'Source/Flux'
QA=ROOT/'QA'
def catalog(path):
    lines=re.findall(r'{([^}]+)}, // (\d+) (\w+)',(SRC/path).read_text('utf8'))
    assert len(lines)==62
    return [tuple(float(i.strip())for i in d.split(',')if i.strip()not in {'true','false'})+(n,)for d,i,n in lines]
prism=catalog('PrismSeats.inl')
caravan=catalog('CaravanSeats.inl')
optic=[list(map(float,re.findall(r'-?[0-9]+\.?[0-9]*',s.split('//')[0]))) for s in (SRC/'OpticFits.inl').read_text().splitlines()if '{' in s]
travel=[3.8,3.16,6.4,5.2,3.2]+[0]*8+[6,4.5,3,5,6,5,7,6,3,4,6,5,8]+[6,4.5,5,3,3.6,4.4,3.2,4.7,4.2,3.8,4.2,6.44,2.38]+[0]*5+[4.6,4.9,4.4,5.6,5.8,4.9,6.1,3.7]+[4.8,6.8,7.,6.,7.,5.9]+[3.04,1.4,5.05,4.09]
def model(i):return i if i<39 else i-39 if i<44 else i-5
@lru_cache(maxsize=45)
def read(stem):
    file=stem+'.tri'
    f=(OUT if stem.startswith('beacon_tally_') else REF)/file
    return np.fromstring(f.read_text('ascii'),float,sep=' ').reshape(-1,12)
def geometry(name):return read(name)[:,3:].reshape(-1,3,3)
def rot(p=0,y=0,r=0):
    s,a,b=np.sin(np.deg2rad([p,y,r]))
    c,d,f=np.cos(np.deg2rad([p,y,r]))
    return np.array([[c*d,c*a,s],[b*s*d-f*a,b*s*a+f*d,-b*c],[-(f*s*d+b*a),b*d-f*s*a,f*c]])
def turn(points,pos=(0,0,0),angles=(0,0,0),scale=1):
    return (np.array(points)*scale)@rot(*angles)+pos
def surface(t,x,z):
    a=t[:,0];u=t[:,1]-a;v=t[:,2]-a
    det=u[:,0]*v[:,2]-u[:,2]*v[:,0]
    keep=abs(det)>1.e-6
    u=u[keep];v=v[keep];det=det[keep];a=a[keep]
    U=((x-a[:,0])*v[:,2]-(z-a[:,2])*v[:,0])/det
    V=((z-a[:,2])*u[:,0]-(x-a[:,0])*u[:,2])/det
    y=(a[:,1]+U*u[:,1]+V*v[:,1])[(U>=-1e-7)&(V>=-1e-7)&(U+V<=1.0000001)]
    return y.min() if len(y) else 0.
def bounds(t):
    return t.min(1),t.max(1)
def assembly(i):
    name=prism[i][-1]
    f=geometry(name+'_frame')
    elements=[]
    def add(p,back=0,extra=0):
        t=geometry(p)
        a,b=bounds(t)
        a[:,0]-=back
        b[:,0]+=extra
        elements.append((a,b))
    if i in (5,6,7,8,9,12):
        add(name+'_machined_preview')
    for j in ('_breaksong_preview','_northglass_preview','_twinflash_preview','_lockwing_preview','_counterflow_preview','_sunspoke_preview'):
        if (REF/(name+j+'.tri')).exists():add(name+j)
    add(name+'_preview')
    if travel[i]and (REF/(name+'_action.tri')).exists():add(name+'_action',travel[i])
    if i==2:add(name+'_pump',8.8)
    if i==49:add(name+'_pump',6.4)
    if i==53:add(name+'_pump',9)
    if 'iron' in name or i>=52:
        if (REF/(name+'_iron.tri')).exists():add(name+'_iron')
    low,high=map(np.concatenate,zip(*elements))
    return f,low,high
def fits(i):
    # Search only the fixed shell. Moving mag, action, clip, carrier and optics
    # are treated as obstructions. The game resizes the spindle in four stops.
    rail,axis,optical,top,px,py,pz,scale,flank,name=prism[i]
    cx,cy,cz,cs,cn=caravan[i];assert name==cn
    f,lo,hi=assembly(i)
    a,b=bounds(f)
    valid=(hi[:,0]>-7)&(lo[:,0]<29)&(hi[:,2]>-3)&(lo[:,2]<10)&(lo[:,1]<-1.0)
    lo=lo[valid];hi=hi[valid]
    m=i if i<39 else i-39 if i<44 else i-5
    reduction=(52 if m in (5,9,13,20)else 26)if m<26 else (31,21,28,24,29,23,20,39,24,18,21,27,23,22,17,20,24,35,18,23,26,32,21,18,36,25,21,20,29,46,21)[m-26]
    af=640/tan(radians((94-reduction)*.5))
    results=[[]for _ in range(4)]
    for x in np.arange(-4.25,23.51,.375):
        mask=(lo[:,0]<x+2.5)&(hi[:,0]>x-2.5)
        u,v=lo[mask],hi[mask]
        for z in np.arange(1.42 if i in (30,33,37) else 3.52,min(axis-3.36,8.15),.21):
            if i==30 and z>(2.82 if x<11 else 2.65):continue
            if i==37 and z>(3.7 if x<10 else 2.94):continue
            if i==33 and 4.0<=z<5.6:continue
            if i==38 and x<.5:continue
            hit=(a[:,0]<x+.27)&(b[:,0]>x-.27)&(a[:,2]<z+.27)&(b[:,2]>z-.27)
            y=surface(f[hit],x,z)
            if y> -1.44 or y<(-9. if i==25 else -7.):continue
            # Optical opening plus conservative screen margin at full zoom.
            X,Z=optic[i][:2]
            bore=max(optic[i][q]*optic[i][q-1]for q in (7,11,15,19,23))/(38+X)
            if hypot(Z-z-.56,y+.44)/(38+x+.6)-bore<.021:continue
            # The revolver's extractor leaves the breech on the left.
            # The harpoon instead takes the post on its outboard axle.
            if i==25 and not(-2.<=x<=1.):continue
            if i==7 and x<17.35:continue
            if i==33 and x>12 and z>5.1:continue
            # Do not sandwich a pushrod on top of a moving outer skin.
            arm=(u[:,0]<x+.19)&(v[:,0]>x-.19)&(u[:,2]<z+.19)&(v[:,2]>z-.19)
            if (u[arm,1]<y-.34).any():continue
            lip=min(y,u[(u[:,2]<z+.45)&(v[:,2]>z-3.54),1].min(initial=0.))
            if lip< -10:continue
            # Primary and auxiliary press fits. At least three points must land.
            inset=sum(abs(y-surface(f[hit],x+dx,z+dz))<.19 for dx,dz in ((.145,0),(-.145,0),(0,.145),(0,-.145)))
            if inset<2:continue
            for state in range(4):
                coat=lip
                if state&1:
                    half=4.16*scale
                    if abs(x-px)<half+.29 and abs(z-pz)<2.51*scale+.26:continue
                    if abs(x-px)<half+2.38 and pz+scale*2.49>z-3.52:coat=min(coat,py-3.25*scale)
                if state&2:
                    if abs(x-cx)<5.63*cs+.29 and abs(z-cz)<3.04*cs+.24:continue
                    if abs(x-cx)<5.63*cs+2.38 and cz+3.05*cs>z-3.54:coat=min(coat,cy-2.92*cs)
                yEnd=min(coat-2.35,-6.51)
                # Cap the post length. Prefer an accessible seat near the
                # shooter's thumb and slightly ahead of the rear sight.
                length=y-yEnd
                if x< -3.75 and z<5.69: continue
                if x>12 and z<5.45 and i not in (1,30,33,37):continue
                weight=.46*abs(x-5.4)+abs(z-5.91)+.49*length+.63*abs(yEnd+7.2)+.13*(4-inset)+1.7*max(0,4.5-z)+.68*max(0,length-6.2)
                # Keep even the lower tip above the central spell tray at a
                # standard 16:9 hip pose (94 degrees). The tightest constraint
                # is the low-slung sniper frame. Float UI may crop in zoom.
                eye=20 if i in (5,9,13,20)else 16
                gap=231-597*(eye-z+3.10)/(38+.997*x+.070*yEnd-1.74)
                weight+=.6*max(0,16-gap)
                # Prefer placements that also clear the mana strip at
                # ordinary sighted FOV. Avoid long cantilevers to chase
                # the eyepiece crop of high-power scopes.
                ads=231-af*(Z-z+3.10)/(38+x-1.6)
                weight+=min(6.,.18*max(0,10-ads))
                if x<-.75:weight+=.82*-x
                if x>12:weight+=.13*(x-12)
                results[state].append((weight,x,y,z,length,inset))
    return results
def solve():
    rows=['// Receiver-local press foot X,Y,Z, travel in cm. Bare, Prism, Caravan and both.']
    for i,entry in enumerate(prism):
        if '--update'in sys.argv and i not in tuple(int(s)for s in sys.argv if s.isdigit()):
            rows.append((LOCAL/'TallySeats.inl').read_text().splitlines()[i+1]);continue
        options=fits(i)
        picks=[min(s)if s else (0,0,0,0,0,0)for s in options]
        print('%2d %-9s'%(i,entry[-1]),' '.join('%5.1f %5.1f %4.1f %4.1f'%tuple(p[1:5])if p[4]else'         NONE          'for p in picks),flush=True)
        rows.append('    {'+', '.join('{'+', '.join('%.4f'%e for e in p[1:5])+'}'for p in picks)+'}, // %d %s'%(i,entry[-1]))
    (LOCAL/'TallySeats.inl').write_bytes(('\n'.join(rows)+'\n').encode())
if __name__=='__main__':solve()
