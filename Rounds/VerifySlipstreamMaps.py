"""Slipstream flight sweeps over the procedural map generators.
Run python Rounds/VerifySlipstreamMaps.py [64] [480]. Native C++20.
Uses actual world generation, nav, anchor planner and corridor policy.
Approximate blocker model (box-expanded real solids). No engine or saves.
"""
from pathlib import Path
import sys,re,shutil,os,subprocess,tempfile
home=Path(__file__).resolve().parent
walk=home/'Source'/'Flux'
if not (walk/'Slipstream.h').exists():walk=home.parent/'Source'/'Flux'
helper=home/'VerifyFrontiers.py'
n=int(sys.argv[2]) if len(sys.argv)>2 else 480
if not helper.exists():
    nextgen=len(sys.argv)>1 and sys.argv[1]=='52'
    helper=home.parent.parent/('Undertow/World/VerifyUndertow.py' if nextgen else 'Relayfall/World/VerifyRelayfall.py')
code=helper.read_text('utf-8-sig').split('with tempfile.TemporaryDirectory(')[0]
if helper.name=='VerifyRelayfall.py':
    code=code[:code.index('# Validate shipped meshes')]+code[code.index('relay=(root/'):code.index('for model,xmax')]+code[code.index('drift=(root/'): ]
    code=code.replace('Path(__file__).resolve().parents[1] / "Source" / "Flux"', "Path(frozen)")
scope={'__file__':str(helper),'frozen':str(home.parent.parent/'Carillon/Runtime/Source/Flux')}
exec(code,scope)
main=scope['main']
front=main[main.index('  FYard yard(nullptr'):main.index('  for(auto i:nav.Blocked')]
if '  int n=0;' in front:
    front=front[:front.index('  nav.Blocked.Init')]+front[front.index('  nav.Blocked.Init'):].split(';')[0]+';\n'+front[front.index('  int n=0;'):]
arc=''  # VerifyFrontiers already provides the shared motion rules
checks=(walk/'Slipstream.cpp').read_text('utf-8-sig')
cuts=checks[checks.index('static bool Flat('):checks.index('static void Sound(')]
cpp=scope['adapter']+scope['api']+scope['world']+main[:main.index('int main(')]+arc+r"""
namespace Slipstream{
struct FBody{V C,H;};
struct AField{
    FFluxNav& Nav;
    std::vector<FBody> Boxes;
    AField* GetWorld(){return this;}
    bool Hit(V A,V B,V S)const{
     for(auto ob:Boxes){
      V lo=ob.C-ob.H-S,hi=ob.C+ob.H+S;
      if((A.X<lo.X&&B.X<lo.X)||(A.X>hi.X&&B.X>hi.X)||
         (A.Y<lo.Y&&B.Y<lo.Y)||(A.Y>hi.Y&&B.Y>hi.Y)||
         (A.Z<lo.Z&&B.Z<lo.Z)||(A.Z>hi.Z&&B.Z>hi.Z))continue;
      double l=0,h=1;
      auto clip=[&](double a,double b,double minimum,double maximum){
       if(std::abs(b-a)<1.e-7)return a>=minimum&&a<=maximum;
       double t0=(minimum-a)/(b-a),t1=(maximum-a)/(b-a);
       if(t0>t1)std::swap(t0,t1);
       l=std::max(l,t0);h=std::min(h,t1);return l<=h;
      };
      if(clip(A.X,B.X,lo.X,hi.X)&&clip(A.Y,B.Y,lo.Y,hi.Y)&&clip(A.Z,B.Z,lo.Z,hi.Z))return true;
     }
     return false;
    }
    bool OverlapBlockingTestByChannel(FVector at,int,int,double s,int){
      return Hit({at.X,at.Y,at.Z},{at.X,at.Y,at.Z},{s,s,s});
    }
};
struct FCollisionShape{static double MakeSphere(double r){return r;}};
constexpr int ECC_Visibility=0,NAME_None=0;
int FCollisionQueryParams(int,bool,AField*){return 0;}
V Local(FVector p){return {p.X,p.Y,p.Z};}
FVector World(V p){return {p.X,p.Y,p.Z};}
bool Visible(AField& f,FVector a,FVector b){return !f.Hit(Local(a),Local(b),{});}
bool Clear(AField& f,FVector a,FVector b){return !f.Hit(Local(a),Local(b),{54,54,102});}
"""+cuts.replace('FQuat::Identity','0')+r"""
}
int main(){
 using namespace FluxArena;
 using namespace Slipstream;
 constexpr int base=757;
 int scanned=0,full=0,low=8,peak=0,valid=0,flanks=0,approaches=0;
 uint64_t hash=0;
 const bool legacy=false,pinned=false,highline=false,drift=false,relayfall=false,undertow=false,focus=false;
 std::set<int> districts;
 for(int s=1;s<="""+str(n)+r""";s++){
"""+front+r"""
  districts.insert(yard.District);
  Slipstream::AField f{nav};
  for(auto& [style,list]:yard.Batches)if(style&Solid)for(auto& t:list){
   auto h=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
   auto c=t.GetLocation();
   if(c.Z+h.Z>1.&&c.Z-h.Z<810.)f.Boxes.push_back({Local(c),Local(h)});
  }
  FLayout out;
  const uint32_t seed=base+7919u*s;
  out.Build(seed,[&](V p,const FArc& plan){return OpenSite(f,p,plan);});
  low=std::min(low,out.Count);peak=std::max(peak,out.Probes);
  if(out.Count==MaxRings)++full;
  if(out.Count<4||out.Points[0].RunUp.Flat()>1.){
    std::cerr<<"bad introductory plaza "<<s<<" district "<<yard.District<<" rings="<<out.Count<<"\n";return 1;
  }
  for(int i=0;i<out.Count;++i){
   const auto& anchor=out.Points[i];
   hash=(hash^uint32_t(10473*anchor.Ring.X+1663*anchor.Ring.Y+150000000.))*1099511628211ull;
   for(int k=0;k<i;++k)if((anchor.Ring-out.Points[k].Ring).Flat()<3220.)return 2;
   FArc a;
   if(!a.Make(anchor.RunUp,anchor.Ring)||!Corridor(f,a,0.))return 3;
   for(int side:{-1,1})if(Corridor(f,a,side*230.))flanks++;
   for(int top:{130,196,258,328}){
    auto start=anchor.RunUp;start.Z=top;
    FArc b;
    if(!b.Make(start,anchor.Ring))return 4;
    if(Corridor(f,b,0.))++approaches;
    else {std::cerr<<"bad arc "<<s<<" at "<<top<<"\n";return 5;}
   }
   ++valid;
  }
 }
 std::cout<<"Slipstream plan count="<<districts.size()<<" seed=757 full="<<full<<" minimum="<<low<<" anchors="<<valid<<" clear side corridors="<<flanks<<" jump profiles="<<approaches<<" peak probes="<<peak<<" hash="<<hash<<"\n";
 return districts.size()==FluxDistrictCount?0:6;
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="clock-qa-") as directory:
    target = Path(directory)
    (target / "check.cpp").write_text(cpp, encoding="utf-8")
    if os.name == "nt":
        env = dict(os.environ)
        if not shutil.which("cl"):
            setup = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat"
            lines = subprocess.check_output(f'call "{setup}" >nul && set', shell=True, text=True, errors="replace")
            env.update((k.upper(),v) for k,v in (line.split("=",1) for line in lines.splitlines() if "=" in line and not line.startswith("=")))
        env.update(TEMP=str(target),TMP=str(target))
        compiler = shutil.which("cl", path=env.get("Path", env.get("PATH")))
        subprocess.run([compiler, "/nologo", "/std:c++20", "/O2", "/EHsc", "check.cpp"], cwd=target, env=env, check=True)
        program = target / "check.exe"
    else:
        subprocess.run(["c++", "-O2", "-std=c++20", "check.cpp", "-o", "check"], cwd=target, check=True)
        program = target / "check"
    subprocess.run([str(program)],check=True,cwd=target)
