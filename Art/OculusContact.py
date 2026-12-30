"""Blender geometry regression for field and showroom optics.

blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/OculusContact.py
Read-only. Disables bytecode and uses triangle/triangle intersections on the
same centimeter meshes as the receiver and the mounted sights.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from TrinketFit import source,tree
from OculusData import layout,rows
from ArsenalDesign import NAMES,SOCKETS
from OculusProbe import read,db,base
import numpy as np

def geometry(index,part):
    kit=list(layout(index,part))
    return [source(name)*scale+offset for name,offset,scale in kit]

def shell(key):
    if key.startswith('chased_'):
        return source(key)
    return read(key).reshape((-1,3))

def check():
    problems=[]
    checked=0
    least=(1e9,'')
    code=(base/'OpticMount.cpp').read_text()
    assert 'Press.Saddle(Kits[3],Row,false' in code
    assert 'Press.Saddle(Library[3],Current,Part!=0' in code
    for text in ('Collar=Index==18','Collar?1.16:.48','Collar?2.28:1.50','Collar?1.87:1.22'):
        assert text in code,text
    for i,(name,x,z,top,width,kind,fits) in enumerate(rows):
        assert db[i][0]==name
        mounting='action' if db[i][-1] else 'frame'
        variants=[name]+(['chased_'+name] if 5<=i<=21 else [])
        # The last four seats are shared with the Highwater family's new
        # receiver bodies. Test the actual parts of both families.
        if i>=58:variants.append(('gannet','killick','snowline','thresher')[i-58])
        if i>=58:variants.extend((('fulmar','helmsman'),('catspaw',),('polestar','shearwater'),('cutwater',))[i-58])
        if i>=58:variants.extend(key for key,port in zip(NAMES,SOCKETS) if port+5==i)
        for live in variants:
            hosts={side:tree(shell(live+'_'+side)) for side in ('preview',mounting)}
            shoe,optic=geometry(i,0)
            foot=tree(shoe)
            for side,hull in hosts.items():
                matches=len(hull.overlap(foot))
                least=min(least,(matches,live+'_'+side))
                if not matches:problems.append((i,live,side,'gap under saddle'))
                checked+=1
            # The prism mount can travel with the action instead of the body.
            # Its footprint is independent of the chosen powered optical tube.
            powered=tree(geometry(i,1)[0])
            if not hosts[mounting].overlap(powered):problems.append((i,live,mounting,'gap under coupler'))
            checked+=1
        for part in range(5):
            stack=geometry(i,part)
            for j in range(len(stack)-1):
                if not tree(stack[j]).overlap(tree(stack[j+1])):problems.append((i,name,part,j,'stack seam'))
                checked+=1
        (span,scale,_,_)=fits[0]
        for label in ('iron','reflex','point','scout','range','nocturne','marksman','sniper'):
            glass=source('optic_'+label)*[span,scale,scale]+[x,0,z]
            if not foot.overlap(tree(glass)):problems.append((i,name,label,'gap under optic'))
            checked+=1
    print(f'Optic contacts {checked}. Minimum saddle intersections {least}. Missing {len(problems)}.')
    if problems:print(problems[:15])
    assert not problems

if __name__=='__main__':check()
