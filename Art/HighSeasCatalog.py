"""Compile just the High Seas catalog. Earlier pages are read-only reference data."""
import re,sys,math
from collections import defaultdict
from HighSeas import BOOK, SRC

FORMS='Volley Ricochet Summon Turret Ward Evade Orbit Retaliate Bombard Field Spiral Mines Gate Blade Trap Shatter Tether'.split()
FORM_NAMES='salvo rebound escort battery ward lunge moons riposte barrage pool spiral mines gate saber snare quake leash'.split()
TACTIC=dict(zip(FORMS,(
    'fires seven shots along your sights','jumps between five targets','calls a moving escort for six shots',
    'deploys an eight-shot sentry','protects you inside four pulses','slashes along your dash',
    'fires six times while circling you','counters up to three attacks','drops four blasts at your marker',
    'pulses five times at your aim point','sends seven blasts spiraling outward','lays four mines that burst on expiry',
    'sweeps five beams across a gate','steers four cuts as you turn','stuns enemies with four pulses',
    'erupts in four widening rings','links two targets with five shocks')))
TONE='Steel Fire Frost Volt Light Shadow Growth Gravity Water'.split()
PAY=dict(Ammo=22,Spell=18,Nova=25,Mana=18,Guard=14,HP=9,Dash=17,Heal=26,Reload=15,Art=18,Cape=32,Barrier=15,Pet=21,Hero=27,Reply=24,Bond=28,Duet=21)
ACTION=dict(Shot='Hit',Crit='Crit',Melee='Strike',Assist='Assist',Cast='Cast',Dash='Evade',Reload='Reload',Kill='Kill',Hurt='Take hit',Nova='Nova',Heal='Heal',Hero='Operator')
VERB=dict(Shot='land a shot',Crit='score a crit',Melee='hit in melee',Assist='call an assist',Cast='cast a spell',Dash='evade',Reload='reload',Kill='finish a foe',Hurt='take a hit',Nova='use Nova',Heal='heal',Hero='use your operator power')
PATTERN=dict(Fan='a broad fan',Wave='a rolling wave',Anvil='a downpour',Net='a lightning net',Reef='a rising wall',Claw='two crosscuts',Fountain='a fountain',Beam='a piercing beam',Torus='a closing ring',Javelin='three lances',Bastion='a sanctuary',Falcon='a diving strike',Helix='a spiral',Sentry='a sentry')
BONUS=dict(Steel=('Stun',9),Fire=('Burn',23),Frost=('Chill',25),Volt=('Arc',28),Light=('Blind',22),Shadow=('Blind',22),Growth=('Stun',9),Gravity=('Draw',28),Water=('Soak',33))
SITE=dict(Aim='at your aim point',Last='at last contact',Pet='near your pet',Origin='at the start',Left='on your left',Right='on your right',Nearby='near a foe',Caster='at your feet')
CONTROL=dict(Steel=('Repel',1.6,'push enemies back'),Fire=('Burn',1.9,'ignite the area'),Frost=('Freeze',1.6,'freeze foes'),Volt=('Shock',2.0,'electrify foes'),Light=('Stun',.7,'stun foes'),Shadow=('Pull',1.5,'pull foes inward'),Growth=('Stun',.8,'snare foes'),Gravity=('Pull',1.8,'draw foes in'),Water=('Repel',1.7,'drive foes back'))
HIT=dict(Burst=(.23,'blast'),Fork=(.19,'split bolts'),Return=(.25,'recall a wave'),Orbit=(.18,'spin blades'),Lance=(.29,'pierce'))
UTILITY=dict(Heal=(6,'restore health'),Guard=(10,'restore shield'),Ammo=(12,'restore ammo'),Mana=(10,'gain mana'),Spell=(1.2,'hasten spells'),HealCD=(1.4,'hasten healing'),Nova=(1.7,'hasten Nova'),Evade=(1.1,'hasten evade'),Hero=(2.2,'hasten your operator'),Pet=(1.9,'hasten assists'),Cape=(2.6,'hasten your cape'),Bond=(1.9,'hasten bond arts'),Duet=(1.2,'hasten a duet'))
SEALS=dict(Ammo='+6% ammo',HP='+4% health',Mana='+6 mana',Guard='+9% shield',Cape='Cape -1.5s',Pet='Assist -1.1s',Art='Path arts -0.6s',Dash='Evade -0.6s',Heal='Heal -1.3s',Bond='Bond Art -1.2s')
CHECK=dict(Moving='on the move',Near='within 6 m',Far='at 10 m or more',Still='standing still',Soak='a soaked foe',Wounded='a foe at half HP',Early='in first 2s',Late='in last 2s',Beat='on the beat',Pack='into the pack',Middle='at 6 to 10 m',Burn='a burning foe',Shield='with shield up',Aim='while aiming')
CONTACT=dict(Crit='crit',Gun='shoot',Blade='melee',Either='hit')
UPGRADE=('trim guard sights footing balance stride'.split(),'spark supply rig stores charge pump'.split(),'colors emblem signal banner sails crest'.split(),'swell current rush surge flow crest'.split(),'link knot hitch splice union line'.split(),'crest squall tide storm peak triumph'.split())
STROKE=('Left','Center','Right')
OUTPUT=defaultdict(list)
STAGES=('Opener','Answer','Finisher')
VERB.update(Opener='start an art',Answer='use a path reply',Finisher='finish an art')
QUICK=dict(PAY,Class=19,Damage=20,Stun=8,Burn=22,Chill=22,Arc=22,Impulse=20,Soak=26,Blind=17,Draw=24)
USED=set()
PLAN={}
PROFILE=set()

def fetch(file,pat):
    return re.findall(pat,(SRC/file).read_text())
def put(tag,line):
    OUTPUT[tag].append(line)
def rotate(seq,n):
    return seq[n%len(seq):]+seq[:n%len(seq)]
def cap(s):
    return s[0].upper()+s[1:]
def unique(label,used):
    assert label and label not in used,label
    used.add(label)
    return label
def short(words,ends,used):
    for part in words:
        for ending in ends:
            label=cap(part)+' '+ending
            if len(label)<=17 and label not in used:
                return unique(label,used)
    raise ValueError((words,ends))

def register(c):
    i=c.id-96
    prompt=ACTION[c.setup]+' > '+ACTION[c.trigger]
    advice=cap(VERB[c.setup])+', then '+VERB[c.trigger]+' for '+PATTERN[c.shape]+'.'
    hint=(ACTION[c.setup]+' > ' if c.setup not in ('Shot','Crit','Melee','Kill') else '')+CONTACT[c.contact]+' '+CHECK[c.check]
    assert c.setup!=c.trigger and len(advice)<=94 and len(hint)<=40
    put('Classes',f'   {c.name},')
    put('Roster',f'  {{"{c.name}","{c.power}","{c.trade}","{advice}",{c.base},0x{c.hue},{21+i%5},{8+i%3}}},')
    put('Aspects',f' {{C::{c.drive},T::{c.tone},P::{c.shape},W::{c.setup},W::{c.trigger},G::{c.gift},{PAY[c.gift]},"{prompt}"}}, // {c.name}')
    put('Moments',f'  {{FluxClasses::{c.name},45,"{prompt}"}},')
    put('Duets',f'  {{C::{c.name},K::{c.contact},Q::{c.check},"{cap(hint)}"}},')
    primary=TONE.index(c.tone)%8
    secondary=(primary+1+i%7)%8
    mark='Deepbell' if c.name=='Diver' else c.name
    put('Kits',f'  {{{c.main},{c.alt},{(i*5+3)%8},{(i*3+2)%10},{primary},{secondary},"{mark} crest"}},')
    put('Companions',f'   {8+(primary+i)%4}, // {c.name}')

def skills(c,r,j,used):
    base=c.id-96
    k=base*3+j
    # Each column has a different combo. One matches the class signature.
    lead,finish=((c.setup,c.trigger),('Dash','Melee'),('Reload','Shot'))[j]
    if j and (lead,finish)==(c.setup,c.trigger): lead,finish=('Cast','Crit')
    when=STAGES[j]
    quick=rotate(list(QUICK),7*j+base)[0]
    charge=QUICK[quick]
    stat,capv=rotate([('Gun',7),('Accuracy',13),('Speed',8)],base)[j]
    active,amount=rotate([('Life',18),('Power',24),('Haste',14)],base//2)[j]
    bridge,value=rotate([('Strike',12),('Rate',7),('Armor',6)],base//3)[j]
    effect,n=BONUS[r.tone]
    turns=[(lead,finish),(when,finish),(lead,when)]
    turns.extend((a,b) for a in rotate(STAGES,k) for b in rotate(list(VERB),base) if a!=b)
    lead,finish=next((a,b) for a,b in turns if ('Chain',a,b,effect) not in USED)
    USED.add(('Chain',lead,finish,effect))
    start=STAGES[(j+1)%3]
    payout=next(x for x in [c.gift]+rotate(list(PAY),base) if ('Bridge',start,x,bridge) not in USED)
    USED.add(('Bridge',start,payout,bridge))
    reward=next(x for x in rotate(list(PAY),k) if ('Apex',when,effect,x) not in USED)
    USED.add(('Apex',when,effect,reward))
    theme=rotate(r.name.split()+r.art.split()+r.reply.split()+[c.name],base%2)
    labels=[short(rotate(theme,h),rotate(UPGRADE[h],k),used) for h in range(6)]
    guide=cap(VERB[lead])+', then '+VERB[finish]+' to trigger '+labels[3]+'.'
    put('Tree',' {"'+r.name+'","'+guide+'",{')
    put('Tree',f'   Body("{labels[0]}",S::{stat},{capv//2},{capv}),')
    put('Tree',f'   Quick("{labels[1]}",W::{when},G::{quick},{max(2,charge//3)},{charge*2//3},{48+k%13}),')
    put('Tree',f'   Signature("{labels[2]}",S::{active},{amount//2},{amount}),')
    put('Tree',f'   Chain("{labels[3]}",W::{lead},W::{finish},G::{effect},{(n+1)//2},{n},{63+k%17}),')
    put('Tree',f'   Bridge("{labels[4]}",W::{start},G::{payout},{PAY[payout]},S::{bridge},{value}),')
    put('Tree',f'   Apex("{labels[5]}",W::{when},G::{effect},{n},G::{reward},{PAY[reward]*3//4},{38+k%11})'+'}}'+(',' if j!=2 else ''))
    return labels


def guidebook():
    text=(SRC/'VocationShapes.h').read_text()
    regex=r'\{(\d+),(\d+),(\d+),([\d.]+)f,([\d.]+)f,(\d+),"([^"]+)"\}'
    rows=re.findall(regex,text)
    assert len(rows)==len(FORMS)+1
    return dict(zip(FORMS,rows))

def arrange():
    """Choose distinct timing, location and payout within each class and form."""
    PLAN.clear()
    USED.clear()
    for row in (SRC/'VocationTree.inl').read_text().splitlines():
        for fn in ('Chain','Apex','Bridge'):
            if fn+'(' in row:USED.add((fn,*re.findall(r'[SWG]::(\w+)',row)))
    legacy=fetch('VocationArts.inl',r' F::(\w+),T::(\w+),')
    paid=['None']*69+fetch('VocationSeals.inl',r'ESeal::(\w+)')
    PROFILE.clear()
    PROFILE.update((form,tone,seal) for (form,tone),seal in zip(legacy,paid))
    old=fetch('VocationArts.inl',r'E\(B::(\w+),S::(\w+),A::(\w+),')
    assert len(old)==2016 and len(PROFILE)==288
    mains=set(old[::7])
    byform=defaultdict(set)
    byrole=defaultdict(set)
    for i,row in enumerate(old):byform[legacy[i//7][0]].add(row)
    force={k:v[0] for k,v in HIT.items()}
    force.update({a:n for a,n,_ in CONTROL.values()})
    force.update({k:v[0] for k,v in UTILITY.items()})
    rows=[r for c in BOOK for r in c.routes]
    for step in range(7):
        for k,r in enumerate(rows):
            axis=rotate(list(HIT),k+step)
            gifts=rotate(list(UTILITY),k*5+step)
            cc=CONTROL[r.tone][0]
            first=[axis[0],gifts[0],cc,axis[2],gifts[3],axis[3],gifts[7]][step]
            prefer=['Half','Impact','Open','End','Half','Impact','End'][step]
            def ideas():
                for action in [first]+axis+rotate(list(force),k):
                    for beat in [prefer]+rotate(['Open','Impact','Half','End'],k):
                        for site in (['Caster'] if action in UTILITY else rotate(list(SITE),k+step)):
                            if site=='Last' and beat=='Open':continue
                            ev=beat,site,action
                            if ev in byform[r.form] or ev in byrole[k//3]:continue
                            if step==0 and ev in mains:continue
                            yield ev
            event=next(ideas())
            if step==0:mains.add(event)
            byform[r.form].add(event)
            byrole[k//3].add(event)
            PLAN[k,step]=(*event,force[event[-1]])
    assert len(mains)==360

def power(c,r,k,labels,options,used):
    f=FORMS.index(r.form)
    t=TONE.index(r.tone)
    q=(t+k)%len(SEALS)
    seal=next(g for g in rotate(list(SEALS),q) if (r.form,r.tone,g) not in PROFILE)
    PROFILE.add((r.form,r.tone,seal))
    count,reach,radius,span,total,cd,guide=options[r.form]
    # Account for two active returns. The normal ability still works on its own.
    scale=float(total)*.84/int(count)
    cd=max(13,int(cd))+(k//3)%3
    amount=max(492,int(reach)+(k%5-2)*19)
    width=int(radius)+(k%7-3)*7
    put('Arts',f'Power("{r.art}",')
    put('Arts',f' "{r.art} {TACTIC[r.form]}. First hit gives {SEALS[seal]}.",')
    put('Arts',f' "{c.motif} {FORM_NAMES[f]} with a {r.tone.lower()} inlay",')
    put('Arts',f' F::{r.form},T::{r.tone},{count},{amount}.f,{width}.f,{span}f,{cd}.f,{scale:.5f}f,')
    effects=[PLAN[k,h] for h in range(7)]
    for j,((beat,site,what,v),title) in enumerate(zip(effects,['Main']+labels)):
        put('Arts',f' E(B::{beat},S::{site},A::{what},{float(v)}f)'+(')' if j==6 else '')+', // '+title)
    put('Seals',f'    ESeal::{seal}, // {r.art}')
    fs=[(f+5+k%5)%len(FORMS),(f+11+k%5)%len(FORMS)]
    ns=[]
    for m,form in enumerate(fs):
        opts=rotate(r.name.split()+r.art.split()+r.reply.split()+r.end.split()+[c.name],m)
        title=short(opts,[FORM_NAMES[form]],used)
        ns.append(f'"{title}",F::{FORMS[form]},T::{TONE[(t+2+3*m)%len(TONE)]}')
    put('Evolutions',' Fork('+', '.join(ns)+'),')

def echo(c,r,k,j,used):
    name=c.name+STROKE[j]
    put('Strokes',f'  {name},')
    put('Echoes',f'Path(M::{name},')
    t=TONE.index(r.tone)
    modes=rotate(list(HIT),k+t)
    sides=rotate(['Last','Nearby','Origin','Aim','Right','Left','Pet'],k)
    extras=rotate(list(UTILITY),k*2+t)
    for step,act in enumerate(modes):
        where=sides[step]
        n,verb=HIT[act]
        if step%2:
            second,amt,how=CONTROL[TONE[(t+(step-1)*2)%len(TONE)]]
            pos=sides[step+2]
            how+=' '+SITE[pos]
        else:
            second=extras[step*2]
            amt,how=UTILITY[second]
            pos='Caster'
        effect='Hit(S::{},A::{},{}f)'
        first=effect.format(where,act,round(n+((k%4)-1)*.01,2))
        last=effect.format(pos,second,float(amt))
        title=short(rotate(r.name.split()+r.reply.split()+r.end.split()+[c.name],step),
                    dict(Burst=['burst','flash'],Fork=['twins','fork'],Return=['return','arc'],Orbit=['wheel','spin'],Lance=['spike','point'])[act],used)
        put('Echoes',f' Cue("{title}","{cap(verb)} {SITE[where]} and {how}.",')
        put('Echoes',f'     {first},{last})'+(')' if step==4 else '')+',')
    # One pair of animated facets along a class-specific nautical pennant.
    a=k//3
    if j==0:
        track=[(1,8),(4+a%3,6),(8,2-a%5),(5,-6),(2+a//6,-8),(3,-2),(1,2)]
    elif j==1:
        track=[(1,-8),(4+a//6,-6),(3,2-a%6),(8,3),(5,5+a//8),(2,8),(1,4)]
    else:
        track=[(1,8),(8,5-a%3),(3,1),(5+a%5,-3),(2,-8),(1,-4+a//8),(4,-1)]
    put('Profiles','  {'+','.join('{%d,%d}'%pt for pt in track)+'}, // '+name)
    put('Combos',f'   {{"{r.reply}",D::{r.second},"{r.end}",D::{r.third}}}, // {c.name} / {r.name}')

def compile_book():
    OUTPUT.clear()
    arrange()
    rules=fetch('VocationAspects.inl',r'\{C::(\w+),T::(\w+),P::(\w+),W::(\w+),')
    lines=fetch('WildDuetEncore.h',r'\{\s*C::(\w+),\s*K::(\w+),\s*Q::(\w+),')
    assert len(lines)==len(rules)==73
    variants=set(x[:3] for x in rules)
    duets=set((x[3],y[1],y[2]) for x,y in zip(rules,lines))
    techniques=set(fetch('VocationTree.inl',r'\w+\("([^"]+)",'))
    branches=set(fetch('VocationTree.inl',r'\{"([^"]+)",'))
    casts=set(fetch('VocationArts.inl',r'Power\("([^"]+)"'))
    replies=set(fetch('VocationEchoes.inl',r'Cue\("([^"]+)"'))
    replies.update(move for c in BOOK for route in c.routes for move in (route.reply,route.end))
    evolution=set(fetch('VocationEvolutions.inl',r'"([^"]+)"'))
    motions=set()
    pairs=set()
    actions=set()
    options=guidebook()
    for i,c in enumerate(BOOK):
        unique((c.drive,c.tone,c.shape),variants)
        unique((c.setup,c.contact,c.check),duets)
        register(c)
        put('Tree','// '+c.name+'\n{')
        for j,r in enumerate(c.routes):
            unique(r.name,branches)
            unique(r.art,casts)
            unique(r.reply,actions)
            unique(r.end,actions)
            unique((r.form,r.second,r.third),motions)
            unique((r.second,r.third),pairs)
            assert r.second!=r.third
            labels=skills(c,r,j,techniques)
            replies.update(techniques)
            replies.add(r.art)
            power(c,r,i*3+j,labels,options,evolution)
            echo(c,r,i*3+j,j,replies)
            techniques.update(replies)
        put('Tree','},')
    assert len(pairs)==len(motions)==len(set(OUTPUT['Profiles']))==72
    assert len(set(row.split('//')[0] for row in OUTPUT['Profiles']))==72
    crests=re.findall(r'^\s*\{\w+,\w+,\d+,\d+,\d+,\d+,"([^"]+)"\s*}',(SRC/'VocationMastery.h').read_text()+'\n'+'\n'.join(OUTPUT['Kits']),re.M)
    assert len(set(crests))==len(crests)==120, (len(crests),len(set(crests)))
    return {SRC/('VocationSeas'+key+'.inl'):'// High Seas. Generated by Art/HighSeasCatalog.py.\n'+'\n'.join(rows)+'\n' for key,rows in OUTPUT.items()}

def write(verify=False):
    for dest,body in compile_book().items():
        if verify:
            assert dest.read_text()==body,dest
        elif not dest.exists() or dest.read_text()!=body:
            dest.write_text(body,encoding='ascii',newline='\n')
    print('High Seas catalog verified' if verify else 'High Seas catalog generated',
          '24 classes, 72 arts, 144 alternate forms, 432 talents, 360 echoes and 144 manual chain steps.')
if __name__=='__main__':
    write('--verify' in sys.argv)
