"""Convergence gameplay probe. Windows MSVC, one worker, no editor or save access.

python -B Rounds/VerifyConvergence.py

Run the existing hunt regression first. Extend its temporary translation
unit with the actual pose solvers, trial automation and linked encounter
checks. The actor, material, roster payout and storage stay synthetic.
"""
from pathlib import Path
import os,sys,subprocess,re,csv,statistics
from collections import defaultdict

here=Path(__file__).resolve().parent
dev='--check-stage' in sys.argv
root=here.parent
base=(root.parent/'Base' if dev else root)/'Source/Flux'
runtime=root/'Source/Flux'
tmp=root.parent/'Native' if dev else root/'Saved/Verification/Thunder'
if not(dev and '--reuse' in sys.argv):
 subprocess.run([sys.executable,'-B',str(here/'VerifyThunder.py')]+(['--check-stage'] if dev else []),check=True)
src=(tmp/'Check.cpp').read_text('utf8')
def swap(a,b):
 global src
 if src.count(a)!=1:raise ValueError('VerifyThunder adapter no longer matches: '+a[:80])
 src=src.replace(a,b)

pose=''.join(re.sub(r'(?m)^#(?:pragma|include).*$', '',(base/p).read_text('utf-8-sig'))+'\n' for p in ['RayvoltMotion.h','FurnacebackDrive.h','FocusRules.h'])
swap('struct FHostile {',pose+'struct FHostile {FurnacebackDrive::Motion Drive;RayvoltMotion::FDrive Wings;FVector Pieces[6]{},Port[3]{};float Prior=0;')
src=src[:src.index('namespace FurnacebackVisual{')]+(here/'ConvergenceMotion.inl').read_text('utf8')+src[src.index('namespace RayvoltVisual {using namespace FurnacebackVisual;}')+len('namespace RayvoltVisual {using namespace FurnacebackVisual;}'):]
swap('bool PrepareTwin(AField&,FHostile&,FRun&){return true;}','bool DenySecond=false;bool PrepareTwin(AField&,FHostile&,FRun&){return !DenySecond;}')
swap('bool Project(AField&,FHostile&,const FFront& M){return M.Mask!=0;}', '''bool DenyProjection=false;
 bool Project(AField& F,FHostile& B,const FFront& M){
  bool ok=!DenyProjection&&M.Mask!=0;
  for(bool Echo:{false,true})M.Sketch(B.Pursuit.Kind,[&](FVector A,FVector C,double W){
   for(bool Ink:{true,false})ok=ok&&FFront::Ribbon(F.Nav,A,C,W,Ink,[](FVector P){assert(!P.ContainsNaN());});
  },Echo);
  return ok;
 }''')
# The bolt-action cooldown and magazine timing use its actual base row.
row=next(s for s in (base/'Progress.cpp').read_text('utf-8-sig').splitlines() if 'TEXT("Long Night")' in s).split(',')
swap('struct Stock{float Power,Delay,Reload;int Mag;};','struct Stock{float Power,Delay,Reload;int Mag;};constexpr float LongNightWait='+row[3].strip()+',LongNightReload='+row[5].strip()+';')
tests=(runtime/'ConvergenceTrial.cpp').read_text('utf8')
cases='''
using FString=const char*;
struct FCase{bool TestTrue(const char* N,bool OK){if(!OK)std::cerr<<N<<std::endl;return OK;}};
#define IMPLEMENT_SIMPLE_AUTOMATION_TEST(T,...) struct T : FCase {bool RunTest(const FString&);};
''' +tests[tests.index('IMPLEMENT_SIMPLE_AUTOMATION_TEST'):tests.index('#endif')]+'\n'
swap('int main(){',cases+(here/'ConvergenceChecks.inl').read_text('utf8')+'\nint main(){')
swap('    Combat(nav,W);\n    Balance(nav,W);','    RelayProof::Battles(nav,W);')
# Two additional authored layouts match the controller gallery.
swap(' for(int s=1;s<=162;++s){',""" for(int game=1;game<=164;++game){
  const int s=game<=162?game:(game==163?18:19);
  const int base=game==164?759:757;""")
swap('  if(s==1){',"""  if(game>=163){RelayProof::Gallery(nav,W,game-162,yard.District);continue;}
  if(s==1){""")
swap('  std::vector<FVector> rooms;','  RelayProof::Terrain(yard,nav,W);\n  std::vector<FVector> rooms;')
swap(' assert(Seen.size()==162);',' assert(Seen.size()==162);RelayProof::Summary();')
swap('std::ofstream Csv("Approaches.csv")','std::ofstream Csv("DuetApproaches.csv")')
(tmp/'Duet.cpp').write_text(src,encoding='utf8')
cmd=(tmp/'Probe.cmd').read_text().replace('Check.cpp','Duet.cpp').replace('Check.exe','Duet.exe')
(tmp/'Duet.cmd').write_text(cmd)
subprocess.run(['cmd','/d','/c','Duet.cmd'],cwd=tmp,env=dict(os.environ,TEMP=str(tmp),TMP=str(tmp)),check=True)
subprocess.run([str(tmp/'Duet.exe')],cwd=tmp,check=True)
samples=defaultdict(list)
with (tmp/'DuetBalance.csv').open() as f:
 for row in csv.DictReader(f):
  samples[int(row['wave'])//20,int(row['gear']),int(row['weight'])].append({k:float(v) for k,v in row.items()})
print('Model only. 0 unaware, 1 mobile, 2 precision, 3 heavy, 4 burst, 5 learning. Kestrel/DMR/GPMG.')
print('wave / gear / weight    seconds p10 / p50 / p90   relays   grounds   breaks   hp lost %   kill %   precision %')
for (w,g,a),v in sorted(samples.items()):
 if a!=1:continue
 times=sorted(r['time'] for r in v)
 avg=lambda key:statistics.mean(r[key] for r in v)
 print('%4d %6d %7d %12.1f %6.1f %6.1f %8.2f %9.2f %8.2f %11.1f %8.1f %12.1f'%(
    w*20+17,g,a,times[len(v)//10],statistics.median(times),times[-len(v)//10],avg('changes'),avg('grounds'),
    avg('breaks'),100*avg('loss'),100*avg('win'),100*statistics.mean(r['grounds']>=2 or (r['grounds']>=1 and r['breaks']>=1) for r in v)))
print('Native Convergence checks passed. Data in',tmp)
