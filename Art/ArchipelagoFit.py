"""Independently reproduce the six Gunsmith mounts and Studio optic masks.

Run python -B Art/ArchipelagoFit.py --measure to inspect the measurements
before integration, then python -B Art/ArchipelagoFit.py to compare installed
tables to the actual .tri receiver, magazine and moving accessory volumes.
"""
from pathlib import Path
import sys,os,struct
os.environ['OPENBLAS_NUM_THREADS']='1'
sys.dont_write_bytecode=True
import numpy as np
import WorkshopSeat as w
import TrinketSeat as c
import FiringSeat as f

BASE=Path(__file__).resolve().parents[1]
NAMES='fulmar catspaw polestar cutwater helmsman shearwater'.split()
SOCKETS=(53,54,55,56,53,55)
OPTICS=(58,59,60,61,58,60)

def initialise():
    if len(w.N)==61:
        w.N+=NAMES
        w.tips+=[w.tips[i] for i in SOCKETS]
        w.LIGHT.add(62)
        for i,b in enumerate(SOCKETS,61):
            for attr in ('GUIDE','CHIN','STOPS','TORCH'):
                dest=getattr(w,attr)
                if b in dest:dest[i]=dest[b]
        w.STOPS[62]=19.65
    assert w.N[61:67]==NAMES and len(w.tips)>=67
    assert 62 in w.LIGHT and w.STOPS[62]==19.65 and w.STOPS[65]==41.47

def mask(name):
    def read(k):return np.fromstring((BASE/'Content/Models'/(name+'_'+k+'.tri')).read_bytes(),sep=' ').reshape(-1,12)
    a,iron=read('preview'),read('iron')
    assert np.array_equal(a[-len(iron):],iron)
    # FluxShapeData preserves insertion order of the first use of each color.
    # Hash the section vertex counts and full float32 positions just like
    # OutriderGlass::Matches. A signature mismatch must never suppress a sight.
    colors=a[:,:3].astype(int)@[65536,256,1]
    h=2166136261;owners=[]
    for key in dict.fromkeys(colors.tolist()):
        group=np.flatnonzero(colors==key)
        vertices=np.float32(a[group,3:]).ravel()
        vertices[vertices==0.]=0.
        h=((h^(3*len(group)))*16777619)&0xffffffff
        for n in vertices.view(np.uint32).tolist():h=((h^n)*16777619)&0xffffffff
        owners.append(group)
    removed=np.concatenate(owners)>=len(a)-len(iron)
    changes=np.flatnonzero(np.diff(np.r_[False,removed,False])).reshape(-1,2)
    assert all(j>i>=0 for i,j in changes)
    assert sum(j-i for i,j in changes)==len(iron)
    return len(a),h,changes

def masks():
    # Validate both packing order and offset against an established receiver.
    a,h,cuts=mask('thresher')
    assert (a,h,len(cuts))==(23484,0xc5d210a6,5)
    runs=[];signatures=[]
    for index,name in zip(OPTICS,NAMES):
        a,h,cuts=mask(name)
        signatures.append('    {%d,{%d,0x%08xu,%d,%d,false,true}}, // %s_preview'%(index,a,h,623+len(runs),len(cuts),name))
        runs+=['    {%d,%d},'%(u,v) for u,v in cuts]
    return runs,signatures

def mount_tables():
    initialise()
    f.hardware.make()
    swept=f.swept()
    brands,prisms=map(c.rows,('TallySeats.inl','PrismSeats.inl'))
    mounts=[];eyes=[];actions=[]
    for i,(name,seat) in enumerate(zip(NAMES,OPTICS),61):
        slots=list(w.socket(i))
        # The Polestar's two guide rods end before its wider exit collar.
        # Use the collar radius for the sleeve. This is also in WorkshopSeat.
        if i==63:slots[6]=slots[7]=1.26
        assert len(slots)==30 and all(np.isfinite(slots))
        assert slots[0]>20 and slots[1]+3.16*slots[4]<9.48 and slots[1]+2.97*slots[7]<9.20,(i,slots)
        assert slots[13]<0 and slots[16]<0 and slots[20]<0
        mounts.append(' {'+', '.join('%.3f'%x for x in slots)+'}, // %d %s'%(i,name))
        slots=[float('%.3f'%x) for x in slots]
        _,x,y,z,length,gap=c.seat(i,brands[seat],prisms[seat],slots)
        assert gap>=4.1 and length<=8.2,(name,gap,length)
        pts=[x,y,z,length]
        eyes.append(' {%.4f,%.4f,%.4f,%.4f}, // %d %s'%(x,y,z,length,i,name))
        moving=f.project(i,swept,slots,[float('%.4f'%v) for v in pts],brands[seat],prisms[seat])
        line='{{'+','.join('{%.4f,%.4f,%.4f,%.4f}'%p for p in moving)+'}}'
        actions.append(' '+line+', // %d %s'%(i,name))
    return {'WorkshopSeats.inl':mounts,'TrinketSeats.inl':eyes,'FiringSeats.inl':actions}

def rows():
    result=mount_tables()
    result['OpticSpans'],result['StudioMasks']=masks()
    return result

if __name__=='__main__':
    generated=rows()
    for file,lines in generated.items():
        if '--measure' in sys.argv:
            print(file+'\n'+'\n'.join(lines))
        else:
            path=w.SOURCE/(file if file.endswith('.inl') else 'ChasingCuts.inl')
            assert '\n'.join(lines) in path.read_text(),path.name
    print('PASS six mounts, 30 moving fittings, six independent Studio masks')
