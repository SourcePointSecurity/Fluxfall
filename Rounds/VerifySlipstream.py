"""Native Flight simulation, C++20. Exercises source movement logic without Unreal.
Mock input, visibility and capsule surroundings. Position integrates using gravity.
No executable or compiler side effects outside test staging directories.
"""
from pathlib import Path
import re,tempfile,os,shutil,subprocess
home=Path(__file__).resolve().parent
src=home/'Source'/'Flux'
if not (src/'Slipstream.h').exists():src=home/'Review'/'Source'/'Flux'
if not (src/'Slipstream.h').exists():src=home.parent/'Source'/'Flux'
def read(name):
    return re.sub('(?m)^#(include|pragma).*','',(src/name).read_text('utf-8-sig'))
play=read('Slipstream.cpp')
cpp=r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <cstdint>
#include <memory>
#include <vector>
#include <string>
#include <cstdlib>
#include <utility>
#define assertx(X) do{ if(!(X)){std::cerr<<"FAILED "<<__LINE__<<" "<<#X<<"\n";std::exit(90);}}while(false)
using int32=int;
using uint32=uint32_t;
constexpr int INDEX_NONE=-1,NAME_None=0,ECC_Visibility=1,ECC_Pawn=2;
struct FMath{
 template<class T>static T Max(T a,T b){return std::max(a,b);}
 template<class T>static T Min(T a,T b){return std::min(a,b);}
 template<class T>static T Square(T a){return a*a;}
 template<class T>static T Abs(T a){return std::abs(a);}
 template<class T>static T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
 static float FInterpTo(float a,float b,float dt,float speed){return a+(b-a)*Clamp(dt*speed,0.f,1.f);}
};
struct FVector{
 double X=0,Y=0,Z=0;
 FVector()=default;
 FVector(double x,double y,double z):X(x),Y(y),Z(z){}
 static const FVector ZeroVector;
 FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
 FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
 FVector operator*(double b)const{return {X*b,Y*b,Z*b};}
 double operator|(FVector b)const{return Dot(b);}
 FVector operator/(double b)const{return *this*(1./b);}
 double Dot(FVector b)const{return X*b.X+Y*b.Y+Z*b.Z;}
 double Size2D()const{return std::sqrt(X*X+Y*Y);}
 double Size()const{return std::sqrt(Dot(*this));}
 bool IsNearlyZero()const{return Size()<.0001;}
 static double DotProduct(FVector a,FVector b){return a.Dot(b);}
 static double Dist(FVector a,FVector b){return (a-b).Size();}
 static double DistSquared(FVector a,FVector b){return DotProduct(a-b,a-b);}
 FVector GetSafeNormal()const{return Size()<1.e-8?FVector{}:*this/Size();}
 FVector GetClampedToMaxSize(double v)const{return Size()>v?GetSafeNormal()*v:*this;}
 FVector GetClampedToMaxSize2D(double v)const{
  double scale=Size2D()>v?v/Size2D():1.;
  return {X*scale,Y*scale,Z};
 }
};
const FVector FVector::ZeroVector={};
struct FQuat{static constexpr int Identity=0;};
struct FCollisionShape{
 static FVector MakeCapsule(double r,double h){return {r,r,h};}
 static FVector MakeSphere(double r){return {r,r,r};}
};
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,void*){}};
struct UProceduralMeshComponent{
 bool IsVisible(){return false;}
 void SetVisibility(bool){}
};
class UStaticMeshComponent{};
class UMaterialInstanceDynamic{};
template<class T> struct TArray:std::vector<T>{
 int Num()const{return int(this->size());}
 void Reset(){this->clear();}
};
template<class T> struct TWeakObjectPtr{
 T* P=nullptr;
 bool IsValid()const{return P!=nullptr;}
 T* Get()const{return P;}
 T* operator->()const{return P;}
};
struct FHostile{double HP=100;};
constexpr int MOVE_Falling=1;
class AField
{
public:
 FVector Here{0,0,98},Velocity,PendingLaunchVelocity,Look{.95,0,.32};
 bool Ground=true,Roof=false,Wall=false,Cable=false,Curb=false;
 float Aim=0,Slide=0,Evade=0,Bind=0,Wait=0,Tune[7]={1,1,1,1,1,1,1};
 float HP=100,Gravity=-980;
 bool Menu=false,Practice=false,Dead=false,Clear=false;
 int Sweeps=0;
 struct MagicT{float Mana=51,MaxMana=100;} Magic;
 struct Control{bool ControllerInput=false;void Feedback(AField&,float,float,bool){}} LineOps;
 struct MobilityT{bool Launch=false;} Mobility;
 struct ProofT{bool Active=false;} Proof;
 struct Pad{struct Settings{bool SlipAssist=true;} Config;} PadFeel;
 bool Firing=false;
 struct Navigation{
  bool BadFloor=false,Wall=false;
  bool Walkable(FVector p)const{return !Wall||p.X<540;}
  FVector OnFloor(FVector p)const{return {p.X,p.Y,BadFloor&&p.X>473?182.:0.};}
 } Nav;
 AField* Eye=this;
 AField* GetCharacterMovement(){return this;}
 AField* GetWorld(){return this;}
 AField* GetCapsuleComponent(){return this;}
 double GetScaledCapsuleRadius()const{return 42.;}
 double GetScaledCapsuleHalfHeight()const{return 96.;}
 bool SweepTestByChannel(FVector a,FVector b,int,int,FVector s,FCollisionQueryParams){
  Sweeps++;
  return (Wall&&b.X>460.)||(Roof&&b.Z>315.)||(Curb&&b.Y+s.Y>180.)||std::min(a.Z,b.Z)<s.Z;
 }
 bool LineTraceTestByChannel(FVector a,FVector b,int,FCollisionQueryParams){return Cable;}
 bool OverlapBlockingTestByChannel(FVector,int,int,FVector,FCollisionQueryParams){return false;}
 void SetMovementMode(int Mode){if(Mode==MOVE_Falling)Ground=false;}
 void StopJumping(){}
 bool IsMovingOnGround()const{return Ground;}
 bool IsFalling()const{return !Ground;}
 double GetGravityZ()const{return Gravity;}
 const AField& GetControlRotation()const{return *this;}
 FVector Vector()const{return Look.GetSafeNormal();}
 FVector GetActorLocation()const{return Here;}
 FVector GetComponentLocation()const{return Here+FVector(0,0,68);}
 FVector GetPawnViewLocation()const{return GetComponentLocation();}
 void Recycle(UStaticMeshComponent*){}
 void Advance(double dt){
  if(Ground)return;
  Here=Here+Velocity*dt;
  Here.Z+=.5*Gravity*dt*dt;
  Velocity.Z+=Gravity*dt;
  if(Here.Z<=98){Ground=true;Here.Z=98;Velocity={};}
 }
};
int sounds[32]{};
void FluxWorldSound(AField*,int i,FVector,float,float){assertx((i>=112&&i<116)||(i>=136&&i<=141));++sounds[i-112];}
"""
cpp+=read('SlipstreamPath.h')+read('LongreachPath.h')+read("LongreachRules.h")+read('Slipstream.h')
cpp+=r"""
namespace Longreach{
struct FStation {
 FPlan Plan;
 float Cool[2]={};
 int Armed=-1,Flying=-1;
 void Viewer(FVector){}
};
}
Longreach::FStation Station;
Longreach::FStation* FluxWind(AField*){return &Station;}
"""
motion=read("LongreachMotion.cpp")
cpp+=motion[:motion.index("bool FSlipstream::WindDisplay")]
cpp+=play[:play.index('void FSlipstream::Reset')]+play[play.index('void FSlipstream::Sever'):]
cpp+=r"""
void FSlipstream::Visuals(AField&){}
struct Run{
 AField F;
 FSlipstream State;
 UProceduralMeshComponent Ring;
 FHostile Bot;
 float Dt=1.f/60.f;
 Run(double d=1536.){
  State.Layout.Count=1;
  State.Layout.Points[0].Ring={d,0,667};
  State.Beacon[0].Ring.P=&Ring;
 }
 void Tick(bool tap=false,bool held=false,bool pad=true,bool priority=false,double steer=0.){
  State.Move(F,Dt,tap,held,pad,priority,{0,steer,0});
 }
 void Jump(bool released=true){
  Tick(true,true);
  F.Ground=false;F.Here.Z=177;
  F.Velocity.Z=260;
  Tick(false,!released);
  LookAt();
 }
 void LookAt(double angle=0.){
  const auto p=State.Layout.Points[0].Ring;
  const auto v=(Slipstream::World(p)-F.GetComponentLocation()).GetSafeNormal();
  F.Look={v.X*std::cos(angle),v.X*std::sin(angle),v.Z};
 }
};
int main(){
 using namespace Slipstream;
 int flights=0,frames=0,claims=0,maxChecks=0;
 double minApex=1.e9,maxApex=0,maxError=0,maxTravel=0;
 for(int rate:{20,24,30,45,60,90,120,144,240})
 for(int distance:{650,805,1248,1536,1900,2180})
 for(int steer:{-1,0,1,2})
 for(int gravity:{-588,-980})
 for(int momentum:{-400,0,1100})
 for(int jump:{130,189,267,328}){
  Run r(distance);auto& f=r.F;auto& t=r.State;
  r.Dt=1.f/rate;f.Gravity=float(gravity);
  r.Jump();f.Here.Z=jump;f.Velocity.X=momentum;
  r.LookAt();r.Tick(true,true);
  if(!t.IsTethered())std::cerr<<"miss rate="<<rate<<" gap="<<distance<<" z="<<jump<<"\n";
  assertx(t.IsTethered()&&t.Casts==1&&t.Journey.Ticket==1);
  double top=0,blue=0;
  int stamp=0;
  for(int i=0;i<rate*4&&!f.Ground;++i){
   ++frames;f.Advance(r.Dt);
   top=std::max(top,f.Here.Z);
   if(t.IsTethered()){
    double error=(f.Here-t.Expected).Size();maxError=std::max(error,maxError);
    assertx(error<.06);
    assertx(f.Velocity.Size()<2451.&&t.Shot()==(Blue(t.Phase)?1:0));
    if(t.Shot()){stamp=t.Shot();blue+=r.Dt;}
   }
   f.Sweeps=0;
   r.Tick(false,false,true,false,steer==2?(t.Phase<.48?1.:-1.):double(steer));
   maxChecks=std::max(maxChecks,f.Sweeps);
  }
  assertx(f.Ground&&!t.IsTethered()&&!t.Traveling()&&t.Exited==1&&t.Drops==0&&t.Cuts==0);
  assertx(stamp&&t.Shot()==0&&blue>.34);
  assertx(top>=424&&top<477.);
  minApex=std::min(minApex,top);maxApex=std::max(maxApex,top);
  const double error=std::abs(f.Here.X-t.Arc.At(1).X);
  maxTravel=std::max(maxTravel,error);assertx(error<152.);
  if(std::abs(steer)==1)assertx(f.Here.Y*steer>192.);
  t.Confirm(f,r.Bot,0);assertx(t.Rewards==0);
  t.Confirm(f,r.Bot,stamp);t.Confirm(f,r.Bot,stamp);
  assertx(t.Rewards==1&&f.Magic.Mana==63.f);
  ++claims;
  ++flights;
 }

 for(int mode=0;mode<23;++mode){
  Run r;auto& f=r.F;auto& t=r.State;
  r.Jump(mode!=0);
  if(mode==1)f.Roof=true;
  if(mode==2)f.Wall=true;
  if(mode==3)f.Cable=true;
  if(mode==4)f.Nav.BadFloor=true;
  if(mode==5)f.Nav.Wall=true;
  if(mode==6)f.Bind=1;
  if(mode==7)f.Mobility.Launch=true;
  if(mode==8)f.Evade=1;
  if(mode==9)t.Journey.Cooldown=.5f;
  if(mode==10)f.Here.Z=376.;
  if(mode==11)f.Velocity.Z=-476.;
  if(mode==12)t.Journey.JumpAge=1;
  if(mode==13){r.LookAt(.19);f.PadFeel.Config.SlipAssist=false;}
  if(mode==14)r.LookAt(.19);
  if(mode==16)t.Suspend(f);
  if(mode==17)f.Look={1,0,0};
  if(mode==18){r.LookAt(.19);f.Firing=true;}
  if(mode==19){r.LookAt(.19);f.Aim=.74f;}
  if(mode==20){f.Menu=true;t.Suspend(f);}
  if(mode==21)f.Slide=.18f;
  if(mode==22)f.PendingLaunchVelocity={1780,0,290};
  r.Tick(true,true,mode!=14,mode==15);
  assertx(!t.IsTethered()&&t.Casts==0&&t.Journey.Ticket==0);
 }
 for(int mode=0;mode<8;++mode){
  Run r;auto& f=r.F;auto& t=r.State;
  r.Jump();r.LookAt(.19);r.Tick(true,true);
  assertx(t.IsTethered()&&t.Guided);
  for(int i=0;i<22;++i){f.Advance(r.Dt);r.Tick();}
  assertx(t.Shot()==1);
  if(mode==0){t.Suspend(f);assertx(t.Drops==1&&f.Velocity.Z<0);}
  if(mode==1){f.Cable=true;r.Tick();assertx(t.Cuts==1);}
  if(mode==2){f.Wall=true;r.Tick();assertx(t.Cuts==1);}
  if(mode==3){f.Here.X+=240;r.Tick();assertx(t.Cuts==1);}
  if(mode==4){f.Evade=.21f;f.Velocity.X=2300;r.Tick();assertx(t.Drops==0&&f.Velocity.X==2300);}
  if(mode==5){f.Mobility.Launch=true;f.Velocity.Z=920;r.Tick();assertx(t.Drops==0&&f.Velocity.Z==920);}
  if(mode==6){r.Tick(true,true);assertx(t.Drops==1&&f.Velocity.Size2D()<=645.001);}
  if(mode==7){
   f.Curb=true;
   for(int i=0;i<50&&t.IsTethered();i++){f.Advance(r.Dt);r.Tick(false,false,true,false,1);}
   assertx(f.Here.Y<=128&&t.Cuts==0&&t.Exited==1);
  }
  assertx(!t.IsTethered()&&!t.Bonus&&t.Journey.Cooldown>1.f);
  f.Magic.Mana=97;
  f.Menu=true;t.Confirm(f,r.Bot,1);f.Menu=false;
  f.Proof.Active=true;t.Confirm(f,r.Bot,1);f.Proof.Active=false;
  f.Practice=true;t.Confirm(f,r.Bot,1);f.Practice=false;
  r.Bot.HP=0;t.Confirm(f,r.Bot,1);r.Bot.HP=35;
  t.Confirm(f,r.Bot,2);
  assertx(t.Rewards==0);
  t.Confirm(f,r.Bot,1);
  assertx(t.Rewards==1&&f.Magic.Mana==100&&t.LastGain==3);
  t.Journey.Catch();t.Confirm(f,r.Bot,1);assertx(t.Rewards==1);
 }
 for(int i=0;i<4;++i)assertx(sounds[i]>0);
 std::cout<<"Slipstream PASS flights="<<flights<<" frames="<<frames<<" verified stamps="<<claims<<" denial and release cases=31\n";
 std::cout<<"apex="<<minApex<<".."<<maxApex<<" cm, max integration residual="<<maxError<<" cm, max landing delta="<<maxTravel<<" cm, peak repeated sweeps="<<maxChecks<<"\n";

 int WindRuns=0,Chained=0;
 double MinWindow=10,TravelError=0,Ceiling=0;
 auto ResetWind=[&](Run& r,double x=0,double y=0){
   Station=Longreach::FStation{};
   Station.Plan.Lanes.push_back({{0,0,0},{1,0,0},0});
   Station.Plan.Lanes.push_back({{4000,0,0},{-1,0,0},180});
   r.State.Wind.Present=true;
   r.F.Here={x,y,98};
   r.F.Look={1,0,0};
 };
 for(int rate:{20,24,30,45,60,90,120,144,240})
 for(int gravity:{-588,-980})
 for(int initial:{-194,-125,0,125,194})
 for(int side:{-137,0,137})
 for(int steer:{-1,0,1,2})
 for(int mode:{0,1,2,3}){
    if(initial*initial+side*side>196*196)continue;
    Run r(Longreach::Hook);
    auto& f=r.F;auto& t=r.State;
    ResetWind(r,initial,side);
    r.Dt=1.f/rate;f.Gravity=float(gravity);
    r.Tick(true,true,true,false,steer);
    assertx(t.Riding()&&t.Traveling()&&!f.Ground&&t.Wind.Count==1&&t.Journey.Armed);
    double window=0,peak=0.;
    bool used=false;
    for(int i=0;i<4*rate&&!f.Ground;++i){
       f.Advance(r.Dt);
       if(t.Riding())peak=std::max(peak,f.Here.Z);
       r.LookAt();
       bool press=false;
       if(mode==1&&t.Available&&!used){press=used=true;}
       if(mode==2&&t.Riding()&&t.Wind.Phase>.29){press=true;f.Look={0,1,0};}
       r.Tick(press,press||mode==3,true,false,steer==2?(t.Wind.Phase<.42?1.:-1.):steer);
       if(mode==0&&t.Available)window+=r.Dt;
       assertx(std::isfinite(f.Velocity.Size())&&f.Velocity.Size()<2921.);
       if(t.Riding())assertx(std::abs(f.Here.Y)<237.);
    }
    assertx(f.Ground&&!t.Riding()&&!t.Traveling());
    assertx(t.Wind.Cuts==0);
    if(mode==1){
        assertx(t.Wind.Transfers==1&&t.Casts==1&&t.Exited==1&&f.Magic.Mana==59.f);
        t.Confirm(f,r.Bot,t.Journey.Ticket);t.Confirm(f,r.Bot,t.Journey.Ticket);
        assertx(f.Magic.Mana==71.f);++Chained;
    }else if(mode==2)assertx(t.Wind.Brakes==1&&f.Here.X<2110.);
    else{
        assertx(t.Wind.Released==1&&!t.Casts);
        TravelError=std::max(TravelError,std::abs(f.Here.X-Longreach::Delivery));
        if(mode==0)MinWindow=std::min(MinWindow,window);
        Ceiling=std::max(Ceiling,peak);
        assertx(peak>299&&peak<=329);
    }
    ++WindRuns;
 }
 assertx(TravelError<184.&&MinWindow>.38);
 for(int j=0;j<14;++j){
    Run r(Longreach::Hook);auto& f=r.F;auto& t=r.State;
    ResetWind(r);
    if(j==0)f.Wall=true;
    if(j==1)f.Roof=true;
    if(j==2)f.Nav.BadFloor=true;
    if(j==3)f.Look={0,1,0};
    if(j==4)f.Here.Y=215;
    if(j==5)f.Mobility.Launch=true;
    if(j==6)f.PendingLaunchVelocity={1000,0,430};
    if(j==7)Station.Cool[0]=1;
    if(j==8)f.Bind=1;
    r.Tick(j!=9,true);
    if(j<10){assertx(!t.Riding()&&t.Wind.Count==0);continue;}
    assertx(t.Riding());
    for(int i=0;i<17;++i){f.Advance(r.Dt);r.Tick();}
    if(j==10)t.Suspend(f);
    if(j==11){f.Wall=true;r.Tick();assertx(t.Wind.Cuts==1);}
    if(j==12){f.PendingLaunchVelocity={2020,0,107};r.Tick();assertx(f.PendingLaunchVelocity.X==2020);}
    if(j==13){f.Here.X+=293;r.Tick();assertx(t.Wind.Cuts==1);}
    assertx(!t.Riding());
 }
 for(int i=136;i<=141;++i)assertx(sounds[i-112]>0);
 std::cout<<"Wind PASS traces="<<WindRuns<<" handoffs="<<Chained<<" max apex="<<Ceiling<<" max landing error="<<TravelError<<" min ring window="<<MinWindow<<"s\n";
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="wind-qa-") as directory:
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

