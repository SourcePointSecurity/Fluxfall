"""Exercise Expedition eligibility with the shipped C++ headers, roster and payout functions.

This fast native regression uses in-memory XP and roll sinks. It deliberately
tests two broken masks on every qualifying sector and a win on every offered
course. It makes no assertions about spawn frequency, rendering or save I/O.
"""
import os, re, shutil, subprocess, tempfile
from pathlib import Path
from VerifyMotion import environment

h=Path(__file__).resolve().parent
src=h.parent/'Source/Flux'
p=(src/'FieldPrizes.cpp').read_text(encoding="utf-8-sig")
q=(src/'FieldPrizes.h').read_text(encoding="utf-8-sig")
def cut(x,a,b):
 i=x.index(a)
 return x[i:x.index(b,i)]
body=cut(q,"namespace FieldPrizes"," void Repair(")+cut(p," static bool Pair"," bool Room(")+cut(p," static bool Supported"," void Announce(")+cut(p," static bool Advance"," void Mask(")+"}\n"
out=(h/'ExpeditionStudy.cpp').read_text('utf-8').replace('/*FieldPrizes*/',body)
t=(src/'PetTeam.cpp').read_text(encoding="utf-8-sig")
protect=cut(t," static bool Protected("," static bool Within(")
# Compile the same hostility and surface predicates used by the real selector.
# Visibility and spatial queries stay with the Unreal integration tests.
surface=cut(t," static bool Ordinary("," static bool Grouped(")
target=cut(t,'int32 FPetTeam::Target','void FPetTeam::Benefit')
score=cut(target,"  double Value=Dist+","  Picks.Add(")
assert 'PetSupport::Protected(F,B)' in target and 'PetSupport::Surface(F,B)' in score
assert 'Protected(F,B)' in cut(t," static bool Within("," static bool Grouped(")
assert 'Protected(F,B)' in cut(t," static bool Grouped("," struct FHit")
assert 'const int Ready=PetSupport::Protected(F,F.Bots[I])?Target(F):I;' in t
out=out.replace('/*Protect*/',protect).replace('/*Surface*/',surface).replace('/*Score*/',score)
roster=re.search(r'BossOrder\[\]=\{([0-9, ]+)\}',(src/'Campaign.h').read_text(encoding='utf-8-sig'))
if not roster or len(set(int(x) for x in roster[1].split(',')))!=15:
    raise RuntimeError('Changed Warden roster. Check the mapping.')
out=out.replace('/*Roster*/',roster[1])
assert 'Plan.Deal(P.CampaignSeed,Room,Driftbound::FreshDeck(P));' in (src/'Stronghold.cpp').read_text('utf-8-sig')
env=environment()
with tempfile.TemporaryDirectory(prefix='flux-expedition-') as tmp:
    exe=Path(tmp)/'journey.exe'
    script=Path(tmp)/'study.cpp'
    script.write_text(out,encoding='utf-8',newline='\n')
    if os.name=='nt':
        compiler=shutil.which('cl',path=env.get('PATH',env.get('Path')))
        build=[compiler,'/nologo','/std:c++20','/EHsc','/O2','/utf-8','/UNDEBUG','/I'+str(src),'/Fe:'+str(exe),str(script)]
    else:
        build=['c++','-std=c++20','-O2','-UNDEBUG','-I'+str(src),'-o',str(exe),str(script)]
    runenv=dict(env,TMP=tmp,TEMP=tmp)
    subprocess.run(build,env=runenv,cwd=tmp,check=True)
    result=subprocess.run([str(exe)],env=runenv,cwd=tmp,check=True,text=True,stdout=subprocess.PIPE,timeout=120)
    for expected in ('PASS 17264 possible chapter transitions','PASS 96 Caravan targeting states',
                     'PASS 98 target surfaces and 20 companion priorities','PASS 25912 scheduled Sliprace offers',
                     'PASS 103680 synthetic progressions, 25920 signed keeps, 8632 prizewind flags'):
        if expected not in result.stdout:
            raise RuntimeError('Missing '+expected)
    print(result.stdout, end='')
