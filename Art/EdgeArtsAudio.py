"""Original one-shot melee telegraphs and impacts. No sampled recordings.

Use python -B Art/EdgeArtsAudio.py to generate 1496 through 1511.
Pass --check to validate raw signed s16le, 48000 Hz, one channel.
"""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
import sys
from pathlib import Path
import numpy as np

DIR=Path(__file__).resolve().parents[1]/'Content/Audio'
RATE=48000
FAMILIES=('cutlass','maul','baton','axe','spear','sickle','gauntlet','prism')
LENGTHS=((.27,.51),(.46,.86),(.25,.59),(.39,.64),(.32,.55),(.31,.58),(.22,.44),(.48,.87))

def synth(family,impact):
    rng=np.random.default_rng(61741+family*145+int(impact))
    length=LENGTHS[family][int(impact)]
    count=round(length*RATE)
    t=np.arange(count,dtype=np.float64)/RATE
    def pulse(start,decay,rise=.001):
        step=np.maximum(t-start,0.)
        return np.exp(-step/decay)*(1.-np.exp(-step/rise))
    def sweep(center,width):
        return np.exp(-((t-center)/width)**2)
    def mode(freq,decay,amp,start=.005,offset=0.,pitch_drop=.03):
        u=np.maximum(t-start,0.)
        phase=freq*(u+pitch_drop*.027*(1.-np.exp(-u/.027)))
        return amp*np.sin(np.pi*2.*phase+offset)*pulse(start,decay)
    def cloud(low,high):
        f=np.fft.rfftfreq(count,1./RATE)
        window=(1.-np.exp(-(f/low)**4))*np.exp(-(f/high)**6)
        noise=np.fft.irfft(np.fft.rfft(rng.standard_normal(count))*window,n=count)
        return noise/noise.std()
    def scatter(first,last,n,low,high,decay,level):
        y=np.zeros(count)
        for _ in range(n):
            start=rng.uniform(first,last)
            f=rng.uniform(low,high)
            y+=mode(f,decay*rng.uniform(.56,1.27),level*rng.uniform(.28,1.),start,rng.uniform(0,np.pi),.06)
        return y
    def air(speed,width):
        rise=sweep(length*speed,length*width)
        return rise*(cloud(134,697)*.44+cloud(825,3625)*.14)
    def hit(bass,dullness):
        return mode(bass,.071,.9,.005,0.,1.78)+cloud(97,dullness)*pulse(.005,.039)*.71
    def ring(seed,decay,level,start=.007):
        y=np.zeros(count)
        for p,m in ((1.,1.),(1.562,.53),(2.177,.68),(3.792,.41),(4.196,.22)):
            y+=mode(seed*p,decay/(.74+.21*p),level*m,start+rng.uniform(0,.002),rng.uniform(0,np.pi*2),.012)
        return y
    if family==0: # curved steel hiss, guard and spine vibrate apart
        if impact:
            y=hit(121,2180)+ring(969,.086,.45)+ring(1434,.074,.19,.037)
            y+=cloud(2513,7721)*pulse(.031,.061)*.33
        else:
            y=air(.45,.21)+.67*air(.72,.13)+ring(1601,.035,.16,.023)
            y+=cloud(1673,6261)*sweep(.162,.047)*.094
    elif family==1: # pistons loading, low strike and tumbling slag
        if impact:
            y=hit(59,620)+.78*mode(71,.146,1.,.026,.1,1.27)+ring(259,.136,.21)
            y+=scatter(.054,.51,34,279,1670,.018,.26)
            y+=cloud(83,478)*pulse(.117,.113,.049)*.24
        else:
            y=air(.54,.23)+cloud(64,242)*sweep(.262,.104)*.39
            for j in range(3):
                y+=ring(379-j*42,.036,.36,.014+j*.043)
                y+=mode(124,.03,.55,.022+j*.043,.2,.72)
    elif family==2: # electrical snap with uneven ionized trails
        y=np.zeros(count)
        if impact:
            y+=hit(142,3112)
            anchors=(.008,.033,.068,.139,.206,.252,.33)
        else:
            y+=air(.54,.227)*.43
            anchors=(.013,.057,.091,.114,.137,.156)
        for j,p in enumerate(anchors):
            z=.91-j*.077
            y+=cloud(1440,6541)*pulse(p,.016,.00041)*z*.6
            y+=mode(253+j*41,.041,z*.82,p,.2,1.14)
        y+=cloud(164,891)*sweep(.12,.064)*.33
    elif family==3: # broad blade turning through two different air pockets
        if impact:
            y=hit(94,1134)+ring(417,.092,.42,.033)+scatter(.04,.25,19,167,1109,.013,.25)
            y+=cloud(316,2729)*pulse(.083,.057,.011)*.4
        else:
            y=air(.29,.152)+.92*air(.663,.155)
            y+=cloud(511,4698)*sweep(.248,.059)*.12+ring(731,.047,.26,.071)
    elif family==4: # displaced air and the long shaft flexing
        if impact:
            y=hit(111,1401)+ring(623,.07,.35)+mode(180,.074,.51,.019,.54,.45)
            y+=scatter(.015,.25,12,1202,3977,.009,.199)
        else:
            y=air(.441,.15)*.81+cloud(1026,4921)*sweep(.105,.041)*.19
            y+=np.sin(np.pi*2.*(169.*t+1084.*t*t))*sweep(.132,.055)*.26
            y+=ring(953,.025,.23,.019)
    elif family==5: # a short rattling hook chain with individual link strikes
        if impact:
            y=hit(137,1780)+ring(716,.139,.42)+cloud(2375,6437)*pulse(.034,.076)*.19
        else:
            y=.68*air(.53,.254)
        for k in range(5):
            y+=ring(1031+rng.uniform(-241,286),.029,.262-k*.021,.02+k*(.062 if impact else .041))
        y+=scatter(.01,.219,22,1121,4072,.007,.115)
    elif family==6: # geared lock, drive piston and receding spring
        if impact:
            y=hit(81,1788)+mode(113,.052,1.,.042,.1,.85)+ring(543,.052,.37,.069)
            y+=cloud(774,4337)*pulse(.089,.034,.005)*.29
        else:
            y=air(.604,.181)*.74
            for i in range(4):
                y+=ring(316+i*42,.016,.41,.009+i*.023)
                y+=cloud(123,886)*pulse(.016+i*.023,.008)*.37
    else: # inharmonic glass fracture and a broad wash of grit
        if impact:
            y=hit(83,1423)+ring(841,.149,.34)+ring(1114,.134,.24,.022)
            y+=scatter(.023,.55,46,1266,5277,.024,.214)
            y+=cloud(1218,4768)*pulse(.053,.163,.031)*.182
        else:
            y=air(.56,.21)+cloud(2651,6006)*sweep(.284,.127)*.122
            y+=scatter(.002,.276,26,1013,3086,.027,.215)
            y+=mode(341,.093,.36,.023,0.,.41)
    env=np.clip(t/.005,0,1)*np.clip((t[-1]-t)/.066,0,1)
    y=np.tanh(y*1.13)
    y=(y-np.dot(y,env)/env.sum())*env
    y*=((.8 if impact else .676)/np.abs(y).max())
    return np.round(32767.*y).astype('<i2').tobytes()

def export(check):
    if not check:DIR.mkdir(exist_ok=True,parents=True)
    values=set()
    for key in range(16):
        n=1496+key
        bank=DIR/f'{n}.pcm'
        data=synth(key//2,key%2)
        if check:assert bank.read_bytes()==data,bank
        else:bank.write_bytes(data)
        track=np.frombuffer(data,dtype='<i2').astype(np.float64)/32768.
        assert data not in values
        assert max(abs(track))<=.801 and .048<track.std()<.38 and abs(track.mean())<.000025
        assert track[0]==track[-1]==0.
        values.add(data)
        print(n,FAMILIES[key//2],'contact' if key%2 else 'lead',f'{len(track)/RATE:.2f}s RMS {track.std():.3f}')
    print('PASS 16 unique 48 kHz mono signed PCM effects')
if __name__=='__main__':export('--check' in sys.argv)
