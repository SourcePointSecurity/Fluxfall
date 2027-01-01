"""Articulation studies for twelve mechanical melee families.

Each bank contains two wind-ups and two contacts. A technique layers a
shorter attack into the heavy motion. Rendered locally as 48 kHz mono S16.
"""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
if not (ROOT/'Flux.uproject').is_file():
    sys.path.insert(0,str(ROOT.parents[2]/'Art'))
import AtelierSound as audio
audio.BANK=ROOT/'Content'/'Audio'
audio.CHECK=ROOT/('Saved/ArmatureChecks' if (ROOT/'Flux.uproject').is_file() else 'QA/Study')

FIRST=2364
# Body resonance, air band limit, joint flutter, light wind-up, light impact.
DESIGN=(
    (1460,9300,93,.205,.177),   # seven separate ribs break the air
    (1990,8400,33,.182,.191),   # crossing blades
    (933,5830,159,.237,.213),   # double auger
    (632,2770,26,.274,.243),    # hollow chain and iron ballast
    (1190,4010,58,.151,.177),   # quick side handle
    (2160,7230,243,.213,.204),  # opposing cutters
    (1850,9720,42,.238,.204),   # three resonant tines
    (1290,5530,64,.178,.185),   # sprung fingers
    (938,4810,37,.259,.278),    # slotted bell with paired strikers
    (1380,6390,71,.246,.229),   # a hooked stone cutter
    (438,3140,25,.261,.237),    # hydraulic jaws
    (2340,9950,131,.163,.171),  # thin sprung foil
    (382,4110,72,.231,.236),    # pressure exhaust, staggered locks
    (1680,7750,37,.248,.221),   # five tines scrape across shale
    (1165,8260,54,.204,.217),   # swivel catch and hollow pole
    (628,5600,115,.252,.251),   # four tether stops
    (1910,9420,204,.169,.176),  # three wings stutter
    (1250,8520,47,.264,.233))   # spring hinge and a trailing edge

def joint(i,a,t,x,scale,contact,heavy):
    f=DESIGN[i][0]*scale
    if i==0:
        a.ratchet(t,.079*x,7,f,.23 if contact else .35,1 if contact else -1)
        a.hiss(t+.018,.12*x,1750,9900,.19,.013,.38,95.)
    elif i==1:
        for j in (0,1):
            a.strike(t+.027*x*j,.09*x,f*(1.19-.19*j),.85,.31,.95)
            a.hiss(t+.009*x*j,.095*x,2290+300*j,8510,.43,.016,.37,61.)
    elif i==2:
        a.zip(t,.169*x,f*.52,f*(.24 if contact else 1.55),.76,124.,.157,.007)
        a.ratchet(t+.026,.131*x,12 if heavy else 9,f,.29,-1)
    elif i==3:
        a.grit(t,.121*x,10 if heavy else 7,f*1.51,.62)
        if contact:a.strike(t+.051*x,.126,f*.45,1.72,1.7,.44)
        else:a.zip(t,.193*x,615.,239.,.57,47.,.22,.009)
    elif i==4:
        a.strike(t,.071*x,f,.61,.95,.49)
        a.strike(t+.045*x,.068,f*.54,1.4,1.,.47)
        a.hiss(t+.022*x,.076,219,1630,.75,.009,.39)
    elif i==5:
        a.hiss(t,.158*x,1430,8230,.53,.004,.4,243.)
        for j in (0,1):
            a.zip(t+.013*j,.157*x,f*(.43+j*.04),f*(.22 if contact else .68),.58,252.-j*21.,.118,.004)
    elif i==6:
        for j in (0,1,2):
            a.strike(t+.013*x*j,.122*x,f*(1.+.13*j),.79,.58,.89)
        a.hiss(t+.009,.123*x,650,3440,.46,.008,.38,47.)
    elif i==7:
        for j in (0,1,2):
            a.hiss(t+.021*x*j,.061*x,1100,7410,.54,.004,.29)
            a.strike(t+.021*x*j,.057*x,f*(1.25-.16*j),.8,.71,.86)
    elif i==8:
        # The inharmonic body and latch ring only under percussive excitation.
        for j,r in enumerate((1.,1.32,2.24,4.15)):
            a.strike(t+.006*j,.153*x,f*r,.94/(1+j*.27),.17,.94)
        a.strike(t+(.058 if contact else .079)*x,.13*x,f*.99,.64,.3,.87)
        a.hiss(t+.025,.157*x,390,2320,.31,.017,.47,28.)
    elif i==9:
        a.strike(t,.076,f*.47,1.51,1.37,.91)
        a.grit(t+.004,.135*x,17 if contact else 8,f*1.97,.45)
        a.hiss(t+.012,.111*x,1500,10600,.41,.009,.42)
    elif i==10:
        a.hiss(t,.145*x,107,937,.74,.016,.52,25.)
        a.zip(t,.132*x,f*.94,f*.34,.79,74.,.159,.013)
        a.strike(t+.074*x,.119*x,f*.83,1.42,1.37,.32)
    elif i==12:
        a.hiss(t,.193*x,116,2020,.74,.008,.33,58.)
        for j in range(3):
            a.strike(t+x*j*.019,.096*x,f*(1.62-.41*j),1.16,.84,.49)
        a.hiss(t+.066*x,.128*x,48.,648.,.68,.002,.28)
    elif i==13:
        for j in range(5):
            a.strike(t+.017*x*j,.114*x,f*(.8+j*.139),.63,.68,.72)
        a.grit(t+.014,.165*x,23 if contact else 9,f*.78,.37)
        a.hiss(t+.038,.155*x,410.,4570.,.37,.011,.69,34.)
    elif i==14:
        a.zip(t,.104*x,f*.58,f*1.36,.48,93.,.038,.006)
        a.strike(t+.045*x,.107*x,f*.55,1.14,.9,.72)
        a.strike(t+.079*x,.086*x,f*1.51,.64,.48,.62)
        a.hiss(t+.041,.11*x,641,7110,.42,.007,.62)
    elif i==15:
        for j,r in enumerate((1.73,.64,2.83,1.096)):
            a.strike(t+x*.023*j,.138*x,f*r,.88/(1.+.17*j),.51,.88)
        a.zip(t+.017,.165*x,f*.34,f*.67,.47,134.,.091,.019)
        a.hiss(t+.035,.14*x,247.,4450.,.32,.014,.39,83.)
    elif i==16:
        a.ratchet(t,.119*x,9 if contact else 6,f*.87,.35,1)
        for j in range(3):
            a.hiss(t+.033*x*j,.079*x,1340.,8170.,.5,.004,.34,153.)
        a.zip(t,.114*x,f*.66,f*.18,.57,174.,.21,.004)
    elif i==17:
        a.strike(t,.092*x,f*.76,.97,.65,.91)
        a.hiss(t+.009,.182*x,930.,8220.,.79,.033,.5,44.)
        a.strike(t+.059*x,.148*x,f*1.41,.83,.38,.86)
        a.grit(t+.062*x,.138*x,11 if contact else 4,f*1.4,.35)
    else:
        a.zip(t,.106*x,f*.638,f*(.37 if contact else 1.09),.45,231.,.041,.0023)
        a.strike(t+.008,.106*x,f,.89,.28,.93)
        a.hiss(t+.024*x,.085*x,2340,9850,.28,.0019,.42,179.)

def render(i,k):
    f,air,flutter,wind,hit=DESIGN[i]
    heavy,contact=bool(k&1),k>=2
    x=1.27 if heavy else 1.
    scale=.814 if heavy else 1.
    duration=x*(hit if contact else wind)
    a=audio.Foley((FIRST+4*i if i<12 else 2814+4*(i-12))+k,duration)
    if contact:
        a.zip(.0001,duration*.73,(146+f*.069)*scale,65.*scale,1.56,51.,.132,.00057,.26)
        a.hiss(.0005,.061*x,350.,air,.76,.0006,.22)
        a.hiss(.0034,duration*.85,61.,532.+f*.156,.59,.0037,.28,flutter*.55)
        a.strike(.001,.072,f*scale*.75,1.32,1.,.81)
        joint(i,a,.007,x,scale,True,heavy)
    else:
        a.hiss(0,.064*x,110.,1540.,.31,.004,.41)
        a.strike(.003,.036,f*scale,.56,.72,.61)
        a.hiss(.014,duration*.85,165.,air*.37,.56,.036*x,.48,flutter)
        a.hiss(.029*x,duration*.67,2180.,air,.18,.016*x,.32,flutter*.71)
        a.zip(.016*x,duration*.88,178.+f*.11,114.,.48,flutter,.218,.023*x,.51)
        joint(i,a,.012,x,scale,False,heavy)
    return a

def main():
    if '--tide' not in sys.argv:batch(0,12,FIRST,'ArmatureVoices')
    if '--classic' not in sys.argv:batch(12,18,2814,'ArmatureTideVoices')

def batch(start,end,first,name):
    book=audio.Bank('--write' in sys.argv,'--preview' in sys.argv)
    for i in range(start,end):
        for k in range(4):
            book.record(render(i,k),(.068,.077,.103,.115)[k],.71)
    book.finish(first,(end-start)*4,range(end-start),name)
if __name__=='__main__':main()
