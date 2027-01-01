"""Build or verify the offline Lifeline stage briefing from live gameplay rules.

Run with --write to regenerate Previews/LifelineBriefing.html. By default only
check. Optional --browser runs the offline view with a local software browser.
After LifelineVoyage.py --export and --check --guide, pass --require-practice
and optionally --practice-sha256 with the export digest. The briefing embeds
the public observations for offline use. It never reads a save or private log.
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

from LifelineCheck import ROOT, SOURCE, compile_probe, depth_stops, depth_risk, depth_pressure

OUTPUT = ROOT / 'Previews/LifelineBriefing.html'
PROBE = r"""
#include "LifelineTactics.h"
#include "LifelineDeck.h"
#include "LifelinePressure.h"
#include "LifelineConvoy.h"
#include "LifelineAssist.h"
#include <cstdio>
using namespace LifelineOps;
int main()
{
    std::printf("%d ",BankCap);
    for (int rank=0;rank<Tier(BankCap);++rank)
    {
        const int threshold=Next(rank);
        if (Tier(threshold)!=rank+1 || Tier(threshold-1)!=rank ||
            Bump(threshold-1,1)!=threshold || Bump(BankCap-2,5)!=BankCap) return 3;
        std::printf("%d ",threshold);
    }
    std::puts("");
    for (const int n : Road::GuestsById) std::printf("%d ", n);
    std::puts("");
    for (int w=1; w<=2*Road::Stages; ++w)
    {
        const auto plan=Plan(0u,w,0);
        const int stops=RescueRoute::Stops(w);
        const int tier=PatrolRules::TierAt(w);
        int times[2]={0,0};
        for (unsigned seed=0; seed!=512; ++seed)
        {
            const auto p=Plan(seed,w,0);
            const int time=int(p.Time)+RescueRoute::Budget(stops);
            int& old=times[int(p.UsesLink())];
            if ((old && old!=time) || plan.Hold!=p.Hold || plan.Pressure!=p.Pressure ||
                (Road::Final(w) && p.Boss!=Road::Group(w).Warden)) return 1;
            old=time;
        }
        if(!times[0] || !times[1]) return 2;
        const auto account=Breakdown(w,plan.Pressure,true,true,stops);
        const int data[]={w,Road::Stage(w),Road::Front(w),int(Road::Rule(w)),int(Road::Seaward(w)),
            Road::Final(w)?plan.Boss:-1,stops,RescueRoute::ExtraTime,times[0],times[1],int(2*plan.Hold),
            int(Road::RadioPeriod(w)),Road::Veteran(w),PatrolRules::Posts(w),tier,
            int(PatrolRules::Warning(tier)*100.f+.5f),plan.Pressure,account.Jobs,account.Warden,
            account.Risk,account.Prism,account.Crew,account.Total(),int(Paired::Available(w,true)),
            int(Paired::Radius(w)),int(Paired::MaxTrail),int(Paired::BreacherReach),int(Paired::ExtraBleed)};
        for (int n : data) std::printf("%d ",n);
        for (int n : Road::Group(w).Regular) std::printf("%d ",n);
        for (int i=0; i!=4; ++i) std::printf("%d ",Road::Lead(w,i));
        for (int n=0; n<=stops; ++n)
            for (int bits=0; bits<4; ++bits)
                std::printf("%d ",Breakdown(w,plan.Pressure,(bits&1)!=0,(bits&2)!=0,n).Total());
        std::puts("");
    }
}
"""

FIELDS = ('wave stage front rule coast boss stops seconds time linked ticks radio upgrades guards tier '
          'warn pressure jobs warden risk prism crew maximum paired kit trail reach bleed').split()


def need(test, reason):
    if not test:
        raise ValueError(reason)


def labels():
    hud = (SOURCE/'LifelineHUD.cpp').read_text(encoding='utf-8')
    campaign = (SOURCE/'Campaign.h').read_text(encoding='utf-8')
    def names(block):
        return re.findall(r'TEXT\("([^"]+)"\)', block.split('};', 1)[0])
    results = {}
    for key, size in [('FrontNames',12),('Words',10),('Tactics',10),('Ledger',12),('Roster',20)]:
        items = names(hud.split(key+'[]={', 1)[1])
        need(len(items)==size and len(set(items))==size, key)
        results[key] = items
    results['Names'] = names(campaign.split('inline const TCHAR* Name(int32 Type){',1)[1])
    need(len(results['Names']) >= 33, 'Missing host names')
    return results


def briefing():
    with tempfile.TemporaryDirectory(prefix='flux-lifeline-guide-') as work:
        folder = Path(work)
        src, out = folder/'Briefing.cpp', folder/('Briefing.exe' if os.name=='nt' else 'Briefing')
        src.write_text(PROBE, encoding='ascii')
        compile_probe(folder, src, out)
        lines = subprocess.run([str(out)], cwd=folder, check=True, timeout=30,
                               capture_output=True, text=True).stdout.splitlines()
    names = labels()
    cap,*thresholds = map(int,lines.pop(0).split())
    need(thresholds==[6,16,35,62,100] and cap>=thresholds[-1], 'Review squad rank progression')
    hud = (SOURCE/'LifelineHUD.cpp').read_text(encoding='utf-8')
    prizes = re.findall(r'TEXT\("([^"]+)"\)',hud.split('Prizes[]={',1)[1].split('};',1)[0])
    need(len(prizes)==len(thresholds), 'Missing squad rank label')
    bank = dict(cap=cap,thresholds=thresholds,prizes=prizes)
    guests = dict(zip(map(int,lines[0].split()),names['Roster']))
    need(len(guests)==20 and len(lines)==241, 'Unexpected campaign dimensions')
    rows = []
    for wave, line in enumerate(lines[1:], 1):
        values = list(map(int,line.split()))
        r = dict(zip(FIELDS,values))
        enemies = values[len(FIELDS):]
        regular, visitors = enemies[:6],enemies[6:10]
        name = 'wave '+str(wave)
        expected = [4+depth_risk(wave)+depth_pressure(wave)//2+d+3*(b&1)+(b>>1)
                    for d in range(depth_stops(wave)+1) for b in range(4)]
        need(enemies[10:]==expected and expected[-1]==r['maximum'], 'Cargo '+name)
        need(r['wave']==wave and r['stage']==(wave-1)%120+1 and r['front']==(wave-1)%120//10 and
             r['upgrades']==min(12,(wave-1)//10) and r['stops']==depth_stops(wave) and
             r['linked']==r['time']+18 and r['seconds']==23 and r['pressure']==depth_pressure(wave) and
             r['guards']==int(wave>=5)+int(wave>=10) and (r['boss']>=0)==(wave%10==0) and
             r['paired']==int(wave>=11) and r['kit']==(1075 if wave<=60 else 1575) and
             (r['trail'],r['reach'],r['bleed'])==(450,1200,6) and
             len(set(regular))==6 and len(set(visitors))==4, name)
        r['regular'] = [names['Names'][n] for n in regular]
        r['visitors'] = [guests[n] for n in visitors]
        r['boss'] = names['Names'][r['boss']].title() if r['boss']>=0 else ''
        r['tip'] = names['Tactics'][r['rule']]
        r['condition'] = names['Words'][r['rule']]
        r['chapter'] = names['FrontNames'][r['front']]
        r['reward'] = names['Ledger'][r['front']]
        rows.append(r)
    for group in (rows[:120],rows[120:]):
        need(sum(row['coast'] for row in group)==30 and
             len({row['boss'] for row in group if row['boss']})==12 and
             len({(row['front'],row['rule']) for row in group})==120, 'Chapter coverage')
    return rows,bank



PRACTICE = Path(__file__).with_name('LifelineVoyage.json')
JOB_NAMES = {'Beacon': 'Signal', 'Courier': 'Cell', 'Hunt': 'Courier', 'Listen': 'Antenna'}
RECEIPT_FIELDS = ('district level result elapsed jobOne jobTwo wardenAt liftAt aboardAt '
                  'hold contested rescued depots revives saved load freight').split()


def practice_row(record, rules, seed):
    """Reduce an official measured row to the details needed to plan the next run."""
    import LifelineVoyage as voyage
    n = rules['wave']
    label = 'Invalid practice row for stage ' + str(n)
    r = record
    predicted = voyage.route(seed, n)
    city = r['districtId']
    need((r['stage'], r['circuit'], r['page'], r['chapter'], r['seed'], r['stageSeed']) ==
         (n, 1 + (n - 1) // 120, rules['stage'], rules['front'] + 1, seed, predicted['stageSeed']), label)
    need(0 <= city < 450 and (city == predicted['area'] if predicted['area'] >= 0 else city < 350) and
         r['district'] == voyage.districts()[city] and r['coast'] == predicted['coast'] and
         (r['coast'] != 'inland') == bool(rules['coast']) and r['boss'] == predicted['boss'] and
         r['jobs'] == [voyage.JOBS[int(k)] for k in predicted['jobs'].split(',')], label)
    bank, rank, level, _ = voyage.depth.depth_profile(n, False)
    result = r['result']
    lifted = int(result == 'lift')
    need(result in voyage.RESULTS and r['writes'] == 0 and (r['level'], r['gunRank']) == (level, rank) and
         r['budget'] == rules['linked' if 'Courier' in r['jobs'] else 'time'] and r['stops'] == rules['stops'] and
         (r['nextStage'], r['losses'], r['bank']) == (n + lifted, 1 - lifted, bank + r['freight']), label)
    need(all(type(r[k]) is int and r[k] >= 0 for k in
             ('rescued', 'depots', 'revives', 'saved', 'freight', 'load', 'level')), label)
    need(r['rescued'] <= rules['stops'] and r['depots'] == r['rescued'] // 2 and r['saved'] <= 3 and
         r['load'] <= 7 + r['depots'] and 0 <= r['contested'] <= r['secondsAboard'] + .05 and
         0 <= r['hold'] <= r['requiredHold'] == rules['ticks'] / 2 and 0 < r['elapsed'] < 1175, label)
    stamps = [r[k] for k in ('jobOne', 'jobTwo', 'wardenAt', 'liftAt', 'aboardAt')]
    seen = [t for t in stamps if t is not None]
    need(stamps == sorted(seen) + [None] * (5 - len(seen)) and all(0 <= t <= r['elapsed'] for t in seen) and
         (r['aboardAt'] is not None or r['contested'] == r['hold'] == 0) and
         r['warden'] == ('unseen' if r['wardenAt'] is None else 'engaged' if r['liftAt'] is None else 'defeated'),
         label)
    if lifted:
        need(len(seen) == 5 and r['rescued'] == r['stops'] and r['hold'] == r['requiredHold'] and
             r['load'] - r['depots'] in (4, 7) and
             r['freight'] == r['load'] + rules['risk'] + int(r['saved'] == 3) and r['remaining'] > 0, label)
    else:
        need(r['freight'] == r['mastery'] == r['alloy'] == 0 and (result != 'timeout' or r['remaining'] == 0), label)
    need(re.fullmatch('[a-f0-9]{64}', r['logSha256']), label)
    return dict({k: r[k] for k in RECEIPT_FIELDS}, jobs=[JOB_NAMES[k] for k in r['jobs']])


def practice_log(rows, required=False, checksum=None):
    """Read only the complete published primary cohort. Ignore private profile folders."""
    if not PRACTICE.exists():
        need(not (required or checksum), 'Missing Rounds/LifelineVoyage.json. Verify and export the practice run first.')
        return None
    import LifelineVoyage as voyage
    raw = PRACTICE.read_bytes()
    digest = voyage.digest(raw)
    if checksum:
        need(digest == checksum.lower(), 'Practice export checksum mismatch')
    official = voyage.read_json(PRACTICE)
    need(raw == voyage.document(official), 'Practice data changed while reading')
    pilot, build = official['pilot'], official['build']
    seed = pilot['seed']
    need(official['format'] == 1 and official['title'] == 'Lifeline practice log' and
         type(seed) is int and pilot == dict(seed=seed, fps=30, learner=True, rescuePilot=True, lean=False) and
         all(re.fullmatch('[a-f0-9]{64}', build[k]) for k in ('projectSha256', 'moduleSha256')),
         'Unsupported practice method or build identity')
    records = official['stages']
    stages = tuple(r['stage'] for r in records)
    need(stages in (voyage.levels(), voyage.levels(True)) and len({r['logSha256'] for r in records}) == len(records)
         and len({(r['circuit'], r['districtId']) for r in records}) == len(records), 'Unexpected practice coverage')
    public = {r['stage']: practice_row(r, rows[r['stage'] - 1], seed) for r in records}
    need(official['summary'] == voyage.totals(records) and len(official['circuits']) == 2 and
         official['lostStages'] == [r['stage'] for r in records if r['result'] != 'lift'], 'Inconsistent practice total')
    for i, circuit in enumerate(official['circuits'], 1):
        group = [r for r in records if r['circuit'] == i]
        need(circuit['circuit'] == i and circuit['summary'] == voyage.totals(group)
             and circuit['coverage'] == ('full' if len(group) == 120 else 'sample'), 'Invalid practice circuit')
    return dict(sha256=digest, seed=seed, logs=public)

PRACTICE_STYLE = """
#practice{margin-top:16px;overflow-wrap:anywhere;scroll-margin:12px;background:linear-gradient(112deg,#102934,#0d202b 70%);border-radius:14px}
#practice [hidden],#applied[hidden]{display:none!important}
#practice button{min-height:44px;touch-action:manipulation}
#runToggle{display:flex;gap:10px 22px;align-items:center;flex-wrap:wrap;text-align:left;width:100%;border-radius:14px;border-color:#345662;background:transparent;padding:12px 19px}
#runToggle[aria-expanded=true]{border-radius:14px 14px 0 0;border-bottom-color:transparent}
#runToggle:enabled:hover{background:#143543;border-color:var(--mint)}
#runToggle:disabled{color:var(--muted);cursor:default}
#runToggle .tag{display:flex;gap:11px;align-items:center;font-size:18px;font-weight:600;letter-spacing:-.012em}
#runToggle .tag svg{width:24px;height:24px;flex:none;color:var(--mint)}
#runToggle .passive{color:#bcd1d7;flex:1;font-size:15px}
#runAction{display:flex;align-items:center;gap:7px;color:var(--mint);font-weight:600}
#runAction b{font-weight:500;font-size:22px;line-height:1}
#practice kbd{font:600 12px var(--mono);padding:4px 6px;color:#d2e8ec;border:1px solid #416373;background:#192f3b}
#runDetail{padding:0 20px 15px;border:1px solid #345662;border-top:0;border-radius:0 0 14px 14px}
#runDetail .line{align-items:flex-start}
#runDetail h3{font-size:clamp(22px,2.6vw,30px);line-height:1.25;font-weight:620;letter-spacing:-.027em;margin:3px 0 4px}
#runDetail .identity{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:8px 20px;border-top:1px solid var(--line);padding-top:16px;align-items:center}
#settlement{text-align:right}
#settlement b{font:600 clamp(18px,2vw,23px)/1.25 var(--mono);color:var(--mint)}
#runDetail.missed #settlement b{color:var(--gold)}
#runDetail .sub{color:#bdd3db}
#observed{display:flex;gap:4px;border-radius:3px;overflow:hidden;margin:19px 0 10px}
#observed i{height:7px;min-width:3px}
#stamps{list-style:none;display:flex;justify-content:space-between;gap:9px 24px;margin:0;padding:0;flex-wrap:wrap}
#stamps li{display:grid;grid-template-columns:10px auto;gap:2px 8px;align-items:center;color:#c0d5dd;font-size:14px}
#stamps i{width:9px;height:9px;border-radius:50%}
#stamps b{grid-column:2;color:var(--light);font:600 18px/1.35 var(--mono)}
#runDetail .notes{display:grid;grid-template-columns:1fr 1fr;gap:18px 28px;border-top:1px solid var(--line);padding-top:14px;margin-top:15px}
#runDetail p{line-height:1.5}
#runDetail .notes h4{margin:0 0 5px;font-size:16px;font-weight:620;color:var(--mint)}
#runDetail .notes p{color:#c8dbe2;font-size:15px}
#runDetail .notes section+section h4{color:var(--gold)}
#runDetail .actions{display:flex;flex-wrap:wrap;align-items:center;gap:12px 14px;margin-top:16px}
#practice .actions button{color:var(--blue);font-size:15px}
#practice .actions button kbd{margin-left:7px}
#runCompare{display:grid;grid-template-columns:1fr 1fr;gap:20px;background:#091a24;border-radius:9px;padding:14px 16px;margin-top:13px}
#runCompare h4{margin:0 0 6px;color:var(--blue);font-weight:600;font-size:16px}
#runCompare h4+div{font-size:16px}
#runCompare p{font-size:14px;color:#bdd3db}
#runCompare .track{height:4px;margin:10px 0;background:#203845;border-radius:3px}
#runCompare .track i{display:block;height:100%;background:var(--mint);border-radius:3px}
#runCompare .track i.lost{background:var(--gold)}
#runSource{margin:14px 0 5px;color:#b4c9d0}
#runKeys{font-size:13px;color:var(--muted)}
#applied{display:block;margin:4px 0 13px;color:var(--mint);font-size:14px}
.padGuide #prev:before,.padGuide #next:after,.padGuide header label:after{vertical-align:middle;color:var(--mint);font:600 13px var(--mono)}
.padGuide #prev:before{content:"LB";padding-right:6px}
.padGuide #next:after{content:"RB";padding-left:6px}
.padGuide header label:after{content:"View"}
.padGuide #practice kbd:first-of-type{display:none}
.padGuide #practice kbd:last-of-type{display:inline-block}
@media(max-width:850px){
 #runToggle{gap:9px 14px}#runToggle .passive{flex-basis:100%;order:3}#runAction{margin-left:auto}
 #runDetail .notes{grid-template-columns:1fr;gap:13px}
 #stamps{justify-content:start;gap:10px 25px}
}
@media(max-width:590px){
 #runToggle{padding:13px 14px}#runToggle .tag{font-size:17px;gap:7px}#runAction kbd{display:none}
 #runToggle .passive{font-size:14px}
 #runDetail{padding:0 14px 14px}
 #runDetail .identity,#runCompare{grid-template-columns:1fr}
 #settlement{text-align:left}
 #runCompare{gap:14px;padding:12px}
 #runDetail .actions{gap:9px}
 #runDetail .actions button{width:100%;padding:10px}
 #runDetail .actions kbd{display:none}
 .padGuide #runGlyph{display:none}
 .padGuide #runToggle{gap:7px}
 .padGuide #practice .actions button kbd{margin:3px 5px}
 #stamps{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
 #stamps b{font-size:16px}
 #runKeys{margin-top:6px}
}
"""

PRACTICE_PANEL = """
 <section id="practice" aria-label="Practice log">
  <button type="button" id="runToggle" aria-controls="runDetail" aria-expanded="false">
   <span class="tag"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/></svg>Practice log</span>
   <span id="runPrompt" class="passive"></span>
   <span id="runAction"><span id="runVerb">Show</span><b aria-hidden="true" id="runGlyph">+</b><kbd>P</kbd><kbd>Xbox Y</kbd></span>
  </button>
  <div id="runDetail" hidden>
   <div class="identity">
    <div><div id="runLabel" class="eyebrow"></div><h3 id="runName"></h3><p id="runJobs" class="sub"></p></div>
    <div id="settlement" role="status"><b id="runOutcome"></b><p id="runFreight" class="sub"></p></div>
   </div>
   <div id="observed" aria-hidden="true"></div>
   <ol id="stamps" aria-label="Recorded milestones in minutes and seconds"></ol>
   <div class="notes">
    <section><h4 id="rescueLabel"></h4><p id="rescueHint"></p></section>
    <section><h4 id="ringLabel"></h4><p id="ringHint"></p></section>
   </div>
   <div class="actions">
    <button id="compare" aria-expanded="false" aria-controls="runCompare"><span id="compareVerb"></span><kbd>C</kbd><kbd>Xbox X</kbd></button>
    <button id="loadPlan" aria-controls="depots cell"><span>Use completed depots and Cell setting</span><kbd>R</kbd><kbd>Xbox A</kbd></button>
   </div>
   <div id="runCompare" hidden></div>
   <p id="runSource" class="small"></p>
   <p id="runKeys">Change stage with [ and ] or LB and RB. Switch circuits with V or View. Scroll with the D-pad. Go back with Esc or B.</p>
  </div>
 </section>
"""

PRACTICE_SCRIPT = """
const practice=__PRACTICE_DATA__;
const recorded=()=>practice.logs[active().wave];
const running=()=>!el('runDetail').hidden;
const circuitName=pilot=>pilot>120?'Veteran circuit':'First circuit';
const runTime=t=>time(Math.round(t));
const secs=t=>t===0?'0':t<.1?'<0.1':Number(t.toFixed(1)).toString();
const verdict={lift:'Evacuated',wipe:'Squad wiped out',timeout:'Time ran out',fall:'Fell'};
const node=(tag,txt)=>{const n=document.createElement(tag);if(txt!==undefined)n.textContent=txt;return n};
const cargoResult=r=>r.result==='lift'?r.freight+' freight banked':(r.load?r.load+' cargo lost · ':'')+'0 freight banked';
function clearPractice(){
 const r=recorded();
 el('runDetail').hidden=true;
 el('runToggle').setAttribute('aria-expanded','false');
 el('runToggle').disabled=!r;el('runAction').hidden=!r;
 put('runVerb','Show');put('runGlyph','+');
 put('runPrompt',r?'Reveal one simulated route and its outcome.':'No recorded run for this stage on this circuit.');
 for(const id of ['runLabel','runName','runJobs','runOutcome','runFreight','stamps','observed',
                  'rescueLabel','rescueHint','ringLabel','ringHint','runSource','runCompare','compareVerb']){
  el(id).replaceChildren();
 }
 el('runCompare').hidden=true;el('compare').setAttribute('aria-expanded','false');
}
function chronology(r){
 const items=[r.jobTwo!=null?[r.jobTwo,'Jobs done','#6defc5']:[r.jobOne,'First job','#6defc5'],
   [r.wardenAt,'Warden seen','#87cefa'],[r.liftAt,'Lift called','#ffc471'],
   [r.aboardAt,'Entered ring','#c1abff'],[r.elapsed,'Run ended','#f1fafb']];
 let last=0;
 for(const [stamp,label,color] of items){
  if(stamp==null)continue;
  if(stamp>last){
   const segment=node('i');segment.style.background=color;segment.style.flex=String(stamp-last);
   el('observed').append(segment);
  }
  const mark=node('li'), dot=node('i');dot.style.background=color;
  mark.append(dot,node('span',label),node('b',runTime(stamp)));
  mark.title=stamp.toFixed(2)+' s';el('stamps').append(mark);last=stamp;
 }
}
function decisions(r,p){
 const won=r.result==='lift', waiting=r.aboardAt==null;
 const pickups=r.rescued===p.stops?count(p.stops,'pickup'):r.rescued+' of '+count(p.stops,'pickup');
 put('rescueLabel',pickups+' · '+count(r.depots,'depot'));
 let escort;
 if(r.jobTwo==null)escort='Finish both jobs before the escort starts. Follow the new marker after each one.';
 else if(r.rescued<p.stops)escort='Stay with the skiff. Return within 10.8 m if the tether stretches. Clear the attacker if it turns red.';
 else if(r.depots)escort=(r.depots===1?'The depot added ':'The depots added ')+(p.seconds*r.depots)+' seconds. Take a depot for a refill or a direct rescue to avoid extra guards.';
 else escort='The pilot took the direct route. A guarded depot adds '+p.seconds+' seconds and refills magazines when you finish the pickup.';
 put('rescueHint',escort);
 const pause=r.contested>0?'Attackers paused boarding for '+secs(r.contested)+' s. ':'';
 const crew=won?(r.saved+' of 3 squadmates aboard'):('Lift held '+secs(r.hold)+' of '+p.ticks/2+' s');
 put('ringLabel',(waiting?'Ring never reached':crew)+' · '+count(r.revives,'revive'));
 let tactic='';
 if(r.result==='fall')tactic='Follow the marked return lane. Keep a safe path between the skiff and solid ground.';
 else if(r.result==='timeout')tactic='Leave time to get the skiff back and hold the clear ring for '+p.ticks/2+' s. Skip the prism when the clock runs low.';
 else if(r.wardenAt==null)tactic='Keep teammates close. Stand within 2 m of a downed operator to revive them.';
 else if(r.liftAt==null)tactic=p.guards?'Mark a guard to interrupt its shield link, then focus the Warden.':'Mark the Warden and attack together.';
 else if(waiting)tactic='Call Rally before heading back. Keep a rescuer near fallen teammates and guide the skiff into the lift.';
 else if(won&&r.saved<3)tactic='Rally before the last charge. All three teammates upright within 8.5 m earn one extra freight.';
 else if(r.contested>0)tactic='Ping the first runner as it approaches. Save two radio charges for Sky Lances if the ring fills.';
 else if(!won)tactic='Help a downed teammate within 2 m. Keep another operator free to recover you.';
 else tactic='The ring stayed clear. Bring the skiff inside 4.4 m and stay there until the charge finishes.';
 put('ringHint',pause+tactic);
}
function compareRuns(open){
 const area=el('runCompare'), p=active(), other=p.stage+(p.wave>120?0:120);
 el('compare').hidden=!practice.logs[other];
 area.hidden=!open||el('compare').hidden;
 el('compare').setAttribute('aria-expanded',String(!area.hidden));area.replaceChildren();
 put('compareVerb',area.hidden?'Compare circuits':'Hide comparison');
 if(area.hidden)return;
 const pair=[p.stage,p.stage+120], max=Math.max(...pair.map(i=>practice.logs[i].elapsed));
 for(const i of pair){
  const r=practice.logs[i], section=node('section'),bar=node('div'),length=node('i');
  const details=r.aboardAt==null?'Ring never reached':secs(r.contested)+' s contested';
  section.append(node('h4',circuitName(i)+' · '+r.district),node('div',verdict[r.result]+' in '+runTime(r.elapsed)));
  bar.className='track';bar.setAttribute('aria-hidden','true');length.style.width=(100*r.elapsed/max)+'%';
  if(r.result!=='lift')length.className='lost';
  bar.append(length);section.append(bar);
  section.append(node('p','Level '+r.level+' · '+r.rescued+'/'+rows[i-1].stops+' pickups · '+details),node('p',cargoResult(r)));
  area.append(section);
 }
}
function renderPractice(){
 clearPractice();
 const r=recorded(), p=active();
 if(!r)return;
 const won=r.result==='lift';
 el('runToggle').setAttribute('aria-expanded','true');
 put('runVerb','Hide');put('runGlyph','−');put('runPrompt','One simulated run on the selected stage.');
 el('runDetail').hidden=false;el('runDetail').classList.toggle('missed',!won);
 put('runLabel',circuitName(p.wave)+' · Stage '+num(p.stage));put('runName',r.district);
 put('runJobs',r.jobs.join(' → ')+' · Pilot level '+r.level+' · Starter gear');
 put('runOutcome',verdict[r.result]+' · '+runTime(r.elapsed));put('runFreight',cargoResult(r));
 chronology(r);decisions(r,p);compareRuns(false);
 put('runSource','One simulated pilot per run, with three AI squadmates and estimated prior progress. Seed '+practice.seed+'. Your seed, route, progression and timing may differ.');
}
function focusRun(){
 el('runToggle').focus({preventScroll:true});
 el('practice').scrollIntoView({block:running()?'start':'nearest'});
}
function togglePractice(){
 if(!recorded())return;
 if(running())clearPractice();else renderPractice();
 focusRun();
}
function toggleCompare(){
 if(!running()||el('compare').hidden)return;
 compareRuns(el('runCompare').hidden);
 if(!el('runCompare').hidden)el('runCompare').scrollIntoView({block:'nearest'});
}
function useChoices(){
 if(!running())return;
 const r=recorded();
 el('cell').checked=r.jobs.includes('Cell');el('depots').value=String(r.depots);cargo();
 put('applied','Using the recorded Cell setting and completed depots. Prism and full crew choices are unchanged.');
 el('applied').hidden=false;el('depots').focus({preventScroll:true});
 el('cargoHead').closest('section').scrollIntoView({block:'start'});
}
el('runToggle').onclick=togglePractice;el('compare').onclick=toggleCompare;el('loadPlan').onclick=useChoices;
function guideKey(key){
 if(key==='p')togglePractice();
 else if(key==='['||key===']'||key==='v'){
  el(key==='['?'prev':key===']'?'next':'veteran').click();
  el('stage').blur();document.querySelector('header').scrollIntoView({block:'start'});
 }else if(key==='escape'&&running()){
  if(!el('runCompare').hidden){compareRuns(false);el('compare').focus()}
  else{clearPractice();focusRun()}
 }else if(key==='c'&&running())toggleCompare();
 else if(key==='r'&&running())useChoices();
 else return false;
 return true;
}
document.addEventListener('keydown',e=>{
 if(e.defaultPrevented||e.repeat||e.ctrlKey||e.altKey||e.metaKey||e.isComposing||
    (e.key!=='Escape'&&e.target.closest('input[type=text],textarea,[contenteditable=true]')))return;
 if(guideKey(e.key.toLowerCase()))e.preventDefault();
});
function bindPracticePad(){
 if(!navigator.getGamepads)return;
 const keys={0:'r',1:'escape',2:'c',3:'p',4:'[',5:']',8:'v',14:'[',15:']'};
 let owner=null, neutral=false, pending=false;
 function reset(){owner=null;neutral=false;document.documentElement.classList.remove('padGuide')}
 function next(){if(!pending){pending=true;requestAnimationFrame(loop)}}
 function loop(){
  pending=false;
  if(document.hidden||!document.hasFocus()){reset();return}
  let pad;
  try{pad=Array.from(navigator.getGamepads()).find(p=>p&&p.connected&&p.mapping==='standard')}catch(_){reset();return}
  if(!pad){reset();return}
  next();
  const id=pad.index+'|'+pad.id, b=pad.buttons;
  if(id!==owner){owner=id;neutral=false;document.documentElement.classList.add('padGuide')}
  if(!b||b.length<16||Array.from(b).some(x=>!x||typeof x.pressed!=='boolean'||!Number.isFinite(x.value))){
   neutral=false;return;
  }
  const held=Array.from(b,(x,i)=>x.pressed||x.value>.6?i:-1).filter(i=>i>=0);
  if(!held.length){neutral=true;return}
  if(!neutral||held.length!==1){neutral=false;return}
  neutral=false;
  if(held[0]===12||held[0]===13)window.scrollBy(0,Math.round(innerHeight*.55)*(held[0]===13?1:-1));
  else if(keys[held[0]]&&(!el('banked').matches(':focus')||held[0]===1))guideKey(keys[held[0]]);
 }
 window.addEventListener('gamepadconnected',next);
 window.addEventListener('gamepaddisconnected',reset);
 window.addEventListener('blur',reset);window.addEventListener('focus',next);
 document.addEventListener('visibilitychange',()=>{reset();if(!document.hidden)next()});next();
}
bindPracticePad();
"""


def payload(value):
    return json.dumps(value, ensure_ascii=True, separators=(',', ':')).replace('<', r'\u003c')


def render(rows, bank, practice=None):
    # Leave the pre-voyage document unchanged on checkouts without the export.
    html = PAGE
    if practice:
        changes = [
            ('</style>', PRACTICE_STYLE + '</style>'),
            (' <section class="route"', PRACTICE_PANEL + ' <section class="route"'),
            ('   <div class="bar"><label for="depots">',
             '   <p id="applied" role="status" hidden></p>\n   <div class="bar"><label for="depots">'),
            ('function cargo(){', "function cargo(){el('applied').hidden=true;put('applied','');"),
            ('function stage(){', 'function stage(){clearPractice();'),
            ('stage();\n</script>', PRACTICE_SCRIPT + 'stage();\n</script>'),
            ('__PRACTICE_DATA__', payload(practice))
        ]
        for token, replacement in changes:
            need(html.count(token) == 1, 'Review practice integration ' + token)
            html = html.replace(token, replacement)
    return html.replace('__LIVE_DECK__', payload(rows)).replace('__LIVE_BANK__', payload(bank)).encode('utf-8')

PAGE = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<title>Lifeline | Stage briefing · Fluxfall</title>
<style>
:root{color-scheme:dark;--ink:#09161e;--navy:#0d202b;--light:#effaf9;--muted:#a8bdc8;--mint:#6defc5;--blue:#87cefa;--gold:#ffc471;--line:#28424f;--mono:ui-monospace,'Cascadia Mono',Consolas,monospace}
*{box-sizing:border-box}
body{margin:0;padding:0 24px;background:radial-gradient(ellipse at 15% -20%,#15404b,transparent 50%),var(--ink);font:16px/1.5 'Segoe UI',system-ui,sans-serif;color:var(--light);min-height:100vh}
body>header,main,footer{max-width:1170px;margin:auto}
body>header,footer,.line,.flow,.title,.bar,.status,.step,.nav{display:flex;align-items:center;gap:12px}
body>header,footer,.line,.title,.bar,.status{justify-content:space-between;flex-wrap:wrap}
body>header{padding:22px 0 18px;border-bottom:1px solid var(--line)}
.brand,.eyebrow,.cap,.status{font:600 13px/1.5 var(--mono);letter-spacing:.1em;text-transform:uppercase}
.brand{display:flex;align-items:center;color:var(--mint);gap:12px}
.brand svg{width:33px;height:33px}
.eyebrow{color:var(--mint)}
.cap,.sub,footer{color:var(--muted)}
h1,h2,h3,p,dl,dt,dd{margin:0}
h1{font-size:clamp(31px,4.4vw,52px);line-height:1.1;letter-spacing:-.042em;font-weight:620}
h2{font-size:22px;line-height:1.24;letter-spacing:-.015em;font-weight:620}
h3{font-size:17px}
.title{margin:25px 0 21px}
.title p{margin-bottom:6px}
button,select,input{font:inherit;accent-color:var(--mint)}
button,select{border:1px solid #46606b;background:#142d39;color:var(--light);border-radius:7px;min-height:42px;cursor:pointer;padding:8px 13px}
button:hover,select:hover{border-color:var(--mint);background:#1c424a}
button:focus-visible,select:focus-visible,input:focus-visible,summary:focus-visible{outline:3px solid var(--gold);outline-offset:4px}
.nav button{min-width:43px;font-size:19px;line-height:1}
.nav{gap:7px}
.nav select{font:600 16px var(--mono);min-width:143px}
label{cursor:pointer;display:flex;align-items:center;gap:9px;min-height:38px}
input[type=checkbox]{width:18px;height:18px;margin:0;flex-shrink:0}
header label{color:#dceced}
.banner,.card,.route{border:1px solid var(--line);background:var(--navy);border-radius:14px;padding:22px;min-width:0}
.banner{background:linear-gradient(115deg,#11323b 0%,#0d242e 55%,#142d3b);display:grid;grid-template-columns:1.3fr 1fr;gap:20px;align-items:center}
.banner h2{font-size:clamp(24px,3vw,32px);margin:4px 0}
.banner p{max-width:57ch}
.status{color:var(--blue);justify-content:start;gap:15px;font-size:12px}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}
.stats div{padding-left:16px;border-left:1px solid #345363}
.stats dt{color:var(--muted);font-size:14px}
.stats dd{font:600 clamp(19px,2.3vw,29px)/1.5 var(--mono)}
.grid{display:grid;grid-template-columns:1.1fr 1fr;gap:16px;margin:16px 0}
.card>h2,.card>.line{margin-bottom:12px}
.card p,.route p{color:#c3d7de}
.card p+p,.route p+p{margin-top:11px}
.steps{display:flex;align-items:stretch;gap:5px;position:relative}
.step{position:relative;flex:1;gap:8px;align-items:flex-start;flex-direction:column;line-height:1.32;color:var(--muted);font-size:14px}
.step b{font-size:16px;color:var(--light)}
.dot{display:grid;place-items:center;height:34px;min-width:34px;border:1px solid #42867c;border-radius:50%;background:#103c3e;color:var(--mint);font:600 15px var(--mono)}
.steps:before{content:"";position:absolute;left:0;right:23%;top:16px;height:1px;background:#418777}
.route{margin-top:16px}
.route .line{margin-bottom:19px}
.route h2+span{color:var(--muted);font-size:14px}
.route .step:nth-child(2) .dot{background:#143750;color:var(--blue);border-color:#4580a2}
.route .step:nth-child(3) .dot{background:#453222;color:var(--gold);border-color:#b78546}
.mint,.credit,.estimate b{color:var(--mint)}
.gold{color:var(--gold)}
.estimate{font:600 20px var(--mono);display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.estimate b{font-size:32px}
.estimate span{font-size:14px;color:var(--muted)}
.range{display:grid;grid-template-columns:auto 1fr auto;gap:12px;margin:10px 0}
input[type=range]{width:100%;height:30px;margin:auto;cursor:pointer}
.range button{font-size:21px;line-height:1}
.options{display:flex;gap:5px 17px;flex-wrap:wrap}
.options label{font-size:15px}
.rule{padding:14px 0;border-top:1px solid var(--line);margin-top:14px}
.total{display:flex;justify-content:space-between;gap:16px;flex-wrap:wrap;font:600 16px/1.6 var(--mono);color:var(--gold)}
.small{font-size:14px;line-height:1.55}
.alert{border-left:3px solid var(--gold);padding-left:13px;margin:14px 0}
#bankPanel{margin-top:16px}
#banked{min-width:0;width:128px;background:#102b37;border:1px solid #56737d;color:var(--light);border-radius:6px;padding:7px 10px;font:16px var(--mono)}
#bankPanel label{margin:10px 0;flex-wrap:wrap}
#bankPanel output{display:block;font-size:15px;line-height:1.6;color:var(--mint)}
#banked[aria-invalid=true]{border-color:var(--gold)}
#toggle{display:block;width:100%;padding:10px;font-weight:600;color:var(--blue);margin-top:18px}
#paired{margin-top:15px}
#intel{padding-top:16px}
#intel div{display:grid;grid-template-columns:110px 1fr;gap:14px;margin-top:9px}
#intel dt{color:var(--muted)}
details{padding:13px 0;border-top:1px solid var(--line)}
details:last-of-type{padding-bottom:0}
summary{cursor:pointer;font-weight:600}
summary::marker{color:var(--mint)}
details p{font-size:15px;padding-top:10px}
kbd{background:#203e4b;color:#e9f8fb;border-radius:4px;padding:1px 5px;font:14px var(--mono);white-space:nowrap}
footer{margin-top:24px;padding:15px 0 25px;font-size:14px;border-top:1px solid var(--line)}
@media(max-width:850px){.grid,.banner{grid-template-columns:1fr}.stats div:first-child{border:none;padding-left:0}.title{margin:17px 0}.steps{gap:12px}}
@media(max-width:560px){body{padding:0 14px}.banner,.card,.route{padding:16px}.steps{flex-direction:column;gap:14px}.step{display:grid;grid-template-columns:34px 1fr;gap:2px 14px;align-items:center}.dot{grid-row:span 2}.steps:before{width:1px;left:17px;height:auto;bottom:15px}.stats{gap:7px}.stats div{padding-left:7px}.stats dt{font-size:13px}.stats dd{font-size:19px}.cap{font-size:12px}.nav{width:100%}.nav select{flex:1;min-width:0}.brand{font-size:12px}header label{font-size:14px}.status{gap:6px 12px}.route .line{gap:5px}.estimate b{font-size:28px}.range{gap:9px}#intel div{display:block}}
</style>
</head>
<body>
<header>
 <div class="brand"><svg viewBox="0 0 36 36" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2.2"><circle cx="18" cy="18" r="15"/><path d="M3 18h7l3-7 5 14 4-12 3 5h8M18 0v6M18 30v6"/></svg>Fluxfall / Lifeline</div>
 <label><input id="veteran" type="checkbox" autocomplete="off">Veteran circuit</label>
</header>
<main>
 <div class="title">
  <div aria-live="polite"><p class="eyebrow" id="page">Stage briefing</p><h1 id="chapter">Lifeline</h1></div>
  <div class="nav" role="group" aria-label="Browse all 120 missions">
   <button id="prev" aria-label="Previous stage">←</button>
   <select id="stage" autocomplete="off" aria-label="Stage"></select>
   <button id="next" aria-label="Next stage">→</button>
  </div>
 </div>
 <noscript>Enable JavaScript for this local briefing. It runs offline.</noscript>
 <section class="banner" aria-label="Stage details">
  <div><div class="status"><span id="terrain"></span><span id="tour"></span></div>
   <h2 id="condition"></h2><p id="advice"></p>
  </div>
  <dl class="stats">
   <div><dt>Start clock</dt><dd id="clock"></dd></div>
   <div><dt>Radio</dt><dd id="radio"></dd></div>
   <div><dt>Clear lift</dt><dd id="hold"></dd></div>
  </dl>
 </section>
 <section class="route" aria-labelledby="routeHead">
  <div class="line"><h2 id="routeHead">Route to the windlift</h2><span>Jobs and terrain are drawn in game.</span></div>
  <div class="steps">
   <div class="step"><span class="dot">1</span><b>Two jobs</b><span>Check the chart after each task. Follow the new marker.</span></div>
   <div class="step"><span class="dot">2</span><b id="stops"></b><span id="choice"></span></div>
   <div class="step"><span class="dot">3</span><b>Defeat the Warden</b><span id="links"></span></div>
   <div class="step"><span class="dot">4</span><b>Board together</b><span id="depart"></span></div>
  </div>
 </section>
 <div class="grid">
  <section class="card" aria-labelledby="cargoHead">
   <div class="line"><h2 id="cargoHead">Plan your cargo</h2><output class="estimate" aria-live="polite"><b id="freight"></b> freight <span id="maximum"></span></output></div>
   <div class="bar"><label for="depots">Guarded depots</label><strong class="gold" id="count"></strong></div>
   <div class="range">
    <button id="minus" aria-label="One fewer depot">−</button>
    <input id="depots" aria-label="Number of depot stops" type="range" min="0" max="1" value="0" autocomplete="off">
    <button id="plus" aria-label="One more depot">+</button>
   </div>
   <div class="options">
    <label><input type="checkbox" id="prism" autocomplete="off"><span id="prismLabel"></span></label>
    <label><input type="checkbox" id="crew" autocomplete="off"><span id="crewLabel"></span></label>
    <label><input type="checkbox" id="cell" autocomplete="off">Cell job</label>
   </div>
   <div class="rule">
    <div class="total"><span id="bonus"></span><span id="budget"></span></div>
    <p id="math" class="small"></p>
   </div>
   <p id="trade" class="small"></p>
   <p class="small"><strong class="gold">At risk until boarding.</strong> A timeout or defeat costs this haul. Your bank and earned weapon XP stay with you.</p>
   <details id="bankPanel"><summary>Will this haul unlock a squad perk?</summary>
    <label>Banked freight <input id="banked" type="text" autocomplete="off" inputmode="numeric" value="0" maxlength="12" aria-describedby="forecast"></label>
    <output id="forecast" aria-live="polite"></output>
    <p class="small" id="fewest"></p>
   </details>
  </section>
  <section class="card" aria-labelledby="orders">
   <div class="line"><h2 id="orders">Squad orders</h2><span id="upgrades" class="cap"></span></div>
   <p id="tactic"></p>
   <div class="alert"><p class="small" id="warning"></p></div>
   <p class="small">Tap <kbd>LT + View</kbd> or the <kbd>Y</kbd> key to mark. Hold on the ground for radio. Tap <kbd>RB</kbd> once for medic, twice for breacher, three times for scout. Steer with the right stick. Release View to issue, or press B to cancel.</p>
   <details id="paired" hidden><summary>How do I use paired support?</summary>
    <p id="kitPair"></p><p id="lancePair"></p>
   </details>
   <button id="toggle" aria-expanded="false" aria-controls="intel">Reveal patrol, Warden family and chapter reward</button>
   <dl id="intel" hidden></dl>
  </section>
 </div>
 <section class="card" aria-labelledby="manual">
  <div class="line"><h2 id="manual">Field notes</h2><span class="cap">Xbox / keyboard</span></div>
  <details><summary>How do I finish the two jobs?</summary>
   <p><strong>Signal.</strong> Hold the cyan ring. Nearby teammates speed up the uplink.</p>
   <p><strong>Cell.</strong> Walk up to the suspended battery and carry it to the marked socket.</p>
   <p><strong>Courier.</strong> Approach the three-pronged tracker and defeat the target it marks.</p>
   <p><strong>Antenna.</strong> Get within 22 m and aim at the dish with <kbd>LT</kbd> or the right mouse button for just over two seconds.</p>
  </details>
  <details><summary>How do I pick a route or find the prism?</summary>
   <p>Open the chart with <kbd>D-pad Right</kbd> or <kbd>M</kbd>. After job one, press <kbd>Y</kbd> or <kbd>T</kbd> on the chart to track the prism. Stay close for 2.3 seconds to take it. Reinforcements arrive faster. The window closes when the lift starts charging.</p>
   <p>During the escort, use <kbd>X</kbd> or <kbd>C</kbd> on the chart to switch from the green rescue to the amber depot. Close the chart with B or M. Each new stop starts on rescue. Enter with the tender to commit. A depot heals, refills magazines and attracts guards.</p>
  </details>
  <details><summary>What should I do if the tender stops?</summary>
   <p>Follow the blue tether back to the skiff if you get more than 22.5 m ahead. Get within 10.8 m to move on. If the tether turns red, kill or stun the enemy pinning it. The winch can free a skiff caught on terrain. You still need the crew at every stop.</p>
  </details>
  <details><summary>How do I send one operator to a post?</summary>
   <p>Wait until you land and finish riding. Holding the radio button in the air or during a ride sends a team ping and clears individual orders.</p>
   <p>Aim at a doorway. Hold <kbd>LT + View</kbd> for radio. If you were turning, center the right stick once the wheel opens. Tap <kbd>RB</kbd> twice to choose your breacher, tilt the right stick toward Hold, then press A. The other two operators keep their orders.</p>
   <p>On keyboard, hold <kbd>Y</kbd>. Use Up and Down to pick a teammate, then Left and Right to choose an order. Press Enter to issue it or Esc to cancel. Every call begins with Everyone selected.</p>
  </details>
  <details><summary>How do I get everyone out?</summary>
   <p>Stay within 2 m of a fallen operator to revive them. If two go down, tend one while the third helps the other. Issue Rally to everyone before departure. Keep all three active operators within 8.5 m of the lift to secure the crew bonus.</p>
   <p>Bring the skiff inside the 4.4 m ring and stand with it. Eliminate nearby attackers. A contested ring pauses boarding while the mission clock keeps running.</p>
  </details>
  <details><summary>How do replay and veteran stages work?</summary>
   <p>If you fail, the report shows your lost freight. The same stage starts again automatically. Check the chart for new jobs. Complete 120 stages to start another circuit. The same chapter order returns with a fresh terrain draw, all twelve squad upgrades and full patrol pressure from the outset. The veteran switch previews the second circuit.</p>
   <p>In game, open the mission chart and use <kbd>LB</kbd>, <kbd>RB</kbd> or <kbd>Tab</kbd> to browse the campaign. This planner only changes its own forecast. Changing stage clears optional cargo and hides spoilers again.</p>
  </details>
 </section>
</main>
<footer><span>Fluxfall · Lifeline field briefing</span><span>Offline · No save access · No network</span></footer>
<script>
'use strict';
const rows=__LIVE_DECK__;
const bank=__LIVE_BANK__;
const el=id=>document.getElementById(id);
const put=(id,text)=>{el(id).textContent=text};
const active=()=>rows[Number(el('stage').value)-1+(el('veteran').checked?120:0)];
const num=n=>String(n).padStart(2,'0');
const time=t=>Math.floor(t/60)+':'+num(t%60);
const count=(n,s)=>n+' '+s+(n===1?'':'s');
function reveal(on) {
 const p=active(), panel=el('intel');
 el('toggle').setAttribute('aria-expanded',String(on));
 put('toggle',on?'Hide mission details':'Reveal patrol, Warden family and chapter reward');
 panel.hidden=!on;
 panel.replaceChildren();
 if(!on)return;
 const text=[
  ['Regular pool',p.regular.join(' · ')],
  ['Visitors',p.visitors.join(' → ')],
  ['Warden family',p.boss?p.boss+'. Check the mission chart for the exact variant.':
    'Drawn on deployment. Each chapter finale has a fixed family.'],
  ['Field tip',p.tip],
  [p.wave>120?'Already earned':'After stage '+(10*p.front+10),p.reward]
 ];
 for(const [a,b] of text){
  const box=document.createElement('div'),dt=document.createElement('dt'),dd=document.createElement('dd');
  dt.textContent=a;dd.textContent=b;
  box.append(dt,dd);panel.append(box);
 }
}
function forecast(){
 const field=el('banked');
 put('forecast','');put('fewest','');
 if(!el('bankPanel').open)return;
 const entered=field.value.trim(), amount=Number(entered);
 const valid=/^[0-9]+$/.test(entered)&&amount<=bank.cap;
 field.setAttribute('aria-invalid',String(!valid));
 if(!valid){put('forecast','Enter a whole number from 0 to '+bank.cap+'.');return}
 const haul=Number(el('freight').textContent), choice=Number(el('depots').value);
 const after=Math.min(bank.cap,amount+haul);
 const tier=v=>bank.thresholds.filter(x=>x<=v).length;
 const from=tier(amount),to=tier(after),threshold=bank.thresholds[from];
 const gain=bank.prizes.slice(from,to);
 put('forecast',after+' freight after extraction. '+(gain.length?'Perks earned · '+gain.join(' · '):''));
 if(from===bank.thresholds.length){put('fewest','All squad perks are unlocked.');return}
 const need=threshold-amount-(haul-choice);
 const line='Next perk at '+threshold+' freight. ';
 if(need<=0){put('fewest',line+'Your prism and crew settings allow a direct route.');return}
 if(need<=active().stops){
  put('fewest',line+'Keep your prism and crew settings and take at least '+count(need,'guarded depot')+'.');return
 }
 const remaining=threshold-amount-active().maximum;
 put('fewest',line+(remaining>0?'Even a full haul leaves '+remaining+' freight to earn later.':'Add the prism or full crew bonus and check the route again.'));
}
function cargo(){
 const p=active(), d=Number(el('depots').value), cell=el('cell').checked;
 const prism=el('prism').checked?p.prism:0,crew=el('crew').checked?p.crew:0;
 const start=cell?p.linked:p.time;
 put('clock',time(start));put('count',d+' / '+p.stops);
 put('choice',count(p.stops-d,'rescue')+' · '+count(d,'depot')+'. Keep the skiff nearby.');
 put('bonus',d?'+'+(d*p.seconds)+' s from depots':'Direct route');
 put('budget',time(start+d*p.seconds)+' total');
 put('freight',p.jobs+p.warden+p.risk+d+prism+crew);
 put('maximum','of '+p.maximum);
 put('math',['Jobs +'+p.jobs,'Warden +'+p.warden,p.risk&&'Risk +'+p.risk,d&&'Depots +'+d,prism&&'Prism +'+prism,crew&&'Crew +'+crew].filter(Boolean).join(' '+String.fromCharCode(183)+' '));
 put('trade',(d?'Each depot adds '+p.seconds+' seconds when you enter with the skiff. Rescue the crew to collect the cargo. ':'Direct rescues keep the escort short. A depot adds one freight and extra guards. ')+(cell?'The cell job adds '+(p.linked-p.time)+' seconds at deployment.':'If a job asks for a cell, check Cell job to update the starting clock.'));
 forecast();
}
function stage(){
 const p=active();
 el('bankPanel').open=false;
 put('page','Mission '+num(p.stage)+' of 120   /   Chapter '+num(p.front+1));
 put('chapter',p.chapter);
 put('terrain',p.coast?'Coastal route':'District route');
 put('tour',(p.wave>120?'Veteran':'First circuit')+' · '+(p.boss?'Chapter finale':'Field mission'));
 put('condition',p.condition);
 put('advice',p.rule===7?'Break enemy healing lines before you push.':p.rule===9?'Open a firing lane through the escort. Keep one charge for the lift.':p.tip);
 put('radio',p.radio+' s');put('hold',p.ticks/2+' s');
 put('stops',count(p.stops,'pickup'));
 put('links',p.guards?'Up to '+count(p.guards,'shield link')+'. Mark a guard to cut its line.':'Mark the target and concentrate fire.');
 put('depart','Keep the skiff in the clear ring for '+p.ticks/2+' s.');
 put('upgrades',count(p.upgrades,'upgrade'));
 el('paired').open=false;el('paired').hidden=!p.paired;
 put('kitPair',p.paired?'Medic + Field Kit. Order the medic alone to Close Guard. Call a kit with the medic and a fallen teammate within '+p.kit/100+' m and in sight. One charge buys a kit and adds '+p.bleed+' seconds to revive that teammate. You still need to finish the rescue.':'');
 put('lancePair',p.paired?'Scout + Sky Lances. Give the scout a personal Ping on a hostile. Call lances on the same target for two charges. Clear sight lets the scout track up to '+p.trail/100+' m until the first impact. A free breacher within '+p.reach/100+' m can briefly disrupt a linked Warden on a direct hit.':'');
 put('tactic',p.guards===2?'Mark one guard. Have the scout cover the second while the breacher disrupts the Warden. Check for fresh links around half health.':p.guards?'Mark the guard to drop its shield link for six seconds. Shoot the Warden while the line is dark.':p.tier?'Watch both flanks. Give your breacher the narrow approach and post the scout where the street opens up.':'Keep the group close. Mark a threat, stay in the objective ring and use Rally if the squad drifts.');
 put('warning',p.guards?'At the lift, RUSH gives at least '+(p.warn/100).toFixed(2)+' s of warning. Ping the runner before it crosses the ring.':'If a teammate falls, hold within 2 m to help. Give the medic a clear path back to you.');
 el('depots').max=p.stops;el('depots').value='0';
 for(const id of ['prism','crew','cell'])el(id).checked=false;
 put('prismLabel','Prism +'+p.prism);put('crewLabel','Full crew +'+p.crew);
 reveal(false);cargo();
}
for(let i=0;i<12;i++){
 const group=document.createElement('optgroup');
 group.label='Chapter '+num(i+1);
 for(let k=1;k<=10;k++){
  const n=i*10+k;
  group.append(new Option('Stage '+num(n),n));
 }
 el('stage').add(group);
}
el('stage').value='1';el('veteran').checked=false;
for(const [id,k] of [['next',1],['prev',-1]])el(id).onclick=()=>{
 el('stage').value=String(1+(Number(el('stage').value)-1+k+120)%120);stage();
};
el('stage').onchange=stage;el('veteran').onchange=stage;
el('toggle').onclick=()=>reveal(el('intel').hidden);
el('bankPanel').ontoggle=forecast;el('banked').oninput=forecast;
for(const id of ['depots','cell','prism','crew'])el(id).oninput=cargo;
el('minus').onclick=()=>{el('depots').stepDown();cargo()};
el('plus').onclick=()=>{el('depots').stepUp();cargo()};
stage();
</script>
</body>
</html>
"""

BROWSER_CHECK = """() => {
 const check=(ok,label)=>{if(!ok)throw new Error(label+' at '+active().wave)};
 const by=id=>document.getElementById(id), text=id=>by(id).textContent;
 const click=id=>by(id).click(), change=id=>by(id).dispatchEvent(new Event('change'));
 const seconds=id=>text(id).split(':').reduce((n,t)=>60*n+parseInt(t,10),0);
 let count=0;
 check(by('stage').options.length===120,'Stage menu');
 check(!by('bankPanel').open&&!text('forecast')&&!text('fewest'),'Initial hidden perks');
 by('bankPanel').open=true;
 by('banked').value='0';by('banked').dispatchEvent(new Event('input'));
 check(text('fewest').includes('Add the prism'),'Detour suggestion');
 click('crew');check(text('fewest').includes('at least 1 guarded depot'),'Depot count');
 click('plus');check(text('forecast').includes(bank.prizes[0]),'Threshold reached');
 click('prism');check(text('fewest').includes('direct route'),'Direct route');
 by('banked').value='16';by('banked').dispatchEvent(new Event('input'));
 check(text('fewest').includes('10 freight to earn later'),'More than a mission');
 by('banked').value='100';by('banked').dispatchEvent(new Event('input'));
 check(text('fewest').includes('All squad perks'),'Top rank');
 check(by('intel').hidden && !by('intel').children.length,'Initial spoilers');
 click('prev');check(active().wave===120,'Reverse wrap');
 click('next');check(active().wave===1,'Forward wrap');
 for(let w=1;w<=240;w++){
  if(w===121)click('veteran');
  by('stage').value=String((w-1)%120+1);change('stage');
  const row=active(), base=row.jobs+row.warden+row.risk;
  check(row.wave===w && text('chapter')===row.chapter,'Mission');
  check(by('paired').hidden===(w<=10) && !by('paired').open,'Paired call reveal');
  check(w<=10?!text('kitPair')&&!text('lancePair'):
    text('kitPair').includes((w<=60?'10.75':'15.75')+' m')&&text('lancePair').includes('4.5 m'),'Live support reach');
  check(!by('bankPanel').open&&!text('forecast')&&!text('fewest'),'Reset hidden perks');
  check(by('intel').hidden&&!text('intel')&&by('toggle').getAttribute('aria-expanded')==='false','Hidden');
  check(Number(text('freight'))===base && seconds('clock')===row.time,'Reset');
  click('toggle');
  check(!by('intel').hidden&&text('intel').includes(row.reward)&&
   text('intel').includes('Warden family')&&text('intel').includes(row.boss||'Drawn on deployment')&&
   text('intel').includes('exact variant')===Boolean(row.boss)&&
   row.visitors.concat(row.regular).every(s=>text('intel').includes(s)),'Intel');
  for(let n=0;n<=row.stops;n++){
   if(n)click('plus');
   for(let bits=0;bits<8;bits++){
    for(const [id,mask] of [['prism',1],['crew',2],['cell',4]])
     if(by(id).checked!==Boolean(bits&mask))click(id);
    const t=bits&4?row.linked:row.time;
    check(Number(text('freight'))===base+n+3*(bits&1)+((bits>>1)&1),'Freight');
    check(seconds('clock')===t&&seconds('budget')===t+n*row.seconds,'Time');
    count++;
   }
  }
  click('plus');check(+by('depots').value===row.stops&&+text('freight')===row.maximum,'Maximum');
  click('minus');check(+by('depots').value===row.stops-1,'Minus');
  by('bankPanel').open=true;
  for(const v of [0,1,5,6,15,16,34,35,61,62,99,100,bank.cap-1,bank.cap]){
   by('banked').value=String(v);by('banked').dispatchEvent(new Event('input'));
   const next=Math.min(bank.cap,v+row.maximum-1);
   check(text('forecast').startsWith(next+' freight '),'Forecast');
   for(let r=0;r<bank.thresholds.length;r++){
    const unlocked=bank.thresholds[r]>v && bank.thresholds[r]<=next;
    check(text('forecast').includes(bank.prizes[r])===unlocked,'Perks');
   }
  }
 }
 click('toggle');check(by('intel').hidden && !text('intel'),'Hidden again');
 for(const s of ['','-1','1.5','1000000001','1e5','a']){
  by('banked').value=s;by('banked').dispatchEvent(new Event('input'));
  check(by('banked').getAttribute('aria-invalid')==='true'&&!text('fewest'),'Invalid bank');
 }
 by('banked').value='0';
 by('banked').dispatchEvent(new Event('input'));
 return count;
}"""


PRACTICE_PAD = """(() => {
 let pad=null;
 Object.defineProperty(navigator,'getGamepads',{value:()=>pad?[pad]:[]});
 window.mockPracticePad=async held=>{
  const ticks=n=>new Promise(done=>{
   const step=()=>--n===0?done():requestAnimationFrame(step);requestAnimationFrame(step);
  });
  if(held===null){pad=null;window.dispatchEvent(new Event('gamepaddisconnected'))}
  else{
   const start=!pad;
   const buttons=Array.from({length:17},(_,i)=>({pressed:held.includes(i),value:Number(held.includes(i))}));
   pad={id:'Offline input test',index:0,connected:true,mapping:'standard',buttons};
   if(start)window.dispatchEvent(new Event('gamepadconnected'));
  }
  await ticks(3);
 };
})();"""


PRACTICE_CHECK = """() => {
 const check=(ok,label)=>{if(!ok)throw Error(label+' on stage '+active().wave)};
 const text=id=>el(id).textContent, click=id=>el(id).click();
 const hidden=()=>el('runDetail').hidden&&el('runToggle').getAttribute('aria-expanded')==='false'&&
    ['runLabel','runName','runJobs','runOutcome','runFreight','stamps','observed','rescueLabel','rescueHint',
     'ringLabel','ringHint','runSource','runCompare'].every(id=>!text(id).length&&!el(id).children.length);
 const numbers=Object.keys(practice.logs).map(Number);
 const tally={visible:0,absent:0,lost:0,paired:0,stamps:0,inputs:0};
 const jump=w=>{
   el('veteran').checked=w>120;el('stage').value=String((w-1)%120+1);
   el('stage').dispatchEvent(new Event('change'));
 };
 check(hidden(),'Initial practice details exposed');
 for(let i=1;i<=240;i++){
  jump(i);
  check(hidden(),'Spoilers after moving to another stage');
  const r=practice.logs[i], other=practice.logs[i>120?i-120:i+120];
  check(el('runToggle').disabled===!r,'Availability');
  if(!r){click('runToggle');check(hidden(),'Missing observation shown');tally.absent++;continue}
  click('runToggle');tally.visible++;
  check(!el('runDetail').hidden&&!el('runDetail').classList.contains('missed')===(r.result==='lift'),'Outcome color');
  check(text('runName')===r.district&&text('runJobs').includes(r.jobs.join(' → ')),'District and job order');
  check(text('runPrompt').includes('simulated')&&text('runSource').includes(String(practice.seed))&&
    text('runSource').includes('may differ')&&text('runSource').includes('three AI'),'Method');
  check(text('runLabel').includes(i>120?'Veteran':'First')&&text('runLabel').includes(String((i-1)%120+1)),'Circuit');
  check(el('intel').hidden&&el('bankPanel').open===false,'Unrequested extra details');
  const expected=[r.jobTwo??r.jobOne,r.wardenAt,r.liftAt,r.aboardAt,r.elapsed].filter(t=>t!=null);
  const shown=Array.from(el('stamps').children);
  check(shown.length===expected.length&&shown.every((n,k)=>n.title===expected[k].toFixed(2)+' s'&&
     n.querySelector('b').textContent.split(':').reduce((n,t)=>60*n+Number(t),0)===Math.round(expected[k])),'Milestones');
  tally.stamps+=shown.length;
  check(text('rescueLabel').includes(String(r.rescued))&&text('rescueLabel').includes(String(r.depots)),'Rescue counts');
  if(r.result!=='lift'){
    tally.lost++;
    check(text('runFreight').includes('0 freight banked')&&(!r.load||text('runFreight').includes(r.load+' cargo lost')),'Lost load');
    check(!text('runOutcome').includes('Evacuated'),'Loss called a win');
  }else check(text('runFreight')===r.freight+' freight banked'&&text('runOutcome').includes('Evacuated'),'Payout');
  check(el('compare').hidden===!other&&el('runCompare').hidden&&!text('runCompare'),'Comparison opt-in');
  if(other){
   click('compare');tally.paired++;
   check(!el('runCompare').hidden&&text('runCompare').includes(r.district)&&text('runCompare').includes(other.district)&&
      text('runCompare').includes('Veteran circuit')&&text('runCompare').includes('First circuit')&&
      el('runCompare').querySelectorAll('section').length===2,'Matching practice pair');
   click('compare');check(el('runCompare').hidden&&!text('runCompare'),'Comparison cleared');
  }
  click('prism');click('crew');click('loadPlan');
  check(el('prism').checked&&el('crew').checked&&el('cell').checked===r.jobs.includes('Cell')&&
        +el('depots').value===r.depots&&!el('applied').hidden,'Planner choices');
  check(+text('freight')===active().jobs+active().warden+active().risk+active().prism+active().crew+r.depots,
        'Forecast still uses planner rules');
  tally.inputs++;
  click('runToggle');check(hidden(),'Unrevealed fields retained');
  click('runToggle');
 }
 jump(numbers[0]);check(hidden()&&el('applied').hidden&&!text('applied'),'Last practice reset');
 check(tally.visible===numbers.length&&tally.visible>0&&tally.visible+tally.absent===240,'Coverage');
 return tally;
}"""


def exercise_practice(page):
    tally = page.evaluate(PRACTICE_CHECK)
    candidates = page.evaluate('''() => {
     const all=Object.keys(practice.logs).map(Number);
     const first=all.find(n=>n<=120&&practice.logs[n+120])||all[0];
     const longest=all.reduce((a,b)=>practice.logs[a].district.length>practice.logs[b].district.length?a:b);
     return {first,longest,paired:Boolean(practice.logs[first>120?first-120:first+120])};
    }''')
    first, paired = candidates['first'], candidates['paired']

    def jump(n):
        page.evaluate("""n=>{
          el('veteran').checked=n>120;el('stage').value=String((n-1)%120+1);stage();
          if(document.activeElement)document.activeElement.blur();
        }""", n)

    def open_panel():
        return page.locator('#runDetail').is_visible()

    def compared():
        return page.locator('#runCompare').is_visible()

    def button(i):
        page.evaluate('mockPracticePad', [i])
        page.evaluate('mockPracticePad', [])

    key = page.keyboard.press
    jump(first)
    page.locator('#stage').focus()
    key('p')
    need(open_panel(), 'Keyboard practice')
    if paired:
        key('c')
        need(compared(), 'Keyboard circuit comparison')
        key('Escape')
        need(open_panel() and not compared(), 'Keyboard comparison exit')
    key('r')
    need(page.locator('#applied').is_visible(), 'Keyboard cargo choices')
    key('Escape')
    need(not open_panel(), 'Keyboard practice exit')
    key('p')
    key(']')
    need(not open_panel() and page.evaluate('active().wave') != first, 'Keyboard stage reset')
    key('[')
    need(page.evaluate('active().wave') == first, 'Keyboard reverse')
    key('p')
    key('v')
    need(not open_panel() and abs(page.evaluate('active().wave') - first) == 120, 'Keyboard veteran')
    page.locator('#bankPanel summary').click()
    page.locator('#banked').fill('0')
    key('v')
    need(page.locator('#banked').input_value() == '0v' and abs(page.evaluate('active().wave') - first) == 120,
         'Keyboard stole text input')
    for width in (320, 360, 1280):
        page.set_viewport_size(dict(width=width, height=800))
        jump(first)
        page.evaluate('mockPracticePad', [3])
        need(not open_panel(), 'Held on gamepad connection')
        page.evaluate('mockPracticePad', [])
        page.evaluate('mockPracticePad', [2, 3])
        page.evaluate('mockPracticePad', [3])
        need(not open_panel(), 'Partial chord')
        page.evaluate('mockPracticePad', [])
        button(3)
        need(open_panel(), 'Xbox Y')
        need(page.evaluate("""() => document.documentElement.classList.contains('padGuide')&&
             document.documentElement.scrollWidth<=innerWidth+1&&
             document.querySelector('#runAction kbd:last-child').getBoundingClientRect().width>0"""),
             'Missing gamepad hints or horizontal overflow')
        y = page.evaluate('window.scrollY')
        button(13)
        need(page.evaluate('window.scrollY') > y, 'Xbox scroll down')
        button(12)
        need(page.evaluate('window.scrollY') <= y + 1, 'Xbox scroll up')
        button(2)
        need(compared() == paired, 'Xbox X')
        if paired:
            button(1)
            need(open_panel() and not compared(), 'Xbox comparison exit')
        button(0)
        need(page.locator('#applied').is_visible(), 'Xbox A')
        button(1)
        need(not open_panel(), 'Xbox B')
        button(3)
        button(5)
        need(not open_panel() and page.evaluate('active().wave') != first, 'Xbox RB')
        button(4)
        need(page.evaluate('active().wave') == first, 'Xbox LB')
        page.evaluate('mockPracticePad', None)
        need(not page.evaluate("document.documentElement.classList.contains('padGuide')"), 'Stale gamepad hints')
        page.evaluate('mockPracticePad', [3])
        need(not open_panel(), 'Stale press on reconnect')
        page.evaluate('mockPracticePad', [])
        button(3)
        button(8)
        need(not open_panel() and abs(page.evaluate('active().wave') - first) == 120, 'Xbox View')
        page.evaluate('mockPracticePad', None)
    jump(first)
    page.set_viewport_size(dict(width=360, height=800))
    page.locator('#runToggle').tap()
    need(open_panel(), 'Tap reveal')
    if paired:
        page.locator('#compare').tap()
        need(compared(), 'Tap comparison')
    page.locator('#loadPlan').tap()
    need(page.locator('#applied').is_visible(), 'Tap cargo')
    page.locator('#runToggle').tap()
    need(not open_panel(), 'Tap conceal')
    for w in (320, 390, 560, 590, 591, 768, 850, 851, 1024, 1280, 1920):
        page.set_viewport_size(dict(width=w, height=800))
        for n in {first, candidates['longest']}:
            jump(n)
            page.locator('#runToggle').click()
            if page.locator('#compare').is_visible():
                page.locator('#compare').click()
            bad = page.evaluate("""() => Array.from(document.querySelectorAll(
             'body,#practice,#runDetail,#runCompare,#practice button,#stamps,#stamps li,#practice section'
            )).filter(n=>n.scrollWidth>n.clientWidth+1).map(n=>n.id||n.className||n.nodeName)""")
            need(not bad, ('Practice overflow', w, n, bad))
    page.reload()
    need(not open_panel() and page.evaluate('active().wave') == 1, 'Practice spoilers carried across reload')
    print('Practice browser PASS',tally,'11 widths, keyboard, touch, simulated Xbox')


def browser_check(path: Path):
    from playwright.sync_api import sync_playwright
    programs = [Path(os.environ.get('BROWSER_BIN','')),
                Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',
                Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    app = next((str(p) for p in programs if p.is_file()), None)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=app, headless=True,
            args=['--disable-gpu','--no-first-run','--disable-background-networking'])
        context = browser.new_context(reduced_motion='reduce', offline=True, has_touch=True)
        context.add_init_script(PRACTICE_PAD)
        page = context.new_page()
        page.set_default_timeout(6000)
        errors = []
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.on('request',lambda r: errors.append(r.url) if not r.url.startswith('file:') else None)
        page.goto(path.resolve().as_uri())
        checked = page.evaluate(BROWSER_CHECK)
        page.locator('#toggle').focus()
        page.keyboard.press('Enter')
        need(page.locator('#intel').is_visible(), 'Keyboard reveal')
        for width in (320,390,560,768,851,1024,1280,1920):
            page.set_viewport_size({'width':width,'height':800})
            bad = page.evaluate("""() => Array.from(document.querySelectorAll(
             'header,main,section,.grid,.step,footer,.stats,button,.nav,#intel'
            )).filter(n=>n.scrollWidth>n.clientWidth+1).map(n=>n.id||n.className||n.nodeName)""")
            need(not bad,(width,bad))
        if page.locator('#practice').count():
            exercise_practice(page)
        need(not errors, errors)
        browser.close()
    print('Lifeline browser PASS',checked,'cargo scenarios, 3360 bank forecasts at 240 stages, 8 widths')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    command = parser.add_mutually_exclusive_group()
    command.add_argument('--write',action='store_true',help='Regenerate the source handbook')
    command.add_argument('--check',action='store_true',help='Check for stale output (default)')
    parser.add_argument('--browser',action='store_true',help='Also exercise controls in offline Chromium')
    parser.add_argument('--path',type=Path,default=OUTPUT,help='Optional extracted copy to verify')
    parser.add_argument('--require-practice', action='store_true', help='Require the official complete practice export')
    parser.add_argument('--practice-sha256', help='Require and pin the exact verified practice export digest')
    args = parser.parse_args()
    rows,bank = briefing()
    practice = practice_log(rows, args.require_practice, args.practice_sha256)
    rendered = render(rows, bank, practice)
    if args.write:
        need(args.path.resolve()==OUTPUT.resolve(), 'Generate the source handbook only')
        OUTPUT.write_bytes(rendered)
    need(args.path.read_bytes().replace(b'\r\n',b'\n')==rendered,
         'Stale Lifeline briefing. Run python -B Rounds/LifelineBriefing.py --write')
    print('Lifeline briefing PASS',len(rows),'stages including veteran,',
          sum(4*(r['stops']+1) for r in rows),'cargo outcomes,',len(rendered),'bytes')
    if practice:
        print('Practice observations',len(practice['logs']),'SHA256',practice['sha256'])
    if args.browser:
        browser_check(args.path)


if __name__=='__main__':
    main()
