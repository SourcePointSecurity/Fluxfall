"""Original 48 kHz mono game cues for Fluxfall Highwater.

Run python -B Art/HighwaterSound.py to build. --verify audits the emitted
files. --preview DIR makes standalone audition WAVs outside shipped data.
No fetching, microphones, middleware or runtime synthesis needed.
"""
from pathlib import Path
import argparse,hashlib,wave
import numpy as np
from scipy.signal import butter,sosfilt,fftconvolve

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'Content'/'Audio'
RATE=48000
# New takes of existing project effects retain the original transient as one layer.
ROLL=[*range(17),18,19,20,21,22,23,24,25,34,35,38,39,40,41,364,371,412,415,886,889,892,895,928,932,936,940]
assert len(ROLL)==43
def norm(x):return x/(1e-8+np.max(np.abs(x)))
def band(x,lo,hi=18000):
    return sosfilt(butter(2,[lo,hi],fs=RATE,btype='bandpass',output='sos'),x)
def read(n):return np.fromfile(OUT/f'{n:02d}.pcm',dtype='<i2').astype(float)/32768
def write(n,x):
    out=(np.rint(np.clip(x,-.94,.94)*32767)).astype('<i2')
    (OUT/f'{n:02d}.pcm').write_bytes(out.tobytes())
def seconds(s):return int(round(s*RATE))
class Scene:
    def __init__(self,n,dur):
        self.r=np.random.default_rng(157231+n*563)
        self.x=np.zeros(seconds(dur))
    def put(self,start,voice,gain):
        i=seconds(start)
        if i>=len(self.x):return
        v=voice[:len(self.x)-i]
        if len(v)>0:self.x[i:i+len(v)]+=gain*norm(v)
    def env(self,d,at,decay):
        t=np.arange(seconds(d))/RATE
        return t,np.minimum(t/max(at,1e-5),1.)*np.exp(-t/decay)*np.minimum(1.,(d-t)/min(d*.08,.018))
    def air(self,start,d,gain,lo,hi,attack=.0008,fall=.24):
        t,e=self.env(d,attack,d*fall)
        self.put(start,e*band(self.r.normal(size=len(t)),lo,hi),gain)
    def bend(self,start,d,gain,a,b,attack=.001,fall=.22,power=1.,grit=0):
        t,e=self.env(d,attack,d*fall)
        f=b+(a-b)*np.power(1-t/d,power)
        phase=2*np.pi*np.cumsum(f)/RATE
        self.put(start,e*np.sin(phase+grit*np.sin(phase*.333+np.cos(t*69))),gain)
    def ring(self,t,hz,tail,level):
        for ratio,size,dec in [(1.,1.,1.),(1.483,.41,.72),(2.741,.27,.34),(4.151,.12,.21)]:
            f=hz*ratio*self.r.uniform(.977,1.03)
            self.bend(t,tail*dec,level*size,f*1.017,f,fall=.20)
    def snap(self,t,mass=1.,power=1.):
        self.air(t,.028*mass,power,1300,11700)
        self.air(t+.003,.056*mass,power*.75,225,1450)
        self.ring(t+.002,1220/mass,.095*mass,power*.36)
        self.bend(t,.054*mass,power*.72,510/mass,82/mass,power=5.)
    def grains(self,t,span,count,power,hz=6200,low=1900):
        for _ in range(count):
            release=self.r.uniform(.001,span)
            self.air(t+release,self.r.uniform(.003,.022),power*self.r.uniform(.2,1.)*(1.-.7*release/span),low,hz)
    def body(self,t,weight,power=1.):
        self.bend(t,.19*weight,.88*power,246/weight,69/weight,power=7.,grit=.45)
        self.air(t,.16*weight,power,80/weight,1060/weight)
        self.air(t+.014,.37*weight,.48*power,62,540)
    def fizz(self,t,d,freq,power):
        self.bend(t,d,power,freq,freq*.14,fall=.26,power=3.8,grit=2.3)
        self.grains(t,d,18,power*.92,13700,1850)
    def room(self,tail,gain,cut=4800):
        size=seconds(tail)
        t=np.arange(size)/RATE
        impulse=band(self.r.normal(size=size),95,cut)*np.exp(-6.*t/tail)
        impulse[:seconds(.021)]=0
        for sec,energy in [(.024,.8),(.047,.55),(.061,.41),(.094,.18)]:
            impulse[seconds(sec*self.r.uniform(.94,1.07))]+=energy*6.
        self.x+=gain*norm(fftconvolve(self.x,impulse)[:len(self.x)])*max(abs(self.x))
    def finish(self,target=.072,peak=.64):
        # Remove infrasonics, tame peaks before normalization, leave headroom for horde overlaps.
        x=norm(band(self.x,42,16500))
        x=np.tanh(2.8*x)
        x*=min(peak/max(abs(x)),target/(1e-6+np.std(x)))
        fade=seconds(.012)
        x[-fade:]*=np.linspace(1.,0.,fade)
        x[:36]*=np.linspace(0.,1.,36)
        return x
def highwater(n):
    i,k=divmod(n-928,4)
    weight=(.68,1.46,1.08,1.23)[i]
    res=(1830,361,2640,535)[i]
    s=Scene(n,[(.32,.92,.29,.43),(.75,1.24,.44,.62),(.98,1.33,.52,.73),(.68,1.26,.41,.53)][i][k])
    if k==0:
        s.air(0,.112,1.5,470,10500)
        s.body(.001,weight,1.48)
        s.snap(.03,weight,.61)
        if i==0:
            s.fizz(0,.168,2960,.81)
            s.bend(.034,.135,.39,1240,163,grit=1.3)
        elif i==1:
            s.body(.054,1.15,.62)
            for j in range(4):s.snap(.119+j*.051,1.34,.32/(1+j*.52))
            s.ring(.044,351,.60,.25)
        elif i==2:
            s.bend(.004,.309,.57,4710,208,power=6.,grit=2.6)
            for j in range(6):s.ring(.047+j*.026,1970+j*315,.405,.16/(1+j*.2))
            s.air(.044,.82,.45,1230,5700,.067)
        else:
            for j in range(6):s.air(.001+j*.0038,.21,.78,104,3980)
            s.snap(.157,1.45,.57);s.snap(.235,.85,.36)
            s.grains(.19,.22,16,.21)
    elif k==1:
        s.snap(0,weight,.81)
        s.air(.043,.30,.64,185,3700,.052)
        for j in range((3,5,2,7)[i]):
            s.snap(.184+j*.057,.71+.08*j,.25+.24*s.r.random())
        t=(.45,.69,.77,.72)[i]
        s.snap(t,weight,1.15);s.ring(t+.027,res,.19,.22)
        s.snap(t+.18,weight*.9,.61);s.snap(t+.24,weight,.91)
        if i in (0,2):s.bend(t-.23,.29,.25,res*.28,res*.96,.079,.53,grit=1.6)
    elif k==2:
        s.snap(0,weight,.77);s.snap(.076,weight*.9,1.)
        s.bend(.061,.18,.36,res*.74,res,.003,.23,grit=1.25)
    else:
        s.body(0,weight*.64,.92);s.ring(.007,res,.27,.42)
        s.grains(.003,.184,24,.5)
        if i==0:s.fizz(.017,.22,2210,.53)
        if i==1:s.snap(.102,1.32,.48)
        if i==2:
            for j in range(6):s.ring(.016+.039*j,1871+152*j,.25,.25)
        if i==3:s.air(.021,.405,.58,260,2400,.011)
    s.room(.27 if not k else .18,.20 if not k else .115)
    return s.finish([.092,.052,.038,.053][k])
def creature(s,i,link):
    if i==0:
        s.air(0,.43,.62,120,1450,.041)
        s.bend(.027,.34,.82,165 if link else 88,48 if link else 146,.036,.48,grit=3.3)
        s.ring(.024,253,.4,.33)
        if link:s.body(.157,1.42,1.2);s.grains(.179,.28,31,.36,950,120)
    if i==1:
        for j in range(7 if link else 2):
            s.snap(j*(.039 if link else .11),.54+j*.047,.85)
        s.ring(.119,1314,.21,.24)
        if link:s.body(.234,.73,.92)
    if i==2:
        s.air(0,.57,.44,430,2950,.057)
        for j in range(8 if link else 5):
            f=345+(j%3)*128+j*86
            s.bend(.026+j*.047,.127,.64,f*.56,f*1.8,.007,.35,power=2.)
        s.bend(.19,.32,.2,575,1295,.052,.63,grit=.54)
    if i==3:
        s.air(0,.40,.5,735,8371,.046)
        s.bend(.009,.135,.55,1415,2400,.036,.62,grit=.43)
        s.bend(.129,.33,.43,2400,876,.007,.39,power=2.5,grit=.12)
        if link:s.air(.145,.32,1.04,375,3060,.018);s.grains(.158,.246,18,.46)
    if i==4:
        for j in range(3):s.bend(j*.062,.096,.58,950+j*672,613+j*109,.003,.27,grit=1.6)
        s.grains(.02,.228,20,.24,9600,3200)
        if link:s.fizz(.127,.32,3720,1.1);s.body(.148,.6,.84)
def signals(n):
    if n<946:
        s=Scene(n,.78)
        s.snap(0,.96,.78);s.bend(.045,.331,.39,311,953,.06,.43,grit=.32);s.ring(.115,835,.52,.34)
        if n==945:s.body(.102,1.2);s.ring(.175,1517,.57,.32)
    elif n<956:
        s=Scene(n,.78 if n>=951 else .59);creature(s,(n-946)%5,n>=951)
    elif n<959:
        s=Scene(n,.635)
        s.ring(0,705 if n==956 else 463,.51,.51)
        s.bend(.019,.278,.39,323,1198,.017,.44,power=2.,grit=.55)
        if n==957:s.air(.033,.47,.84,123,2150,.049);s.ring(.124,544,.44,.42)
        if n==958:s.fizz(.034,.28,1956,.63);s.body(.052,.98)
    else:
        s=Scene(n,.11)
        s.snap(0,.52+n%3*.12,.91)
        s.ring(.006,710+n%3*91,.083,.44)
        return s.finish(.041,.31)
    s.room(.245,.148)
    return s.finish(.053 if 946<=n<951 else .067,.49)
def alternate(n):
    key,take=divmod(n-962,2)
    origin=ROLL[key]
    x=read(origin)
    # Body, reflections, mechanics and grain patterns differ on each take.
    pitch=(.936,1.065)[take]
    y=np.interp(np.arange(0,len(x)-1,pitch),np.arange(len(x)),x)
    rapid=origin in {0,1,3,4,6,7,8,9,14,22,23,24,25,38,39,40,41,886,928}
    s=Scene(n,min(len(y)/RATE+.031,.43 if rapid else 1.92))
    s.put(0,band(y,66 if take else 48,14650 if take else 9850),1.)
    if origin in (7,8,9,14):
        s.snap(0,.66+.13*take,.52)
        s.air(.015,.106,.4,180,850)
    elif origin==12:
        s.snap(.041,.88,.41);s.snap(.275,.62,.36);s.snap(.613,.92,.34)
    elif origin in (10,11,13,16):
        s.air(0,.51,.54,133,1950,.075)
        s.ring(.02,435+142*take,.58,.26)
    elif origin in (18,19,20,21,364,371,412,415):
        if origin==18:s.fizz(.024,.26,3536-770*take,.86)
        if origin==19:s.body(.052,.88+take*.23);s.grains(.043,.64,24,.26)
        if origin==20:
            for j in range(8):s.ring(.055*j,s.r.uniform(1200,2398),.4,.18)
        if origin==21:
            s.bend(.12,.91,.48,478+take*91,126,.088,.53,grit=1.3)
        if origin==364:s.air(.015,.414,.56,158,3342,.071)
        if origin==371:s.bend(0,.38,.47,1335+220*take,145,.035,.64,grit=2.43)
        if origin==412:s.grains(.05,.33,17,.62,2700,270)
        if origin==415:s.bend(.015,.68,.34,418,2162+150*take,.068,.38,grit=.8)
    elif origin in (34,35):
        s.air(0,.335,.59,197,3081,.038)
        if origin==35:s.body(.027,.73,.58)
    else:
        s.snap(.025+take*.014,.8+s.r.uniform(0,.38),.44)
        s.body(.007,.75+.3*s.r.random()+(.26 if not rapid else 0),.69)
        s.grains(.055,.12 if rapid else .39,9,.16)
    s.room(.16 if rapid else .34,.155 if take else .245,2890+1130*take)
    return s.finish(min(.137,max(.044,np.std(x)*.99)),.75)
def steps(n):
    surface,side=divmod(n-1048,4)
    s=Scene(n,.22 if surface<4 else .37)
    m=s.r.uniform(.84,1.18)
    s.body(.002,.51*m,.9)
    s.air(.029,.12,.55,230,1640,.006)
    if surface==0:
        s.grains(.017,.079,15,.28,3990,960)
        s.air(.031,.094,.31,726,3492,.013)
    elif surface==1:
        s.snap(.006,.96*m,.62);s.ring(.004,426*m,.175,.35);s.ring(.021,774*m,.149,.26)
    elif surface==2:
        s.grains(.008,.157,56,.32,8627,2450);s.air(.014,.17,.79,2920,6920,.021)
    elif surface==3:
        s.air(.012,.21,.95,545,6947,.013)
        for j in range(11):
            f=s.r.uniform(340,1090);s.bend(.015+s.r.uniform(0,.128),.035,.26,.46*f,f,.002,.29,grit=.33)
    elif surface==4:
        s.air(0,.354,1.,146,1980,.024,.34)
        s.air(.016,.266,.56,1024,7550,.033)
        s.bend(.007,.21,.35,367,68,grit=1.54)
        s.grains(.027,.178,9,.24)
    return s.finish(.068,.54)
def canticle(n):
    release,kind=divmod(n-1068,8)
    length=(1.14 if release else .42)
    timbre=[820,113,1430,252,381,688,551,977][kind]
    s=Scene(n,length)
    s.air(.002,.37*length,.54,149,1540,.028,.39)
    s.bend(.005,.44*length,.64,.73*timbre,1.41*timbre,.067*length,.47,grit=.4)
    strike=.118*length
    if release:
        s.body(strike,.91+kind*.049,.96)
        s.ring(strike,timbre*1.103,.78,.37)
    if kind==0: # Arcing discharge with an irregular return stroke.
        for i in range(8 if release else 3):
            t=strike+s.r.uniform(.001,.55)*length
            s.snap(t,s.r.uniform(.2,.7),.64)
            s.fizz(t,.092,s.r.uniform(1460,3430),.7)
    elif kind==1:
        s.air(strike,.69*length,1.18,64,816,.027,.39)
        s.grains(strike,.56*length,66,.39,6732,1250)
        s.bend(strike,.47*length,.47,184,48,grit=3.9)
    elif kind==2:
        for i in range(13):
            s.ring(strike+s.r.uniform(.01,.44)*length,s.r.uniform(890,2860),.32,.32)
        s.grains(strike,.54*length,60,.48,14600,4100)
    elif kind==3:
        for j in range(3):
            t=strike+j*.086*length
            s.bend(t,.59*length,.57,345-j*37,123+j*17,.078,.33,grit=2.9)
            s.air(t,.41*length,.39,629,2851,.015,.6)
    elif kind==4:
        for j in range(4):
            t=strike+.09*j*length
            s.air(t,.45*length,.72,63+125*j,412+739*j,.05,.34)
            s.bend(t,.34*length,.38,317+135*j,84,grit=.6)
    elif kind==5:
        s.bend(strike,.52*length,.71,683,114,.036,.54,power=1.17,grit=.64)
        s.ring(strike+.038,380,.61,.34)
        s.air(strike,.48*length,.45,2685,6810,.028,.21)
    elif kind==6:
        s.grains(.006,.78*length,53,.47,4530,756)
        for j in range(8):
            s.bend(strike+j*.063*length,.047,.32,s.r.uniform(87,316),s.r.uniform(513,893),grit=1.1)
    else:
        s.ring(strike,1178,.63,.38)
        s.fizz(strike,.17*length,1860,.28)
        s.bend(.04,.76*length,.46,91,1804,.15,.68,grit=.18)
    s.room(.47 if release else .24,.23,3690+221*kind)
    return s.finish(.093 if release else .058,.71)
def drill(n):
    k=n-1084
    s=Scene(n,[.25,.23,.38,.15,.21,.27,.62,.87][k])
    if k<=1:
        s.air(.0,.178,.71,367,2964,.005,.36)
        s.snap(.066 if k else .012,.79)
        s.bend(.019,.141,.44,560 if k else 146,95 if k else 788,grit=.34)
    elif k==2:
        s.snap(.002,.47);s.ring(.008,1148,.36,1)
        s.air(.006,.125,.63,2475,9870)
    elif k==3:
        s.snap(.01,.87,.63);s.bend(.018,.072,.76,172,55)
    elif k<6:
        s.snap(.001,.38,.38)
        s.bend(.004,.188,.74,394 if k==4 else 965,987 if k==4 else 480,.008,.29,grit=.44)
    else:
        s.snap(.005,.7,.8);s.body(.016,.62,.82)
        s.ring(.035,639 if k==6 else 987,.57,.76)
        s.bend(.046,.386,.64,814 if k==6 else 477,281 if k==6 else 1616,.01,.27)
        if k==7:s.grains(.068,.451,29,.24,12260,3504)
    return s.finish(.075,.61)
def tackle(n):
    kind,k=divmod(n-1092,4)
    weight=[.78,1.49,.59,1.22,1.1,.92,.62,1.46][kind]
    metal=[846,281,1404,396,638,956,164,1170][kind]
    heavy=k%2
    contact=k>1
    factor=weight*(1+.24*heavy)
    duration=.25+.22*factor if contact else .201*factor+.086
    s=Scene(n,duration)
    if not contact:
        t=.018*weight
        s.air(.001,.173*factor,.94,81/weight,1031/weight,.042*factor,.46)
        s.air(t,.145*factor,.57,820,5830,.027*factor,.43)
        s.bend(t,.15*factor,.46,551/weight,87/weight,.039*factor,.37,grit=.47)
        if heavy:s.body(.049*weight,.49*weight,.52)
    else:
        t=.012
        s.snap(.001,.62*factor,1.05)
        s.body(.011,.88*factor,.94)
        s.grains(.02,.133*factor,9+heavy*12,.41,6976,1096)
        if heavy:s.air(.014,.36,.67,92,1070)
    if kind in (0,3,5,7):
        s.ring(t+.017,metal*(1.11 if not contact else .9),duration*.8,.64 if contact else .17)
    if kind in (1,4,6):
        s.bend(t+.007,.168*factor,.63,355/weight,62/weight,.009,.19,grit=1.2)
        s.snap(t+.056*factor,.38*weight,.54)
    if kind==2 or (kind==7 and heavy):
        s.fizz(t,.151*factor,1889,.53)
    if kind==4:s.bend(t,.183,.4,676 if contact else 132,308 if contact else 1408,.035,.33)
    if kind==5:s.grains(.007,.139*factor,24,.28,7910,3740)
    s.room(.18*factor+.081,.175 if contact else .08,3640)
    return s.finish(.099 if contact else .078,.71)
def workshop(n):
    # Discovery, latch, mastery and temper. The following six stings identify part quality.
    k=n-1124
    reward=k==0 or 4<=k<=9
    s=Scene(n,.508+.034*k if reward else .346)
    s.snap(.002,.54+.04*(k%6),.77)
    if reward:
        s.ring(.014,465+81*k,.54,.65)
        s.air(.003,.271,.38,1520,7100,.022,.31)
        s.bend(.019,.262,.46,336,740+61*k,.022,.33,grit=.07)
        if k>6:s.grains(.079,.449,41,.21,12311,2510)
    elif k in (1,3,10,12,16):
        s.snap(.044+k*.003,.71,.9);s.body(.054,.46,.61)
        s.air(.024,.141,.43,177,2406,.004)
        if k==3:s.ring(.036,713,.246,.59)
    elif k in (11,14):
        s.bend(.002,.112,.58,329,86,.005,.29,grit=.62)
        s.air(.013,.067,.74,157,801)
    else:
        s.bend(.003,.132,.46,251+24*k,741+36*k,.015,.3)
        s.ring(.019,1096+11*k,.24,.33)
    return s.finish(.063 if reward else .057,.58)
def muted(n):
    group,take=divmod(n-1144,2)
    mass=(.74,.53,1.15,.65,.85,1.3,1.25,.87)[group]*(.93 if take else 1.03)
    s=Scene(n,.225+.111*mass)
    # Dry cycling chatter over a round low-frequency discharge.
    s.bend(.002,.108*mass,.85,294/mass,82/mass,.0005,.23,3,grit=.25)
    s.air(.001,.093*mass,.84,118/mass,1434/mass,.0008,.21)
    s.air(.002,.057,.35,1040,4990)
    s.snap(.018*mass,.41,.49)
    s.snap(.043*mass,.36,.28)
    if group%2==0:s.air(.03,.13,.18,81,804,.016,.21)
    if group>=4:s.ring(.044,640/mass,.135,.16)
    s.room(.211,.096,2150)
    return s.finish(.086,.64)
def broadside(n):
    k=n-1160
    s=Scene(n,.49 if k<2 else .755)
    s.snap(.001,1.07);s.body(.006,.73,.62)
    if k<2:
        # The two signs are distinct even with mono output.
        s.bend(.046,.261,.68,851 if k else 357,326 if k else 896,.021,.38,grit=.36)
        s.air(.011,.207,.48,541,3156,.088,.58)
        s.snap(.075 if k else .197,.64,.58)
    if k in (2,3):
        s.ring(.042,1114 if k==2 else 473,.52,.63)
        s.bend(.027,.372,.72,1587 if k==2 else 417,288 if k==2 else 102,.001,.28,grit=2.7)
        s.grains(.077,.235,33,.36,11170,1860)
    if k==4:
        s.bend(.002,.539,.74,218,524,.018,.48)
        s.ring(.022,1180,.65,.53);s.ring(.099,972,.62,.46)
        s.air(.053,.49,.39,1380,7970,.034,.33)
    if k==5:
        for j,t in enumerate([.033,.107,.172,.22,.256,.282]):
            s.snap(t,.64-j*.039,.75);s.grains(t,.024,6,.19)
        s.body(.335,1.09,.96);s.fizz(.331,.138,840,.54)
    if k==6:
        for j in range(14):
            t=.035+j*.034
            f=s.r.uniform(255,698)
            s.bend(t,.057,.44,f,2.3*f,.003,.34)
        s.ring(.092,861,.61,.34)
        s.air(.07,.42,.48,550,5530,.066,.36)
    if k==7:
        s.air(.009,.389,.55,646,7000,.031,.27)
        s.bend(.072,.378,.56,1486,630,.035,.4,power=.41,grit=.68)
        s.bend(.21,.311,.32,2466,1173,.002,.36,power=.58,grit=.96)
    if k==8:
        for j in range(5):
            t=.043+.071*j
            s.fizz(t,.054,s.r.uniform(2150,3110),.71)
            s.bend(t,.176,.57,1208-j*128,80,.003,.19,power=3.2,grit=2.41)
        s.snap(.356,.45,.8)
    s.room(.38,.146,6354)
    return s.finish(.076,.63)
def switchyard(n):
    # Distinct textures for a live lane, an umbrella, a catch and a recharge.
    m=n-1169
    s=Scene(n,[.76,.86,.39,.57][m])
    if m==0:
        for i in range(6):
            t=.012+i*.068-.003*i*i
            s.snap(t,.72+i*.032,.74)
            s.air(t,.089,.53,136,1270)
        s.fizz(.286,.241,1380,.65)
        s.body(.312,.92,.8)
    if m==1:
        for j,h in enumerate((92,178,351,680)):
            s.bend(.008+j*.027,.66,.49,h*.61,h,.112,.55,grit=.68)
        s.air(.024,.577,.6,622,4510,.157,.46)
        s.ring(.276,790,.45,.31)
        s.snap(.331,1.68,.58)
    if m==2:
        s.air(.002,.204,.88,785,9840)
        s.body(.004,.75,.82)
        s.bend(.005,.221,.53,2360,363,grit=1.32,power=2.1)
        s.grains(.035,.134,23,.41)
    if m==3:
        s.snap(.003,.68,.76)
        s.bend(.024,.186,.38,363,1290,.014,.47,power=1.95)
        s.snap(.142,.42,.54)
        s.ring(.159,983,.355,.32)
    s.room(.29,.141,5500)
    return s.finish(.068,.55)
def recast(n):
    k=n-1173
    s=Scene(n,[.82,1.22,.91,.88,1.06,1.16,.92,1.04][k])
    # Short high-frequency cues leave a pocket for the trigger and hit report.
    if k==0:
        s.snap(.006,.45,.77)
        for j in range(9):
            t=.014+.039*j
            s.fizz(t,.114,s.r.uniform(1750,4410),s.r.uniform(.35,.67))
            s.bend(t,.09,.28,677,178,.005,.32,grit=4.5)
        s.body(.347,1.25,.89)
        s.grains(.341,.289,41,.66,10518,6100)
    if k==1:
        s.body(.023,1.22,1.18)
        s.air(.052,.97,.91,85,750,.12,.33)
        s.air(.076,.676,.64,342,6100,.06,.32)
        s.grains(.045,.74,91,.48,7840,1420)
        s.bend(.079,.64,.48,167,56,.001,.53,power=.55,grit=5.2)
    if k==2:
        for i in range(4):
            t=.024+i*.085
            s.air(t,.303,.754,407+i*241,8011,.041,.28)
            s.bend(t,.27,.31,770+i*664,280,.021,.27,grit=1.12)
            s.ring(t+.084,s.r.uniform(1810,3040),.322,.38)
        s.grains(.105,.47,69,.51,15000,3670)
    if k==3:
        for z in [1.,1.026,2.9,4.02]:
            s.bend(.006,.451,.41,96*z,173*z,.044,.64,power=1.2,grit=3.42)
            s.bend(.375,.346,.6,204*z,94*z,.014,.26,power=2.5,grit=3.5)
        s.air(.228,.267,1.,109,3890,.097,.43)
        s.snap(.373,1.3,1.19)
        s.body(.354,1.02,.81)
    if k==4:
        s.body(.068,.99,1.16)
        s.air(.034,.898,.86,520,6920,.156,.51)
        s.air(.031,.609,.62,128,940,.021,.4)
        for i in range(71):
            t=s.r.uniform(.022,.787)
            f=s.r.uniform(290,2102)
            s.bend(t,s.r.uniform(.012,.061),s.r.uniform(.14,.41),f,f*s.r.uniform(1.43,2.52),.002,.35,power=1.55)
    if k==5:
        for j,t in enumerate([.006,.344]):
            s.body(t,1.5,.78)
            s.ring(t,318-j*111,.782,.76)
            s.air(t,.351,.62,228,5204)
            s.bend(t,.68,.24,610/(j+1),204/(j+1),.085,.4,grit=2.21)
    if k==6:
        for i in range(8):
            t=.002+i*.082-i*i*.004
            s.snap(t,1.47-i*.132,.67)
            s.air(t,.11,.43,351,1486)
            s.grains(t,.034,9,.34,4300,1170)
        s.bend(.017,.39,.47,232,741,.041,.68,power=.67,grit=1.94)
        s.body(.428,1.24,.95)
    if k==7:
        for i in range(14):
            t=.005+i*.025
            h=674+i*i*9+s.r.uniform(-61,61)
            s.ring(t,h,.284,.24)
            s.bend(t,.136,.17,h*.9,h*1.16,.032,.4)
        s.air(.201,.611,.54,1775,11090,.061,.47)
        s.grains(.319,.417,64,.4,12580,4960)
        s.snap(.404,.49,.73)
    s.room(.47,.18,6845)
    return s.finish(.073,.64)
def shells(n):
    k=n-1181
    s=Scene(n,[.74,.7,.61,.68,.71,.49,1.09,.93][k])
    # The warnings differ in rhythm and pitch even on a mono speaker.
    if k==0:
        s.body(.009,1.41,.77)
        for t in [.019,.219,.388,.497]:
            s.snap(t,1.48,.85)
            s.air(t,.16,.76,96,1866)
        s.bend(.055,.538,.6,127,316,.043,.46,grit=2.7)
    if k==1:
        s.snap(.002,1.08,1.1)
        s.bend(.004,.331,.59,820,97,power=2.3,grit=2.7)
        s.grains(.035,.416,52,.58,10480,2478)
        s.air(.06,.51,.44,1143,9821,.052,.34)
    if k==2:
        for i in range(3):
            t=.004+i*.046
            s.body(t,.75+.1*i,.94)
            s.bend(t,.26,.56,1431-i*231,243,power=2.1,grit=1.1)
            s.air(t,.194,.62,330,6820)
    if k==3:
        s.bend(.021,.472,.59,507,1390,.098,.52,power=.7,grit=.93)
        for j in range(7):
            t=.028+.064*j
            s.snap(t,.58,.52)
            s.grains(t,.033,6,.39,7000,3350)
        s.ring(.374,1640,.24,.51)
    if k==4:
        s.fizz(.012,.334,2310,.7)
        s.air(.029,.499,.86,395,7230)
        s.ring(.083,1192,.36,.4)
        s.bend(.064,.43,.65,485,53,.002,.33,power=1.9,grit=2.3)
    if k==5:
        for i,t in enumerate([.009,.13]):
            s.snap(t,.78,.85)
            s.air(t,.137,.81,515,5221)
            s.bend(t,.223,.61,2211-i*645,163,power=3.2,grit=1.8)
    if k>=6:
        s.body(.003,1.46 if k==6 else .89,1.1)
        for i in range(3):
            z=1+.02*i
            s.bend(.04,.627,.51,(387 if k==6 else 843)*z,(62 if k==6 else 193)*z,.023,.51,power=1.72,grit=2.54)
        s.grains(.034,.63,63,.57,11202,1960)
        for j in range(6):
            t=.106+.094*j
            s.snap(t,s.r.uniform(.4,1.72),.67-.088*j)
    s.room(.43,.17,5164)
    return s.finish(.076,.62)
def pendant(n):
    k=n-1189
    s=Scene(n,.54 if k!=7 else .81)
    s.snap(.005,.52,.58)
    if k==0:
        s.air(.016,.31,.54,428,4120,.057,.46)
        s.bend(.051,.267,.41,432,652,.014,.34,grit=.37)
    if k==1:
        s.bend(.011,.263,.53,730,1850,.042,.41,power=.45)
        s.ring(.142,1598,.33,.4)
    if k==2:
        s.snap(.063,1.5,.6)
        s.bend(.042,.259,.38,1220,188,.028,.54,power=1.1,grit=2.5)
        s.grains(.071,.15,24,.28)
    if k==3:
        for j,t in enumerate([.02,.074,.127,.168,.201,.271]):
            s.snap(t,.31+.093*(j%3),.63-.053*j)
        s.ring(.256,1040,.27,.31)
    if k==4:
        for i in range(7):
            s.snap(.011+.062*i-.003*i*i,.38+i*.05,.39)
        s.bend(.007,.273,.54,136,849,.034,.54,power=.64,grit=.92)
    if k==5:
        for i in range(4):
            s.fizz(.016+i*.061,.127,2500-i*420,.52)
        s.body(.127,.87,.47)
    if k==6:
        s.ring(.081,735,.39,.56);s.ring(.148,1828,.24,.25)
        s.snap(.076,.31,.44)
    if k==7:
        s.body(.004,.96,.46)
        s.ring(.015,476,.72,.71)
        s.bend(.063,.55,.19,1158,1110,.035,.37,grit=.68)
    s.room(.24,.13,7430)
    return s.finish(.058,.51)

def gate(n):
    # One brass mechanism unfolds in two directions. Repeated taps are short
    # and dry, with a wide open resonance only on the final through shot.
    step=n-1197
    s=Scene(n,[.84,.26,1.06][step])
    if step==0:
        s.body(.009,.86,.4)
        for j,dt in enumerate([.008,.119,.25,.354]):
            s.snap(dt,.65+j*.12,.56)
            s.ring(dt+.009,511+(j%2)*95,.24,.14)
        s.air(.044,.39,.47,449,3207,.074,.49)
        s.bend(.029,.429,.48,111,486,.049,.56,power=1.28,grit=.8)
        s.ring(.376,874,.43,.52)
    if step==1:
        s.snap(.005,.33,.49)
        s.bend(.003,.101,.38,1021,1405,.004,.34,grit=.09)
        s.ring(.011,1338,.18,.53)
    if step==2:
        s.body(.004,1.29,.5)
        s.air(.013,.41,.39,280,6119,.046,.37)
        s.bend(.014,.214,.45,345,831,.028,.45,power=.58,grit=.29)
        s.snap(.117,.49,.76)
        s.ring(.12,886,.81,.61)
        s.ring(.121,1783,.53,.19)
        s.ring(.126,612,.64,.46)
        s.grains(.16,.24,24,.21)
    s.room(.13 if step==1 else .28,.135,5371)
    return s.finish(.058 if step==1 else .069,.54)

def convoy(n):
    # Two different advance warnings. The ferry ratchets to a stop before
    # the hammers release. The ray gathers little electric filaments that
    # merge into one thin line. Ruptures are short so players can hear a hit.
    mode=(n-1200)%5
    flying=n>=1205
    span=([1.53,1.5,.58,.93,1.91],[1.24,1.4,.65,.92,1.84])[flying][mode]
    s=Scene(n,span)
    if not flying:
        if mode==0:
            s.air(.016,1.41,.46,110,1320,.32,.57)
            s.bend(.001,.82,.46,91,156,.18,.75,grit=2.1)
            for j in range(9):
                t=.008+.053*j+.006*j*j
                s.snap(t,1.7-.13*(j%2),.27+.22*j/9)
                s.ring(t+.01,327 if j%2 else 416,.25,.15)
            s.body(.837,1.47,.76)
            s.bend(.811,.639,.56,244,86,.079,.57,1.84,2.4)
            s.ring(.858,265,.62,.42)
        elif mode==1:
            for j in range(10):
                t=.009+.203*j-.0085*j*j
                s.snap(t,1.08+.1*(j%2),.33+.036*j)
                s.bend(t,.16,.31,211+j*9,121+j*8,.005,.33,2.55,.92)
            s.air(.052,1.36,.57,530,4100,.61,.8)
            s.bend(.177,1.21,.38,106,347,.51,1.2,.55,1.67)
            s.ring(1.261,655,.217,.66)
        elif mode==2:
            s.air(.004,.544,.87,842,5732)
            s.snap(.012,1.65,.75)
            s.body(.024,1.01,.71)
            s.grains(.02,.36,52,.28,7150,1940)
            s.ring(.078,1170,.391,.53)
        elif mode==3:
            s.air(.004,.37,.72,121,3872,.048,.54)
            for j,t in enumerate([.081,.195]):
                s.body(t,1.48-.13*j,.97);s.snap(t,2.01-j*.21,.78)
                s.ring(t,420-71*j,.46,.42)
                s.grains(t,.3,23,.41,3950,664)
            s.air(.212,.6,.7,122,1250)
        else:
            s.bend(.001,1.39,.52,243,51,.097,.71,2.28,3.31)
            s.air(.09,1.52,.51,99,2027,.34,.46)
            for j,t in enumerate([.04,.62,.89,1.059,1.31,1.58]):
                s.body(t,1.79-j*.16,.96-.116*j)
                s.snap(t+.017,2.01-j*.164,.81-.082*j)
                s.ring(t+.02,332+j*93,.54,.42-.056*j)
            s.grains(.421,1.17,72,.34)
    else:
        if mode==0:
            s.bend(.005,1.037,.56,236,587,.14,.56,1.74,1.45)
            s.bend(.133,.872,.34,1715,296,.18,.56,3.1,.99)
            s.air(.022,.933,.7,570,4367,.174,.43)
            for j in range(6):
                s.fizz(.319+.068*j,.194,1271-j*54,.51)
            s.ring(.681,885,.53,.45)
        elif mode==1:
            s.bend(.004,1.36,.44,186,1012,.14,.91,.56,1.28)
            s.bend(.15,1.21,.32,845,1024,.28,.89,3.05,1.49)
            for j in range(14):
                s.fizz(.01+.155*j-.0041*j*j,.11+.003*j,3310-j*102,.36+.012*j)
            s.air(.45,.88,.51,1514,6190,.45,.92)
            s.snap(1.246,.44,.69)
        elif mode==2:
            s.snap(.006,.37,.85)
            s.bend(.017,.345,.51,1894,214,.007,.5,2.37,1.86)
            s.grains(.012,.455,39,.49,9224,2800)
            s.body(.086,.71,.68)
            s.ring(.051,1428,.57,.46)
        elif mode==3:
            s.body(.011,1.68,.98)
            s.air(.005,.82,.82,81,5230,.005,.41)
            for j,t in enumerate((.001,.024,.029,.116,.131,.278)):
                s.fizz(t,.21,2200-319*j,.86-.089*j)
                s.snap(t,.47+.16*j,.83-.073*j)
            s.bend(.032,.574,.46,661,54,.005,.31,7.5,2.87)
        else:
            s.bend(.012,1.027,.57,1118,96,.067,.54,2.82,1.21)
            s.air(.017,1.737,.69,180,5520,.137,.28)
            for j in range(12):
                s.fizz(.001+.035*j+.005*j*j,.171,2645-161*j,.76-.035*j)
            s.body(.967,1.83,.98)
            s.air(.947,.841,.71,55,1914)
            s.ring(.981,547,.81,.34)
            s.grains(.853,.87,67,.43)
    s.room(.41,.23,6845 if flying else 4430)
    return s.finish(.076 if mode in (1,3) else .066,.63)

def pressureworks(n):
    k=n-1210
    s=Scene(n,[.92,1.17,1.04,.74,.39,.71][k])
    if k==0: # the cylinder latches before the piston fires
        s.snap(.012,.61,.48)
        s.snap(.05,.98,.79)
        s.body(.073,1.45,.85)
        s.air(.044,.48,.81,156,6000,.005,.17)
        s.bend(.093,.5,.77,197,45,.005,.28,3.2,1.9)
        s.snap(.339,1.27,.59)
    elif k==1: # drawn-in air, then the frost bell splinters
        s.air(.003,.27,.85,257,6578,.22,.95)
        s.bend(.041,.23,.44,177,2198,.104,.78,1.3,2)
        s.ring(.232,1263,.71,.87)
        s.ring(.243,1868,.53,.58)
        s.grains(.246,.78,80,.83,8200,1725)
        s.body(.253,.71,.75)
    elif k==2: # electrical windings parting in order
        s.ring(.007,878,.29,.35)
        for i in range(9):
            t=.01+i*.023+i*i*.0031
            s.fizz(t,.14,2734-246*i,.93-.05*i)
            s.snap(t,.31+.06*i,.54-.02*i)
        s.body(.14,.83,.75)
        s.air(.112,.61,.46,138,7945)
    elif k==3:
        s.body(.004,1.94,.94)
        s.snap(.011,1.16,.84)
        s.grains(.027,.4,35,.39,2783,337)
        s.air(.011,.36,.61,93,4623)
        s.ring(.026,623,.35,.22)
    elif k==4:
        for i,t in enumerate((.006,.107,.178,.231)):
            s.snap(t,.16,.56/(i+1))
            s.ring(t,2315+93*i,.131,.46/(i+1))
    else: # class seal stamp, a sliding shutter over a glass etch
        s.snap(.007,.54,.61)
        s.bend(.018,.32,.61,391,1596,.035,.24,1.41,.76)
        s.grains(.135,.28,26,.24)
        s.ring(.152,1679,.31,.53)
        s.body(.141,.64,.55)
    s.room(.28,.19)
    return s.finish(.043 if k==4 else .071,.59)

def marshal(n):
    k=n-1216
    s=Scene(n,[1.76,.66,.78,1.24,.76,.83,1.96][k])
    if k==0:
        # leg ratchets, mirror plates unfold, a heavy foot locks
        for j,t in enumerate([.004,.197,.319,.525]):
            s.body(t,1.19+j*.22,.72)
            s.snap(t+.027,.63,.41)
        s.bend(.397,.712,.53,123,961,.16,.59,1.73,1.63)
        s.grains(.337,.69,71,.54)
        s.ring(.836,824,.85,.46)
    elif k in (1,2):
        s.bend(.01,.28,.5,305+200*k,1192+391*k,.12,.37,1.66,.35)
        s.snap(.188,.52,.62)
        s.ring(.186,854+471*k,.41,.58)
        if k==2:
            s.bend(.235,.27,.48,2589,905,.027,.52,.73,.61)
            s.snap(.369,.32,.42)
    elif k==3:
        s.grains(.001,.71,124,.84,11811,2381)
        s.body(.036,1.8,1.07)
        s.bend(.006,.615,.54,2201,55,.015,.33,4.06,1.83)
        s.air(.078,.92,.62,83,2863)
        s.ring(.133,366,.51,.33)
    elif k==4:
        s.bend(.004,.36,.67,1875,118,.002,.41,3.9,1.53)
        for i in range(4):
            s.fizz(.023+i*.039,.23,2979-468*i,.43)
            s.snap(.019+i*.046,.76,.45)
        s.air(.016,.47,.58,235,8500)
    elif k==5:
        s.air(.005,.56,.42,301,2878,.189,.66)
        s.ring(.124,1306,.61,.36)
        s.ring(.145,2108,.51,.29)
        s.body(.127,.88,.52)
        s.grains(.132,.448,30,.33)
    else:
        s.bend(.006,.89,.73,951,46,.027,.47,2.8,2.2)
        s.body(.113,1.84,1.05)
        s.grains(.052,1.58,186,.8,9104,1894)
        for j in range(5):
            s.snap(.053+j*.105,.57+j*.29,.54)
        s.air(.267,1.19,.8,147,2519)
        s.body(.971,2.2,1.21)
    s.room(.29,.21,6565)
    return s.finish(.071,.65)

def signature(n):
    # Instrumental layers are single action sounds. The launch and the
    # release share a resonant material while moving in opposite directions.
    k=(n-1223)%23
    tail=n>=1246
    gesture,mass,pitch,length=[
      ('ratchet',.84,745,.66),('air',.65,1372,.94),('dust',.52,2015,1.16),
      ('plate',1.49,518,1.05),('prism',.71,1786,.94),('clash',1.1,411,.72),
      ('veil',.42,1440,.92),('beast',1.29,232,1.01),('veil',1.14,527,1.26),
      ('dust',1.63,442,1.49),('twang',.59,1354,.67),('ratchet',1.24,971,.89),
      ('twang',1.22,815,.82),('roots',1.32,492,1.25),('air',1.2,380,.76),
      ('plate',.53,1381,.87),('clock',.91,2073,1.21),('beast',.71,633,.98),
      ('clash',.68,1356,.68),('arc',.83,2643,.9),('fuel',1.62,741,1.21),
      ('prism',.93,2481,1.33),('ratchet',1.47,293,.86)
    ][k]
    if tail:length*=.72
    s=Scene(n,length)
    z=.085 if tail else .009
    end=.16+.026*(k%5)
    if tail:
        s.air(.001,.23,.53,183,4381,.102,.62)
        s.bend(.03,.25,.47,pitch*.73,pitch*.12,.021,.61,3,.63)
    else:
        s.bend(.006,.24,.41,68/mass,pitch*.36,.077,.59,1.33,.93)
    s.body(z,mass,.51 if tail else .81)
    if gesture=='ratchet':
        for j in range(6 if k==0 else 3 if k==22 else 4):
            s.snap(z+.038*j*mass,.51*mass+.09*j,.95-j*.09)
        s.bend(z,.42,.45,1065,137 if tail else 2324,.033,.31,1.79,1.2)
    elif gesture=='air':
        s.air(.011,.43,.91,342,8801,.073 if tail else .016,.32)
        s.bend(.073,.44,.48,pitch*1.3,pitch*.39,.035,.44,2.,1.36)
        s.ring(.117,pitch,.39,.25)
    elif gesture in ('dust','veil','roots'):
        s.air(.011,.66,.72,85 if k in (8,9) else 461,6811,.123,.63)
        s.grains(.042,.61,51+k,.72,3974 if k==13 else 7187,719)
        s.bend(.005,.73,.43,pitch*1.36,pitch*.17,.086,.48,3.26,3.4)
        if gesture=='veil':s.fizz(.038,.35,1632,.41)
        if gesture=='roots':
            for j in range(8):s.snap(.015+j*.06,.64+j*.11,.37)
        if k==9:s.bend(.17,.86,.42,104,442,.147,.43,1.2,2.65)
    elif gesture in ('plate','clash','twang'):
        s.snap(z,mass,.91)
        s.ring(z+.014,pitch,.67,.77)
        s.ring(z+.028,pitch*1.31,.42,.34)
        if gesture=='twang':
            s.bend(z+.06,.4,.39,pitch*1.4,pitch*.53,.005,.31,5.26,2.08)
        if gesture=='clash':
            s.grains(z,.39,27,.52)
            s.snap(z+.121,mass*.69,.68)
    elif gesture=='beast':
        s.air(.015,.52,.73,106,2149,.045,.44)
        s.bend(z,.57,.62,pitch,pitch*.2,.031,.51,1.27,4.4)
        s.bend(z+.037,.41,.53,pitch*.32,pitch*1.1,.05,.45,.76,3.7)
    elif gesture=='clock':
        for j in range(10):
            t=.006+.091*j-.0048*j*j
            s.snap(t,.39 if j%2 else .52,.52)
        s.ring(.27,pitch,.42,.34)
        s.air(.11,.57,.55,230,5100,.103,.47)
    elif gesture=='arc':
        for j in range(9):s.fizz(z+.038*j,.18,pitch-188*j,.79)
        s.snap(.096,1.21,.71)
    elif gesture=='prism':
        s.grains(.024,.61,69,.69,10972,2117)
        s.ring(z,pitch,.61,.61)
        s.bend(.054,.31,.42,pitch*.41,pitch,.133,.51,1.73,1.27)
    elif gesture=='fuel':
        s.air(z,.71,1.14,59,7410,.007,.29)
        s.body(.072,1.84,.76)
        s.grains(.083,.59,63,.74,6211,1698)
    s.room(.21,.14,5700)
    return s.finish(.055 if tail else .068,.55 if tail else .61)

def branch_voice(n):
    # Each path uses one launch and a softer answer. Motion and material
    # are taken directly from the gameplay catalogue, with no extra manifest.
    import re
    path=ROOT/"Source"/"Flux"/"VocationArts.inl"
    shapes=re.findall(r'F::(\w+),T::(\w+),(\d+),',path.read_text(encoding='utf-8'))
    assert len(shapes)==69
    key=(n-1269)%69
    form,tone,count=shapes[key]
    end=n>=1338
    amount=.6 if end else 1.
    s=Scene(n,.49 if end else .82)
    mass=.84+(key%7)*.045
    sweep=.12 if end else .34
    z=.014 if end else .052
    pitch=378+((key*137)%417)
    if form=='Volley' or form=='Turret':
        # A staggered feed click and a release on the return spring.
        for i in range(2 if end else min(4,int(count))):
            s.snap(.002+i*.049*mass+(.013 if i>1 else 0),.47*mass,.57-i*.07)
        s.body(z,.7,.46)
        if form=='Turret':s.bend(.06,.22,.27,210,558,fall=.32,grit=1.3)
    elif form=='Ricochet' or form=='Shatter':
        s.snap(.002,.57,.79)
        for i in range(2 if end else 4):
            s.bend(z+i*.047,.093,.45,pitch*(2.5+i*.25),380+.1*pitch,grit=.25)
            if form=='Shatter':s.grains(z+i*.047,.115,14,.44,9050,2200)
    elif form=='Summon':
        # Split throaty call, carried by an opening wingbeat.
        s.air(0,.38,.62,140,1340,.037,.34)
        for i in range(2 if not end else 1):
            s.bend(z+i*.13,.23,.38,pitch*.24,pitch*.76,.031,.41,1.52,1.92)
            s.bend(z+i*.13+.056,.18,.33,pitch*.48,pitch*.168,.018,.53,1.21,2.6)
    elif form in ('Ward','Gate','Field'):
        s.body(z,1.06*mass,.64)
        s.bend(.005,sweep,.51,164,pitch*.65,.022,.54,2.1,.67)
        s.air(z,sweep+.1,.61,280,3200,.076,.4)
        if form=='Gate':
            s.snap(.058,.63,.58);s.snap(.186,.94,.43)
        if form=='Field':s.ring(.098,pitch*.7,.37,.31)
    elif form in ('Mines','Trap','Retaliate'):
        for i in range(2 if end else 3):
            s.snap(z+.068*i,(.42+.16*i)*mass,.65)
            s.ring(z+.068*i,pitch*(1.48 if i%2 else .62),.13,.21)
        s.body(.052 if form=='Retaliate' else .217,1.33,.64)
    elif form=='Bombard':
        s.bend(.003,.136,.45,pitch*2.,152,.023,.68)
        s.body(.112,1.41*mass,.87)
        s.air(.13,.38,.7,90,4300)
        if not end:s.body(.304,.94,.41)
    elif form in ('Orbit','Spiral','Tether'):
        for i in range(2 if end else 4):
            s.air(.078*i,.14,.65,124+i*81,2210,.04,.44)
            s.bend(.08*i,.14,.29,pitch*.42,pitch*(.85 if i%2 else .21),.027,.51,1.4,.41)
        if form=='Tether':s.bend(.023,sweep,.3,pitch*.4,pitch*.56,grit=1.2)
    elif form in ('Blade','Recall','Evade'):
        s.air(.003,.218,.95,161,6160,.035,.54)
        s.bend(.002,.159,.5,pitch*.76,pitch*.13,.014,.5,1.4,.33)
        if form=='Blade':s.ring(.059,pitch*1.35,.33,.38)
        elif form=='Recall':s.air(.127,.183,.67,290,2520,.086,.73)
        else:s.body(.14,.76,.4)
    else:raise ValueError(form)
    # Distinct material tails sustain recognition across the class roster.
    if tone=='Steel':
        s.ring(z,pitch*1.64,.34,.25);s.snap(.14,.31,.43)
    elif tone=='Fire':
        s.air(z,.58*amount,.78,78,3650,.021,.37)
        s.grains(z,.44*amount,38,.58,5730,690)
    elif tone=='Frost':
        for i in range(3):s.ring(z+i*.026,pitch*(2.18+.44*i),.44,.14)
        s.grains(.027,.28,26,.48,12700,3211)
    elif tone=='Volt':
        for i in range(3):s.fizz(z+.067*i,.112,pitch*(4.7-.92*i),.53)
    elif tone=='Light':
        s.ring(z,pitch*1.3,.57,.31)
        s.air(.015,.42,.47,931,7520,.09,.51)
    elif tone=='Shadow':
        s.bend(.019,.45,.55,243*mass,59,.065,.42,3.84,1.65)
        s.air(.005,.32,.61,101,1220,.084,.45)
    elif tone=='Growth':
        s.grains(z,.39,51,.56,4517,460)
        for i in range(4):s.bend(z+i*.059,.059,.3,pitch,300+i*94,grit=1.4)
    elif tone=='Gravity':
        s.bend(.001,.27,.61,54,184*mass,.098,.58,1.2,.84)
        s.body(.206,1.81,.59)
    s.room(.17,.098,5900)
    return s.finish(.046 if end else .061,.42 if end else .57)

def high_stakes(n):
    # Visible to both counterplay and accessibility UIs. No melody.
    bird=n>=1412
    mode=(n-1407)%5
    s=Scene(n,(1.52,.93,1.07,.97,1.83)[mode])
    if bird:
        if mode==0: # hollow bill cry above the rush of hot air
            for t in [.033,.56]:
                s.bend(t,.36,.49,378,1168,.048,.57,1.9,1.7)
                s.bend(t+.17,.47,.44,1131,219,.096,.32,1.4,2.5)
                s.air(t,.53,.63,125,6916,.12,.47)
        elif mode==1:
            s.air(.007,.61,.93,129,4900,.27,.52)
            s.grains(.13,.48,63,.68,7100,850)
            s.bend(.13,.51,.32,412,1240,.11,.43,1.24,1.27)
        elif mode==2:
            s.body(.012,1.19,.87)
            s.air(.049,.67,1.11,90,8500,.015,.36)
            s.fizz(.146,.3,1142,.57)
        elif mode==3:
            s.snap(.01,.54,.91)
            s.air(.019,.46,.96,1150,11700,.028,.4)
            s.bend(.04,.35,.42,1500,98,grit=1.76)
        else:
            s.bend(.01,.93,.52,1400,84,.024,.5,1.3,2.51)
            s.air(.044,1.4,.96,176,4420,.17,.32)
            for i in range(4):s.body(.46+i*.19,1.83-.16*i,.89-.1*i)
    else:
        if mode in (0,1,2):
            s.bend(0,.73,.42,74,157+mode*81,.022,.52,2.84,2.62)
            for i in range((10,8,6)[mode]):
                t=.014+.098*i-.0026*i*i
                s.snap(t,.75+.11*(i%2),.52+.027*i)
                s.ring(t,283+i*19,.173,.22)
            if mode==0:s.body(.83,2.08,.88)
            elif mode==1:s.bend(.11,.49,.34,302,731,.092,.55,1.2,1.1)
            else:s.body(.13,1.91,.87);s.air(.08,.51,.66,70,1690,.042,.43)
        elif mode==3:
            s.snap(.004,.58,.84);s.ring(.053,921,.68,.41)
            s.fizz(.035,.31,2173,.59);s.grains(.139,.36,34,.63)
        else:
            s.bend(.004,.84,.57,291,58,grit=3.6)
            for i in range(4):
                t=.062+i*.237
                s.snap(t,1.35,.66)
                s.ring(t,218+i*31,.59,.41)
                s.body(t,2.33-.27*i,.94)
            s.grains(.18,1.28,151,.61,6600,495)
    s.room(.32,.18)
    return s.finish(.075,.64)

def fauna(n):
    """Distinct approach, charge, release for five wildlife chassis, then two folds.
    Keep the onset sharp for direction cues, throttle peaks for groups and use
    different time envelopes rather than pitch-shifting a single stock sample.
    """
    assert 1417<=n<1434
    lengths=(.64,.57,.38,.52,.61,.42,.84,.77,.91,.72,.69,.86,.64,.53,.74,.92,.79)
    index=n-1417
    d=lengths[index]
    s=Scene(n,d)
    def rotor(t,d,root,last,level,flutter):
        # Two asynchronous banks of wing pulses. A faster pressure hiss
        # accompanies the tip on the reversal of each stroke.
        x=np.arange(seconds(d))/RATE
        p=x/d
        env=np.sin(np.pi*p)**.76
        rate=root+(last-root)*(p*p*(3-2*p))+root*.046*np.sin(35*x)
        a=2*np.pi*np.cumsum(rate)/RATE
        hiss=norm(band(s.r.normal(size=len(x)),430,5150))
        swell=.58+.42*np.sin(x*flutter*2*np.pi+np.cos(x*11))
        motor=np.tanh(1.93*(np.sin(a)+.45*np.sin(a*1.96+p)+.27*np.sin(a*4.073)))
        edge=(.2+.8*np.maximum(0,np.cos(a))**4)*hiss
        s.put(t,env*swell*(.41*motor+1.6*edge),level)
    def piston(t,mass,level):
        s.air(t,.095*mass,.69*level,440,6120,.006)
        s.bend(t,.17*mass,.51*level,442/mass,111/mass,.008,fall=.42,power=2.6,grit=1.5)
        s.snap(t+.06*mass,mass,.85*level)
        s.ring(t+.067*mass,856/mass,.21*mass,.29*level)
    def paw(t,k,level):
        s.air(t,.022,.84*level,2700,10400,.0006)
        s.bend(t,.035,.5*level,743/k,155/k,power=3.4,grit=.8)
        s.air(t+.003,.061,.59*level,290,1470,.003)
        s.ring(t+.001,1973/k,.067,.145*level)
        s.grains(t,.054,6,.32*level)
    def latch(t,c,w):
        s.body(t,c,w)
        s.snap(t+.004,c,w)
        s.ring(t+.011,771/c,.264*c,.31*w)
        s.air(t+.036,.071*c,.45*w,530,2960)
    if index==0: # Needlewing • an agile flyby
        rotor(0,.59,129,243,1.,19)
        s.air(.06,.48,.28,2150,8200,.12,.67)
        s.bend(.12,.35,.17,760,442,.079,.53,power=2.8,grit=3.8)
        s.snap(.34,.49,.21)
    elif index==1: # Leading edges flatten, the sting cocks
        rotor(0,.48,208,353,.75,28)
        s.bend(0,.39,.47,578,1950,.067,.94,power=.61,grit=.9)
        for i,t in enumerate((.023,.17,.264,.326)):
            paw(t,.77-i*.055,.55+.155*i)
        s.snap(.392,.85,.91)
        s.air(.34,.17,.49,1120,6200,.052,.6)
    elif index==2: # Dry needle crack and a narrow descending slipstream
        s.snap(0,.58,1.3)
        s.bend(.003,.095,.91,5300,380,power=4.4,grit=1.94)
        s.air(.004,.16,1.,610,10370)
        s.bend(.058,.17,.38,1350,530,.011,.32,1.18,1.37)
        s.grains(.014,.096,12,.46)
        s.body(.013,.56,.73)
    elif index==3: # Coal Skitter • two alternating tripods
        for k,t in enumerate((0,.042,.092,.213,.254,.289,.373)):
            paw(t,(1.,.77,1.14)[k%3],(.64,1.,.78,.82,.97,.68,.55)[k])
        s.air(.011,.31,.28,852,4010,.044,.62)
        rotor(.016,.24,72,116,.28,20)
    elif index==4: # Pounce load. Scrape, claws close, shell flexes
        s.air(0,.37,.72,490,4650,.112,.68)
        for k,t in enumerate((.005,.119,.172,.221,.279,.302,.325)):
            paw(t,.64+k*.07,.64+.058*k)
        s.bend(.093,.339,.44,223,804,.065,.92,.76,2.02)
        s.bend(.268,.217,.51,355,96,.018,.81,.92,2.9)
        s.snap(.385,1.1,.82)
        s.ring(.41,772,.154,.25)
    elif index==5: # Shell launch
        s.body(0,1.05,1.26)
        s.snap(.005,1.2,1.1)
        for t in (.023,.052,.134):paw(t,.93,.94)
        s.grains(0,.176,37,.54,11850,890)
        s.bend(0,.228,.51,250,59,.041,.87,.35,1.1)
        s.air(.02,.37,.94,320,3100,.039)
    elif index==6: # Thunder Kite • broad wings, low pressure slap
        rotor(.001,.784,67,105,.8,4.2)
        for t,v in ((.002,.85),(.234,1.),(.506,.61)):
            s.air(t,.314,v,109,1320,.075,.62)
            s.air(t+.041,.2,v*.36,1040,5650,.081,.6)
            s.bend(t,.212,.55*v,195,63,.045,.75,1.6,1.14)
    elif index==7: # Opposed bomb clutches open before the volley
        rotor(.03,.61,113,177,.59,6)
        for t,m in ((.01,1.16),(.122,1.03),(.381,.92),(.489,.84)):piston(t,m,.75)
        s.air(.09,.48,.52,375,2810,.16,.93)
        s.bend(.061,.511,.48,155,451,.055,.97,.7,2.4)
        s.ring(.49,961,.17,.39)
    elif index==8: # Staggered heavy aerial salvo with a distant rolling tail
        for t,mass,v in ((0,1.37,1.01),(.098,1.22,.85),(.171,1.11,.58)):
            s.body(t,mass,v)
            s.air(t,.32,.88*v,120,4900)
            s.snap(t,mass,v)
            s.bend(t+.004,.345,.71*v,937,59,.002,.36,5.,2.37)
        s.air(.163,.72,.53,86,798,.062,.33)
        s.grains(.05,.34,24,.53,7210,1500)
    elif index==9: # Brass Strider • a pair of weighty piston steps
        for t,mass,gain in ((.003,1.29,.89),(.318,1.4,1.)):
            piston(t,mass,gain)
            latch(t+.115,mass*.93,.84*gain)
            s.grains(t+.125,.15,23,.28,3910,340)
    elif index==10: # Ratchet wheel and compressed gas charging
        for j in range(9):
            t=.015+.089*j-.0046*j*j
            s.snap(t,.85-j*.032,.51+j*.055)
            s.ring(t,635+61*j,.097,.23)
        s.air(.004,.59,.56,721,5890,.187,.84)
        s.bend(.09,.383,.7,97,213,.039,.91,.74,2.7)
        latch(.473,.83,.8)
    elif index==11: # Rocket leaves the tube
        s.snap(.001,1.46,1.)
        s.body(0,1.5,1.31)
        s.air(.027,.63,1.,190,2590,.026,.43)
        s.bend(.002,.23,.72,537,51,power=5.,grit=4.)
        s.bend(.041,.515,.44,992,221,.046,.65,2.9,2.36)
        s.air(.086,.413,.61,810,8083,.065)
        s.grains(.001,.4,48,.57,6710,327)
    elif index==12: # Rimclaw • asymmetric tread drum and shifting gears
        rotor(.002,.53,53,104,.60,16)
        for j in range(13):
            t=.005+j*.048-.001*j*j
            s.snap(t,1.62-j*.035,.28+.054*(j%3))
            s.air(t,.061,.2,280,1150)
        piston(.314,1.05,.64)
        s.bend(.141,.28,.48,630,244,.037,.59,2.63,1.2)
    elif index==13: # A short braking whine followed by a locking claw
        rotor(0,.38,192,42,.65,23)
        s.bend(.013,.273,.56,1640,315,.016,.63,.59,1.7)
        s.air(.004,.35,.59,921,7700,.051,.6)
        for j,t in enumerate((.003,.11,.234,.329)):s.snap(t,.62+j*.26,.44+j*.24)
        latch(.354,.87,.75)
    elif index==14: # Rotary discharge. Distinct metallic chatter
        for j in range(5):
            t=.073*j+.007*int(j>2)
            k=1.-.066*j
            latch(t,1.-.055*j,.95*k)
            s.air(t,.19,1.*k,585,8300)
            s.bend(t,.131,.53,1572,110,power=4.1,grit=1.59)
        s.grains(.023,.433,50,.36)
        s.air(.24,.42,.29,86,1720)
    elif index==15: # Strider unfolding, four locks and an expanding piston
        s.body(0,1.33,1.)
        s.air(.019,.642,.68,421,4750,.075,.81)
        for t,mass,gain in ((.014,1.,.78),(.154,.83,.68),(.285,1.34,.714),(.472,1.09,.83)):
            piston(t,mass,gain)
        s.bend(.211,.36,.41,164,391,.032,.92,.44,1.87)
        latch(.609,1.33,1.21)
        s.ring(.64,407,.26,.43)
    else: # Rimclaw stows the wheel hubs, then snaps open
        rotor(.001,.546,144,49,.87,15)
        s.air(.012,.46,.53,305,2350,.159,.67)
        for j in range(7):s.snap(.012+j*.039,.7+.091*j,.49+j*.044)
        for t,g in ((.275,.66),(.377,.71)):piston(t,.81,g)
        latch(.514,1.05,1.22)
        latch(.584,.75,.78)
        s.ring(.602,613,.148,.36)
    s.room(.18 if d<.6 else .263,.125,4900)
    return s.finish((.058,.076,.084,.077)[index%3 if index<15 else 3],.58)


# Controller tree and path confirmation kit. Short dry detents and friction
# for menu actions leave the deployed warning and release easy to identify.
def pathways(n):
    assert 1434<=n<1444
    k=n-1434
    s=Scene(n,(.11,.27,.52,.48,.21,.56,.29,.39,.22,.17)[k])
    if k==0:  # Card focus. Little weight on a rapidly repeated click.
        s.air(.001,.025,.65,540,6200)
        s.bend(.003,.064,.74,1045,356,power=3.)
        s.ring(.009,781,.067,.26)
    elif k==1:  # Selection seats in a spring clip.
        s.snap(0,.76,.56)
        s.bend(.011,.091,.67,239,111,power=2.1)
        s.air(.014,.088,.40,550,2840)
        s.snap(.053,.51,.32)
        s.ring(.055,1341,.137,.39)
    elif k==2:  # Ready warning, rising airflow followed by one cutoff.
        s.bend(.004,.246,.67,233,1589,.075,.76,1.36,.48)
        s.air(.006,.245,.81,1200,5900,.10,.51)
        s.snap(.171,.8,.6)
        s.ring(.181,1144,.29,.61)
        s.grains(.202,.15,11,.25,10400,2900)
    elif k==3:  # A new path spends its charge. Broad, short pressure hiss.
        s.snap(.001,1.04,.68)
        s.body(.008,.78,.68)
        s.bend(.006,.264,.61,652,78,.01,.27,4.1,.86)
        s.air(.009,.208,.81,180,3380,.024,.29)
        s.grains(.029,.23,17,.39,9500,1100)
        s.room(.28,.22,4500)
    elif k==4:  # A stop with enough bass to differ from a navigation tick.
        s.air(.001,.058,.56,170,1650)
        s.bend(.002,.119,.71,294,109,.0014,.47,2.3,1.73)
        s.air(.046,.041,.51,280,950)
    elif k==5:  # Finish. A broad steam valve springs open then decays.
        s.bend(0,.129,.76,357,121,power=4.)
        s.air(.006,.31,.84,902,5850,.048,.45)
        s.ring(.017,874,.432,.41)
        s.ring(.019,1836,.24,.23)
        s.grains(.049,.32,24,.48,11700,1800)
        s.room(.31,.23)
    elif k==6:  # Suggest a route. Cards slide into view.
        for m,t in enumerate((.0,.031,.073)):
            s.air(t,.073,.53,550+130*m,3770+190*m,.008,.38)
            s.snap(t+.014,.72-.056*m,.29)
        s.bend(.083,.133,.31,416,158,power=3.)
    elif k==7:  # Rank. Ratchet into place with a metal latch.
        for t in (.003,.023,.047,.076):
            s.snap(t,.63,.26)
        s.body(.094,.64,.65)
        s.snap(.097,.95,.71)
        s.ring(.101,992,.235,.43)
    elif k==8:  # Pin. Hard tip with a quick rebound.
        s.air(.001,.041,.49,900,10900)
        s.ring(.002,2217,.136,.51)
        s.bend(.004,.108,.50,884,244,.002,.22,3.8)
        s.snap(.038,.49,.28)
    else:  # Back. Muted sliding cover.
        s.air(.001,.105,.79,300,2320,.012,.36)
        s.bend(.003,.103,.46,526,146,.015,.45,2.8)
        s.snap(.064,.89,.39)
    return s.finish((.042,.069,.074,.082,.055,.073,.054,.067,.058,.048)[k],.47)

END_CUE=1444
def render(n):
    if n<944:return highwater(n)
    if n<962:return signals(n)
    if n<1048:return alternate(n)
    if n<1068:return steps(n)
    if n<1084:return canticle(n)
    if n<1092:return drill(n)
    if n<1124:return tackle(n)
    if n<1144:return workshop(n)
    if n<1160:return muted(n)
    if n<1169:return broadside(n)
    if n<1173:return switchyard(n)
    if n<1181:return recast(n)
    if n<1189:return shells(n)
    if n<1197:return pendant(n)
    if n<1200:return gate(n)
    if n<1210:return convoy(n)
    if n<1216:return pressureworks(n)
    if n<1223:return marshal(n)
    if n<1269:return signature(n)
    if n<1407:return branch_voice(n)
    if n<1417:return high_stakes(n)
    if n<1434:return fauna(n)
    return pathways(n)
def audit():
    files=[read(i) for i in range(928,END_CUE)]
    assert len({hashlib.sha256(x.tobytes()).digest() for x in files})==len(files)
    for i,x in enumerate(files,928):
        assert len(x)>4000 and len(x)<=RATE*2,(i,len(x))
        assert abs(x[0])+abs(x[-1])<.002,(i,x[0],x[-1])
        assert .014<np.std(x)<.155 and np.max(abs(x))<.951,(i,np.std(x))
        assert abs(np.mean(x))<.002,(i,np.mean(x))
    # Simulate the fast starter weapon with player movement, impact hits,
    # shield and a pet. Flag sustained full-scale clipping on the effects bus.
    mix=np.zeros(6*RATE)
    for notes,delta,g in [([4,970,971],.061,.58),([7,976,977],.121,.47),([1048,1050,1049,1051],.29,.23),([948,953,956],1.32,.39)]:
        for j,t in enumerate(np.arange(0,5.,delta)):
            v=read(notes[j%len(notes)])
            mix[seconds(t):seconds(t)+len(v)]+=g*v
    clips=np.mean(np.abs(mix)>=1.)
    assert clips<.001,clips
    print('PASS',len(files),'unique PCM cues; rms',round(float(np.std(mix)),3),'peak',round(float(np.max(abs(mix))),3),'full scale %',round(float(100*clips),4))
    # Test crowded wildlife waves on the same bus, with the real per-action
    # gains and no attenuation or panning to reduce their mono peaks.
    crowd=np.pad(mix,(0,RATE))
    def add(t,idx,gain):
        voice=files[idx-928]
        i=seconds(t)
        crowd[i:i+len(voice)]+=voice*gain
    for j in range(16):
        kind=(2*j)%5
        start=.071*j
        add(start,1417+3*kind,.38 if j==1 else .25)
        if kind>=3:add(start+.36,1432+kind-3,.41)
        for at in (.83,3.21):
            add(start+at,1418+3*kind,.42)
            add(start+at+(.54,.61,.77,.69,.53)[kind],1419+3*kind,.44)
    assert np.max(np.abs(crowd))<1.
    print('PASS 16 overlapping enemy kits, mono peak',round(float(np.max(np.abs(crowd))),4))
    # Deliberately overlap a full path, weapon and movement. Rapid menu
    # repeats are verified on their own, with the in-game gains.
    for at,i,gain in ((.65,1436,.53),(1.2,1437,.54),(1.54,1439,.47),(2.77,1438,.36)):
        add(at,i,gain)
    assert np.max(np.abs(crowd))<1.
    menu=np.zeros(RATE*3)
    for i,idx in enumerate([1434]*10+[1440,1441,1442,1435,1434,1438,1443]):
        voice=read(idx)
        start=seconds(.059*i)
        menu[start:start+len(voice)]+=voice*(.28 if idx==1434 else .47)
    assert np.max(np.abs(menu))<.65 and np.std(menu)>.01
    print('PASS operator casts and tree input',round(float(np.max(np.abs(crowd))),4),round(float(np.max(np.abs(menu))),4))
def preview(dest):
    dest.mkdir(parents=True,exist_ok=True)
    for name,notes in [('Paths',range(1434,1444)),('Wildsignal',range(1417,1434)),('Endgame',range(1407,1417)),('Branch',range(1269,1338)),('Answer',range(1338,1407)),('Classes',range(1223,1246)),('Closing',range(1246,1269)),('Marshal',range(1216,1223)),('Pressureworks',range(1210,1216)),('Ferry',range(1200,1205)),('StormRay',range(1205,1210)),('Gate',range(1197,1200)),('Charms',range(1189,1197)),('Shells',range(1181,1189)),('Recasts',range(1173,1181)),('Relays',range(1169,1173)),('Broadside',range(1160,1169)),('Damped',range(1144,1160)),('Spells',range(1068,1084)),('Drills',range(1084,1092)),('Melee',range(1092,1124)),('Gunsmith',range(1124,1144)),('Weapons',range(928,944)),('Partners',range(946,956)),('World',[944,945,956,957,958,959,1048,1052,1056,1060,1064])]:
        with wave.open(str(dest/(name+'.wav')),'wb') as w:
            w.setparams((1,2,RATE,0,'NONE','not compressed'))
            for n in notes:
                w.writeframes((OUT/f'{n}.pcm').read_bytes())
                w.writeframes(bytes(2*seconds(.12)))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--verify',action='store_true')
    p.add_argument('--preview',type=Path)
    a=p.parse_args()
    if not a.verify:
        for cue in range(928,END_CUE):write(cue,render(cue))
    audit()
    if a.preview:preview(a.preview)

