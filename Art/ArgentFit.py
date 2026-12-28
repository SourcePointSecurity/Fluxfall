"""Numerical and portrait studies. Reads Ironwork's assembler and the shipped Highline test helpers."""
from Argent import *
sys.path.insert(0,str(ROOT/'Art'))
from IronFit import Sheet,write_png,props,sleeve,world,receiver,grip,assembled,PIN,locations,magazine,read,PINS,LOADS,RIGS
from IronParts import data,deserialize
from HighlinePose import cast_wrist
from HighlineCheck import Solid
@lru_cache(None)
def readpart(k):
    return list(deserialize(data(k,OUT))) if k.startswith('argent_') else props(k)
def rig(i,t=0,ads=0,kick=0,pump=0,spell='',charge=.5,focus=0,pull=0,suit=None):
    s=i if suit is None else suit
    name=lambda n:key(s,n)
    gun=receiver(i,ads,kick,t)
    if spell:gun=add(gun[0],(0,0,-10)),add(gun[1],(0,0,18))
    k,p,r=grip(i,t,kick,pump)
    # (part, parent, position, rotation, scale) in topological order
    yield 'Gun','Root',*gun,1
    yield 'lyra','Gun',PIN[i],A,1
    for n,v,w,u in locations(i,kick,t,pump=pump):yield n,'Gun',v,w,u
    yield name('hand_right'),'Gun',RIGHT,A,1
    yield name('hand_trigger'),name('hand_right'),TRIGGER,(0,-10*kick,0),1
    yield name('distal'),name('hand_trigger'),(3.02,-2.54,2.74),(0,-5*kick,0),1
    if spell:
        k=spell;p,r=cast_wrist(spell)
    yield name('hand_'+k),'Root' if spell else 'Gun',p,r,1
    if spell in ('cast','cup','point'):
        yield name('hand_'+k+'_index'),name('hand_'+k),INDEX,(2*pull,12*pull,0),1
        yield name(k+'_flex'),name('hand_'+k),(7,.55,.23),(0,7*pull,0),1
    left=p if spell else add(gun[0],spin(p,gun[1]))
    wrist=add(gun[0],spin(RIGHT,gun[1]))
    yield name('sleeve_left'),'Root',left,*sleeve(left,(6,-25+1.5*ads,-42))
    yield name('sleeve_right'),'Root',wrist,*sleeve(wrist,(6,28-1.5*ads,-42))
    yield name('meter'),name('sleeve_left'),METER,(0,-60+120*charge,0),1
    yield name('shuttle'),name('sleeve_left'),(-22.24+2.04*charge,0,6.62),A,1
    if focus:yield 'focus'+str(focus),name('sleeve_left'),A,A,1
def pose(i,**kw):
    graph={}
    for n,parent,p,r,s in rig(i,**kw):
        graph[n]=(parent,p,r,s)
        if n=='Gun' or not s:continue
        bits=read(n) if n.startswith(RIGS[i]+'_') else readpart(n)
        k=n
        while k!='Root':
            k,a,b,c=graph[k]
            bits=world(bits,a,b,c if isinstance(c,tuple) else (c,c,c))
        yield from bits
def draw():
    from PIL import Image
    def close(i):
        for n,p in [('hand_cast',A),('hand_cast_index',INDEX),('sleeve_left',A),('meter',METER),('cast_flex',(7,.55,.23)),('shuttle',(-21.48,0,6.62))]:
            yield from world(readpart(key(i,n)),p,(0,28,0) if n=='meter' else A)
    panel=Sheet(1,3,1030,396)
    flight=Sheet(4,3,650,366)
    for i in range(3):
        panel.view(i,close(i),(.16,.77,-.73),origin=(-8,0,1),scale=19)
        for j,opts in enumerate([{},dict(ads=1,focus=1),dict(t=.21,charge=.7),dict(spell=('point','cup','cast')[i],charge=.92,focus=i+1)]):
            flight.view(i*4+j,pose(i,**opts),(1,0,0),76 if j==1 else 94)
    for label,t in [('ArgentHands',panel),('ArgentMotion',flight)]:
        pic=Image.frombytes('RGB',(t.width,t.height),bytes(t.pixels));pic.save(HERE/(label+'.png'))
        pic.thumbnail((1230,806));pic.save(HERE/(label+'Small.png'))
if __name__=='__main__':draw()
