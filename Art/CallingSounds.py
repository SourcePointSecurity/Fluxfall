"""Fluxfall class cast, prime, transformation and cooldown one-shots.

Reads class shape and element from the same rows as combat. Each take has
an attack, a material response and a short mechanical tail. Mono 16-bit PCM.
"""
from pathlib import Path
import hashlib,re,sys
import numpy as np
from HighwaterSound import OUT,RATE,Scene,read,write

ROOT=Path(__file__).resolve().parents[1]
RULES=(ROOT/"Source/Flux/VocationAspects.inl").read_text(encoding="utf8")
BOOK=re.findall(r'\{C::(\w+),T::(\w+),P::(\w+),.*?//\s*(\w+)',RULES)
FIRST=1804
assert len(BOOK)==73 and RATE==48000

def surface(s,t,tone,span,scale,strength):
    if tone=="Water":
        # A pressure jet carries several independent rising air pockets.
        s.air(t,span*.89,strength,178,1644,.007,.41)
        s.air(t+.015,span*.54,strength*.58,2207,8805,.022,.46)
        for _ in range(6):
            start=t+s.r.uniform(.012,.42*span)
            freq=s.r.uniform(196,1544)*scale
            s.bend(start,s.r.uniform(.029,.075),strength*.29,freq,freq*1.68,.004,.33,1.46,.22)
    elif tone=="Fire":
        s.air(t,span*.88,strength,71,915,.009,.39)
        s.air(t+.015,span*.71,.6*strength,1481,7190,.01,.48)
        s.grains(t,span*.71,23,.54*strength,13025,2320)
    elif tone=="Volt":
        s.bend(t,span*.58,strength*.53,2940*scale,270*scale,.004,.56,2.3,3.2)
        for _ in range(5):
            q=t+s.r.uniform(0,.54*span)
            s.air(q,s.r.uniform(.006,.024),strength,2382,12275)
    elif tone=="Frost":
        s.grains(t,span*.69,18,strength*.73,13540,4630)
        s.ring(t+.013,2840*scale,span*.74,.40*strength)
        s.air(t+.027,span*.32,.48*strength,480,2955)
    elif tone=="Light":
        s.air(t,span*.47,.41*strength,2218,8050,.026,.64)
        s.bend(t+.011,span*.65,.49*strength,2077*scale,627*scale,.017,.43,1.44,.83)
        s.grains(t+.056,span*.46,11,.25*strength,12100,6670)
    elif tone=="Shadow":
        s.air(t,span*.9,.8*strength,90,1140,.041,.52)
        s.bend(t,span*.81,.74*strength,984*scale,97,.015,.46,2.62,2.1)
    elif tone=="Gravity":
        s.body(t,.73*scale,.62*strength)
        s.bend(t+.009,span*.63,.6*strength,451,81,.003,.62,4.12,1.02)
        s.air(t+.063,span*.43,.46*strength,2294,6820)
    elif tone=="Growth":
        s.air(t,span*.73,.72*strength,264,2342,.011,.47)
        s.grains(t+.027,span*.55,17,.59*strength,7781,803)
    else:
        s.snap(t,.71*scale,.81*strength)
        s.air(t+.009,span*.41,strength,278,1704)
        s.ring(t+.039,939/scale,span*.56,.47*strength)

def geometry(s,shape,span,scale,intensity):
    if shape in ("Fan","Wave"):
        count=3 if shape=="Fan" else 5
        for j in range(count):
            s.air(.009+j*.34*span/count,.059,.48*intensity,120+j*181,2180+1535*j,.009,.58)
    elif shape in ("Anvil","Fountain"):
        s.bend(.012,.12,.43*intensity,984,96 if shape=="Anvil" else 1468,.021,.55,1.4,.62)
        s.body(.064,.78*scale,.74*intensity)
    elif shape in ("Net","Sentry"):
        count=4 if shape=="Sentry" else 3
        for j in range(count):
            s.snap(.021+j*(.029 if count==4 else .037),.66*scale,(.67-.064*j)*intensity)
    elif shape in ("Reef","Bastion"):
        s.snap(.016,.86*scale,.65*intensity)
        s.grains(.041,span*.45,13,.49*intensity,6244,824)
        s.air(.067,span*.48,.40*intensity,214,1525,.021,.48)
    elif shape in ("Beam","Javelin"):
        s.air(.004,.074,.69*intensity,1837,9027,.016,.53)
        s.bend(.041,.11,.51*intensity,3915/scale,218,.008,.38,4.85,1.26)
    elif shape in ("Falcon","Claw"):
        for onset in (.006,.063):
            s.air(onset,.087,.74*intensity,701,5457,.019,.32)
            s.bend(onset+.016,.072,.52*intensity,842*scale,158,.007,.47,.74,1.6)
    else:
        s.fizz(.016,.153,2141*scale,.46*intensity)
        s.air(.06,.111,.44*intensity,220,4219,.029,.52)

def build(index,event):
    actor,tone,shape,name=BOOK[index]
    duration=(.252,.211,.326,.223)[event]+.003*((index*11+event*5)%10)
    key=FIRST+4*index+event
    s=Scene(key,duration)
    scale=.81+.034*((sum(map(ord,name))+3*len(actor))%13)
    if event==0:
        s.snap(0,.77*scale,.63)
        s.body(.012,.74*scale,.64)
        surface(s,.016,tone,duration,scale,.7)
        geometry(s,shape,duration,scale,.58)
    elif event==1:
        s.air(0,.043,.58,441,4670,.006)
        s.snap(.026,.60*scale,.61)
        surface(s,.037,tone,duration*.83,scale,.41)
    elif event==2:
        s.body(.016,1.03*scale,.72)
        s.air(0,.097,.43,449,6201,.031,.6)
        geometry(s,shape,duration,scale,.93)
        surface(s,.049,tone,duration*.82,scale,.84)
    else:
        s.air(0,.09,.52,163,2584,.005,.38)
        surface(s,.012,tone,duration*.8,scale,.48)
        s.snap(.061,.89*scale,.68)
        s.body(.071,.56*scale,.44)
    s.room(.123,.094 if event==1 else .14,5125)
    return s.finish((.062,.053,.067,.056)[event],.642)

def main():
    verify="--verify" in sys.argv
    if not verify:OUT.mkdir(parents=True,exist_ok=True)
    seen=set()
    lengths=[]
    levels=[]
    for index in range(len(BOOK)):
        for event in range(4):
            sample=FIRST+4*index+event
            pcm=build(index,event)
            if not verify:write(sample,pcm)
            stored=read(sample)
            assert len(stored)==len(pcm) and abs(stored[0])+abs(stored[-1])<.0001,sample
            assert np.max(abs(stored*32768-np.rint(pcm*32767)))<=1,sample
            assert .023<np.std(stored)<.074 and .10<np.max(abs(stored))<.66,sample
            assert .2<len(stored)/RATE<.36 and abs(np.mean(stored))<.003,sample
            seen.add(hashlib.sha256(stored.tobytes()).hexdigest())
            lengths.append(len(stored));levels.append(np.std(stored))
    assert len(seen)==292 and sample==2095
    print("Class FX PASS 292 unique samples, 1804-2095, 48 kHz mono 16-bit,%6.3f to %.3fs, RMS %.3f to %.3f, %d bytes"%
          (min(lengths)/RATE,max(lengths)/RATE,min(levels),max(levels),2*sum(lengths)))
if __name__=="__main__":main()
