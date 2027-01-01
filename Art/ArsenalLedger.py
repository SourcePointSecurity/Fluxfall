"""Emit native catalog rows directly from the 101 mechanical plans.

python -B Art/ArsenalLedger.py --write
python -B Art/ArsenalLedger.py
The validation path never edits a game or save.
"""
from pathlib import Path
from ArsenalDesign import *
from ArsenalNames import names
import re,sys
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Source'/'Flux'
OLD=next(q for q in [SRC]+[x/'Source'/'Flux' for x in ROOT.parents] if (q/'ArchipelagoSigns.inl').is_file())
EARN=(
    'Tap to the beat','Strafe','Hold aim','Rest trigger','Hit same foe twice','Change targets',
    'Hit hip, then aim','Hit aimed, then hip','Hold for burst','At mag end','Open on full mag',
    'Chain hits','Score a crit','Land a fan','Fire, then rest','Move forward','Backpedal','Stand still',
    'Jump and land','Reverse strafe','Run then stop','Move diagonally','Back then advance',
    'Aim and strafe','Strafe airborne','Aim then hip','Reverse twice','Brace then move')
PAY={'Pierce':'pierce','Chain':'fork','Blast':'blast','Freeze':'freeze','Scorch':'burn','Quick':'haste',
     'Needle':'pinpoint','Return':'reclaim','Stagger':'stagger','Execute':'finish','Surge':'surge'}
READY={'Pierce':'DRILL','Chain':'FORK','Blast':'NOVA','Freeze':'RIME','Scorch':'CINDER','Quick':'QUICKDRAW',
       'Needle':'PINPOINT','Return':'RECLAIM','Stagger':'STAGGER','Execute':'EXECUTE','Surge':'SURGE'}
IDLE=('TAP ON BEAT','STRAFE','HOLD AIM','REST TRIGGER','TAG A FOE','TAG A FOE','HIP FIRST','AIM FIRST',
      'HOLD BURST','MAG END','FIRST SHOT','STACK HITS','LAND A CRIT','LAND A FAN','BUILD HEAT',
      'MOVE IN','BACKPEDAL','BRACE','JUMP & LAND','SWAP STRAFE','RUN THEN STOP','DIAGONAL',
      'BACK THEN IN','AIM + STRAFE','AIR STRAFE','STEADY AIM','SWAP TWICE','BRACE FIRST')
TARGETS=('on timed shot','after strafing','on steady aim','after resting','on repeat hit','on target swap',
         'after hip hit','after aimed hit','on burst end','at mag end','on full mag','on hit chain',
         'after a crit','after pellet fan','on vent','on advance','on retreat','when braced',
         'after landing','after reversing','after braking','on diagonal','on return',
         'on aimed strafe','on air strafe','after unscoping','on double swap','leaving brace')
TUNES=('','fast cycle','heavy hit','crit boost','tight spread','deep mag','stagger','quick return','twin fork')
FLIGHT_LABELS=('line','wide bolt','rebound','ground skip','seed arc','falling orb','corkscrew','wave',
               'side hook','high arch','braid','rope weave','ice facet')
RELOAD=(1.455,1.252,1.672,2.029,1.325,1.718,1.81,1.49,1.43,1.44)
CONE=(.85,.91,4.11,1.21,1.48,1.18,1.41,.94,1.28,1.57)
ZOOM=(24,29,22,20,19,48,26,29,36,23)
REACH=(10200,9300,7350,9100,7800,17600,10300,11700,14500,9900)
ART=(0,2,1,0,0,2,1,0,2,1)
LEGACY=(0,1,2,0,0,3,4,5,3,4)
GROUPS=[house(i) for i in range(len(FAMILIES))]
def signature(spec,k,i,used):
    # Every pair can occur together. A full magazine cannot itself be the
    # last slot. Distance and aim conditions also follow the release rule.
    opts=['Precision','Warden','Fresh','Wounded','Execute','Middle']
    if spec.cycle not in ('Fade','Thaw'):opts.append('Scoped')
    if spec.cycle not in ('Rise','Focus','Reef'):opts.append('Hip')
    opts+=['Close','PointBlank','Airburst','Far','Distant','Shock','Snared']
    if spec.cycle=='Opening':
        opts+=['Opener','Edge','Upper','OpeningThird']
    elif spec.cycle=='Low':
        opts+=['Last','Volley','Edge','LowCell']
    else:
        mag=row(i,k)[4]
        warmup={'Burst':spec.cost-1,'Hit':spec.cost,'Vent':spec.cost}.get(spec.cycle,1)
        if spec.cycle in ('Brace','Run','Forward','Back','Focus','Land','Rest','Reverse') or i>=67:warmup=0
        good=set()
        for spent in range(warmup+1,mag+1,spec.cost if spec.cycle=='Burst' else 1):
            ammo=mag-spent
            for word,ok in (('Last',ammo*4<mag),('Volley',ammo*2<mag),('Upper',ammo*2>=mag),
                            ('OpeningThird',ammo*3>=2*mag),('MiddleThird',mag<=ammo*3<mag*2),
                            ('LowCell',ammo*3<mag),('Triplet',spent%3==0),('Edge',ammo in (0,mag-1))):
                if ok:good.add(word)
        opts+=sorted(good)
    offset=(i*7+k*5)%len(opts)
    first=['Precision'] if k==3 else ['Opener'] if spec.cycle=='Opening' and k==0 else ['LowCell'] if spec.cycle=='Low' and k==0 else []
    for face in (k&1,1-(k&1)):
        for word in first+opts[offset:]+opts[:offset]:
            pair=('Atelier'+spec.cycle,word)
            if face:pair=pair[::-1]
            if pair not in used:
                used.add(pair)
                return pair
    raise ValueError((i,spec,k))
def unlock(i,k):
    # First examples from all seven houses appear before level 15.
    # An 8-arm house also gets a late-game recess, without a ninth row.
    if not k:return 1+((i*31+5*house(i))%73)
    if k==8:return 1148+(i*52//23 if i<67 else (i-67)*52//7)
    lo,hi=((0,0),(81,123),(131,209),(222,318),(333,488),(510,673),(700,890),(920,1132))[k]
    return lo+(i*23+k*31)%(hi-lo+1)
def row(i,k):
    spec=FAMILIES[i]
    a=POWER.index(spec.arm)
    mult=(1.,.912,1.094,.998,.935,1.052,1.021,.958,1.065)[k]
    delay=round(spec.rate*mult)*.001
    spread=CONE[a]*(.94+((i*5)%7)*.013)*(1.00,.98,1.11,.885,.72,1.04,.96,.96,.85)[k]
    if spec.pellets>1 and spec.arm!='Shotgun':spread+=1.14
    if spec.flight in ('Seed','Skip','Meteor'):spread*=.79
    if spec.arm=='Bow' and spec.pellets>1:spread*=.74
    mag=max(4,round(spec.mag*(1.,.89,.86,.95,1.,1.39,1.,1.05,1.22)[k]))
    reload=RELOAD[a]*(1+(.051 if spec.mag>=30 else 0)+.015*(i%4-1))*(1,.92,1.06,1.01,1,1.13,.95,.96,1.07)[k]
    # Listed damage is per contact. DPS quote includes nominal reload cycles.
    # Bonuses live in the actual shot plan and never inflate the bench estimate.
    dps=(174+((i*13)%24))*[1.,1.09,1.186,1.27,1.38,1.49,1.58,1.72,1.81][k]
    if spec.arm in ('Bow','Shotgun','Launcher'):dps*=1.067
    if spec.gift in ('Quick','Surge','Chain'):dps*=.98
    damage=dps*(delay+reload/mag)/spec.pellets
    return round(damage,3),delay,round(spread,3),round(reload,3),mag,spec.pellets,unlock(i,k)
def short(i,k):
    spec=FAMILIES[i]
    term=EARN[CYCLES.index(spec.cycle)]
    if spec.cycle in ('Low','Burst','Vent','Volley','Hit'):
        term={'Low':'Last %d rounds','Burst':'Round %d','Vent':'Fire %d, then lift','Volley':'Land %d pellets','Hit':'Chain %d hits'}[spec.cycle]%spec.cost
    if spec.cycle in ('Focus','Rest','Brace','Beat','Reef','Glide','Tack'):term+=f' {spec.cost*.01:.2f}s'
    if spec.cycle in ('Run','Forward','Back'):term+=f' {spec.cost*.01:.2f}m'
    if spec.cycle=='Hitch':term=f'Run {spec.cost*.01:.2f}m then stop'
    if spec.cycle=='Haul':term=f'Back {spec.cost*.01:.2f}m then advance'
    if spec.cycle=='Thaw':term=f'Aim {spec.cost*.01:.2f}s then hip'
    if spec.cycle=='Crack':term=f'Brace {spec.cost*.01:.2f}s then move'
    if spec.cycle=='Fade':term='ADS hit, hip '+dict(Bank='bank',Braid='braid',Hook='hook')[spec.flight]
    if spec.cycle=='Opening':term='Full mag '+dict(Meteor='orb',Seed='seed',Bore='bolt',Skip='skip')[spec.flight]
    tune=('wide blast' if spec.gift=='Blast' else 'long relay' if spec.gift=='Chain' else 'arc relay') if k==8 else TUNES[k]
    return term+' for '+PAY[spec.gift]+('.' if not k else '. '+tune.capitalize()+'.')
def native():
    catalog=[];register=[];signs=[];effects=[];labels=[];nameset=set()
    pairs=set()
    P=(OLD/'Progress.cpp').read_text(encoding='utf-8-sig')
    extra=''.join((OLD/(k+'.inl')).read_text() for k in (
        'AfterstormCatalog','HighwaterCatalog','ArchipelagoCatalog','ArchipelagoSigns'))
    # Compare both registries, including case-only differences.
    nameset.update(s.lower() for s in re.findall(r'TEXT\("([^"]+)"\)',P+extra))
    for i,items in enumerate(names()):
        spec=FAMILIES[i];a=POWER.index(spec.arm);m=67+i
        view=ZOOM[a]+(i*11%7)-3
        span=REACH[a]+((i*7)%13-6)*100
        if spec.flight in ('Seed','Meteor','Skip'):span=min(span,9000)
        register.append(' {'+','.join([
            str(i),str(spec.port+53),str(house(i)),str(ART[a]),str(LEGACY[a]),str(a),
            'EPump::'+spec.cycle,str(spec.cost),'EFlight::'+spec.flight,'EGift::'+spec.gift,
            'EMotion::'+spec.motion,str(spec.rate),str(spec.pellets),str(view),str(span),
            '0x'+spec.glow+'u'])+'}, // '+str(m)+' '+spec.name)
        labels.append(' {TEXT("%s"),TEXT("%s"),TEXT("%s"),TEXT("%s"),TEXT("%s")},'%(
            items[0][0],spec.name.lower()+'_',IDLE[CYCLES.index(spec.cycle)],READY[spec.gift],
            FLIGHT_LABELS[FLIGHTS.index(spec.flight)]))
        for k,(name,mark) in enumerate(items):
            for item in (name,mark):
                assert item.lower() not in nameset and 0<len(item)<=18,(item,i,k)
                nameset.add(item.lower())
            params=row(i,k)
            dmg,delay,spread,reload,mag,pellets,level=params
            assert min(params)>0 and 1<=level<=1200
            assert .052<=delay<1 and 0<spread<=6.8 and 4<=mag<=80
            dps=dmg*pellets/(delay+reload/mag)
            assert 160<=dps<=391,(i,k,dps)
            assert len(catalog)==first(i)-560+k
            catalog.append('{TEXT("%s"), %d, %.3ff, %.3ff, %.3ff, %.3ff, %d, %d, %d},'%((name,m)+params))
            pair=signature(spec,k,i,pairs)
            signs.append('{TEXT("%s"),%s,%s},'%((mark,)+tuple(pair)))
            line=short(i,k)
            assert len(line)<=51,(i,k,line)
            effects.append(' TEXT("'+line+'"),')
    assert len(catalog)==len(signs)==len(effects)==len(pairs)==840
    assert len(set(effects))==840
    return {'Catalog':catalog,'Signs':signs,'Register':register,'Hints':effects,'Labels':labels}

def main():
    audit()
    for name,lines in native().items():
        path=SRC/('Arsenal'+name+'.inl')
        body='\n'.join(lines)+'\n'
        if '--write' in sys.argv:path.write_text(body,encoding='utf-8',newline='\n')
        assert path.read_text(encoding='utf-8')==body
    print('PASS 840 names, 840 signatures, 101 unique mechanisms, 7 ateliers, no legacy name collisions.')
if __name__=='__main__':main()
