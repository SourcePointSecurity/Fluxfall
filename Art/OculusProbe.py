"""Read every actual weapon, ocular and rail socket. CPU, one worker."""
from pathlib import Path
import sys,os,math,re
for k in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','NUMEXPR_NUM_THREADS'):os.environ[k]='1'
sys.dont_write_bytecode=True
import numpy as np
here=Path(__file__).resolve().parent
root=next(p for p in here.parents if (p/'Content/Models/bobbin_preview.tri').is_file())
staged=root/'Saved/Launch/PostImpact/Source/Flux'
src=here.parent/'Source/Flux'
base=src if (src/'PrismSeats.inl').is_file() else staged if staged.is_dir() else root/'Source/Flux'
db=[]
for line in (base/'PrismSeats.inl').read_text().splitlines():
    if '{'in line:
        fields=line.split('{')[1].split('}')[0].split(',')
        db.append((line.split()[-1],*map(float,fields[:-1]),'true'in fields[-1]))
assert len(db)==62
def read(k):
    p=here.parent/'Content/Models'/(k+'.tri')
    if not p.is_file():p=root/'Content/Models'/(k+'.tri')
    t=np.fromstring(p.read_bytes(),sep=' ').reshape(-1,12)[:,3:].reshape(-1,3,3)
    from OculusTrim import omit
    return t[~omit(k,t)]
def radius(t,z=0,dx=38,xmin=0):
    p=t-[[-dx,0,z]]
    p=p[p[:,:,0].max(axis=1)>xmin+.001]
    p=p[:,:,1:]/np.maximum(p[:,:,:1],.001)
    q=p[:,[1,2,0]]
    det=p[:,:,0]*q[:,:,1]-p[:,:,1]*q[:,:,0]
    if ((det.min(axis=1)>1.e-11)|(det.max(axis=1)<-1.e-11)).any():return 0.
    d=q-p
    f=-(p*d).sum(axis=2)/np.maximum((d*d).sum(axis=2),1.e-16)
    nearest=p+d*f.clip(0,1)[:,:,None]
    return math.sqrt((nearest*nearest).sum(axis=2).min())
def height(t,apex,ratio,dx=38):
    # Maximum angular position of solid surfaces relative to the opened sightline.
    # Use a conservative rectangular tube around the line of sight.
    x=t[:,:,0]+dx;y=t[:,:,1];z=t[:,:,2]
    ok=(x.max(axis=1)>1.)&((y-ratio*x).min(axis=1)<0.)&((y+ratio*x).max(axis=1)>0.)
    return max(apex,(z+ratio*x)[ok].max())
def report():
    for i in range(1,5):
        t=read('prism'+str(i))
        print('Prism',i,t.min(axis=(0,1)),t.max(axis=(0,1)),'r',round(radius(t,0,50)*50,2))
    print('seat, name, x, axis, power, AABB max z, angular bore unmodified, required z for .035/.05/.06/.08 aperture, top at rail +/-4cm')
    for j,seat in enumerate(db):
        name,x,z,scale,top,*_=seat
        t=read(name+'_preview')
        h=[height(t,z,bore)for bore in (.035,.05,.06,.08)]
        roi=(t[:,:,0].min(axis=1)<x+4)&(t[:,:,0].max(axis=1)>x-4)
        print(f'{j:>2} {name:<10s}{x:4.0f}{z:4.0f}{scale:5.2f} {t[:,:,2].max():5.1f} {radius(t,z)*100:5.2f}',*['%4.1f'%v for v in h],'%5.1f'%t[roi,:,2].max())
if __name__=='__main__':report()
