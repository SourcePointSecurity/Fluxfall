"""Read-only contact pass on the shipped first-person accessory solids.
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/WorkshopContact.py
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from TrinketFit import source,tree
from WorkshopForge import STATIONS
from TrinketSeat import rows
import WorkshopSeat as w
import numpy as np

def transform(i,seat,slot,k,kick=0.):
    port,z,sx,sy,sz,barrel,by,bz,grip,chin,stop,x,y,foot,feed,depth,rear,cheek,pad,rail,face,rise,size,tilt,hx,hz,angle,u,v,q=seat
    piece=source(f'fit_{slot}_{k}')
    if slot in ('barrel','muzzle'):
        if i==21:
            piece=piece.copy()
            r=np.linalg.norm(piece[:,1:],axis=1)
            piece[:,1:]*=(.43+1.58/np.maximum(.1,r))[:,None]
            sy=sz=2.98;by=bz=2.93
        if slot=='muzzle':return piece*(sx,sy,sz)+(port-.41*kick,0.,z)
        return piece*(barrel,by,bz)+(port-.26*kick,0.,z)
    if slot=='grip':
        if hx and k==3:return (source('fit_grip_sleeve')*(u,v,q))@w.axes(angle)+(hx,0.,hz)
        return piece*stop+(grip,0.,chin)
    if slot=='mag':
        shift=(0.,0.,-.21*kick if k==8 else 0.)
        return (piece*(feed,depth,stop)+shift)@w.axes(tilt)+(x,y,foot)
    if slot=='stock':return piece*(pad,stop,stop)+(rear+.31*kick,0.,cheek)
    if slot=='laser':return piece*size+(rail,face,rise)
    raise ValueError(slot)

def check():
    seats=rows('WorkshopSeats.inl')
    bad=[];count=0
    for i,n in enumerate(w.N):
        bodies=[n]+(['chased_'+n] if 5<=i<=21 else [])
        rig={m:{p:tree(source(m+'_'+p)) for p in ('preview','frame','mag')} for m in bodies}
        for slot in STATIONS:
            host='preview' if slot in ('muzzle','barrel') else 'mag' if slot=='mag' else 'frame'
            for k in range(1,9):
                steps=(0.,1.) if slot in ('muzzle','barrel','stock') or (slot=='mag'and k==8) else (0.,)
                for step in steps:
                    mesh=tree(transform(i,seats[i],slot,k,step))
                    for body in bodies:
                        count+=1
                        if not rig[body][host].overlap(mesh):bad.append((body,slot,k,step))
    print('Actual accessory contacts',count,'misses',len(bad))
    if bad:
        for slot in STATIONS:
            d={}
            for body,station,k,step in bad:
                if station==slot:d.setdefault(body,[]).append(str(k)+('r'if step else ''))
            if d:print(slot,d)
    assert not bad
if __name__=='__main__':check()
