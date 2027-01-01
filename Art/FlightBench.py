"""Extract the extra pilot profiles directly from the Unreal operator rulebook."""
import re
ROLES=[
 'Duelist','Breaker','Life medic','Arc diver','Dock hunter','Bladedancer','Night guard',
 'Rivet ace','Tide keeper','Shock driver','Wire runner','Twin marshal','Glass guard',
 'Drone chief','Observer','Flare caller','Mine layer','Hive tender','Shield hand',
 'Lancer','Saw pilot','Bore chief','Tide anchor','Pathfinder','Mirror scout','Repair pilot',
 'Sun scout','Bell striker','Spring keeper','Rail cutter','Pressure diver','Outrider',
 'Harbor guard','Wave drummer','Pin spotter','Moon medic','Freight marshal','Vortex pilot'
]
INTENT={
 'Focus':('022441305','121','Keep the center of the pattern on one elite.'),
 'Wide':('133550224','212','Catch a full pack before it fans out.'),
 'Drive':('133022445','111','Spend the short interval firing into a moving group.'),
 'Long':('024241335','221','Open early to make room for the last pulse.'),
 'Heavy':('022413530','211','Take a clear shot before committing to the slower rhythm.'),
 'Aegis':('135502244','122','Hold your ground to stack protection as the pulses land.'),
 'Restore':('135502244','222','Spend the first pulses moving back into cover to recover.'),
 'Capacitor':('024411335','111','Weave a spell between volleys to avoid wasting mana.'),
 'Reach':('022413530','221','Open the fight from the far side of the lane.'),
 'Point':('102233045','111','Step into close range, commit, then move out.')
}
def profiles(text,strings,section,crew,panel):
    rules=text('OperatorRules.h')
    shapes=text('OperatorShapes.h')
    data=text('OperatorData.inl')
    guide=strings(section(panel,'const Guide[]={','};'))
    base=22
    rows=[line.strip() for line in data.splitlines() if 'ESkill::' in line]
    assert len(rows)==len(ROLES)==len(guide)==len(crew)-base
    first=r'ESkill::(\w+),EProc::(\w+),EStyle::(\w+),EStyle::(\w+),'
    order=['Pulses','Targets','Interval','Charge','Reach','Radius','Force','Hue']
    for i,row in enumerate(rows):
        form,effect,a,b=re.search(first,row).groups()
        knobs=[float(v.rstrip('f')) for v in row.split('}',1)[0].split(',')[4:]]
        assert len(knobs)==len(order)
        stats=dict(zip(order,knobs))
        c=crew[i+base]
        name=row.split('//')[1].strip().split()
        assert int(name[0])==i+base and name[1].upper()==c['name']
        presets=[]
        for j,style in enumerate([a,b]):
            rule,codes,hint=INTENT[style]
            title,summary=c['options'][4+j]
            presets.append([title,rule,codes[:2]+str(j+1),hint+' '+summary])
        hue=['#ffad74','#66ecff','#b8f579','#7dfff5','#ceadff','#ffe28e'][int(stats['Hue'])]
        bonus=re.search(r'if\(Skill==ESkill::'+form+r'&&LastHit\)return ([0-9.]+)f;',rules)
        if form=='Still':bonus=re.search(r'if\(Form==F::Still&&Core&&I\+1==K.Shots\)return ([0-9.]+)f;',shapes)
        core=re.search(r'if\(Form==F::'+form+r'&&Core\)return ([0-9.]+)f;',shapes)
        catch=re.search(r'if\(Form==F::'+form+r'&&Charged\)return ([0-9.]+)f;',shapes)
        c['drive']=dict(**stats,Form=form,Effect=effect,Modes=['Normal',a,b],Finish=float(bonus[1]) if bonus else 1.,
                        Center=float(core[1]) if core else 1.,Charged=float(catch[1]) if catch else 1.)
        c['kits']=[ROLES[i],hue,guide[i],*presets]
    assert len({c['drive']['Form'] for c in crew[base:]})==len(rows)
    # The same flat tuning expressions are valid JavaScript once the enum
    # identifiers and explicit C++ type conversions have been translated.
    s=section(rules,'const M Mode=Style(S.Hero,S.Mode);','\n}')
    s=re.sub(r'(?<=[0-9.])f\b','',s)
    s=re.sub(r'\b(M|EProc)::(\w+)',r"'\2'",s)
    s=s.replace('S.Rank(','rank(').replace('int(Mode','Number(Mode')
    blockers=re.findall(r'S==ESkill::(\w+)',section(rules,'constexpr bool Blocks(ESkill S)','}'))
    assert len(blockers)==5
    s=s.replace('Blocks(P.Form)',str(blockers)+'.includes(P.Form)')
    s=s.replace('Clamp(','Bound(').replace('MaxCatches','7')
    assert '::' not in s and s.count(';')==17, s.count(';')
    return s
