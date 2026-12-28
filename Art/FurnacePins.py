
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FurnaceRig import ROOT,bvh,OUT,add
D=ROOT/'Content/Models'
def load(f,y=0):
    for row in f.read_text().splitlines():
        f=list(map(float,row.split()))
        yield [add((0,y,0),f[j:j+3]) for j in (3,9,6)]
frames={f.stem[:-6]:f for d in (D,ROOT/'Saved/Ironwork/Guns/Content/Models',ROOT/'Saved/Lodestar/Foundry/Content/Models',ROOT/'Saved/Brassline/Foundry/Content/Models')for f in d.glob('*_frame.tri')}
missing=[]
for n,f in frames.items():
    y=dict(cadence=-2,bellows=-2.5,cleaver=-3.3,trident=-1.95,pitch=-2.35,
           duet=-2,hailstone=-3.15,shiver=-2.15,diadem=-2.65).get(n,-3.15 if n in 'reed ox kite sundog chasm bellvine krait bobbin ratchet accord shrike'.split() else 0)
    frame=bvh(load(f))
    for k in ('juno','cairn','beryl','lyra'):
        pin=bvh(load((OUT if k in ('juno','cairn') else D)/(k+'.tri'),y))
        if not frame.overlap(pin):missing.append((n,k))
print('Missing contacts',missing,'of',len(frames)*4)
assert not [m for m in missing if m[1] in ('juno','cairn')]

