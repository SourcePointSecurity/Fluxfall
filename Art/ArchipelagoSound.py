"""Twenty-four original dry, mechanical weapon effects. No external samples.

Each family gets a shot, magazine exchange, short ready signal and a contact
signature. Generate via python -B Art/ArchipelagoSound.py, audit via --verify.
"""
from pathlib import Path
from argparse import ArgumentParser
import numpy as np
from HighwaterSound import Scene, RATE, write, read

IDS=range(1472,1496)
MASS=(.729,1.274,1.183,1.352,.824,1.023)
METAL=(1644.,493.,2310.,667.,971.,1292.)
NAMES='Fulmar Catspaw Polestar Cutwater Helmsman Shearwater'.split()

def fire(n,f):
    w,r=MASS[f],METAL[f]
    s=Scene(n,(.255,.532,.719,.563,.314,.556)[f])
    # Short, differentiated initial pressure impulses. Never add a fake
    # second gunshot. Automatic fire continues only while RT is held.
    s.snap(0,w,.63)
    s.body(.002,w,1.13)
    s.air(.001,.109*w,1.09,560,10200)
    if f==0:
        s.snap(.016,.472,.58)
        s.bend(.008,.112,.51,1380,148,power=6.3,grit=.64)
        s.grains(.016,.087,17,.29,11125)
        s.snap(.056,.58,.19)
    elif f==1:
        s.air(.012,.225,.67,130,1376)
        s.ring(.009,r,.286,.24)
        s.bend(.001,.19,.53,642,72,power=5.,grit=.31)
        for i in range(4):
            s.snap(.117+.023*i,.49,.29-.038*i)
        s.snap(.227,.74,.31)
    elif f==2:
        s.fizz(.003,.154,2443,.57)
        s.bend(.015,.432,.45,938,193,.006,.32,3.11,1.04)
        s.bend(.016,.36,.22,1253,362,.009,.26,3.64,.66)
        s.grains(.017,.39,29,.175,11870)
        s.snap(.24,.723,.28)
        s.air(.091,.397,.24,161,2170,.036)
    elif f==3:
        s.air(.011,.276,.95,88,1410)
        s.grains(.001,.113,42,.4,11300)
        for j in range(3):
            s.air(.006+j*.002,.112-j*.011,.51,375+248*j,4790)
        s.bend(.05,.171,.35,341,38,power=3.8,grit=1.32)
        s.snap(.19,1.1,.28)
        s.snap(.267,.69,.227)
    elif f==4:
        s.air(.006,.105,.63,244,1378)
        s.bend(.002,.139,.62,187,41,power=4.06,grit=.873)
        s.ring(.021,723,.124,.217)
        s.air(.024,.189,.42,1840,7120,.022)
        s.snap(.084,.85,.23)
    else:
        s.bend(.004,.21,.59,962,151,power=6.72,grit=.822)
        s.bend(.022,.211,.32,327,67,.013,.36,2.58,2.84)
        s.grains(.034,.185,18,.319,7494)
        s.air(.029,.271,.546,425,3560,.03)
        s.snap(.141,.52,.29)
        s.ring(.146,r,.27,.207)
    s.room(.15 if f in (0,4) else .245,.137,5829)
    return s.finish((.069,.076,.072,.077,.068,.072)[f],.595)

def load(n,f):
    w,r=MASS[f],METAL[f]
    t=(.43,.408,.58,.628,.739,.541)[f]
    s=Scene(n,t+.38)
    s.snap(0,.87*w,.85)
    s.snap(.061,.69*w,.43)
    s.air(.029,.229,.57,445,3900,.06)
    if f==0:
        for j in range(3):s.snap(.154+j*.04,.584,.26)
    elif f==1:
        for j in range(6):
            s.snap(.112+j*.041,.66,.331)
            s.ring(.114+j*.041,r*2.8,.13,.118)
    elif f==2:
        s.bend(.185,.372,.331,287,1492,.117,.459,1.1,.77)
        s.air(.22,.281,.368,710,6150,.047)
    elif f==3:
        s.body(.205,1.02,.391)
        for j in range(4):
            s.snap(.264+.078*j,.884,.355)
    elif f==4:
        s.air(.061,.556,.76,1137,6710,.087,.413)
        s.grains(.301,.21,21,.148,7480)
        s.snap(.511,1.22,.431)
    else:
        s.bend(.129,.244,.252,482,139,grit=1.24)
        s.ring(.177,874,.277,.137)
        s.snap(.313,.88,.373)
        s.snap(.354,.61,.261)
    s.air(t-.083,.115,.442,655,3832,.059)
    s.snap(t,w,1.1)
    s.body(t+.003,.52*w,.564)
    s.ring(t+.024,r,.17,.182)
    s.snap(t+.138,.81*w,.47)
    s.snap(t+.19,w,.665)
    return s.finish(.063,.521)

def signal(n,f,hit):
    w,r=MASS[f],METAL[f]
    s=Scene(n,(.218,.296,.424,.364,.277,.338)[f] if hit else (.142,.217,.265,.203,.311,.21)[f])
    if hit:
        s.body(.002,.61*w,.63)
        s.air(.008,.136,.59,481,6749)
        if f==0:s.fizz(.003,.154,2267,.49)
        if f==1:
            s.snap(.011,.93,.62)
            s.ring(.009,r*1.493,.27,.271)
        if f==2:
            s.bend(.003,.305,.48,2031,454,power=5.4,grit=1.36)
            s.grains(.003,.26,36,.194,12950)
        if f==3:
            s.grains(.005,.14,31,.28,10900)
            s.air(.045,.229,.67,131,1296,.014)
        if f==4:
            s.air(.003,.227,.59,912,4537,.011)
            s.bend(.006,.133,.47,546,118,power=2.9,grit=2.18)
        if f==5:
            s.ring(.017,1243,.231,.231)
            s.bend(.002,.211,.54,482,80,power=2.77,grit=2.37)
            s.snap(.061,.78,.293)
        return s.finish(.055,.452)
    s.snap(0,.671*w,.63)
    if f==0:
        s.snap(.038,.43,.345)
        s.ring(.004,r,.094,.157)
    elif f==1:
        s.bend(.013,.122,.31,r,r*2.26,.015,.414,power=.664,grit=1.13)
        s.snap(.058,.548,.384)
    elif f==2:
        s.bend(.009,.214,.352,804,1986,.051,.491,.723,.632)
        s.ring(.097,r,.111,.121)
    elif f==3:
        s.snap(.07,.97,.563)
        s.air(.015,.133,.342,322,2683,.024)
    elif f==4:
        s.air(.009,.27,.664,1470,9165,.018,.352)
        s.bend(.007,.172,.29,740,160,grit=2.162)
        s.snap(.089,.7,.352)
    else:
        s.snap(.028,.613,.52)
        s.bend(.016,.152,.287,r*.5,r,.011,.27,.87,1.37)
    return s.finish(.049,.418)

def render(n):
    f,k=divmod(n-1472,4)
    return fire(n,f) if k==0 else load(n,f) if k==1 else signal(n,f,k==3)

def main():
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--verify',action='store_true')
    opts=ap.parse_args()
    assert RATE==48000
    found=set();peaks=[];power=[]
    for n in IDS:
        x=render(n)
        raw=np.rint(x*32767.).astype('<i2').tobytes()
        if not opts.verify:write(n,x)
        actual=(Path(__file__).resolve().parents[1]/'Content'/'Audio'/f'{n}.pcm').read_bytes()
        sig=read(n)
        assert actual==raw and raw not in found and raw[:2]==raw[-2:]==bytes(2)
        rms=float(np.std(sig));peak=float(np.max(abs(sig)))
        assert np.isfinite(sig).all() and .034<rms<.08 and .12<peak<.61,(n,rms,peak)
        assert abs(np.mean(sig))<.001
        found.add(raw);peaks.append(peak);power.append(rms)
        if n%4==3:print(NAMES[(n-1472)//4],n-3,'to',n,'peak',round(max(peaks[-4:]),4),'RMS',round(np.mean(power[-4:]),4))
    print('PASS',len(found),'distinct signed mono 48 kHz PCM effects, highest peak',round(max(peaks),4))

if __name__=='__main__':main()
