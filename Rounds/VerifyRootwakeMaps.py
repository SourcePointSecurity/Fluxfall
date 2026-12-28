"""Rootwake-specific spatial sweep. Shares the team's portable geometry adapter.
All generation, district selection, and masks come from the arena implementation.
Checks proxy volumes, not UE physics. Run python Rounds/VerifyRootwakeMaps.py.
"""
from pathlib import Path
import os,shutil,subprocess,tempfile
home=Path(__file__).resolve().parent
helper=home/'VerifyFrontiers.py'
if not helper.exists():helper=home.parent.parent/'Longreach'/'World'/'VerifyLongreach.py'
scope={'__file__':str(helper)}
exec(helper.read_text('utf-8-sig').split('with tempfile.TemporaryDirectory(')[0],scope)
main=scope['main']
start=main.index('int main(')
front=main[main.index('  FYard yard(nullptr',start):main.index('  for(auto i:nav.Blocked)',start)]
cpp=scope['adapter']+scope['api']+scope['world']+main[:start]+r"""
int main(){
 using namespace FluxArena;
 const int base=757;
 int scanned=0,full=0,close=0,open=0;
 const bool legacy=false,pinned=false,highline=false,drift=false,relayfall=false,undertow=false,focus=false;
 std::set<int> districts;
 for(int s=1;s<=480;s++){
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
  if(clear({1600,0,295},{350,350,285}))++full;
  if(clear({1600,0,155},{181,181,145}))++close;
  if(!nav.Walkable({1600,0,0})||!clear({1600,0,64},{79,79,54})||
     !clear({800,0,119},{793,27,60})){
     std::cerr<<"blocked entrance "<<s<<" / "<<yard.District<<"\n";return 2;
  }
  auto runway=[&](FVector anchor){
   for(int x:{0,600,1200})for(int y:{-520,0,520}){
     const FVector spot=anchor+FVector(x,y,0);
     if(!nav.Walkable(spot)||std::abs(nav.OnFloor(spot).Z)>1.)return false;
   }
   return clear(anchor+FVector(687,0,303),{1097,761,292});
  };
  bool found=runway({});
  for(int i=0;i<900&&!found;i++)found=runway({512.*((i%30)-15),512.*((i/30)-15),0});
  if(found)++open;
 }
 std::cout<<"Rootwake clear approaches="<<scanned<<" districts="<<districts.size()<<" full-scale="<<full<<" medium+scale="<<close<<" clean trial runway="<<open<<"\n";
 return districts.size()==64&&open==scanned?0:3;
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="roots-qa-") as directory:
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


