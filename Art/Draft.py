"""Author and verify the periodic RGBA field for the brazier volume.
R and G store the two components of a divergence-free flow to displace
samples. B and A store independent fuel and smoke concentrations. Both
are bounded to encode linearly. This is a numerical field, not color art.
"""
from pathlib import Path
import argparse, struct
import numpy as np
from scipy.ndimage import map_coordinates
N=2048
OUT=Path(__file__).with_name('T_Draft.tga')
def build():
    rng=np.random.default_rng(197569)
    y,x=np.mgrid[0:N,0:N].astype(np.float32)
    def wave(tiles):
        cells=rng.standard_normal((tiles,tiles)).astype(np.float32)
        # Cubic interpolation keeps fractional motion at full field resolution.
        return map_coordinates(cells,[y*(tiles/N),x*(tiles/N)],order=3,mode="grid-wrap")
    def octaves(base,gain,count):
        a=sum(gain**i*wave(base<<i) for i in range(count))
        return (a-a.mean())/a.std()
    def delta(a,axis):
        return np.roll(a,-1,axis)-np.roll(a,1,axis)
    psi=octaves(6,.3,6)
    vx,vy=delta(psi,0),-delta(psi,1)
    assert np.max(np.abs(delta(vx,1)+delta(vy,0)))<1.e-5
    field=np.stack((octaves(11,.57,7),vy/vy.std(),vx/vx.std(),octaves(8,.66,7)),axis=2)
    packed=np.rint(np.clip(127.5+44.*field,0,255)).astype(np.uint8)
    return struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)+packed.tobytes()
def validate(raw):
    assert len(raw)==18+4*N*N
    t=np.frombuffer(raw,dtype=np.uint8,offset=18).reshape(N,N,4).astype(np.float32)/255.
    for i,label in enumerate(['fuel','up','across','soot']):
        a=t[:,:,i]
        assert abs(a.mean()-.5)<.004 and .164<a.std()<.18
        assert ((a>.999)|(a<.001)).mean()<.014
        for x in (a,a.T):
            border=np.abs(x[0]-x[-1]).mean()
            internal=np.abs(x[1:]-x[:-1]).mean()
            assert border<1.9*internal+.002
        print(label,'mean %.4f std %.4f'%(a.mean(),a.std()))
    print('PASS Draft periodic curl, fuel and soot')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--write',action='store_true')
    raw=build()
    validate(raw)
    if p.parse_args().write:OUT.write_bytes(raw)
    assert OUT.read_bytes()==raw
