"""Independent sweep of the channel flow law and its derivatives."""
from pathlib import Path
import numpy as np
here=Path(__file__).resolve().parent
script=(here.parent/'Art/Atlas/Atmosphere.py').read_text(encoding='utf8')
assert '76.*v-1.68*time+seed+x*x*(1.63+.65*sin(14.*v-.55*time+seed))' in script
X=np.linspace(-1.,1.,33)[None,None,:]
V=np.linspace(0.,1.,17)[None,:,None]
n=0
lo=1000.;hi=-1000.;peak=0.
for t0 in (0.,57.,131.,300.,1800.,3600.,86400.):
    T=t0+np.linspace(0.,40.,241)[:,None,None]
    for seed in (-14*.62,-3*.62,10*.62):
        phase=14*V-.55*T+seed
        ex=X*X*(1.63+.65*np.sin(phase))
        ds=2.*X*(1.63+.65*np.sin(phase))
        dt=-1.68-.65*.55*np.cos(phase)*X*X
        dv=76.+.65*14.*np.cos(phase)*X*X
        assert np.max(ex)<=2.28001 and np.max(abs(ds))<=4.56001
        assert np.max(dt)<0. and np.min(dv)>0.
        vel=-dt/dv
        lo=min(lo,np.min(vel));hi=max(hi,np.max(vel))
        peak=max(peak,np.max(abs(ds)));n+=vel.size
msg=f'PASS {n} molten flow samples to 24h. Width derivative <= {peak:.4f}, downhill speed {lo:.6f}..{hi:.6f} UV/s'
print(msg);(here/'Lava.txt').write_bytes((msg+'\n').encode('ascii'))
