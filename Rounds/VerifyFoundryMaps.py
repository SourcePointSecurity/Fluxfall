"""Foundry-specific spatial sweep. Shares the team's portable geometry adapter.
All generation, district selection, and masks come from the arena implementation.
Checks proxy volumes, not UE physics. Run python Rounds/VerifyFoundryMaps.py.
"""
from pathlib import Path
import os,shutil,subprocess,tempfile
home=Path(__file__).resolve().parent
helper=home/'VerifyFrontiers.py'
if not helper.exists():helper=home/'VerifyWhitecap.py'
scope={'__file__':str(helper)}
exec(helper.read_text('utf-8-sig').split('with tempfile.TemporaryDirectory(')[0],scope)
main=scope['main']
start=main.index('int main(')
front=main[main.index('  FYard yard(nullptr',start):main.index('  for(auto i:nav.Blocked)',start)]
rules=home.parent/'Source'/'Flux'/'Ironwork.h'
if not rules.exists():rules=home/'Review'/'Source'/'Flux'/'Ironwork.h'
cpp=rules.read_text('utf-8-sig').replace('#pragma once','')+scope['adapter']+scope['api']+scope['world']+main[:start]+r"""
namespace Galleria{ void StationThresholds(void*,const FVector&,double,bool){} }
bool Run(bool prior80){
 using namespace FluxArena;
 const int base=757;
 int scanned=0,side=0,open=0,testable=0;
 const bool legacy=false,pinned=false,highline=false,drift=false,relayfall=false,undertow=false,longreach=false,focus=false;
 const bool prior104=false,prior128=false,prior138=false,prior150=false,onlyAir=false;
 std::set<int> districts;
 const int expected=prior80?80:FluxDistrictCount;
 for(int s=1;s<=expected*8;s++){
"""+front+r"""
  districts.insert(yard.District);
  auto clear=[&](FVector center,FVector extent){
    for(auto& [style,list]:yard.Batches)if(style&Solid)for(auto& t:list){
      auto h=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
      auto d=(center-t.GetLocation()).GetAbs();
      if(d.X<h.X+extent.X&&d.Y<h.Y+extent.Y&&d.Z<h.Z+extent.Z)return false;
    }
    return true;
  };
  auto probe=[&](int X,int Y,int U,int V){
    FVector center(X,Y,0),axis(U,V,0);
    for(auto p:yard.Sites)if((p-center).Size2D()<375.)return false;
    for(int J=-8;J<=8;++J){
        const auto q=center+axis*(J*68.);
        if(!nav.Walkable(q)||std::abs(nav.OnFloor(q).Z)>1.)return false;
    }
    if(!clear(center+FVector(0,0,349),{114,114,146}))return false;
    if(!clear(center+FVector(0,0,110),{73.+U*545,73.+std::abs(V)*545,104}))return false;
    nav.Update({});
    auto step=center;
    for(int K=0;K<250&&step.Size2D()>146.;++K)step=nav.OnFloor(step+nav.Direction(step)*16.);
    if(step.Size2D()>146.)return false;
    if(Y)side++;
    if(Y>700||Y<-700)testable++;
    if(s<12)std::cout<<"station "<<s<<": "<<X<<" "<<Y<<" axis "<<U<<" "<<V<<"\n";
    return true;
  };
  if(Ironwork::Search(uint32(base)+7919u*s,probe))++open;
  else std::cerr<<"no station "<<s<<" / "<<yard.District<<"\n";
 }
 std::cout<<"Foundry "<<scanned<<" approaches "<<open<<" clear "<<side<<" off-center "<<testable<<" wide across "<<districts.size()<<" districts\n";
 return districts.size()==expected&&scanned==expected*8&&open==scanned;
}
int main(){
 const bool before=Run(true),current=Run(false);
 return before&&current?0:3;
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="iron-qa-") as directory:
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


