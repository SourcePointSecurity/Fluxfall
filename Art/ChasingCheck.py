"""Validate the optional 1.2.1 frame kit, closed geometry and exact cuts.
python -B Art/ChasingCheck.py
"""
import sys
sys.dont_write_bytecode=True
from Chasing import *
import ChasingCuts
import numpy as np

def contacts(i,part):
    # The solid added hardware should be one connected assembly per station.
    # Reject unsupported parts even if a frame would hide them in projection.
    pieces=extra(i,part)
    groups=islands(pieces)
    old=source(NAMES[i]+'_'+part)
    base=islands(old)
    count=len(base)
    all_bounds=np.array([g.bounds(t) for t in base+groups])
    lo=all_bounds[:,:,0];hi=all_bounds[:,:,1]
    # Small clearances under one millimetre at hinges and captive pins.
    close=np.all((lo[:,None,:]<=hi[None,:,:]+.092)&(hi[:,None,:]+.092>=lo[None,:,:]),axis=2)
    keep=np.arange(len(all_bounds))<count
    while True:
        more=keep|np.any(close[keep],axis=0)
        if np.array_equal(more,keep):break
        keep=more
    assert keep.all(),(i,part,int((~keep).sum()),(lo[~keep][0]+hi[~keep][0])*.5)
def check(i):
    key=NAMES[i]
    path=lambda suffix:OUT/('chased_'+key+'_'+suffix+'.tri')
    existing=lambda s:(OUT/(key+'_'+s+'.tri')).read_bytes()
    rows=[]
    for role in ['frame','mag']+(['action']if i>=13 else []):
        data=path(role).read_bytes()
        assert validate(data,key+' '+role)>=len(existing(role).splitlines())*.94
        rows.append(data)
        if role!='action':contacts(i,role)
        colors=set(tuple(map(int,r.split()[:3]))for r in data.splitlines())
        if role=='frame':assert SWATCH['signal']in colors and len(colors)<=19
    full=path('preview').read_bytes()
    assert full==b''.join(rows)
    total=len(full.splitlines())
    assert total<15600 and total>len(existing('preview').splitlines())
    if i in JACKET:
        coat=path('machined_preview').read_bytes()
        assert coat.startswith(full)
        assert (len(coat.splitlines())-total)==len(existing('machined_preview').splitlines())-len(existing('preview').splitlines())
    return total

if __name__=='__main__':
    assert len(list(OUT.glob('chased_*.tri')))==67
    courier=(OUT/'chased_courier_preview.tri').read_bytes()
    assert courier==(OUT/'courier_preview.tri').read_bytes().rstrip()+b'\n'+(OUT/'courier_mag.tri').read_bytes()
    print('Resting geometry:',sum(check(i)for i in USE),'triangles over 17 receivers')
    assert ChasingCuts.DEST.read_text()==ChasingCuts.bake()
    print('67 frame, moving-part and studio files verified')
