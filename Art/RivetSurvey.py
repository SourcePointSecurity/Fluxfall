"""Blender CPU-only fit audit. Analyze local mesh against exported receiver geometry."""
import sys,re
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import RivetFit as fit
import RivetFoundry as art
import AuroraClear as check
import numpy as np
from collections import Counter
from math import sin,cos,radians
from functools import lru_cache
HERE=fit.HERE
def floats(row):return [float(q)for q in re.findall(r'-?\d+(?:\.\d+)?',row.split('//')[0])]
def records():
    for row in (HERE/'RivetTrace.txt').read_text().splitlines():
        i,f,*data=map(float,row.split())
        yield int(i),int(f),data
@lru_cache(None)
def shape(n):return np.array([row[1:] for row in art.g.deserialize(art.g.data(n,art.OUT))])
def parts(n,p=(0,0,0),r=(0,0,0)):
    return shape(n)@np.array([art.g.spin(t,r)for t in [art.g.X,art.g.Y,art.g.Z]])+np.array(p)
def fixture(i):
    table=(fit.SRC/'OpticFits.inl').read_text().splitlines()[i+1]
    x,z,top,w,g,*data=floats(table)
    apex=0
    solids=[]
    for v in range(5):
        length,s,r,floor=data[v*4:v*4+4]
        apex=max(apex,r/(38+x))
        bottom=top+(.124 if v else -.268)
        solids.append(check.solid(('prism'+str(v)if v else 'optic_'+('quay','beacon','zenith')[int(g)]),(x,0,z),check.A,(length,s,s)))
        solids.append(check.solid('optic_shoe',(x,0,bottom),check.A,(w,w,z+floor*s+.024-bottom)))
    return z,apex,solids
def checks():
    issue=Counter()
    trace=list(records())
    pins=check.bvh(np.concatenate([check.solid(j) for j in check.PINS]))
    anchors=(fit.SRC/'HandRig.cpp').read_text().split('HandAnchors[] = {')[1].splitlines()
    count=0
    for i in range(5,13):
        gun=fit.NAMES[i]
        chassis=check.bvh(fit.geom(gun+'_frame'))
        n='rivet_'+str(i)
        rail=parts(n+'_rail')
        near=check.bvh(rail)
        if not near.overlap(chassis):issue[i,'loose rail']+=1
        z,margin,fixtures=fixture(i)
        row=(fit.SRC/'PrismSeats.inl').read_text().splitlines()[i+1]
        x0,z0,scale,top,x,y,h,s,end=floats(row)
        mods=[check.solid('prism'+str(j),(x,y,h),check.A,(s,s,s))for j in range(5,9)]
        mods+=[check.solid('prism'+str(j),(x0,0,z0),check.A,(scale,scale,scale))for j in range(1,5)]
        mods.append(check.solid('prism_shoe',(x,.5*(y+end+.31),h),(0,0,-90),(3.64*s,1.87*s,end+.35-y)))
        anchor=anchors[i+1];values=floats(anchor)
        left='hand_'+anchor.split('::')[1].split(',')[0].lower()
        obstacles={'pin':pins,'optic':check.bvh(np.concatenate(fixtures)),'prism':check.bvh(np.concatenate(mods)),
            'left':check.bvh(check.solid(left,tuple(values[:3]),tuple(values[3:6]))),
            'right':check.bvh(check.solid('hand_right',check.RIGHT))}
        clear=1
        for j,f,pose in trace:
            if j!=i:continue
            drive=parts(n+'_drive',pose[:3],(pose[3],0,0))
            active=check.bvh(drive)
            if not active.overlap(near):issue[i,'loose carriage']+=1
            if active.overlap(chassis):issue[i,'buried']+=1
            for key,solid in obstacles.items():
                if active.overlap(solid):issue[i,'drive vs '+key]+=1
                if not f and near.overlap(solid):issue[i,'rail vs '+key]+=1
            clear=min(clear,check.diameter(drive,z),check.diameter(rail,z))
            count+=1
        if clear<margin:issue[i,'optical opening']+=1
        print('Rivet',gun,'cone',round(clear,4),round(margin,4))
    ports=next(p for p in (HERE.parent/'Source/Flux',fit.SRC)if(p/'RivetPorts.inl').exists())
    passable=0
    for i,line in enumerate((ports/'RivetPorts.inl').read_text().splitlines()[1:]):
        x,y,z=floats(line)[:3]
        if fit.KINDS[i]not in ('Steam','Arc','Bloom','Fire','Frost'):continue
        axis,margin,fixtures=fixture(i)
        limits=check.bvh(np.concatenate(fixtures))
        bodies=[fit.geom(fit.NAMES[i]+'_frame'),fit.geom(fit.NAMES[i]+'_action')]
        frame=check.bvh(np.concatenate(bodies))
        for j in range(6):
            t=j/5
            jet=parts('rivet_valve',(x,y+.4*t,z+.14*t),(0,0,-22))
            if not check.bvh(jet).overlap(frame):issue[i,'base gap']+=1
            if check.diameter(jet,axis)<margin or check.bvh(jet).overlap(limits):issue[i,'vent sight']+=1
            passable+=1
    print('Rivet',count,'frames and',passable,'valve poses. Contact exceptions',dict(issue),flush=True)
    assert not issue
if __name__=='__main__':checks()
