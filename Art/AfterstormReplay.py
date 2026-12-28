"""Portable replay of the receiver, magazine coupling, settled wrists and attachments."""
import sys,re,zlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from AfterstormStudio import *
from AuroraFit import receiver,sleeve,props,grip as pair_grip,PINS
from functools import lru_cache
import importlib.util
def optic_source():
    spec=importlib.util.spec_from_file_location('optic',HERE/'OculusData.py')
    table=importlib.util.module_from_spec(spec);spec.loader.exec_module(table)
    return table
optic=optic_source()
assert tuple(r[0] for r in optic.rows[58:62])==tuple(NAMES)
FPS=30;COUNT=180
ONE=(1.,1.,1.)
SCREENS=(20.,29.,46.,21.)
def glasses(i,opt=0):
    for k,p,s in optic.layout(i+58,opt):yield k,p,A,s
def suffixes(i):
    return tuple(NAMES[i]+'_'+s for s in SLOTS)
def seat(i):
    return 5 if i==1 else 0
@lru_cache(None)
def samples():
    d={}
    for line in zlib.decompress((HERE/'AfterstormSamples.z').read_bytes()).splitlines():
        x=list(map(float,line.split()))
        index,f=int(x[0])-53,int(x[1])
        assert len(x)==74 and (index,f)not in d
        d[index,f]=x
    assert len(d)==COUNT*4
    return d
def readout(i,f):
    return samples()[i,f][2:12]
def parts(i,f):
    a=samples()[i,f]
    x,z,dx,dy,dz,pitch,yaw,roll=a[12:20]
    q=(x,0,z)
    r=(pitch,yaw,roll)
    p=add((dx,dy,dz),sub(q,spin(q,r)))
    mp,mr,_=magazine(a[3],seat(i))
    assert math.dist(p,mp)<.0001 and math.dist(r,mr)<.0001
    yield 'frame',A,A
    yield 'iron',A,A
    yield 'mag',p,r
    for j,key in enumerate(('action','rotor','pawl_l','pawl_r','trigger','cam')):
        k=20+9*j
        d,r,q=tuple(a[k:k+3]),tuple(a[k+3:k+6]),tuple(a[k+6:k+9])
        yield key,add(d,sub(q,spin(q,r))),r
def arms(i,f):
    _,t,finger,*_=readout(i,f)
    k,p,r=pair_grip(seat(i),t)
    yield 'hand_right',RIGHT,A
    yield 'hand_trigger',add(RIGHT,TRIGGER),(0,-10*finger,0)
    yield 'hand_'+k,p,r
def mount(i,f,opt=0):
    ads,t,kick,*_,roll,pitch,yaw,height=readout(i,f)
    p,r=receiver(seat(i),ads,.47*kick,t,angle=(roll,pitch,yaw,height))
    if opt>=0:p=add(p,(0,0,-(optic.rows[i+58][2]-11)*smooth(.07,1.,ads)))
    return p,r
def parse(i,file):
    for line in (HERE.parent/'Source/Flux'/(file+'Seats.inl')).read_text().splitlines():
        if line.strip().endswith(f'// {i+58} {NAMES[i]}'):
            return tuple(map(float,re.findall(r'-?\d+(?:\.\d+)?',line.split('//')[0])))
    raise ValueError(file)
def pattern(i,die,a,hit,breath=0):
    x,y,z,s=parse(i,'Caravan')
    k=('gilt','wing','cask')[die]
    t=18*a+4*breath+12*hit
    motion=[
        [('feed',(-.52*a+.43*hit,0,0),0),('crown',(-.19*a,0,0),57*a+13*hit+2*breath)],
        [('upper',(-.34*a,0,.18*a),t),('lower',(-.34*a,0,-.18*a),-t)],
        [('wheel',A,63*a+54*(1-hit)+2*breath),('valve',(-.39*a-.23*hit,0,0),-18*a)]][die]
    for slot,d,r in [('body',A,0),*motion]:
        yield 'beacon_gear_'+k+'_'+slot,add((x,y,z),mul(d,s)),(0,0,r),(s,s,s)
def charm(i,guard,core,fire,swing,u):
    key=int(guard)+2*int(core)
    x,y,z,w=parse(i,'Tally')[key*4:key*4+4]
    assert w>0
    end=(x,y-w,z)
    anchor=add(end,spin((.437,0,0),(14,-158,0)))
    yield 'arm',end,(0,-90,0),(w,1,1),False
    yield 'hinge',anchor,(14,-158,0),ONE,False
    k='kiln'if fire else 'storm'
    r=(14,-158,swing)
    yield k,anchor,r,ONE,False
    for s,a in zip(sides,('_l','_r')):
        socket=(.052,.661*s,-1.236) if fire else (-.066,.48*s,-1.199)
        rot=(0,s*(3+13*u if fire else 7*u),s*(3-24*u if fire else 16-32*u))
        yield k+a,rot,r,(anchor,socket),True
